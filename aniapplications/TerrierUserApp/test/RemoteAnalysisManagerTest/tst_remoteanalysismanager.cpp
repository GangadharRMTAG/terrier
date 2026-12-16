/**
 * @file      test/RemoteAnalysisManagerTest/tst_remoteanalysismanager.cpp
 * @brief     QTest suite for how RemoteAnalysisManager handles middleware responses.
 * @details   Feeds response messages through MiddlewareClient::jsonReceived() and checks
 *            the signals and state that result: the initial-load lifecycle (including a
 *            device without tests and an unanswered request), login, template lists,
 *            permissions and logout. Login forwarding is checked against FakeMiddleware.
 * @author    Gangadhar Thalange
 * @copyright Copyright (c) 2026 Wabtec Corporation. All rights reserved.
 */

#include <QJsonArray>
#include <QLoggingCategory>
#include <QRegularExpression>
#include <QSignalSpy>
#include <QTest>

#include "include/managers/remoteanalysismanager.h"
#include "test/common/fakemiddleware.h"

namespace {

/**
 * @brief Builds a middleware response <tt>{commandId, params}</tt>.
 */
QJsonObject response(int commandId, const QJsonObject &params)
{
    return QJsonObject{ { "commandId", commandId }, { "params", params } };
}

/**
 * @brief Builds a 110 response listing @p ids (newest first).
 */
QJsonObject latestTestIds(const QList<int> &ids)
{
    QJsonArray tidInfo;
    for (int id : ids)
        tidInfo.append(QJsonObject{ { "tid", id } });
    return response(110, QJsonObject{ { "tidInfo", tidInfo } });
}

/**
 * @brief Builds a 101 response with a minimal test result for @p testId.
 */
QJsonObject testResult(int testId)
{
    const QJsonObject analysis{ { "testId", testId }, { "methodDispName", "Alloy" } };
    return response(101, QJsonObject{ { "testResult", QJsonObject{ { "analysis", analysis } } } });
}

/**
 * @brief Builds a 301 login response; a non-zero @p errorCode means a wrong PIN.
 */
QJsonObject loginResponse(int errorCode, const QString &userType = QString())
{
    QJsonObject message = response(301, QJsonObject{ { "userType", userType } });
    message.insert("error", QJsonObject{ { "errorCode", errorCode } });
    return message;
}

} // namespace

/**
 * @class RemoteAnalysisManagerTest
 * @brief Unit tests for RemoteAnalysisManager.
 */
class RemoteAnalysisManagerTest : public QObject
{
    Q_OBJECT

private slots:
    void initTestCase();

    void initialLoadWithoutTests();
    void initialLoadWaitsForFirstResult();
    void unansweredResultTimesOut();
    void wrongPin();
    void loginSucceeds();
    void loginForwardsAllParameters();
    void notesTemplateListSortedWithoutNone();
    void batchModeTemplatesForwarded();
    void pdfTemplateListKeepsStrings();
    void permissionsAndElementOrder();
    void permissionsWithoutSubGroups();
    void logoutClearsSession();
    void resultsAfterLogoutIgnored();
    void methodsRequestedOnlyAfterLogin();
    void pushedResultsStayBounded();
    void newestKeptAfterPagingToTheEnd();
    void pushedResultWhilePagedAwayIsLoadedLater();
};

/**
 * @brief Silences the "middleware not ready" warnings of the unconnected client.
 */
void RemoteAnalysisManagerTest::initTestCase()
{
    QLoggingCategory::setFilterRules(QStringLiteral("terrier.transport.warning=false"));
}

/**
 * @brief A device without tests still finishes the initial load (with 0 results).
 */
void RemoteAnalysisManagerTest::initialLoadWithoutTests()
{
    MiddlewareClient client;
    RemoteAnalysisManager manager(&client);
    QSignalSpy ready(&manager, &RemoteAnalysisManager::initialDataReady);

    emit client.jsonReceived(latestTestIds({}));

    QCOMPARE(ready.count(), 1);
    QCOMPARE(ready.at(0).at(0).toInt(), 0);
}

/**
 * @brief With tests, the initial load finishes on the first result, and only once.
 */
