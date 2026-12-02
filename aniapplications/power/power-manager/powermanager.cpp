#include <QWebSocketServer>
#include <QWebSocket>
#include <QSettings>
#include <QJsonObject>
#include <QJsonDocument>
#include <unistd.h>

#include "powermanager.h"

const QString COMPANY_NAME = "Evident";
const QString PROGRAM_NAME = "PowerManager";

const QString SUSPEND_AFTER_IDLE_FOR_SECONDS = "SuspendAfterIdleForSeconds";
const quint16 DEFAULT_SUSPEND_AFTER_IDLE_FOR_SECONDS = 300;
const quint16 MIN_SUSPEND_AFTER_IDLE_FOR_SECONDS = 60;
const quint16 MAX_SUSPEND_AFTER_IDLE_FOR_SECONDS = (30 * 60);

const QString PRE_SUSPEND_WARNING_SECONDS = "PreSuspendWarningSeconds";
const quint16 DEFAULT_PRE_SUSPEND_WARNING_SECONDS = 10;
const quint16 MIN_PRE_SUSPEND_WARNING_SECONDS = 5;
const quint16 MAX_PRE_SUSPEND_WARNING_SECONDS = 30;

const QString ALWAYS_ON_SETTING = "AlwaysOn";
const bool    DEFAULT_ALWAYS_ON_SETTING = false;

PowerManager::PowerManager(quint16 port, QObject *parent)
    : QObject{parent}
    , m_hasIdleTimerEverBeenStarted(false)
    , m_isPreparingToSuspend(false)
    , m_isWakelockHeld(true)
    , m_isIdleButWakelock(false)
    , m_essentialClientSupportingSuspend(nullptr)
    , m_isAlwaysOn(false)
{
    // When started under systemd the settings end up in /etc/xdg/Evident/PowerManager.ini
    QSettings settings(QSettings::IniFormat, QSettings::SystemScope, COMPANY_NAME, PROGRAM_NAME);

    m_suspendAfterIdleForSeconds = settings.value(SUSPEND_AFTER_IDLE_FOR_SECONDS, DEFAULT_SUSPEND_AFTER_IDLE_FOR_SECONDS).toUInt();
    if (m_suspendAfterIdleForSeconds < MIN_SUSPEND_AFTER_IDLE_FOR_SECONDS) {
        m_suspendAfterIdleForSeconds = MIN_SUSPEND_AFTER_IDLE_FOR_SECONDS;
    } else if (m_suspendAfterIdleForSeconds > MAX_SUSPEND_AFTER_IDLE_FOR_SECONDS) {
        m_suspendAfterIdleForSeconds = MAX_SUSPEND_AFTER_IDLE_FOR_SECONDS;
    }

    m_preSuspendWarningSeconds = settings.value(PRE_SUSPEND_WARNING_SECONDS, DEFAULT_PRE_SUSPEND_WARNING_SECONDS).toUInt();
    if (m_preSuspendWarningSeconds < MIN_PRE_SUSPEND_WARNING_SECONDS) {
        m_preSuspendWarningSeconds = MIN_PRE_SUSPEND_WARNING_SECONDS;
    } else if (m_preSuspendWarningSeconds > MAX_PRE_SUSPEND_WARNING_SECONDS) {
        m_preSuspendWarningSeconds = MAX_PRE_SUSPEND_WARNING_SECONDS;
    }

    m_isAlwaysOn = settings.value(ALWAYS_ON_SETTING, DEFAULT_ALWAYS_ON_SETTING).toBool();

    settings.setValue(SUSPEND_AFTER_IDLE_FOR_SECONDS, m_suspendAfterIdleForSeconds);
    settings.setValue(PRE_SUSPEND_WARNING_SECONDS, m_preSuspendWarningSeconds);
    settings.setValue(ALWAYS_ON_SETTING, m_isAlwaysOn);
    settings.sync();
    qInfo() << "PowerManager::PowerManager() - Using settings file" << settings.fileName();

    m_idleTimer.setInterval(m_suspendAfterIdleForSeconds * 1000);
    m_idleTimer.setSingleShot(true);
    connect(&m_idleTimer, &QTimer::timeout, this, &PowerManager::onIdleTimerTimeout);

    m_suspendTimer.setInterval(m_preSuspendWarningSeconds * 1000);
    m_suspendTimer.setSingleShot(true);
    connect(&m_suspendTimer, &QTimer::timeout, this, &PowerManager::onSuspendTimerTimeout);

    m_pWebSocketServer = new QWebSocketServer(QStringLiteral("Power Manager"), QWebSocketServer::NonSecureMode, this);
    if (m_pWebSocketServer->listen(QHostAddress::Any, port)) {
        qInfo() << "PowerManager::PowerManager() - Listening on port" << port << "suspending after idle for" << m_suspendAfterIdleForSeconds <<
            "seconds with" << m_preSuspendWarningSeconds << "second pre-suspend warning" << (m_isAlwaysOn ? "(isAlwaysOn: true)" : "");
        connect(m_pWebSocketServer, &QWebSocketServer::newConnection, this, &PowerManager::onNewConnection);
        connect(m_pWebSocketServer, &QWebSocketServer::closed, this, &PowerManager::closed);
    } else {
        qCritical() << "PowerManager::PowerManager() - Unable to listen on port" << port;
        exit(-1);
    }

    qInfo() << "PowerManager::PowerManager() - Essential client supporting suspend not connected, internal wakelock activated";
}

