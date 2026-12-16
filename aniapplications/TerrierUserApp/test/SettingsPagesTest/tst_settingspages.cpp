/**
 * @file      test/SettingsPagesTest/tst_settingspages.cpp
 * @brief     QTest suite that guards device settings against unintended writes.
 * @details   Loads the real Main.qml, logs in to an in-process simulated device and opens
 *            and closes every settings page. Nothing may be written unless the user edited
 *            something, whether or not the device has answered yet; an edit must be written
 *            with all other values intact. Edits are also made with mouse and keyboard and left
 *            with the header's back arrow, as a user does it.
 * @author    Gangadhar Thalange
 * @copyright Copyright (c) 2026 Wabtec Corporation. All rights reserved.
 */

#include <QHash>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QQmlApplicationEngine>
#include <QQmlExpression>
#include <QQuickItem>
#include <QQuickWindow>
#include <QSet>
#include <QSignalSpy>
#include <QTest>
#include <QWebSocket>
#include <QWebSocketServer>

#include "include/appinterface.h"
#include "include/transport/middlewareclient.h"

#include <algorithm>

namespace {

constexpr int EchoCommand = 9999;  ///< Command the simulated device sends straight back.

/**
 * @brief Parses a JSON object literal.
 */
QJsonObject json(const char *text)
{
    return QJsonDocument::fromJson(text).object();
}

/**
 * @class SimulatedDevice
 * @brief Answers the app's requests with fixed settings and records everything that writes.
 */
class SimulatedDevice
{
public:
    /** @brief One write command received from the app. */
    struct Write
    {
        int commandId;       ///< Command number.
        QJsonObject params;  ///< Command parameters.
    };

    SimulatedDevice()
        : m_server(QStringLiteral("SimulatedDevice"), QWebSocketServer::NonSecureMode)
    {
        m_answers.insert(317, json(R"({"userIdList":"Factory,Operator"})"));
        m_answers.insert(110, json(R"({"tidInfo":[]})"));
        m_answers.insert(701, json(R"({"methodList":[{"id":"alloy-1","name":"Alloy"}]})"));
        m_answers.insert(739, json(R"({"hideChemistry":0,"showUncertainty":1,"displaySigma":2})"));
        m_answers.insert(744, json(R"({"gradeMatchOptions":{"forceLoad":false,
            "gradeMatch":{"matchParams":{"cutOff":4,"nSigma":2},"numberOfMatch":3,"gradeMessage":true,
                "nominalChemistry":false,"matchPseudoElement":false,"matchScale":100,"showMatchNumber":true},
            "passFail":{"matchParams":{"cutOff":5,"nSigma":3},"showMatchNumber":true,"grade":"SS316"},
            "gradeCompare":{"selected":"None","grade":""},"gradeLibrary":["Lib A"],"trampLibrary":"T1"}})"));
        m_answers.insert(747, json(R"({"multipleTests":{"averaging":{"autoStopCount":5,"mode":"autoStop"},
            "batch":{"selectedTemplate":"B1"},
            "repeatTests":{"count":4,"enableAverage":true,"promptMessage":true},"type":"repeatTests"}})"));
        m_answers.insert(750, json(R"({"userFactorTemplateList":"UF1,UF2"})"));
        m_answers.insert(751, json(R"({"sample":[{"element":"Fe","factor":1.23456,"offset":0.5}]})"));
        m_answers.insert(757, json(R"({"name":"UF2"})"));
        m_answers.insert(769, json(R"({"settings":{"Allow Post-test Edit":true,
            "testInfoType":"Pre-Test Force Notes Entry",
            "Force Notes Entry":{"Post-test":false,"Pre-test":true,"enabled":true},"template":"Lot-Lot"}})"));
        m_answers.insert(771, json(R"({"beamConfiguration":{"beams":[{"beam":"Main","min":3,"max":10}],
            "testEnd":"maxTime","alloyPlusOptions":{"singleBeamNoLE":false,"singleBeamWithLE":true,
            "twoBeamsAlways":false,"smartSort":false}}})"));
        m_answers.insert(779, json(R"({"export":{"fileType":"PDF","selectedPdfLayout":"Layout1",
            "selectedTemplate":"T1","selectedLocation":"USB",
            "locationList":{"location1":"USB","location2":"SD","location3":"Net"},"autoExport":true,
            "templateOverride":{"inlineImage":true,"spectrum":true},
            "fileName":{"custom":true,"default":false,"customFileName":"plant7"}}})"));
        m_answers.insert(789, json(R"({"tifTemplateList":["Heat","Lot","None"]})"));
        m_answers.insert(614, json(R"({"templates":["B1"]})"));

        m_server.listen(QHostAddress::LocalHost);
        QObject::connect(&m_server, &QWebSocketServer::newConnection, &m_server, [this]() {
            m_peer = m_server.nextPendingConnection();
            QObject::connect(m_peer, &QWebSocket::textMessageReceived, &m_server, [this](const QString &) {
                m_peer->sendTextMessage(QStringLiteral("Server ready"));
            });
            QObject::connect(m_peer, &QWebSocket::binaryMessageReceived, &m_server, [this](const QByteArray &data) {
                handle(QJsonDocument::fromJson(data).object());
            });
        });
    }

    /** @brief Returns the ws:// URL of the device. */
    QString url() const { return QStringLiteral("ws://127.0.0.1:%1").arg(m_server.serverPort()); }

    /** @brief Stops or resumes answering requests for settings. */
    void setSilent(bool silent) { m_silent = silent; }

    QSet<int> received;   ///< Ids of all commands received so far.
    QList<Write> writes;  ///< Writes received since the last clear().