void RemoteAnalysisManagerTest::initialLoadWaitsForFirstResult()
{
    MiddlewareClient client;
    RemoteAnalysisManager manager(&client);
    QSignalSpy ready(&manager, &RemoteAnalysisManager::initialDataReady);

    emit client.jsonReceived(latestTestIds({ 2, 1 }));
    QCOMPARE(ready.count(), 0);

    emit client.jsonReceived(testResult(2));
    QCOMPARE(ready.count(), 1);
    QCOMPARE(ready.at(0).at(0).toInt(), 1);

    emit client.jsonReceived(testResult(1));
    QCOMPARE(ready.count(), 1);
    QCOMPARE(manager.results().size(), 2);
    QCOMPARE(manager.results().at(0)->testId(), 2);
}

/**
 * @brief A result request without an answer is abandoned so loading can finish.
 */
void RemoteAnalysisManagerTest::unansweredResultTimesOut()
{
    MiddlewareClient client;
    RemoteAnalysisManager manager(&client);
    QSignalSpy ready(&manager, &RemoteAnalysisManager::initialDataReady);

    QTest::ignoreMessage(QtWarningMsg, QRegularExpression("No answer for test 7 within"));
    emit client.jsonReceived(latestTestIds({ 7 }));
    QCOMPARE(ready.count(), 0);

    QTRY_COMPARE_WITH_TIMEOUT(ready.count(), 1, 8000);
    QCOMPARE(ready.at(0).at(0).toInt(), 0);
}

/**
 * @brief A 301 error reports invalidPassword() and does not log in.
 */
void RemoteAnalysisManagerTest::wrongPin()
{
    MiddlewareClient client;
    RemoteAnalysisManager manager(&client);
    QSignalSpy invalid(&manager, &RemoteAnalysisManager::invalidPassword);
    QSignalSpy success(&manager, &RemoteAnalysisManager::loginSuccessful);

    emit client.jsonReceived(loginResponse(5));

    QCOMPARE(invalid.count(), 1);
    QCOMPARE(success.count(), 0);
    QVERIFY(!manager.isLoggedIn());
}

/**
 * @brief A successful 301 logs in and stores the user type.
 */
void RemoteAnalysisManagerTest::loginSucceeds()
{
    MiddlewareClient client;
    RemoteAnalysisManager manager(&client);
    QSignalSpy success(&manager, &RemoteAnalysisManager::loginSuccessful);

    emit client.jsonReceived(loginResponse(0, QStringLiteral("Admin")));

    QCOMPARE(success.count(), 1);
    QVERIFY(manager.isLoggedIn());
    QCOMPARE(manager.userType(), QStringLiteral("Admin"));
}

/**
 * @brief login() passes the sound and login-type flags through to the middleware.
 */
void RemoteAnalysisManagerTest::loginForwardsAllParameters()
{
    FakeMiddleware server;
    MiddlewareClient client;
    RemoteAnalysisManager manager(&client);
    QVERIFY(server.connectClient(client));

    manager.login(QStringLiteral("operator"), QStringLiteral("1234"), false, false);

    QVERIFY(QTest::qWaitFor([&server]() {
        for (const QJsonObject &command : server.commands())
            if (command.value("commandId").toInt() == 301)
                return true;
        return false;
    }, 3000));
    for (const QJsonObject &command : server.commands()) {
        if (command.value("commandId").toInt() != 301)
            continue;
        const QJsonObject params = command.value("params").toObject();
        QCOMPARE(params.value("withSound").toBool(true), false);
        QCOMPARE(params.value("fullLogin").toBool(true), false);
    }
}

/**
 * @brief The notes template list is sorted and "None" is removed.
 */
void RemoteAnalysisManagerTest::notesTemplateListSortedWithoutNone()
{
    MiddlewareClient client;
    RemoteAnalysisManager manager(&client);
    QSignalSpy list(&manager, &RemoteAnalysisManager::notesTemplateListReceived);

    emit client.jsonReceived(response(789, QJsonObject{ { "tifTemplateList", QJsonArray{ "b", "None", "a" } } }));

    QCOMPARE(list.count(), 1);
    QCOMPARE(list.at(0).at(0).toStringList(), (QStringList{ "a", "b" }));
}

/**
 * @brief The batch mode template response (614) is forwarded.
 */
void RemoteAnalysisManagerTest::batchModeTemplatesForwarded()
{
    MiddlewareClient client;
    RemoteAnalysisManager manager(&client);
    QSignalSpy templates(&manager, &RemoteAnalysisManager::batchModeTemplateListReceived);

    const QJsonObject params{ { "templates", QJsonArray{ "Batch1" } } };
    emit client.jsonReceived(response(614, params));

    QCOMPARE(templates.count(), 1);
    QCOMPARE(templates.at(0).at(0).toJsonObject(), params);
}