PowerManager::~PowerManager()
{
    qInfo() << "PowerManager::~PowerManager() - Shutting down";
    m_idleTimer.stop();
    m_suspendTimer.stop();
    m_pWebSocketServer->close();
    qDeleteAll(m_clients.begin(), m_clients.end());
}

void PowerManager::onNewConnection()
{
    QWebSocket *pSocket = m_pWebSocketServer->nextPendingConnection();
    qInfo() << "PowerManager::onNewConnection() - New connection from" << pSocket;

    connect(pSocket, &QWebSocket::textMessageReceived, this, &PowerManager::onTextMessageReceived);
    connect(pSocket, &QWebSocket::disconnected, this, &PowerManager::onDisconnected);

    m_clients << pSocket;
    m_wakelocks[pSocket] = false;
    m_prepared[pSocket] = false;
    m_identities[pSocket] = "";

    if (!m_hasIdleTimerEverBeenStarted) {
        qInfo() << "PowerManager::onNewConnection() - First client connected, starting idle timer";
        m_idleTimer.start();
        m_hasIdleTimerEverBeenStarted = true;
    }

    // If a new client connects after we have sent out the PREPARED_FOR_SUSPEND message, let it know how much time is remaining
    if (m_isPreparingToSuspend) {
        quint16 remainingTimeSeconds = m_suspendTimer.remainingTime() / 1000;
        qInfo() << "PowerManager::onNewConnection() - Already preparing to suspend, sending new client PREPARE_TO_SUSPEND with remaining time";

        QJsonObject jsonObject;
        jsonObject["type"] = "PREPARE_FOR_SUSPEND";
        jsonObject["value"] = remainingTimeSeconds;
        QString strFromObj = QJsonDocument(jsonObject).toJson(QJsonDocument::Compact);
        pSocket->sendTextMessage(strFromObj);
    }
}

