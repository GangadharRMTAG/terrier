/**
 * @file      src/transport/qWebSocketClient.cpp
 * @brief     Implements the WebSocket transport for middleware communication.
 * @author    Gangadhar Thalange
 * @copyright Copyright (c) 2026 Wabtec Corporation. All rights reserved.
 */

#include "include/transport/qWebSocketClient.h"

#include <QJsonDocument>
#include <QJsonParseError>
#include <QDebug>
#include <QUrl>
#include <QTimer>


/**
 * @brief Greeting sent after connecting; the middleware answers with "Server ready".
 */
static const QString ControllerHandshake = QStringLiteral("Hi i am a controller");

/**
 * @brief Creates the client and wires the socket and reconnect timer.
 */
QWebSocketClient::QWebSocketClient(QObject *parent)
    : QObject(parent)
{
    connect(&m_socket, &QWebSocket::connected, this, &QWebSocketClient::onConnected);
    connect(&m_socket, &QWebSocket::disconnected, this, &QWebSocketClient::onDisconnected);
    connect(&m_socket, &QWebSocket::textMessageReceived, this, &QWebSocketClient::onTextMessageReceived);
    connect(&m_socket, &QWebSocket::binaryMessageReceived, this, &QWebSocketClient::onBinaryMessageReceived);

#if QT_VERSION >= QT_VERSION_CHECK(6, 0, 0)
    connect(&m_socket, &QWebSocket::errorOccurred, this, [this](QAbstractSocket::SocketError) {
        emit errorOccurred(m_socket.errorString());
    });
#else
    connect(&m_socket,
            QOverload<QAbstractSocket::SocketError>::of(&QWebSocket::error),
            this,
            [this](QAbstractSocket::SocketError) {
                emit errorOccurred(m_socket.errorString());
            });
#endif

    m_reconnectTimer.setInterval(3000);
    m_reconnectTimer.setSingleShot(true);
    connect(&m_reconnectTimer, &QTimer::timeout, this, &QWebSocketClient::reconnect);
}

/**
 * @brief Closes the connection.
 */
QWebSocketClient::~QWebSocketClient()
{
    disconnectFromServer();
}

/**
 * @brief Reports whether the socket is connected.
 */
bool QWebSocketClient::isConnected() const
{
    return m_connected;
}

/**
 * @brief Sets the WebSocket URL used by connectToServer() and stops pending reconnects.
 */
void QWebSocketClient::setServerUrl(const QString &url)
{
    if (m_url == url)
        return;

    m_url = url.trimmed();
    m_reconnectTimer.stop();
    emit serverUrlChanged();
}

/**
 * @brief Returns the WebSocket URL.
 */
QString QWebSocketClient::serverUrl() const
{
    return m_url;
}

/**
 * @brief Requests the grade match settings (command 744).
 */
void QWebSocketClient::getGradeMatchSettings()
{
     sendCommand(744, {});
}

/**
 * @brief Writes the grade match settings (command 745).
 */
void QWebSocketClient::setGradeMatchSettings(const QVariantMap &params)
{
    sendCommand(745, QJsonObject::fromVariantMap(params));
}

/**
 * @brief Requests the grades grouped by base (command 723).
 */
void QWebSocketClient::getGradeListByBase()
{
     sendCommand(723, {});
}

/**
 * @brief Requests the list of grade libraries (command 722).
 */
void QWebSocketClient::getGradeLibrariesList()
{
    sendCommand(722, {});
}

/**
 * @brief Requests the list of tramp libraries (command 725).
 */
void QWebSocketClient::getTrampLibrariesList()
{
    sendCommand(725, {});
}

/**
 * @brief Opens the socket to serverUrl() unless already connected or connecting.
 */
void QWebSocketClient::connectToServer()
{
    if (m_socket.state() == QAbstractSocket::ConnectedState
        || m_socket.state() == QAbstractSocket::ConnectingState) {
        return;
    }

    qDebug() << "Connecting to middleware:" << m_url;
    m_socket.open(QUrl(m_url));
}

/**
 * @brief Stops reconnecting, closes the socket and resets the handshake state.
 */
