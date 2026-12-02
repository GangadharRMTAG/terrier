#include <QTest>
#include <QProcess>
#include <QWebSocket>
#include <QJsonDocument>
#include <QJsonObject>
#include <QSettings>

class CoordinatorTest : public QObject
{
    Q_OBJECT

private slots:
    void initTestCase();
    void testLoginAdmin();
    void testLoginFactory();
    void testFailedLogin();
    void cleanupTestCase(); 
    
private:
    QProcess coordinatorProcess;
    QWebSocket socket;
    bool waitingForResponse = false;
    QString oldPasswordFilePath;
};

void CoordinatorTest::initTestCase()
{
    // Set the Coordinator's settings to point it to the loginInfo.json file
    QSettings settings("Wabtec", "Coordinator");
    oldPasswordFilePath = settings.value("passwordFilePath").toString();    // we'll revert later
    settings.setValue("passwordFilePath", QCoreApplication::applicationDirPath() + "/json/loginInfo.json");

    // Start the Coordinator process
    coordinatorProcess.start("../../Coordinator");
    coordinatorProcess.waitForStarted();
    QVERIFY(coordinatorProcess.state() == QProcess::Running);

    // Connect to the Coordinator process
    socket.open(QUrl("ws://localhost:7860"));
    QTRY_VERIFY(socket.state() == QAbstractSocket::ConnectedState);

    // Send the ClientHandshake message
    QFile handshakeMessageFile(QStringLiteral(":/messages/ClientHandshake.json"));
    QVERIFY(handshakeMessageFile.open(QIODevice::ReadOnly | QIODevice::Text));
    QString handshakeMessage = handshakeMessageFile.readAll();
    connect(&socket, &QWebSocket::textMessageReceived, this, [this](const QString &message) {
        qDebug() << "Received handshake response:" << message;
        disconnect(&socket, &QWebSocket::textMessageReceived, this, nullptr);
        waitingForResponse = false;
    });
    waitingForResponse = true;
    qDebug() << "Sending handshake message" << handshakeMessage;
    socket.sendTextMessage(handshakeMessage);
    QTRY_VERIFY(!waitingForResponse);
}

void CoordinatorTest::testLoginAdmin()
{
    QFile loginMessageFile(QStringLiteral(":/messages/AdminLogin.json"));
    QVERIFY(loginMessageFile.open(QIODevice::ReadOnly | QIODevice::Text));
    connect(&socket, &QWebSocket::textMessageReceived, this, [this](const QString &message) {
        qDebug() << "Received response:" << message;
        QJsonDocument jsonResponse = QJsonDocument::fromJson(message.toUtf8());
        QVERIFY(!jsonResponse.isNull());
        QVERIFY(jsonResponse.isObject());
        QJsonObject jsonObject = jsonResponse.object();
        QVERIFY(jsonObject.value("command").toString() == "Login");
        QVERIFY(jsonObject.value("errorString").toString().isEmpty());
        waitingForResponse = false;
        disconnect(&socket, &QWebSocket::textMessageReceived, this, nullptr);
    });
    qDebug() << "Sending login message";
    waitingForResponse = true;
    socket.sendTextMessage(loginMessageFile.readAll());
    QTRY_VERIFY(!waitingForResponse);
}

void CoordinatorTest::testLoginFactory()
{
    QFile loginMessageFile(QStringLiteral(":/messages/FactoryLogin.json"));
    QVERIFY(loginMessageFile.open(QIODevice::ReadOnly | QIODevice::Text));
    connect(&socket, &QWebSocket::textMessageReceived, this, [this](const QString &message) {
        qDebug() << "Received response:" << message;
        QJsonDocument jsonResponse = QJsonDocument::fromJson(message.toUtf8());
        QVERIFY(!jsonResponse.isNull());
        QVERIFY(jsonResponse.isObject());
        QJsonObject jsonObject = jsonResponse.object();
        QVERIFY(jsonObject.value("command").toString() == "Login");
        QVERIFY(jsonObject.value("errorString").toString().isEmpty());
        waitingForResponse = false;
        disconnect(&socket, &QWebSocket::textMessageReceived, this, nullptr);
    });
    qDebug() << "Sending login message";
    waitingForResponse = true;
    socket.sendTextMessage(loginMessageFile.readAll());
    QTRY_VERIFY(!waitingForResponse);
}

void CoordinatorTest::testFailedLogin()
{
    QFile loginMessageFile(QStringLiteral(":/messages/FailedLogin.json"));
    QVERIFY(loginMessageFile.open(QIODevice::ReadOnly | QIODevice::Text));
    connect(&socket, &QWebSocket::textMessageReceived, this, [this](const QString &message) {
        qDebug() << "Received response:" << message;
        QJsonDocument jsonResponse = QJsonDocument::fromJson(message.toUtf8());
        QVERIFY(!jsonResponse.isNull());
        QVERIFY(jsonResponse.isObject());
        QJsonObject jsonObject = jsonResponse.object();
        QVERIFY(jsonObject.value("command").toString() == "Login");
        QVERIFY(!jsonObject.value("errorString").toString().isEmpty());
        QCOMPARE(jsonObject.value("errorString").toString(), QString("Invalid username or password."));
        waitingForResponse = false;
        disconnect(&socket, &QWebSocket::textMessageReceived, this, nullptr);
    });
    qDebug() << "Sending login message";
    waitingForResponse = true;
    socket.sendTextMessage(loginMessageFile.readAll());
    QTRY_VERIFY(!waitingForResponse);
}

void CoordinatorTest::cleanupTestCase()
{
    socket.close();
    coordinatorProcess.terminate();
    coordinatorProcess.waitForFinished();
    QSettings settings("Wabtec", "Coordinator");
    settings.setValue("passwordFilePath", oldPasswordFilePath);
}

QTEST_GUILESS_MAIN(CoordinatorTest)
#include "main.moc"