void PowerManager::onTextMessageReceived(QString message)
{
    QWebSocket *pSender = qobject_cast<QWebSocket *>(sender());
    qDebug() << "PowerManager::onTextMessageReceived(" << message << ") from" << pSender << "aka" << m_identities[pSender];

    // Validate the JSON, extract the message type, and then act upon it
    QJsonParseError jsonParseError;
    QJsonDocument jsonDocument = QJsonDocument::fromJson(message.toUtf8(), &jsonParseError);
    if (jsonDocument.isNull()) {
        qWarning() << "PowerManager::onTextMessageReceived() - Error parsing message:" << jsonParseError.errorString();
        return;
    }
    QString messageType = jsonDocument["type"].toString();

    // Process messages that are allowed at any time
    if (messageType == "IDENTITY") {
        QString identity = jsonDocument["value"].toString();
        int protocolVersion = jsonDocument["protocol_version"].toInt(0);
        bool isEssentialAndSupportsSuspend = jsonDocument["essential_and_supports_suspend"].toBool(false);

        qInfo() << "PowerManager::onTextMessageReceived() - The client" << pSender << "identified itself as" << identity << "protocol version" << protocolVersion;

        m_identities[pSender] = identity;
        if (protocolVersion != PROTOCOL_VERSION) {
            qWarning() << "PowerManager::onTextMessageReceived() - Detected protocol version mismatch! Expected protocol version" << PROTOCOL_VERSION;
        }
        if (isEssentialAndSupportsSuspend) {
            qInfo() << "PowerManager::onTextMessageReceived() - Essential client supporting suspend connected, internal wakelock deactivated";
            m_essentialClientSupportingSuspend = pSender;
            activityReceived(); // prevent immediately suspending if we were idle
            updateWakelocksHeldAndMaybePrepareForSuspend(); // resync wakelocks
        }
    } else {
        if (m_isPreparingToSuspend) {
            // Process messages that are only allowed while preparing to suspend
            if (messageType == "PREPARED") {
                m_prepared[pSender] = true;
                updatePreparedAndMaybePerformSuspend();
            } else {
                qWarning() << "PowerManager::onTextMessageReceived() - Suspend already initiated, ignoring invalid message" << message << "from" << pSender << "aka" << m_identities[pSender];
            }
        } else {
            // Process messages that are only allowed when not preparing to suspend
            if (messageType == "ACTIVITY") {
                activityReceived();
            } else if (messageType == "WAKELOCK") {
                bool value = jsonDocument["value"].toBool();
                m_wakelocks[pSender] = value;
                qInfo() << "PowerManager::onTextMessageReceived() - WAKELOCK AUDIT -" << pSender << "aka" << m_identities[pSender] << (value ? "took" : "released") << "WAKELOCK";
                updateWakelocksHeldAndMaybePrepareForSuspend();
            } else if (messageType == "USER_SUSPEND") {
                qInfo() << "PowerManager::onTextMessageReceived() - Received user suspend request from" << pSender << "aka" << m_identities[pSender];
                attemptUserSuspend(pSender);
            } else if (messageType == "SET_SUSPEND_AFTER_IDLE_TIME_SECONDS") {
                quint16 newSuspendAfterIdleForSeconds = jsonDocument["value"].toInt();
                if (newSuspendAfterIdleForSeconds < MIN_SUSPEND_AFTER_IDLE_FOR_SECONDS) {
                    newSuspendAfterIdleForSeconds = MIN_SUSPEND_AFTER_IDLE_FOR_SECONDS;
                } else if (newSuspendAfterIdleForSeconds > MAX_SUSPEND_AFTER_IDLE_FOR_SECONDS) {
                    newSuspendAfterIdleForSeconds = MAX_SUSPEND_AFTER_IDLE_FOR_SECONDS;
                }
                if (newSuspendAfterIdleForSeconds != m_suspendAfterIdleForSeconds) {
                    qInfo() << "PowerManager::onTextMessageReceived() - Changing" << SUSPEND_AFTER_IDLE_FOR_SECONDS << "to" << newSuspendAfterIdleForSeconds << "seconds for" << pSender << "aka" << m_identities[pSender];
                    m_suspendAfterIdleForSeconds = newSuspendAfterIdleForSeconds;
                    m_idleTimer.setInterval(m_suspendAfterIdleForSeconds * 1000);
                    QSettings settings(QSettings::IniFormat, QSettings::SystemScope, COMPANY_NAME, PROGRAM_NAME);
                    settings.setValue(SUSPEND_AFTER_IDLE_FOR_SECONDS, m_suspendAfterIdleForSeconds);
                    settings.sync();
                }
            } else if (messageType == "SET_ALWAYS_ON_SETTING") {
                bool newIsAlwaysOn = jsonDocument["value"].toBool();
                if (newIsAlwaysOn != m_isAlwaysOn) {
                    qInfo() << "PowerManager::onTextMessageReceived() - Changing" << ALWAYS_ON_SETTING << "to" << newIsAlwaysOn << "for" << pSender << "aka" << m_identities[pSender];
                    m_isAlwaysOn = newIsAlwaysOn;
                    QSettings settings(QSettings::IniFormat, QSettings::SystemScope, COMPANY_NAME, PROGRAM_NAME);
                    settings.setValue(ALWAYS_ON_SETTING, m_isAlwaysOn);
                    settings.sync();
                    activityReceived(); // prevent immediately suspending if we were idle
                    updateWakelocksHeldAndMaybePrepareForSuspend(); // resync wakelocks
                }
            } else {
                qWarning() << "PowerManager::onTextMessageReceived() - Ignoring invalid message:" << message << "from" << pSender << "aka" << m_identities[pSender];
            }
        }
    }
}