void QWebSocketClient::disconnectFromServer()
{
    m_reconnectTimer.stop();

    if (m_socket.state() == QAbstractSocket::ConnectedState)
        m_socket.close();

    m_connected = false;
    m_handshakeDone = false;
    emit connectedChanged();
}
/**
 * @brief Marks the socket connected and sends the controller handshake.
 */
void QWebSocketClient::onConnected()
{
    qDebug() << "Connected to middleware";

    m_connected = true;
    emit connected();
    emit connectedChanged();
    m_socket.sendTextMessage(ControllerHandshake);
}

/**
 * @brief Resets the connection state and schedules a reconnect if previously connected.
 */
void QWebSocketClient::onDisconnected()
{
    qDebug() << "Disconnected from middleware";

    m_connected = false;
    m_handshakeDone = false;

    emit disconnected();
    emit connectedChanged();

    // Only auto-reconnect if we had a working connection before, so a fresh
    // (possibly wrong) IP during setup doesn't retry forever in the background.
    if (m_hasConnectedOnce && !m_reconnectTimer.isActive())
        m_reconnectTimer.start();
}

/**
 * @brief Reconnect timer handler; calls connectToServer().
 */
void QWebSocketClient::reconnect()
{
    qDebug() << "Reconnecting...";
    connectToServer();
}

/**
 * @brief Handles text frames: completes the handshake or parses JSON payloads.
 */
void QWebSocketClient::onTextMessageReceived(const QString &message)
{
    qDebug() << "TEXT <<" << message;
    emit textReceived(message);

    if (message.contains(QStringLiteral("Server ready"))) {
        if (!m_handshakeDone) {
            m_handshakeDone = true;
            m_hasConnectedOnce = true;
            emit handshakeReady();
        }
        return;
    }

    if (message.trimmed().startsWith(QLatin1Char('{')))
        processJson(message.toUtf8());
}

/**
 * @brief Parses a binary frame as JSON.
 */
void QWebSocketClient::onBinaryMessageReceived(const QByteArray &message)
{
    // qDebug() << "BINARY <<" << message.size() << "bytes";
    processJson(message);
}

/**
 * @brief Parses
 */
void QWebSocketClient::processJson(const QByteArray &data)
{
    QJsonParseError error;
    QJsonDocument doc = QJsonDocument::fromJson(data, &error);

    if (error.error != QJsonParseError::NoError) {
        qDebug() << "JSON parse error:" << error.errorString();
        emit errorOccurred(error.errorString());
        return;
    }

    if (!doc.isObject()) {
        qDebug() << "Received JSON is not an object.";
        return;
    }

    const QJsonObject obj = doc.object();
    emit jsonReceived(obj);
    emit snapshotReceived(obj);
}

/**
 * @brief Sends a pre-built command object.
 */
void QWebSocketClient::sendCommand(const QJsonObject &command)
{
    if (!m_connected) {
        qDebug() << "Not connected to middleware.";
        return;
    }

    if (!m_handshakeDone) {
        qDebug() << "Handshake not completed yet.";
        return;
    }

    const QByteArray data = QJsonDocument(command).toJson(QJsonDocument::Compact);
    qDebug() << "SEND BINARY:" << data;
    m_socket.sendBinaryMessage(data);
}

/**
 * @brief Sends a command with the next request id.
 */
void QWebSocketClient::sendCommand(int commandId, const QJsonObject &params)
{
    if (!m_connected) {
        qDebug() << "Not connected to middleware.";
        return;
    }

    if (!m_handshakeDone) {
        qDebug() << "Handshake not completed yet.";
        return;
    }

    QJsonObject command;
    command.insert(QStringLiteral("commandId"), commandId);
    command.insert(QStringLiteral("id"), m_requestId++);
    command.insert(QStringLiteral("params"), params);

    const QByteArray data =
        QJsonDocument(command).toJson(QJsonDocument::Compact);

    qDebug().noquote() << "SEND:" << data;
    m_socket.sendBinaryMessage(data);
}



/**
 * @brief Requests the full results of one test (command 101).
 */
