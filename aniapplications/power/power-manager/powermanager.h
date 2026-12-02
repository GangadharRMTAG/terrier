#ifndef POWERMANAGER_H
#define POWERMANAGER_H

#include <QObject>
#include <QtCore/QList>
#include <QtCore/QMap>
#include <QTimer>

const QString SERVER_IDENTITY = "power-manager";
const quint16 PROTOCOL_VERSION = 1;

class QWebSocketServer;
class QWebSocket;

class PowerManager : public QObject
{
    Q_OBJECT
public:
    explicit PowerManager(quint16 port, QObject *parent = nullptr);
    ~PowerManager();

signals:
    void closed();

private slots:
    void onNewConnection();
    void onTextMessageReceived(QString message);
    void onDisconnected();
    void onIdleTimerTimeout();
    void onSuspendTimerTimeout();

private:
    void prepareForSuspend();
    void updateWakelocksHeldAndMaybePrepareForSuspend();
    void performSuspend();
    void updatePreparedAndMaybePerformSuspend();
    void activityReceived();
    void attemptUserSuspend(QWebSocket* pFromClient);

    // The WebSocketServer listening for connections
    QWebSocketServer *m_pWebSocketServer;

    // List of currently connected clients
    QList<QWebSocket *> m_clients;

    // Map that indicates whether a client is holding a wakelock
    QMap<QWebSocket *, bool> m_wakelocks;

    // Map that indicates whether a client has sent a PREPARED message in response to a PREPARE_FOR_SUSPEND message
    QMap<QWebSocket *, bool> m_prepared;

    // Map holding the friendly name identity of each client
    QMap<QWebSocket *, QString> m_identities;

    // Countdown timer for determining idle
    QTimer m_idleTimer;

    // Countdown timer that triggers the actual suspend
    QTimer m_suspendTimer;

    // Configurable parameters read from settings
    quint16 m_suspendAfterIdleForSeconds;
    quint16 m_preSuspendWarningSeconds;

    // Flag that prevents the idle timer from starting until the first client connects
    bool m_hasIdleTimerEverBeenStarted;

    // Flag that indicates a suspend countdown is in progress
    bool m_isPreparingToSuspend;

    // Flag that indicates if any client is holding a wakelock
    bool m_isWakelockHeld;

    // Flag that indicates if the idle timer is currently expired but one or more clients are holding a wakelock
    bool m_isIdleButWakelock;

    // If the device firmware supports suspend, the Vanta_MW client should set "essential_and_supports_suspend" to true in
    // its IDENTITY message, and this variable will store its QWebSocket*, otherwise it will remain nullptr. As long as this
    // remains nullptr, we will never attempt to suspend. If the device firmware does not support suspend, its Vanta_MW client
    // should not include essential_and_supports_suspend. Only one client may set this flag when connecting.
    QWebSocket *m_essentialClientSupportingSuspend;

    // Flag that indicates if the user has set their power profile to always on
    bool m_isAlwaysOn;
};

#endif // POWERMANAGER_H