void PowerManager::onDisconnected()
{
    QWebSocket *pClient = qobject_cast<QWebSocket *>(sender());
    qInfo() << "PowerManager::onDisconnected() - Disconnected from" << pClient << "aka" << m_identities[pClient];

    if (pClient) {
        pClient->close();
        m_clients.removeAll(pClient);
        if (m_wakelocks[pClient]) {
            qInfo() << "PowerManager::onDisconnected() - WAKELOCK AUDIT -" << pClient << "aka" << m_identities[pClient] << "released WAKELOCK";
        }
        m_wakelocks.remove(pClient);
        m_prepared.remove(pClient);
        m_identities.remove(pClient);

        if (pClient == m_essentialClientSupportingSuspend) {
            qInfo() << "PowerManager::onDisconnected() - Essential client supporting suspend disconnected, internal wakelock activated" << (m_isPreparingToSuspend ? "(too late)" : "");
            m_essentialClientSupportingSuspend = nullptr;
        }

        pClient->deleteLater();
    }

    updateWakelocksHeldAndMaybePrepareForSuspend();
    updatePreparedAndMaybePerformSuspend();
}

void PowerManager::onIdleTimerTimeout()
{
    if (m_isWakelockHeld) {
        m_isIdleButWakelock = true;
        qInfo() << "PowerManager::onIdleTimerTimeout() - Suspend deferred until wakelock(s) released";
        return;
    }

    qInfo() << "PowerManager::onIdleTimerTimeout()";
    prepareForSuspend();
}

void PowerManager::prepareForSuspend()
{
    if (m_isPreparingToSuspend) {
        qCritical() << "PowerManager::prepareForSuspend() - Already preparing for suspend, ignoring";
        return;
    }
    m_isPreparingToSuspend = true;
    qInfo() << "PowerManager::prepareForSuspend() - Sending PREPARE_FOR_SUSPEND";

    // Reset the prepared status for all connected clients before sending out the PREPARE_FOR_SUSPEND message
#if QT_VERSION < QT_VERSION_CHECK(6, 5, 0)
    for (auto it = m_prepared.keyValueBegin(); it != m_prepared.keyValueEnd(); ++it) {
        m_prepared[it->first] = false;
    }
#else
    for (auto [key, value] : m_prepared.asKeyValueRange()) {
        m_prepared[key] = false;
    }
#endif

    // Notify all connected clients we are about to suspend, and start the suspend timer (which triggers the actual suspend)
    QJsonObject jsonObject;
    jsonObject["type"] = "PREPARE_FOR_SUSPEND";
    jsonObject["value"] = m_preSuspendWarningSeconds;
    QString strFromObj = QJsonDocument(jsonObject).toJson(QJsonDocument::Compact);
    for (QWebSocket *pClient : std::as_const(m_clients)) {
        pClient->sendTextMessage(strFromObj);
    }
    m_suspendTimer.start();
}

void PowerManager::updateWakelocksHeldAndMaybePrepareForSuspend()
{
    bool anyWakelocksBeingHeld = false;

#if QT_VERSION < QT_VERSION_CHECK(6, 5, 0)
    for (auto it = m_wakelocks.keyValueBegin(); it != m_wakelocks.keyValueEnd(); ++it) {
        //qDebug() << "PowerManager::updateWakelocksHeldAndMaybePrepareForSuspend() - m_wakelocks[" << it->first << "] =" << it->second;
        anyWakelocksBeingHeld |= it->second;
    }
#else
    for (auto [key, value] : m_wakelocks.asKeyValueRange()) {
        //qDebug() << "PowerManager::updateWakelocksHeldAndMaybePrepareForSuspend() - m_wakelocks[" << key << "] =" << value;
        anyWakelocksBeingHeld |= value;
    }
#endif

    m_isWakelockHeld = anyWakelocksBeingHeld | (nullptr == m_essentialClientSupportingSuspend) | m_isAlwaysOn;

    // If we are idle when the last wakelock gets released, proceed with the deferred suspend
    if (m_isIdleButWakelock && !m_isWakelockHeld) {
        qInfo() << "PowerManager::updateWakelocksHeldAndMaybePrepareForSuspend() - Last wakelock released when idle";
        m_isIdleButWakelock = false;
        prepareForSuspend();
    }
}

void PowerManager::onSuspendTimerTimeout()
{
    qInfo() << "PowerManager::onSuspendTimerTimeout()";
    if (m_isPreparingToSuspend) {
        performSuspend();
    } else {
        qCritical() << "PowerManager::onSuspendTimerTimeout() - Avoiding performSuspend call because m_isPreparingToSuspend is false (this should never happen)";
    }
}