void QWebSocketClient::getResults(QString testId)
{
    if (!m_connected || !m_handshakeDone) {
        qDebug() << "Middleware is not ready.";
        return;
    }

    QJsonObject params;
    params.insert(QStringLiteral("xrfString"), testId);

    QJsonObject command;
    command.insert(QStringLiteral("commandId"), 101);
    command.insert(QStringLiteral("id"), m_requestId++);
    command.insert(QStringLiteral("params"), params);

    const QByteArray data = QJsonDocument(command).toJson(QJsonDocument::Compact);
    qDebug().noquote() << "Sending:" << data;
    m_socket.sendBinaryMessage(data);
}

/**
 * @brief Requests the ids of the most recent tests (command 110).
 */
void QWebSocketClient::getLatestTestIds(int count)
{
    QJsonObject params;
    params.insert(QStringLiteral("number"), count > 0 ? count : 25);

    QJsonObject command;
    command.insert(QStringLiteral("commandId"), 110);
    command.insert(QStringLiteral("id"), m_requestId++);
    command.insert(QStringLiteral("params"), params);

    const QByteArray data = QJsonDocument(command).toJson(QJsonDocument::Compact);
    qDebug().noquote() << "Sending1111:" << data;
    m_socket.sendBinaryMessage(data);
}

/**
 * @brief Requests a notes template by name (command 790).
 */
void QWebSocketClient::getNotesSettings(const QString &templateName)
{
    if (!m_connected || !m_handshakeDone) {
        qDebug() << "Middleware is not ready.";
        return;
    }

    QJsonObject params;
    params.insert(QStringLiteral("templateName"), templateName);
    sendCommand(790,params);
}

/**
 * @brief Requests the list of notes templates (command 789).
 */
void QWebSocketClient::getNotesList()
{
    sendCommand(789,{});
}

/**
 * @brief Logs a user in (command 301) and then requests the method list.
 */
void QWebSocketClient::login(QString userID, QString password, bool withSound,bool fullLogin){
    QJsonObject params;
    params.insert("userId", userID);
    params.insert("password", password);
    params.insert("withSound", withSound);
    params.insert("fullLogin", fullLogin);
    sendCommand(301,params);
    getMethodList();
}

/**
 * @brief Selects the analysis method (command 703).
 */
void QWebSocketClient::setCurrentMethod(const QString &methodId)
{
    if (!m_connected || !m_handshakeDone) {
        qDebug() << "Middleware is not ready.";
        return;
    }

    QJsonObject params;
    params.insert(QStringLiteral("methodId"), methodId);

    QJsonObject command;
    command.insert(QStringLiteral("commandId"),703);
    command.insert(QStringLiteral("id"), m_requestId++);
    command.insert(QStringLiteral("params"), params);

    const QByteArray data =
        QJsonDocument(command).toJson(QJsonDocument::Compact);

    qDebug().noquote() << "Sending:" << data;

    m_socket.sendBinaryMessage(data);

    const int generation = ++m_methodFetchGeneration;
    /**
     * @brief Handles single shot.
     */
    QTimer::singleShot(1500, this, [this, generation]() {
        if (generation != m_methodFetchGeneration)
            return;
        getTestTime();
        getMultipleTestSettings();
        getMethodDisplay();
        getNotesFieldSetting();
        getNotesList();
        getBatchModeTemplateList();
        getExportSettings();
        getActiveUserFactor();
        getUserFactorsTemplateList();
        getGradeMatchSettings();
    });
}

/**
 * @brief Requests the list of analysis methods (command 701).
 */
void QWebSocketClient::getMethodList()
{
    sendCommand(701, {});
}

/**
 * @brief Requests the beam configuration / test times (command 771).
 */
void QWebSocketClient::getTestTime()
{
    sendCommand(771, {});
}

/**
 * @brief Writes the beam configuration (command 772).
 */
void QWebSocketClient::setBeamConfiguration(const QJsonObject &params)
{
    sendCommand(772, params);
}

/**
 * @brief Writes the beam configuration (command 772) from a QML map.
 */
