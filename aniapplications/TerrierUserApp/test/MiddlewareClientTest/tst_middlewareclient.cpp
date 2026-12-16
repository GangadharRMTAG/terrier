/**
 * @file      test/MiddlewareClientTest/tst_middlewareclient.cpp
 * @brief     QTest suite for the MiddlewareClient WebSocket transport.
 * @details   Connects the client to an in-process FakeMiddleware and checks the
 *            handshake, the command frames it sends, that nothing is sent before the
 *            handshake, and that the logged copy of a login hides the password.
 * @author    Gangadhar Thalange
 * @copyright Copyright (c) 2026 Wabtec Corporation. All rights reserved.
 */

#include <QJsonArray>
#include <QLoggingCategory>
#include <QRegularExpression>
#include <QTcpServer>
#include <QTest>

#include "test/common/fakemiddleware.h"

namespace {

/** @brief Messages captured by captureMessage() while a test installs it. */
QStringList g_capturedMessages;

/** @brief Handler that was active before captureMessage() (QTest's own). */
QtMessageHandler g_previousHandler = nullptr;

/**
 * @brief Message handler that records every message instead of printing it.
 */
void captureMessage(QtMsgType, const QMessageLogContext &, const QString &message)
{
    g_capturedMessages.append(message);
}

} // namespace

/**
 * @class MiddlewareClientTest
 * @brief Unit tests for MiddlewareClient.
 */
class MiddlewareClientTest : public QObject
{
    Q_OBJECT

private slots:
    void cleanup();

    void handshake();
    void commandFrames_data();
    void commandFrames();
    void requestIdsIncrease();
    void loginSendsAllParameters();
    void commandsDroppedBeforeHandshake();
    void debugLoggingOffByDefault();
    void passwordRedactedInLog();
    void pendingAttemptIsReplaced();
    void initialConnectionRetriedWhenEnabled();
    void disconnectStopsRetrying();
};

/**
 * @brief Restores logging after each test.
 */
void MiddlewareClientTest::cleanup()
{
    QLoggingCategory::setFilterRules(QString());
    g_capturedMessages.clear();
}

/**
 * @brief The client greets the server and reports handshakeReady() on "Server ready".
 */
void MiddlewareClientTest::handshake()
{
    FakeMiddleware server;
    QVERIFY(server.isListening());
    MiddlewareClient client;
    QVERIFY(!client.isHandshakeReady());

    QVERIFY(server.connectClient(client));
    QVERIFY(client.isConnected());
    QVERIFY(client.isHandshakeReady());
}

/**
 * @brief One row per request method: the command number and parameters it must send.
 */
void MiddlewareClientTest::commandFrames_data()
{
    QTest::addColumn<int>("request");
    QTest::addColumn<int>("commandId");
    QTest::addColumn<QJsonObject>("params");

    QTest::newRow("getResults") << 0 << 101 << QJsonObject{ { "xrfString", "42" } };
    QTest::newRow("getLatestTestIds default") << 1 << 110 << QJsonObject{ { "number", 25 } };
    QTest::newRow("getLatestTestIds 10") << 2 << 110 << QJsonObject{ { "number", 10 } };
    QTest::newRow("getNotesSettings") << 3 << 790 << QJsonObject{ { "templateName", "Lot" } };
    QTest::newRow("getUserFactorTemplate") << 4 << 751 << QJsonObject{ { "templateName", "UF1" } };
    QTest::newRow("setActiveUserFactor") << 5 << 756 << QJsonObject{ { "name", "UF1" } };
    QTest::newRow("setBeamConfiguration map") << 6 << 772 << QJsonObject{ { "beam", 1 } };
    QTest::newRow("getNotesList") << 7 << 789 << QJsonObject{};
    QTest::newRow("updateUserFactorTemplate") << 8 << 755
        << QJsonObject{ { "UF1", QJsonObject{ { "sample", QJsonArray{ 1, 2 } } } } };
}

/**
 * @brief Each request method sends its command number and parameters.
 */
void MiddlewareClientTest::commandFrames()
{
    QFETCH(int, request);
    QFETCH(int, commandId);
    QFETCH(QJsonObject, params);

    FakeMiddleware server;
    MiddlewareClient client;
    QVERIFY(server.connectClient(client));

    switch (request) {
    case 0: client.getResults(QStringLiteral("42")); break;
    case 1: client.getLatestTestIds(0); break;
    case 2: client.getLatestTestIds(10); break;
    case 3: client.getNotesSettings(QStringLiteral("Lot")); break;
    case 4: client.getUserFactorTemplate(QStringLiteral("UF1")); break;
    case 5: client.setActiveUserFactor(QStringLiteral("UF1")); break;
    case 6: client.setBeamConfiguration(QVariantMap{ { QStringLiteral("beam"), 1 } }); break;
    case 7: client.getNotesList(); break;
    case 8: client.updateUserFactorTemplate(QStringLiteral("UF1"), QJsonArray{ 1, 2 }); break;
    default: QFAIL("unknown request");
    }

    QVERIFY(server.waitForCommands(1));
    const QJsonObject frame = server.commands().constFirst();
    QCOMPARE(frame.value("commandId").toInt(), commandId);
    QCOMPARE(frame.value("params").toObject(), params);
    QVERIFY(frame.contains("id"));
}

/**
 * @brief Every command gets the next request id.
 */
void MiddlewareClientTest::requestIdsIncrease()
{
    FakeMiddleware server;
    MiddlewareClient client;
    QVERIFY(server.connectClient(client));

    client.getMethodList();
    client.getUserList();
    QVERIFY(server.waitForCommands(2));
    const int first = server.commands().at(0).value("id").toInt();
    QCOMPARE(server.commands().at(1).value("id").toInt(), first + 1);
}

