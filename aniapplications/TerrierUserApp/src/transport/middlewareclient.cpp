/**
 * @file      src/transport/middlewareclient.cpp
 * @brief     Implements the WebSocket transport for middleware communication.
 * @author    Gangadhar Thalange
 * @copyright Copyright (c) 2026 Wabtec Corporation. All rights reserved.
 */

#include "include/transport/middlewareclient.h"

#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonParseError>
#include <QLoggingCategory>
#include <QUrl>

namespace {

Q_LOGGING_CATEGORY(lcTransport, "terrier.transport", QtInfoMsg)

/**
 * @brief Greeting sent after connecting; the middleware answers with "Server ready".
 */
const QString ControllerHandshake = QStringLiteral("Hi i am a controller");

/**
 * @brief Delay before a lost connection is retried, in milliseconds.
 */
constexpr int ReconnectIntervalMs = 3000;

/**
 * @brief How long connecting plus handshake may take before the attempt is abandoned, in milliseconds.
 */
constexpr int ConnectTimeoutMs = 10000;

/**
 * @brief Delay after a method change before its settings are re-requested, in milliseconds.
 */
constexpr int MethodSettingsRefreshDelayMs = 1500;

/**
 * @brief Number of test ids requested when the caller passes a non-positive count.
 */
constexpr int DefaultLatestTestIdCount = 25;

/**
 * @brief Returns @p command as compact JSON with any password replaced by "***".
 */
QByteArray redactedForLog(QJsonObject command)
{
    QJsonObject params = command.value(QStringLiteral("params")).toObject();
    if (params.contains(QStringLiteral("password"))) {
        params.insert(QStringLiteral("password"), QStringLiteral("***"));
        command.insert(QStringLiteral("params"), params);
    }
    return QJsonDocument(command).toJson(QJsonDocument::Compact);
}

} // namespace

/**
 * @brief Creates the client and wires the socket and reconnect timer.
 */
MiddlewareClient::MiddlewareClient(QObject *parent)
    : QObject(parent)
{
    connect(&m_socket, &QWebSocket::connected, this, &MiddlewareClient::onConnected);
    connect(&m_socket, &QWebSocket::disconnected, this, &MiddlewareClient::onDisconnected);
    connect(&m_socket, &QWebSocket::textMessageReceived, this, &MiddlewareClient::onTextMessageReceived);
    connect(&m_socket, &QWebSocket::binaryMessageReceived, this, &MiddlewareClient::onBinaryMessageReceived);
    connect(&m_socket, &QWebSocket::errorOccurred, this, [this](QAbstractSocket::SocketError error) {
        qCWarning(lcTransport).noquote() << "Socket error on" << m_url << "-" << m_socket.errorString()
                                         << QStringLiteral("(%1)").arg(static_cast<int>(error));
        emit errorOccurred(m_socket.errorString());
        // A refused or failed attempt does not always emit disconnected().
        scheduleReconnect();
    });
#if QT_CONFIG(ssl)
    // wss:// certificate problems: the connection is refused (Qt's default), report why.
    connect(&m_socket, &QWebSocket::sslErrors, this, [this](const QList<QSslError> &errors) {
        for (const QSslError &error : errors)
            qCWarning(lcTransport).noquote() << "TLS error from" << QUrl(m_url).host() << "-" << error.errorString();
        if (!errors.isEmpty())
            emit errorOccurred(tr("Secure connection failed: %1").arg(errors.first().errorString()));
    });
#endif

    m_reconnectTimer.setInterval(ReconnectIntervalMs);
    m_reconnectTimer.setSingleShot(true);
    connect(&m_reconnectTimer, &QTimer::timeout, this, &MiddlewareClient::reconnect);

    m_connectTimer.setInterval(ConnectTimeoutMs);
    m_connectTimer.setSingleShot(true);
    connect(&m_connectTimer, &QTimer::timeout, this, &MiddlewareClient::onConnectTimeout);
}

/**
 * @brief Closes the connection.
 */