void QWebSocketClient::setBeamConfiguration(const QVariantMap &config)
{
    QJsonObject params = QJsonObject::fromVariantMap(config);

    QJsonObject command;
    command.insert("commandId", 772);
    command.insert("id", m_requestId++);
    command.insert("params", params);

    QByteArray data = QJsonDocument(command).toJson(QJsonDocument::Compact);

    m_socket.sendBinaryMessage(data);
}

/**
 * @brief Writes the element display order (command 792).
 */
void QWebSocketClient::setElementOrder(const QJsonObject &params)
{
    sendCommand(792, params);
}
/**
 * @brief Requests the multiple test settings (command 747).
 */
void QWebSocketClient::getMultipleTestSettings()
{
    sendCommand(747, {});
}

/**
 * @brief Writes the multiple test settings (command 748).
 */
void QWebSocketClient::setMultipleTestSettings(const QJsonObject &params)
{
    sendCommand(748, params);
}

/**
 * @brief Requests the export settings (command 779).
 */
void QWebSocketClient::getExportSettings()
{
    sendCommand(779, {});
}

/**
 * @brief Requests the list of PDF report templates (command 818).
 */
void QWebSocketClient::getPDFTemplateList()
{
    sendCommand(818, {});
}

/**
 * @brief Requests the list of export templates (command 781).
 */
void QWebSocketClient::getExportTemplateList()
{
    sendCommand(781, {});
}

/**
 * @brief Writes the export settings (command 780).
 */
void QWebSocketClient::setExportSettings(const QVariantMap &params)
{
    sendCommand(780, QJsonObject::fromVariantMap(params));
}

/**
 * @brief Writes the method display settings (command 738).
 */
void QWebSocketClient::setMethodDisplay(const QVariantMap &params)
{
    sendCommand(738, QJsonObject::fromVariantMap(params));
}

/**
 * @brief Requests the method display settings (command 739).
 */
void QWebSocketClient::getMethodDisplay()
{
    sendCommand(739,{});
}

/**
 * @brief Requests the notes field settings (command 769).
 */
void QWebSocketClient::getNotesFieldSetting()
{
    sendCommand(769,{});
}

/**
 * @brief Writes the notes settings (command 788).
 */
void QWebSocketClient::setNotesSettings(const QJsonObject &params)
{
    sendCommand(788, params);
}

/**
 * @brief Creates or updates a notes (test info) template (command 785).
 */
void QWebSocketClient::updateTestInfoTemplate(const QJsonObject &params)
{
    sendCommand(785, params);
}

/**
 * @brief Requests the batch mode templates (command 614).
 */
void QWebSocketClient::getBatchModeTemplateList()
{
    sendCommand(614, {});
}


/**
 * @brief Writes the multiple test settings (command 748) from a QML map.
 */
void QWebSocketClient::setMultipleTestSettings(const QVariantMap &params)
{
    sendCommand(748,QJsonObject::fromVariantMap(params));
}

/**
 * @brief Requests the list of users (command 317).
 */
void QWebSocketClient::getUserList()
{
    sendCommand(317,{});// UserList = 317
}


/**
 * @brief Requests the list of user factor templates (command 750).
 */
void QWebSocketClient::getUserFactorsTemplateList()
{
    sendCommand(750,{});
}

/**
 * @brief Requests the active user factor template (command 757).
 */
void QWebSocketClient::getActiveUserFactor()
{
    sendCommand(757,{});
}

/**
 * @brief Requests one user factor template (command 751).
 */
void QWebSocketClient::getUserFactorTemplate(QString templateName)
{
    QJsonObject params;
    params.insert(QStringLiteral("templateName"), templateName);
    sendCommand(751, params);
}

/**
 * @brief Writes the samples of a user factor template (command 755).
 */
void QWebSocketClient::updateUserFactorTemplate(const QString &templateName, const QJsonArray &sampleArray)
{
    QJsonObject templateData;
    templateData.insert(QStringLiteral("sample"), sampleArray);

    QJsonObject params;
    params.insert(templateName, templateData);
    sendCommand(755, params);
}

/**
 * @brief Activates a user factor template (command 756).
 */
void QWebSocketClient::setActiveUserFactor(QString templateName)
{
    QJsonObject params;
   params.insert(QStringLiteral("name"), templateName);
    sendCommand(756,params);
}