private:
    void send(int commandId, const QJsonObject &params, int errorCode = 0)
    {
        QJsonObject message{ { "commandId", commandId }, { "params", params } };
        if (errorCode != 0)
            message.insert("error", QJsonObject{ { "errorCode", errorCode } });
        m_peer->sendTextMessage(QString::fromUtf8(QJsonDocument(message).toJson(QJsonDocument::Compact)));
    }

    void handle(const QJsonObject &message)
    {
        static const QSet<int> writeCommands{ 703, 738, 745, 748, 755, 756, 772, 780, 785, 788, 792 };
        const int commandId = message.value("commandId").toInt();
        const QJsonObject params = message.value("params").toObject();

        received.insert(commandId);
        if (commandId == EchoCommand) {
            send(EchoCommand, {});
        } else if (writeCommands.contains(commandId)) {
            writes.append({ commandId, params });
        } else if (commandId == 301) {
            if (params.value("password").toString() != QLatin1String("1234")) {
                send(301, {}, 5);
                return;
            }
            send(301, { { "userType", "Factory" } });
            send(403, json(R"({"elementOrder":{"customOrder":["Fe","Ni","Cr"],"excludeList":["Ni"]}})"));
        } else if (commandId == 790) {
            const QString name = params.value("templateName").toString();
            const QJsonArray fields{
                QJsonObject{ { "label", "Heat number of the melt" }, { "dataType", "text" }, { "textValue", "A long stored value" } },
                QJsonObject{ { "label", "Shift" }, { "dataType", "fixedList" },
                             { "fixedListValues", QJsonArray{ "Day", "Night" } }, { "defaultFixedListValue", "Night" } }
            };
            send(790, { { "templateName", name }, { name, fields } });
        } else if (m_answers.contains(commandId) && !m_silent) {
            send(commandId, m_answers.value(commandId));
        }
    }

    QWebSocketServer m_server;          ///< Listening server.
    QWebSocket *m_peer = nullptr;       ///< Connected app (owned by m_server).
    QHash<int, QJsonObject> m_answers;  ///< Fixed answer per request.
    bool m_silent = false;              ///< Settings requests stay unanswered.
};

} // namespace

/**
 * @class SettingsPagesTest
 * @brief Runs the settings pages against SimulatedDevice.
 */
class SettingsPagesTest : public QObject
{
    Q_OBJECT

private slots:
    void initTestCase();
    void cleanup();