/**
 * @brief Login (301) carries user, password, sound and login type, and sends nothing else.
 */
void MiddlewareClientTest::loginSendsAllParameters()
{
    FakeMiddleware server;
    MiddlewareClient client;
    QVERIFY(server.connectClient(client));

    client.login(QStringLiteral("operator"), QStringLiteral("1234"), false, false);

    QVERIFY(server.waitForCommands(1));
    QTest::qWait(200);
    QCOMPARE(server.commands().size(), 1);
    const QJsonObject login = server.commands().at(0);
    QCOMPARE(login.value("commandId").toInt(), 301);
    const QJsonObject params = login.value("params").toObject();
    QCOMPARE(params.value("userId").toString(), QStringLiteral("operator"));
    QCOMPARE(params.value("password").toString(), QStringLiteral("1234"));
    QCOMPARE(params.value("withSound").toBool(true), false);
    QCOMPARE(params.value("fullLogin").toBool(true), false);
}

/**
 * @brief Commands are not sent (and a warning is logged) until the handshake completes.
 */
void MiddlewareClientTest::commandsDroppedBeforeHandshake()
{
    FakeMiddleware server;
    MiddlewareClient client;
    QVERIFY(server.connectClient(client, false));

    QTest::ignoreMessage(QtWarningMsg, QRegularExpression("not ready \\(awaiting handshake\\); dropping command 110"));
    client.getLatestTestIds(5);
    QTest::qWait(200);
    QVERIFY(server.commands().isEmpty());
}

/**
 * @brief Without logging rules, sent commands are not logged (debug is off by default).
 */
void MiddlewareClientTest::debugLoggingOffByDefault()
{
    FakeMiddleware server;
    MiddlewareClient client;
    QVERIFY(server.connectClient(client));

    g_previousHandler = qInstallMessageHandler(captureMessage);
    client.getMethodList();
    QVERIFY(server.waitForCommands(1));
    qInstallMessageHandler(g_previousHandler);

    for (const QString &message : std::as_const(g_capturedMessages))
        QVERIFY2(!message.contains(QLatin1String("Sending:")), qPrintable(message));
}

/**
 * @brief With debug logging on, the logged login frame hides the password; the sent frame keeps it.
 */
void MiddlewareClientTest::passwordRedactedInLog()
{
    FakeMiddleware server;
    MiddlewareClient client;
    QVERIFY(server.connectClient(client));

    QLoggingCategory::setFilterRules(QStringLiteral("terrier.transport.debug=true"));
    g_previousHandler = qInstallMessageHandler(captureMessage);
    client.login(QStringLiteral("operator"), QStringLiteral("secret-pin"));
    QVERIFY(server.waitForCommands(1));
    qInstallMessageHandler(g_previousHandler);

    const QString log = g_capturedMessages.join(QLatin1Char('\n'));
    QVERIFY2(log.contains(QLatin1String("\"commandId\":301")), qPrintable(log));
    QVERIFY2(log.contains(QLatin1String("\"password\":\"***\"")), qPrintable(log));
    QVERIFY2(!log.contains(QLatin1String("secret-pin")), qPrintable(log));

    const QJsonObject params = server.commands().constFirst().value("params").toObject();
    QCOMPARE(params.value("password").toString(), QStringLiteral("secret-pin"));
}

/**
 * @brief Connecting to another address works while an earlier attempt is still unanswered.
 */
void MiddlewareClientTest::pendingAttemptIsReplaced()
{
    QTcpServer silent;  // Accepts the connection but never answers the WebSocket request.
    QVERIFY(silent.listen(QHostAddress::LocalHost));
    MiddlewareClient client;
    client.setServerUrl(QStringLiteral("ws://127.0.0.1:%1").arg(silent.serverPort()));
    client.connectToServer();
    QTest::qWait(200);

    client.disconnectFromServer();
    FakeMiddleware server;
    QVERIFY(server.connectClient(client));
}

/**
 * @brief With retrying on, the client connects to a server that starts after the first attempt.
 */
void MiddlewareClientTest::initialConnectionRetriedWhenEnabled()
{
    quint16 port = 0;
    {
        QTcpServer probe;
        QVERIFY(probe.listen(QHostAddress::LocalHost));
        port = probe.serverPort();
    }
    MiddlewareClient client;
    QSignalSpy failed(&client, &MiddlewareClient::errorOccurred);
    QSignalSpy connected(&client, &MiddlewareClient::connected);
    QLoggingCategory::setFilterRules(QStringLiteral("terrier.transport.warning=false"));
    client.setRetryInitialConnection(true);
    client.setServerUrl(QStringLiteral("ws://127.0.0.1:%1").arg(port));
    client.connectToServer();
    QTRY_VERIFY_WITH_TIMEOUT(failed.count() > 0, 15000);

    QWebSocketServer late(QStringLiteral("late"), QWebSocketServer::NonSecureMode);
    QVERIFY(late.listen(QHostAddress::LocalHost, port));
    QTRY_COMPARE_WITH_TIMEOUT(connected.count(), 1, 15000);
}

/**
 * @brief disconnectFromServer() does not reconnect by itself.
 */
void MiddlewareClientTest::disconnectStopsRetrying()
{
    FakeMiddleware server;
    MiddlewareClient client;
    QVERIFY(server.connectClient(client));
    QSignalSpy connected(&client, &MiddlewareClient::connected);
    client.disconnectFromServer();
    QTest::qWait(4000);
    QCOMPARE(connected.count(), 0);
    QVERIFY(!client.isConnected());
}

QTEST_GUILESS_MAIN(MiddlewareClientTest)
#include "tst_middlewareclient.moc"
