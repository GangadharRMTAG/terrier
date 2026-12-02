#ifndef POWERCLIENT_H
#define POWERCLIENT_H

#include <QObject>
#include <QWebSocket>
#include <QElapsedTimer>

class PowerClient : public QObject
{
    Q_OBJECT
public:
    explicit PowerClient(QUrl url, QString identity, QObject *parent = nullptr, bool isEssentialClientSupportingSuspend = false);
    ~PowerClient();

signals:
    // This signal is emitted when the client is connected to the power manager.
    void connectedToPowerManager();

    // This signal is emitted if the client gets disconnected from the power manager, or if it the
    // connectToPowerManager() method fails.
    void disconnectedFromPowerManager();

    // When this signal is received, the client should do what it needs to do before a suspend (de-initialize
    // hardware, unmount network drives, etc...) Once everything is prepared, a well-behaved client will send
    // call PowerClient::indicatePrepared() instead of just waiting for the suspend timer to run out.
    void prepareForSuspend(quint16 remainingTime);

    // When this signal is received, the client should do what it needs to do after resuming from a suspend
    // (check the wake reason, re-initialize hardware, re-establish network drives, etc...)
    void resumeFromSuspend();

    // This signal is emitted if a user suspend is attempted with a wakelock held. clientWakelockHeld will be
    // true if a PowerClient is holding a wakelock, and internalWakelockHeld will be true if the device
    // firmware does not support suspend, or if the "essential" (Vanta_MW) PowerClient is not connected.
    void userSuspendFailed(bool isClientWakelockHeld, bool isInternalWakelockHeld);

public:
    // Here are the public methods that the client should call to interact with the power manager
    void connectToPowerManager();
    void disconnectFromPowerManager();
    void takeWakelock();
    void releaseWakelock();
    bool isHoldingWakelock();
    void indicateActivity();
    void attemptUserSuspend();
    void indicatePrepared();
    void setSuspendAfterIdleTime(quint16 seconds);
    void setAlwaysOn(bool isAlwaysOn);

private slots:
    void onConnected();
    void onDisconnected();
    void onTextMessageReceived(QString message);

private:
    QWebSocket m_webSocket;
    QUrl m_url;
    QString m_identity;
    bool m_isEssentialClientSupportingSuspend;

    bool m_isHoldingWakelock;

    QElapsedTimer m_coalescedActivityTimer;

    // Cached messages
    QString m_strFromObjActivity;
};

#endif // POWERCLIENT_H
