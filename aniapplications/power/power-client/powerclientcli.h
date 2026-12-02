#ifndef POWERCLIENTCLI_H
#define POWERCLIENTCLI_H

#include <QObject>
#include <QThread>

#include "powerclient.h"

class PowerClientCli : public QObject
{
    Q_OBJECT
public:
    explicit PowerClientCli(QObject *parent = nullptr, bool isEssentialClientSupportingSuspend = false);

signals:
    void quitApplication();

private slots:
    void onKeyPressed(char key);
    void onQuitInputThread();

    void onConnectedToPowerManager();
    void onDisconnectedFromPowerManager();
    void onPrepareForSuspend(quint16 remainingTime);
    void onResumeFromSuspend();
    void onUserSuspendFailed(bool isClientWakelockHeld, bool isInternalWakelockHeld);

private:
    QThread inputThread;
    PowerClient *powerClient;
};

#endif // POWERCLIENTCLI_H