/**
 * @brief The PDF template list (818) keeps only string entries.
 */
void RemoteAnalysisManagerTest::pdfTemplateListKeepsStrings()
{
    MiddlewareClient client;
    RemoteAnalysisManager manager(&client);
    QSignalSpy list(&manager, &RemoteAnalysisManager::pdfTemplateListReceived);

    emit client.jsonReceived(response(818, QJsonObject{ { "templateList", QJsonArray{ "T1", 5, "T2" } } }));

    QCOMPARE(list.count(), 1);
    QCOMPARE(list.at(0).at(0).toStringList(), (QStringList{ "T1", "T2" }));
}

/**
 * @brief A 403 message updates permissions and forwards the element order.
 */
void RemoteAnalysisManagerTest::permissionsAndElementOrder()
{
    MiddlewareClient client;
    RemoteAnalysisManager manager(&client);
    QSignalSpy order(&manager, &RemoteAnalysisManager::elementOrderReceived);
    emit client.jsonReceived(loginResponse(0, QStringLiteral("Operator")));

    const QJsonArray actions{ QJsonObject{ { "actionID", "BEAM" }, { "status", true } },
                              QJsonObject{ { "actionID", "EXPO" }, { "status", false } } };
    const QJsonObject actionsData{
        { "mainTrayActions", QJsonArray{ QJsonObject{ { "subGroups", QJsonArray{ QJsonObject{ { "actions", actions } } } } } } }
    };
    const QJsonObject elementOrder{ { "customOrder", QJsonArray{ "Fe", "Ni" } } };
    emit client.jsonReceived(response(403, QJsonObject{ { "actionsData", actionsData },
                                                        { "elementOrder", elementOrder } }));

    QVERIFY(manager.hasActionPermission(QStringLiteral("BEAM")));
    QVERIFY(manager.hasActionPermission(QStringLiteral("EXPO")));
    QVERIFY(!manager.hasActionPermission(QStringLiteral("NOPE")));
    QVERIFY(manager.hasActionPermission(QString()));
    QVERIFY(manager.isActionDisabled(QStringLiteral("EXPO")));
    QVERIFY(!manager.isActionDisabled(QStringLiteral("BEAM")));
    QCOMPARE(order.count(), 1);
    QCOMPARE(order.at(0).at(0).toJsonObject(), elementOrder);
}

/**
 * @brief Actions directly in a group are used; the first entry of a repeated id wins; logout resets.
 */
void RemoteAnalysisManagerTest::permissionsWithoutSubGroups()
{
    MiddlewareClient client;
    RemoteAnalysisManager manager(&client);
    emit client.jsonReceived(loginResponse(0, QStringLiteral("Operator")));

    const QJsonArray actions{ QJsonObject{ { "actionID", "SAVE" }, { "status", false } },
                              QJsonObject{ { "actionID", "SAVE" }, { "status", true } },
                              QJsonObject{ { "actionID", "" }, { "status", true } } };
    const QJsonObject actionsData{
        { "mainTrayActions", QJsonArray{ QJsonObject{ { "actions", actions } } } }
    };
    emit client.jsonReceived(response(403, QJsonObject{ { "actionsData", actionsData } }));

    QVERIFY(manager.hasActionPermission(QStringLiteral("SAVE")));
    QVERIFY(manager.isActionDisabled(QStringLiteral("SAVE")));
    QVERIFY(!manager.hasActionPermission(QStringLiteral("OTHER")));

    QTest::ignoreMessage(QtInfoMsg, "Logout: clearing session data");
    manager.logout();
    QVERIFY(manager.hasActionPermission(QStringLiteral("OTHER")));
    QVERIFY(!manager.isActionDisabled(QStringLiteral("SAVE")));
}

/**
 * @brief logout() clears results and the session.
 */
