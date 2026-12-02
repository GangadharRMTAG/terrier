#include <QDebug>
#include <QJsonObject>
#include <QJsonDocument>

#include "powerclient.h"

const quint16 PROTOCOL_VERSION = 1;
const qint64 COALESCE_ACTIVITY_EVENTS_WITHIN_MS = 2000;

PowerClient::PowerClient(QUrl url, QString identity, QObject *parent, bool isEssentialClientSupportingSuspend)
    : QObject{parent}
    , m_url(url)
    , m_identity(identity)
    , m_isEssentialClientSupportingSuspend(isEssentialClientSupportingSuspend)
    , m_isHoldingWakelock(false)
{
    /* Cache ACTIVITY message */ {
        QJsonObject jsonObject;
        jsonObject["type"] = "ACTIVITY";
        m_strFromObjActivity = QJsonDocument(jsonObject).toJson(QJsonDocument::Compact);
    }

    m_coalescedActivityTimer.start();

    connect(&m_webSocket, &QWebSocket::connected, this, &PowerClient::onConnected);
    connect(&m_webSocket, &QWebSocket::disconnected, this, &PowerClient::onDisconnected);
    connect(&m_webSocket, &QWebSocket::textMessageReceived, this, &PowerClient::onTextMessageReceived);
}

PowerClient::~PowerClient()
{
}

void PowerClient::onConnected()
{
    // Send the client's identity to the power manager
    QJsonObject jsonObject;
    jsonObject["type"] = "IDENTITY";
    jsonObject["value"] = m_identity;
    jsonObject["protocol_version"] = PROTOCOL_VERSION;
    if (m_isEssentialClientSupportingSuspend) {
        //qDebug() << "PowerClient::onConnected() - Sending 'essential_and_supports_suspend' flag with IDENTITY message";
        jsonObject["essential_and_supports_suspend"] = true;
    }
    QString strFromObj = QJsonDocument(jsonObject).toJson(QJsonDocument::Compact);
    m_webSocket.sendTextMessage(strFromObj);

    emit connectedToPowerManager();
}

void PowerClient::onDisconnected()
{
    m_isHoldingWakelock = false;

    emit disconnectedFromPowerManager();
}

void PowerClient::onTextMessageReceived(QString message)
{
    // Validate the JSON, extract the message type, and then act upon it
    QJsonParseError jsonParseError;
    QJsonDocument jsonDocument = QJsonDocument::fromJson(message.toUtf8(), &jsonParseError);
    if (jsonDocument.isNull()) {
        qWarning() << "PowerClient::onTextMessageReceived() - Error parsing message:" << jsonParseError.errorString();
        return;
    }
    QString messageType = jsonDocument["type"].toString();

    if (messageType == "PREPARE_FOR_SUSPEND") {
        quint16 remainingTime = jsonDocument["value"].toInt();

        emit prepareForSuspend(remainingTime);
    } else if (messageType == "RESUME_FROM_SUSPEND") {
        m_isHoldingWakelock = false;

        emit resumeFromSuspend();
    } else if (messageType == "USER_SUSPEND_FAILED") {
        bool isClientWakelockHeld = jsonDocument["client_wakelock"].toBool();
        bool isInternalWakelockHeld = jsonDocument["internal_wakelock"].toBool();

        emit userSuspendFailed(isClientWakelockHeld, isInternalWakelockHeld);
    } else {
        qWarning() << "PowerClient::onTextMessageReceived - Ignoring unknown message:" << message;
    }
}

void PowerClient::connectToPowerManager()
{
    // Allow connecting while already connected, it will force a disconnection first
    if (m_webSocket.state() == QAbstractSocket::ConnectedState)
        m_webSocket.close();
    m_webSocket.open(m_url);
}

void PowerClient::disconnectFromPowerManager()
{
    if (m_webSocket.state() != QAbstractSocket::ConnectedState) {
        qWarning() << "PowerClient::disconnectFromPowerManager() - Not connected, unable to disconnect";
        return;
    }

    m_webSocket.close();
}