MiddlewareClient::~MiddlewareClient()
{
    disconnectFromServer();
}

/**
 * @brief Reports whether the socket is connected.
 */
bool MiddlewareClient::isConnected() const
{
    return m_connected;
}

/**
 * @brief Sets the WebSocket URL used by connectToServer() and stops pending reconnects.
 */
void MiddlewareClient::setServerUrl(const QString &url)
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
QString MiddlewareClient::serverUrl() const
{
    return m_url;
}

/**
 * @brief Opens the socket to serverUrl() unless already connected or connecting.
 */
void MiddlewareClient::connectToServer()
{
    if (m_socket.state() == QAbstractSocket::ConnectedState
        || m_socket.state() == QAbstractSocket::ConnectingState) {
        return;
    }

    qCInfo(lcTransport).noquote() << "Connecting to middleware at" << m_url;
    m_connectionWanted = true;
    m_connectTimer.start();
    m_socket.open(QUrl(m_url));
}

/**
 * @brief Enables or disables retrying before the first successful connection.
 */
void MiddlewareClient::setRetryInitialConnection(bool enabled)
{
    m_retryInitialConnection = enabled;
}

/**
 * @brief Stops reconnecting, closes or aborts the socket and resets the handshake state.
 */
void MiddlewareClient::disconnectFromServer()
{
    m_connectionWanted = false;
    m_reconnectTimer.stop();
    m_connectTimer.stop();

    if (m_socket.state() == QAbstractSocket::ConnectedState)
        m_socket.close();
    else if (m_socket.state() != QAbstractSocket::UnconnectedState)
        m_socket.abort();  // A pending attempt would otherwise block the next connectToServer().

    m_connected = false;
    m_handshakeDone = false;
    emit connectedChanged();
}

/**
 * @brief Marks the socket connected and sends the controller handshake.
 */
void MiddlewareClient::onConnected()
{
    qCInfo(lcTransport).noquote() << "Connected to middleware at" << m_url << "- sending handshake";

    m_connected = true;
    emit connected();
    emit connectedChanged();
    m_socket.sendTextMessage(ControllerHandshake);
}

/**
 * @brief Resets the connection state and schedules a reconnect if one is wanted.
 */
void MiddlewareClient::onDisconnected()
{
    const QString reason = m_socket.closeReason();
    qCInfo(lcTransport).noquote() << "Disconnected from middleware at" << m_url << "- close code"
                                  << m_socket.closeCode() << (reason.isEmpty() ? QString() : QStringLiteral("(%1)").arg(reason));

    m_connected = false;
    m_handshakeDone = false;

    emit disconnected();
    emit connectedChanged();

    scheduleReconnect();
}

/**
 * @brief Starts the reconnect timer unless the connection is unwanted or a retry is pending.
 */
void MiddlewareClient::scheduleReconnect()
{
    // Only auto-reconnect if we had a working connection before, so a fresh
    // (possibly wrong) IP during setup doesn't retry forever in the background.
    // The device itself (fixed address) opts in with setRetryInitialConnection().
    if (!m_connectionWanted || !(m_hasConnectedOnce || m_retryInitialConnection) || m_reconnectTimer.isActive())
        return;

    qCInfo(lcTransport) << "Will reconnect in" << ReconnectIntervalMs << "ms";
    m_reconnectTimer.start();
}

/**
 * @brief Abandons a connection attempt whose handshake did not complete in time.
 */
void MiddlewareClient::onConnectTimeout()
{
    if (m_handshakeDone || !m_connectionWanted)
        return;

    qCWarning(lcTransport).noquote().nospace() << "No answer from middleware at " << m_url << " within "
                                               << ConnectTimeoutMs << " ms; giving up this attempt";
    if (m_socket.state() != QAbstractSocket::UnconnectedState)
        m_socket.abort();
    emit errorOccurred(tr("The device did not answer"));
    scheduleReconnect();
}

/**
 * @brief Reconnect timer handler; calls connectToServer().
 */