void RemoteAnalysisManagerTest::logoutClearsSession()
{
    MiddlewareClient client;
    RemoteAnalysisManager manager(&client);
    emit client.jsonReceived(loginResponse(0, QStringLiteral("Admin")));
    emit client.jsonReceived(latestTestIds({ 3 }));
    emit client.jsonReceived(testResult(3));
    QCOMPARE(manager.results().size(), 1);

    QTest::ignoreMessage(QtInfoMsg, "Logout: clearing session data");
    manager.logout();

    QVERIFY(manager.results().isEmpty());
    QVERIFY(!manager.isLoggedIn());
    QVERIFY(manager.userType().isEmpty());
    QVERIFY(manager.actionsData().isEmpty());
}

/**
 * @brief Answers that arrive after logout are dropped; the next login accepts results again.
 */
void RemoteAnalysisManagerTest::resultsAfterLogoutIgnored()
{
    MiddlewareClient client;
    RemoteAnalysisManager manager(&client);
    emit client.jsonReceived(loginResponse(0, QStringLiteral("Admin")));
    emit client.jsonReceived(latestTestIds({ 3 }));
    manager.logout();
    QSignalSpy ready(&manager, &RemoteAnalysisManager::initialDataReady);

    emit client.jsonReceived(latestTestIds({ 3 }));
    emit client.jsonReceived(testResult(3));
    QVERIFY(manager.results().isEmpty());
    QCOMPARE(ready.count(), 0);

    emit client.jsonReceived(loginResponse(0, QStringLiteral("Admin")));
    emit client.jsonReceived(latestTestIds({ 3 }));
    emit client.jsonReceived(testResult(3));
    QCOMPARE(manager.results().size(), 1);
}

/**
 * @brief The method list, which selects the first method, is only requested once the PIN was accepted.
 */
void RemoteAnalysisManagerTest::methodsRequestedOnlyAfterLogin()
{
    FakeMiddleware server;
    MiddlewareClient client;
    RemoteAnalysisManager manager(&client);
    QVERIFY(server.connectClient(client));
    const auto requested = [&server]() {
        for (const QJsonObject &command : server.commands())
            if (command.value("commandId").toInt() == 701)
                return true;
        return false;
    };

    emit client.jsonReceived(loginResponse(5));
    QTest::qWait(200);
    QVERIFY(!requested());

    emit client.jsonReceived(loginResponse(0, QStringLiteral("Admin")));
    QTRY_VERIFY(requested());
}

/**
 * @brief Results sent by the middleware itself replace the oldest ones instead of piling up.
 */
void RemoteAnalysisManagerTest::pushedResultsStayBounded()
{
    MiddlewareClient client;
    RemoteAnalysisManager manager(&client);
    for (int id = 1; id <= 200; ++id)
        emit client.jsonReceived(testResult(id));

    QCOMPARE(manager.results().size(), 25);
    QCOMPARE(manager.results().constFirst()->testId(), 200);
    QCOMPARE(manager.results().constLast()->testId(), 176);
}

/**
 * @brief Asking for older results when there are none must not drop the next new result.
 */
void RemoteAnalysisManagerTest::newestKeptAfterPagingToTheEnd()
{
    MiddlewareClient client;
    RemoteAnalysisManager manager(&client);
    for (int id = 1; id <= 25; ++id)
        emit client.jsonReceived(testResult(id));

    manager.addOlderRecords();
    emit client.jsonReceived(testResult(26));

    QCOMPARE(manager.results().size(), 25);
    QCOMPARE(manager.results().constFirst()->testId(), 26);
}

/**
 * @brief A new result leaves no gap when the newest results were paged out; paging back loads it.
 */
void RemoteAnalysisManagerTest::pushedResultWhilePagedAwayIsLoadedLater()
{
    MiddlewareClient client;
    RemoteAnalysisManager manager(&client);
    for (int id = 11; id <= 35; ++id)
        emit client.jsonReceived(testResult(id));

    manager.addOlderRecords();
    for (int id = 10; id >= 6; --id)
        emit client.jsonReceived(testResult(id));
    QCOMPARE(manager.results().constFirst()->testId(), 30);

    emit client.jsonReceived(testResult(36));
    QCOMPARE(manager.results().constFirst()->testId(), 30);

    manager.addNewerRecords();
    for (int id = 31; id <= 35; ++id)
        emit client.jsonReceived(testResult(id));
    manager.addNewerRecords();
    emit client.jsonReceived(testResult(36));
    QCOMPARE(manager.results().size(), 25);
    QCOMPARE(manager.results().constFirst()->testId(), 36);
}

QTEST_GUILESS_MAIN(RemoteAnalysisManagerTest)
#include "tst_remoteanalysismanager.moc"