    void wrongPinWritesNothing();
    void login();
    void openAndCloseWritesNothing_data();
    void openAndCloseWritesNothing();
    void closeBeforeAnswerWritesNothing_data();
    void closeBeforeAnswerWritesNothing();
    void editIsSaved_data();
    void editIsSaved();
    void pickedUserFactorBecomesActive();
    void editedNotesFieldIsSaved();
    void typedEditIsSavedOnBack_data();
    void typedEditIsSavedOnBack();
    void editIsSavedWhenLeftThroughMenu();

private:
    QVariant evaluate(const QString &script);
    void settle();
    void openPage(const QString &actionId);
    void closePage();
    void pressBack();
    void click(QQuickItem *item);
    QQuickItem *findItem(const QString &property, const QVariant &value);
    QString writtenText() const;
    static void addPageRows();

    SimulatedDevice m_device;             ///< Device the app is connected to.
    QQmlApplicationEngine m_engine;       ///< Runs Main.qml.
    QObject *m_window = nullptr;          ///< Main window.
    MiddlewareClient *m_client = nullptr;         ///< The app's transport.
    RemoteAnalysisManager *m_analysis = nullptr;  ///< The app's analysis manager.
};

/**
 * @brief Evaluates JavaScript in the main window's context and fails the test on an error.
 */
QVariant SettingsPagesTest::evaluate(const QString &script)
{
    QQmlExpression expression(qmlContext(m_window), m_window, script);
    const QVariant result = expression.evaluate();
    if (expression.hasError())
        QTest::qFail(qPrintable(expression.error().toString()), __FILE__, __LINE__);
    return result;
}

/**
 * @brief Waits until everything sent so far was answered and handled.
 * @details Messages keep their order, so once an echo returns, all earlier requests were
 * answered. Three rounds cover requests that are sent in response to an answer.
 */
void SettingsPagesTest::settle()
{
    for (int round = 0; round < 3; ++round) {
        QSignalSpy answers(m_client, &MiddlewareClient::jsonReceived);
        m_client->sendCommand(QJsonObject{ { "commandId", EchoCommand } });
        QTRY_VERIFY_WITH_TIMEOUT(std::any_of(answers.cbegin(), answers.cend(), [](const QVariantList &answer) {
            return answer.at(0).toJsonObject().value("commandId").toInt() == EchoCommand;
        }), 10000);
    }
}

/**
 * @brief Opens a page by action id and waits until the device's answers were applied.
 */
void SettingsPagesTest::openPage(const QString &actionId)
{
    evaluate(QStringLiteral("pageManager.pushAction('%1')").arg(actionId));
    QTRY_COMPARE(evaluate(QStringLiteral("pageManager.currentPageName")).toString(), actionId);
    settle();
}

/**
 * @brief Does what the page's back button does.
 */
void SettingsPagesTest::closePage()
{
    const QString name = evaluate(QStringLiteral("pageManager.currentPageName")).toString();
    evaluate(QStringLiteral("pageManager.currentPage.saveChanges(); pageManager.popAction()"));
    QTRY_VERIFY(evaluate(QStringLiteral("pageManager.currentPageName")).toString() != name);
    settle();
}

/**
 * @brief Returns the recorded writes as text for comparisons and failure messages.
 */
QString SettingsPagesTest::writtenText() const
{
    QStringList lines;
    for (const SimulatedDevice::Write &write : m_device.writes)
        lines << QStringLiteral("%1 %2").arg(write.commandId)
                     .arg(QString::fromUtf8(QJsonDocument(write.params).toJson(QJsonDocument::Compact)));
    return lines.join(QLatin1Char('\n'));
}

/**
 * @brief Starts the app and connects it to the simulated device.
 */
void SettingsPagesTest::initTestCase()
{
    m_engine.loadFromModule("Terrier", "Main");
    QVERIFY(!m_engine.rootObjects().isEmpty());
    m_window = m_engine.rootObjects().constFirst();

    auto *app = m_engine.singletonInstance<AppInterface *>("Terrier", "AppInterface");
    QVERIFY(app);
    m_analysis = app->findChild<RemoteAnalysisManager *>();
    QVERIFY(m_analysis);
    m_client = app->findChild<MiddlewareClient *>();
    QVERIFY(m_client);

    app->connectToMiddleware(m_device.url());
    QTRY_COMPARE(evaluate(QStringLiteral("pageManager.currentPage.userList.length")).toInt(), 2);
}