void PowerClient::takeWakelock()
{
    if (m_webSocket.state() != QAbstractSocket::ConnectedState) {
        qWarning() << "PowerClient::takeWakelock() - Not connected, unable to take wake lock";
        return;
    }
    m_isHoldingWakelock = true;

    QJsonObject jsonObject;
    jsonObject["type"] = "WAKELOCK";
    jsonObject["value"] = m_isHoldingWakelock;
    QString strFromObj = QJsonDocument(jsonObject).toJson(QJsonDocument::Compact);
    m_webSocket.sendTextMessage(strFromObj);
}

void PowerClient::releaseWakelock()
{
    if (m_webSocket.state() != QAbstractSocket::ConnectedState) {
        qWarning() << "PowerClient::releaseWakelock() - Not connected, unable to release wake lock";
        return;
    }
    m_isHoldingWakelock = false;

    QJsonObject jsonObject;
    jsonObject["type"] = "WAKELOCK";
    jsonObject["value"] = m_isHoldingWakelock;
    QString strFromObj = QJsonDocument(jsonObject).toJson(QJsonDocument::Compact);
    m_webSocket.sendTextMessage(strFromObj);
}

bool PowerClient::isHoldingWakelock()
{
    return m_isHoldingWakelock;
}

void PowerClient::indicateActivity()
{
    if (m_webSocket.state() != QAbstractSocket::ConnectedState) {
        qWarning() << "PowerClient::indicateActivity() - Not connected, unable to indicate activity";
        return;
    }

    // Ensure we don't spam ACTIVITY messages across the wire when swiping finger across the screen
    qint64 elapsed_in_ms = m_coalescedActivityTimer.elapsed();
    if (elapsed_in_ms > COALESCE_ACTIVITY_EVENTS_WITHIN_MS) {
        m_webSocket.sendTextMessage(m_strFromObjActivity);
        m_coalescedActivityTimer.restart();
    }
}

void PowerClient::attemptUserSuspend()
{
    if (m_webSocket.state() != QAbstractSocket::ConnectedState) {
        qWarning() << "PowerClient::attemptUserSuspend() - Not connected, unable to initiate user suspend";
        return;
    }

    QJsonObject jsonObject;
    jsonObject["type"] = "USER_SUSPEND";
    QString strFromObj = QJsonDocument(jsonObject).toJson(QJsonDocument::Compact);
    m_webSocket.sendTextMessage(strFromObj);
}

void PowerClient::indicatePrepared()
{
    if (m_webSocket.state() != QAbstractSocket::ConnectedState) {
        qWarning() << "PowerClient::indicatePrepared() - Not connected, unable to indicate prepared";
        return;
    }

    QJsonObject jsonObject;
    jsonObject["type"] = "PREPARED";
    QString strFromObj = QJsonDocument(jsonObject).toJson(QJsonDocument::Compact);
    m_webSocket.sendTextMessage(strFromObj);
}

void PowerClient::setSuspendAfterIdleTime(quint16 seconds)
{
    if (m_webSocket.state() != QAbstractSocket::ConnectedState) {
        qWarning() << "PowerClient::setSuspendAfterIdleTime() - Not connected, unable to set suspend after idle time";
        return;
    }

    QJsonObject jsonObject;
    jsonObject["type"] = "SET_SUSPEND_AFTER_IDLE_TIME_SECONDS";
    jsonObject["value"] = seconds;
    QString strFromObj = QJsonDocument(jsonObject).toJson(QJsonDocument::Compact);
    m_webSocket.sendTextMessage(strFromObj);
}

void PowerClient::setAlwaysOn(bool isAlwaysOn)
{
    if (m_webSocket.state() != QAbstractSocket::ConnectedState) {
        qWarning() << "PowerClient::setAlwaysOn() - Not connected, unable to set always on";
        return;
    }

    QJsonObject jsonObject;
    jsonObject["type"] = "SET_ALWAYS_ON_SETTING";
    jsonObject["value"] = isAlwaysOn;
    QString strFromObj = QJsonDocument(jsonObject).toJson(QJsonDocument::Compact);
    m_webSocket.sendTextMessage(strFromObj);
}