void PowerManager::performSuspend()
{
#ifdef SIMULATE_SUSPEND
    qInfo() << "PowerManager::performSuspend() - Simulating suspend for 20 seconds";
    sleep(20);
#else
    qInfo() << "PowerManager::performSuspend()";
    sleep(1);

    // Send the command to go to suspend
    QString cmd = QString("echo mem > /sys/power/state");
    int exitCode = system(cmd.toLocal8Bit());
    if (exitCode != 0) {
        qCritical() << "PowerManager::performSuspend() - Failed to suspend, will resume immediately";
    }
#endif

    // Once we get here, we have already resumed from suspend (or failed to suspend, but still need to act like we are resuming)
    qInfo() << "PowerManager::performSuspend() - Resumed from suspend, sending RESUME_FROM_SUSPEND";

    m_isPreparingToSuspend = false;
    m_idleTimer.start();

    // Notify all connected clients that we have resumed from suspend
    QJsonObject jsonObject;
    jsonObject["type"] = "RESUME_FROM_SUSPEND";
    QString strFromObj = QJsonDocument(jsonObject).toJson(QJsonDocument::Compact);
    for (QWebSocket *pClient : std::as_const(m_clients)) {
        pClient->sendTextMessage(strFromObj);
    }
}

void PowerManager::updatePreparedAndMaybePerformSuspend()
{
    if (m_isPreparingToSuspend) {
        // Check to see if all currently connected clients are prepared to suspend early
        bool allPrepared = true;

#if QT_VERSION < QT_VERSION_CHECK(6, 5, 0)
        for (auto it = m_prepared.keyValueBegin(); it != m_prepared.keyValueEnd(); ++it) {
            //qDebug() << "PowerManager::updatePreparedAndMaybePerformSuspend() - m_prepared[" << it->first << "] =" << it->second;
            allPrepared &= it->second;
        }
#else
        for (auto [key, value] : m_prepared.asKeyValueRange()) {
            //qDebug() << "PowerManager::updatePreparedAndMaybePerformSuspend() - m_prepared[" << key << "] =" << value;
            allPrepared &= value;
        }
#endif

        // If all clients have indicated PREPARED in response to the current PREPARE_TO_SUSPEND message, don't wait for the suspend timer to finish counting down
        if (allPrepared) {
            qInfo() << "PowerManager::updatePreparedAndMaybePerformSuspend() - All connected clients are prepared to suspend early";
            if (m_suspendTimer.isActive()) {
                m_suspendTimer.stop();
                onSuspendTimerTimeout();
            } else {
                qCritical() << "PowerManager::updatePreparedAndMaybePerformSuspend() - Suspend timer not active, avoiding forced call of onSuspendTimerTimeout (this should not happen)";
            }
        }
    }
}

void PowerManager::activityReceived()
{
    m_idleTimer.setInterval(m_suspendAfterIdleForSeconds * 1000);
    if (m_isIdleButWakelock) {
        qDebug() << "PowerManager::activityReceived() - Activity cancelled deferred suspend";
        m_isIdleButWakelock = false;
        m_idleTimer.start();
    }
}

void PowerManager::attemptUserSuspend(QWebSocket *pFromClient)
{
    bool anyWakelocksBeingHeld = false;

#if QT_VERSION < QT_VERSION_CHECK(6, 5, 0)
    for (auto it = m_wakelocks.keyValueBegin(); it != m_wakelocks.keyValueEnd(); ++it) {
        //qDebug() << "PowerManager::updateWakelocksHeldAndMaybePrepareForSuspend() - m_wakelocks[" << it->first << "] =" << it->second;
        anyWakelocksBeingHeld |= it->second;
    }
#else
    for (auto [key, value] : m_wakelocks.asKeyValueRange()) {
        //qDebug() << "PowerManager::updateWakelocksHeldAndMaybePrepareForSuspend() - m_wakelocks[" << key << "] =" << value;
        anyWakelocksBeingHeld |= value;
    }
#endif

    if (anyWakelocksBeingHeld | (nullptr == m_essentialClientSupportingSuspend)) { // User suspend ignores m_isAlwaysOn on purpose
        qInfo() << "PowerManager::attemptUserSuspend() - Sending USER_SUSPEND_FAILED - isClientWakelockHeld:" << anyWakelocksBeingHeld << "isInternalWakelockHeld:" << (nullptr == m_essentialClientSupportingSuspend);
        QJsonObject jsonObject;
        jsonObject["type"] = "USER_SUSPEND_FAILED";
        jsonObject["client_wakelock"] = anyWakelocksBeingHeld;
        jsonObject["internal_wakelock"] = (nullptr == m_essentialClientSupportingSuspend);
        QString strFromObj = QJsonDocument(jsonObject).toJson(QJsonDocument::Compact);
        pFromClient->sendTextMessage(strFromObj);
    } else {
        qInfo() << "PowerManager::attemptUserSuspend()";
        prepareForSuspend();
    }
}