/**
 * @brief Leaves the device answering and without recorded writes.
 */
void SettingsPagesTest::cleanup()
{
    m_device.setSilent(false);
    m_device.writes.clear();
}

/**
 * @brief A rejected PIN must not change the device's method.
 */
void SettingsPagesTest::wrongPinWritesNothing()
{
    m_analysis->login(QStringLiteral("Factory"), QStringLiteral("0000"));
    settle();
    QVERIFY(!m_analysis->isLoggedIn());
    QCOMPARE(writtenText(), QString());
}

/**
 * @brief The right PIN logs in and selects the first method.
 */
void SettingsPagesTest::login()
{
    m_analysis->login(QStringLiteral("Factory"), QStringLiteral("1234"));
    QTRY_VERIFY(m_analysis->isLoggedIn());
    // The settings are requested 1.5 s after the method was selected, grade match last.
    QTRY_VERIFY_WITH_TIMEOUT(m_device.received.contains(744), 15000);
    settle();
    QCOMPARE(writtenText(), QStringLiteral("703 {\"methodId\":\"alloy-1\"}"));
}

/**
 * @brief One row per settings page.
 */
void SettingsPagesTest::addPageRows()
{
    QTest::addColumn<QString>("actionId");
    for (const char *id : { "MDSP", "MUTT", "BEAM", "TSTF", "EXPO", "USEF", "ELOR", "ELSU", "GMCH" })
        QTest::newRow(id) << QString::fromLatin1(id);
}

void SettingsPagesTest::openAndCloseWritesNothing_data()
{
    addPageRows();
}

/**
 * @brief Opening and closing a page twice without an edit writes nothing.
 */
void SettingsPagesTest::openAndCloseWritesNothing()
{
    QFETCH(QString, actionId);
    for (int visit = 0; visit < 2; ++visit) {
        openPage(actionId);
        closePage();
        QCOMPARE(writtenText(), QString());
    }
}

void SettingsPagesTest::closeBeforeAnswerWritesNothing_data()
{
    addPageRows();
}

/**
 * @brief Leaving a page before the device has answered writes nothing.
 */
void SettingsPagesTest::closeBeforeAnswerWritesNothing()
{
    QFETCH(QString, actionId);
    m_device.setSilent(true);
    emit m_analysis->methodChanging();  // Clears the cached settings, as a method change does.
    openPage(actionId);
    closePage();
    QCOMPARE(writtenText(), QString());
}

/**
 * @brief One row per page: an edit and the complete command it must produce.
 */
void SettingsPagesTest::editIsSaved_data()
{
    QTest::addColumn<QString>("actionId");
    QTest::addColumn<QString>("edit");
    QTest::addColumn<QString>("expected");

    QTest::newRow("method display") << "MDSP" << "page.currentPageData.showUncertainty = 0"
        << R"(738 {"displaySigma":2,"hideChemistry":0,"showUncertainty":0})";
    QTest::newRow("multiple tests") << "MUTT" << "page.selectedTestIndex = 3"
        << R"(748 {"multipleTests":{"averaging":{"autoStopCount":5,"mode":"autoStop"},"batch":{"selectedTemplate":"B1"},"repeatTests":{"count":4,"enableAverage":true,"promptMessage":true},"type":"none"}})";
    QTest::newRow("export") << "EXPO" << "page.selectedDestination = 'SD'"
        << R"(780 {"autoExport":true,"fileName":{"custom":true,"customFileName":"plant7","default":false},"fileType":"PDF","locationList":{"location1":"USB","location2":"SD","location3":"Net"},"selectedLocation":"SD","selectedPdfLayout":"Layout1","selectedTemplate":"T1","templateOverride":{"inlineImage":true,"spectrum":true}})";
    QTest::newRow("user factor") << "USEF"
        << "let d = page.tableData; d[0] = { element: 'Fe', factor: 2, offset: d[0].offset }; page.tableData = d"
        << R"(755 {"UF2":{"sample":[{"element":"Fe","factor":2,"offset":0.5}]}})";
    QTest::newRow("element order") << "ELOR" << "page.checkElements('Yes')"
        << R"(792 {"customOrder":["Fe","Ni","Cr"],"excludeList":[]})";
    QTest::newRow("notes type") << "TSTF" << "page.selectedTestIndex = 1"
        << R"(788 {"settings":{"Allow Post-test Edit":true,"Force Notes Entry":{"Post-test":true,"Pre-test":false,"enabled":true},"template":"Lot-Lot","testInfoType":"Post-Test Force Notes Entry"}})";
    QTest::newRow("grade match") << "GMCH" << "page.currentPageData.gradeMatchOptions.passFail.grade = 'SS304'"
        << R"(745 {"gradeMatchOptions":{"forceLoad":false,"gradeCompare":{"grade":"","selected":"None"},"gradeLibrary":["Lib A"],"gradeMatch":{"gradeMessage":true,"matchParams":{"cutOff":4,"nSigma":2},"matchPseudoElement":false,"matchScale":100,"nominalChemistry":false,"numberOfMatch":3,"showMatchNumber":true},"passFail":{"grade":"SS304","matchParams":{"cutOff":5,"nSigma":3},"showMatchNumber":true},"trampLibrary":"T1"}})";
}