void MiddlewareClient::reconnect()
{
    qCInfo(lcTransport).noquote() << "Reconnecting to middleware at" << m_url;
    connectToServer();
}

/**
 * @brief Handles text frames: completes the handshake or parses JSON payloads.
 */
void MiddlewareClient::onTextMessageReceived(const QString &message)
{
    qCDebug(lcTransport).noquote() << "Received text:" << message;
    emit textReceived(message);

    if (message.contains(QStringLiteral("Server ready"))) {
        if (!m_handshakeDone) {
            m_handshakeDone = true;
            m_hasConnectedOnce = true;
            m_connectTimer.stop();
            qCInfo(lcTransport) << "Handshake complete; middleware is ready";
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
void MiddlewareClient::onBinaryMessageReceived(const QByteArray &message)
{
    // Results carry whole spectra, so log the size only; the parsed command is logged below.
    qCDebug(lcTransport) << "Received binary frame of" << message.size() << "bytes";
    processJson(message);
}

/**
 * @brief Parses @p data and emits jsonReceived() / snapshotReceived(), or errorOccurred().
 */
void MiddlewareClient::processJson(const QByteArray &data)
{
    QJsonParseError error;
    const QJsonDocument doc = QJsonDocument::fromJson(data, &error);

    if (error.error != QJsonParseError::NoError) {
        qCWarning(lcTransport).nospace() << "Could not parse middleware message (" << data.size()
                                         << " bytes) at offset " << error.offset << ": " << error.errorString();
        emit errorOccurred(error.errorString());
        return;
    }

    if (!doc.isObject()) {
        qCWarning(lcTransport) << "Ignoring middleware message: expected a JSON object, got"
                               << (doc.isArray() ? "an array" : "an empty document");
        return;
    }

    const QJsonObject obj = doc.object();
    qCDebug(lcTransport) << "Received response to command" << obj.value(QStringLiteral("commandId")).toInt(-1);
    emit jsonReceived(obj);
    emit snapshotReceived(obj);
}

/**
 * @brief Sends a complete command object as a binary frame, logging a redacted copy.
 */
void MiddlewareClient::sendFrame(const QJsonObject &command)
{
    if (!m_connected || !m_handshakeDone) {
        qCWarning(lcTransport).nospace() << "Middleware is not ready ("
                                         << (m_connected ? "awaiting handshake" : "not connected")
                                         << "); dropping command " << command.value(QStringLiteral("commandId")).toInt();
        return;
    }

    qCDebug(lcTransport).noquote() << "Sending:" << redactedForLog(command);
    m_socket.sendBinaryMessage(QJsonDocument(command).toJson(QJsonDocument::Compact));
}

/**
 * @brief Sends a pre-built command object.
 */
void MiddlewareClient::sendCommand(const QJsonObject &command)
{
    sendFrame(command);
}

/**
 * @brief Sends a command with the next request id.
 */
void MiddlewareClient::sendCommand(MiddlewareCommand command, const QJsonObject &params)
{
    QJsonObject frame;
    frame.insert(QStringLiteral("commandId"), static_cast<int>(command));
    frame.insert(QStringLiteral("id"), m_requestId++);
    frame.insert(QStringLiteral("params"), params);
    sendFrame(frame);
}

/**
 * @brief Requests the full results of one test (command 101).
 */
void MiddlewareClient::getResults(const QString &testId)
{
    sendCommand(MiddlewareCommand::GetTestResult, { { QStringLiteral("xrfString"), testId } });
}

/**
 * @brief Requests the ids of the most recent tests (command 110).
 */
void MiddlewareClient::getLatestTestIds(int count)
{
    sendCommand(MiddlewareCommand::GetLatestTestIds,
                { { QStringLiteral("number"), count > 0 ? count : DefaultLatestTestIdCount } });
}

/**
 * @brief Requests a notes template by name (command 790).
 */
void MiddlewareClient::getNotesSettings(const QString &templateName)
{
    sendCommand(MiddlewareCommand::GetNotesTemplate, { { QStringLiteral("templateName"), templateName } });
}

/**
 * @brief Requests the list of notes templates (command 789).
 */
void MiddlewareClient::getNotesList()
{
    sendCommand(MiddlewareCommand::GetNotesTemplateList);
}

/**
 * @brief Logs a user in (command 301).
 */
void MiddlewareClient::login(const QString &userID, const QString &password, bool withSound, bool fullLogin)
{
    QJsonObject params;
    params.insert(QStringLiteral("userId"), userID);
    params.insert(QStringLiteral("password"), password);
    params.insert(QStringLiteral("withSound"), withSound);
    params.insert(QStringLiteral("fullLogin"), fullLogin);
    sendCommand(MiddlewareCommand::Login, params);
}

/**
 * @brief Selects the analysis method (command 703) and schedules a settings refresh.
 */
void MiddlewareClient::setCurrentMethod(const QString &methodId)
{
    if (!m_connected || !m_handshakeDone) {
        qCWarning(lcTransport).noquote() << "Middleware is not ready; method" << methodId << "not selected";
        return;
    }

    sendCommand(MiddlewareCommand::SetCurrentMethod, { { QStringLiteral("methodId"), methodId } });

    const int generation = ++m_methodFetchGeneration;
    QTimer::singleShot(MethodSettingsRefreshDelayMs, this, [this, generation]() {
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
void MiddlewareClient::getMethodList()
{
    sendCommand(MiddlewareCommand::GetMethodList);
}

/**
 * @brief Requests the beam configuration / test times (command 771).
 */
void MiddlewareClient::getTestTime()
{
    sendCommand(MiddlewareCommand::GetTestTime);
}

/**
 * @brief Writes the beam configuration (command 772).
 */
void MiddlewareClient::setBeamConfiguration(const QJsonObject &params)
{
    sendCommand(MiddlewareCommand::SetBeamConfiguration, params);
}

/**
 * @brief Writes the beam configuration (command 772) from a QML map.
 */
void MiddlewareClient::setBeamConfiguration(const QVariantMap &config)
{
    setBeamConfiguration(QJsonObject::fromVariantMap(config));
}

/**
 * @brief Writes the element display order (command 792).
 */
void MiddlewareClient::setElementOrder(const QJsonObject &params)
{
    sendCommand(MiddlewareCommand::SetElementOrder, params);
}

/**
 * @brief Requests the multiple test settings (command 747).
 */
void MiddlewareClient::getMultipleTestSettings()
{
    sendCommand(MiddlewareCommand::GetMultipleTestSettings);
}

/**
 * @brief Writes the multiple test settings (command 748).
 */
void MiddlewareClient::setMultipleTestSettings(const QJsonObject &params)
{
    sendCommand(MiddlewareCommand::SetMultipleTestSettings, params);
}

/**
 * @brief Writes the multiple test settings (command 748) from a QML map.
 */
void MiddlewareClient::setMultipleTestSettings(const QVariantMap &params)
{
    setMultipleTestSettings(QJsonObject::fromVariantMap(params));
}

/**
 * @brief Requests the export settings (command 779).
 */
void MiddlewareClient::getExportSettings()
{
    sendCommand(MiddlewareCommand::GetExportSettings);
}

/**
 * @brief Requests the list of PDF report templates (command 818).
 */
void MiddlewareClient::getPDFTemplateList()
{
    sendCommand(MiddlewareCommand::GetPdfTemplateList);
}

/**
 * @brief Requests the list of export templates (command 781).
 */
void MiddlewareClient::getExportTemplateList()
{
    sendCommand(MiddlewareCommand::GetExportTemplateList);
}

/**
 * @brief Writes the export settings (command 780).
 */
void MiddlewareClient::setExportSettings(const QVariantMap &params)
{
    sendCommand(MiddlewareCommand::SetExportSettings, QJsonObject::fromVariantMap(params));
}

/**
 * @brief Writes the method display settings (command 738).
 */
void MiddlewareClient::setMethodDisplay(const QVariantMap &params)
{
    sendCommand(MiddlewareCommand::SetMethodDisplay, QJsonObject::fromVariantMap(params));
}

/**
 * @brief Requests the method display settings (command 739).
 */
void MiddlewareClient::getMethodDisplay()
{
    sendCommand(MiddlewareCommand::GetMethodDisplay);
}

/**
 * @brief Requests the notes field settings (command 769).
 */
void MiddlewareClient::getNotesFieldSetting()
{
    sendCommand(MiddlewareCommand::GetNotesFieldSettings);
}

/**
 * @brief Writes the notes settings (command 788).
 */
void MiddlewareClient::setNotesSettings(const QJsonObject &params)
{
    sendCommand(MiddlewareCommand::SetNotesSettings, params);
}

/**
 * @brief Creates or updates a notes (test info) template (command 785).
 */
void MiddlewareClient::updateTestInfoTemplate(const QJsonObject &params)
{
    sendCommand(MiddlewareCommand::UpdateTestInfoTemplate, params);
}

/**
 * @brief Requests the batch mode templates (command 614).
 */
void MiddlewareClient::getBatchModeTemplateList()
{
    sendCommand(MiddlewareCommand::GetBatchModeTemplateList);
}

/**
 * @brief Requests the list of users (command 317).
 */
void MiddlewareClient::getUserList()
{
    sendCommand(MiddlewareCommand::GetUserList);
}

/**
 * @brief Requests the list of user factor templates (command 750).
 */
void MiddlewareClient::getUserFactorsTemplateList()
{
    sendCommand(MiddlewareCommand::GetUserFactorTemplateList);
}

/**
 * @brief Requests the active user factor template (command 757).
 */
void MiddlewareClient::getActiveUserFactor()
{
    sendCommand(MiddlewareCommand::GetActiveUserFactor);
}

/**
 * @brief Requests one user factor template (command 751).
 */
void MiddlewareClient::getUserFactorTemplate(const QString &templateName)
{
    sendCommand(MiddlewareCommand::GetUserFactorTemplate, { { QStringLiteral("templateName"), templateName } });
}

/**
 * @brief Writes the samples of a user factor template (command 755).
 */
void MiddlewareClient::updateUserFactorTemplate(const QString &templateName, const QJsonArray &sampleArray)
{
    QJsonObject templateData;
    templateData.insert(QStringLiteral("sample"), sampleArray);

    QJsonObject params;
    params.insert(templateName, templateData);
    sendCommand(MiddlewareCommand::UpdateUserFactorTemplate, params);
}

/**
 * @brief Activates a user factor template (command 756).
 */
void MiddlewareClient::setActiveUserFactor(const QString &templateName)
{
    sendCommand(MiddlewareCommand::SetActiveUserFactor, { { QStringLiteral("name"), templateName } });
}

/**
 * @brief Requests the grade match settings (command 744).
 */
void MiddlewareClient::getGradeMatchSettings()
{
    sendCommand(MiddlewareCommand::GetGradeMatchSettings);
}

/**
 * @brief Writes the grade match settings (command 745).
 */
void MiddlewareClient::setGradeMatchSettings(const QVariantMap &params)
{
    sendCommand(MiddlewareCommand::SetGradeMatchSettings, QJsonObject::fromVariantMap(params));
}

/**
 * @brief Requests the grades grouped by base (command 723).
 */
void MiddlewareClient::getGradeListByBase()
{
    sendCommand(MiddlewareCommand::GetGradeListByBase);
}

/**
 * @brief Requests the list of grade libraries (command 722).
 */
void MiddlewareClient::getGradeLibrariesList()
{
    sendCommand(MiddlewareCommand::GetGradeLibrariesList);
}

/**
 * @brief Requests the list of tramp libraries (command 725).
 */
void MiddlewareClient::getTrampLibrariesList()
{
    sendCommand(MiddlewareCommand::GetTrampLibrariesList);
}