/**
 * @brief An edit is written exactly once, with every other value as the device sent it.
 */
void SettingsPagesTest::editIsSaved()
{
    QFETCH(QString, actionId);
    QFETCH(QString, edit);
    QFETCH(QString, expected);

    openPage(actionId);
    evaluate(QStringLiteral("(function() { let page = pageManager.currentPage; %1 })()").arg(edit));
    closePage();
    QCOMPARE(writtenText(), expected);
}

/**
 * @brief Picking another template only changes the active one; its factors are not rewritten.
 */
void SettingsPagesTest::pickedUserFactorBecomesActive()
{
    openPage(QStringLiteral("USEF"));
    evaluate(QStringLiteral("pageManager.currentPage.selectTemplate(0)"));
    settle();
    closePage();
    QCOMPARE(writtenText(), QStringLiteral("756 {\"name\":\"UF1\"}"));
}

/**
 * @brief An edited note field is written without shortening the other labels and values.
 */
void SettingsPagesTest::editedNotesFieldIsSaved()
{
    openPage(QStringLiteral("TSTF"));
    evaluate(QStringLiteral("pageManager.currentPage.testValues[1] = 'Day'"));
    closePage();
    QCOMPARE(m_device.writes.size(), 2);
    QCOMPARE(m_device.writes.at(0).commandId, 785);
    const QJsonObject written = m_device.writes.at(0).params;
    QCOMPARE(written.value("templateName").toString(), QStringLiteral("Lot"));
    const QJsonArray fields = written.value("optionalTemplate").toArray();
    QCOMPARE(fields.size(), 2);
    QCOMPARE(fields.at(0).toObject().value("label").toString(), QStringLiteral("Heat number of the melt"));
    QCOMPARE(fields.at(0).toObject().value("textValue").toString(), QStringLiteral("A long stored value"));
    QCOMPARE(fields.at(1).toObject().value("defaultFixedListValue").toString(), QStringLiteral("Day"));
    QCOMPARE(m_device.writes.at(1).commandId, 788);
}

/**
 * @brief Returns the visible item of the current page whose property has the given value, or null.
 */
QQuickItem *SettingsPagesTest::findItem(const QString &property, const QVariant &value)
{
    auto *page = evaluate(QStringLiteral("pageManager.currentPage")).value<QQuickItem *>();
    QList<QQuickItem *> pending{ page };
    while (!pending.isEmpty()) {
        QQuickItem *item = pending.takeFirst();
        if (!item || !item->isVisible())
            continue;
        const QVariant actual = item->property(qPrintable(property));
        if (actual.isValid() && actual.toString() == value.toString() && item->width() > 0)
            return item;
        pending += item->childItems();
    }
    return nullptr;
}

/**
 * @brief Scrolls an item into view and clicks its middle.
 */
void SettingsPagesTest::click(QQuickItem *item)
{
    QVERIFY(item);
    for (QQuickItem *parent = item->parentItem(); parent; parent = parent->parentItem()) {
        if (!parent->inherits("QQuickFlickable"))
            continue;
        const qreal bottom = item->mapToItem(parent, QPointF(0, item->height())).y();
        if (bottom > parent->height())
            parent->setProperty("contentY", parent->property("contentY").toReal() + bottom - parent->height());
    }
    QTest::mouseClick(item->window(), Qt::LeftButton, Qt::NoModifier,
                      item->mapToScene(QPointF(item->width() / 2, item->height() / 2)).toPoint());
}

/**
 * @brief Clicks the back arrow in the page header and waits until the page is closed.
 */
void SettingsPagesTest::pressBack()
{
    const QString name = evaluate(QStringLiteral("pageManager.currentPageName")).toString();
    click(findItem(QStringLiteral("text"), evaluate(QStringLiteral("Styles.icons.lessthan"))));
    QTRY_VERIFY(evaluate(QStringLiteral("pageManager.currentPageName")).toString() != name);
    settle();
}

/**
 * @brief One row per control type: the item to click, the text to type and the expected part of the command.
 */
void SettingsPagesTest::typedEditIsSavedOnBack_data()
{
    QTest::addColumn<QString>("actionId");
    QTest::addColumn<QString>("property");
    QTest::addColumn<QString>("value");
    QTest::addColumn<QString>("typed");
    QTest::addColumn<QString>("expected");

    QTest::newRow("method display check box") << "MDSP" << "objectName" << "MethodDisplayPage.UncertaintyCheckbox" << ""
        << R"(738 {"displaySigma":2,"hideChemistry":0,"showUncertainty":0})";
    QTest::newRow("method display spinner") << "MDSP" << "text" << QString::fromUtf8("\u25B6") << ""
        << R"(738 {"displaySigma":3,"hideChemistry":0,"showUncertainty":1})";
    QTest::newRow("beam time") << "BEAM" << "text" << "10" << "25" << R"("max":25)";
    QTest::newRow("repeat count") << "MUTT" << "text" << "4" << "7" << R"("count":7)";
    QTest::newRow("export file name") << "EXPO" << "text" << "plant7" << "plant8" << R"("customFileName":"plant8")";
    QTest::newRow("user factor") << "USEF" << "text" << "1.235" << "2.5" << R"("factor":2.5,"offset":0.5)";
    QTest::newRow("notes field") << "TSTF" << "text" << "A long stored value" << "New" << R"("textValue":"New")";
    QTest::newRow("pass/fail cut-off") << "GMCH" << "text" << "5" << "8" << R"("passFail":{"grade":"SS316","matchParams":{"cutOff":8)";
}

/**
 * @brief An edit made with mouse and keyboard is written when the back arrow is clicked right after it.
 */
void SettingsPagesTest::typedEditIsSavedOnBack()
{
    QFETCH(QString, actionId);
    QFETCH(QString, property);
    QFETCH(QString, value);
    QFETCH(QString, typed);
    QFETCH(QString, expected);

    openPage(actionId);
    QQuickItem *item = findItem(property, value);
    QVERIFY2(item, "control not found");
    click(item);
    if (!typed.isEmpty()) {
        QQuickWindow *window = item->window();
        QTRY_VERIFY(window->activeFocusItem() && window->activeFocusItem()->property("cursorPosition").isValid());
        QVERIFY(QMetaObject::invokeMethod(window->activeFocusItem(), "selectAll"));
        for (const QChar character : typed)
            QTest::keyClick(window, character.toLatin1());
    }
    pressBack();
    QVERIFY2(writtenText().contains(expected), qPrintable(writtenText()));
}

/**
 * @brief An edit is also written when another page replaces the settings page without the back arrow.
 */
void SettingsPagesTest::editIsSavedWhenLeftThroughMenu()
{
    openPage(QStringLiteral("MDSP"));
    evaluate(QStringLiteral("pageManager.currentPage.currentPageData.showUncertainty = 0"));
    evaluate(QStringLiteral("pageManager.popAction()"));
    settle();
    QCOMPARE(writtenText(), QStringLiteral(R"(738 {"displaySigma":2,"hideChemistry":0,"showUncertainty":0})"));
}

QTEST_MAIN(SettingsPagesTest)
#include "tst_settingspages.moc"
