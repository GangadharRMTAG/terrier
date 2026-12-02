#ifndef XRFMIDDLEWAREPROCESS_H
#define XRFMIDDLEWAREPROCESS_H

#include "Common_global.h"
#include "xrfmiddlewaremessage.h"
#include <QCoreApplication>
#include <QString>
#include <QtWebSockets>

#define COORDINATOR_PORT        8861
#define SETTINGS_MANAGER_PORT   8862
#define XRF_DAEMON_PORT         8863
#define RESULT_MANAGER_PORT     8864

class COMMON_EXPORT XrfMiddlewareProcess : public QCoreApplication
{
    Q_OBJECT
    Q_PROPERTY(QString processName READ processName WRITE setProcessName NOTIFY processNameChanged)

public:
    XrfMiddlewareProcess(int &argc, char **argv, const QString &processName = "XrfMiddlewareProcess", int listenPort = 8860);

    QString processName() const;
    void setProcessName(const QString &processName);
    void connectToProcess(const QString &remoteProcessName, int port);
    virtual void processMessage(const XrfMiddlewareMessage &message, const QString &senderName);

signals:
    void processNameChanged();

private slots:
    void onNewIncomingConnection();
    void onTextMessageReceived(const QString &message);
    void onBinaryMessageReceived(const QByteArray &message);
    void onSocketConnected();
    void onSocketDisconnected();

protected:
    QString _processName;
    QWebSocketServer * _webSocketServer;
    QMap<QString, QWebSocket *> _sockets;   // connections to other processes
};

#endif // XRFMIDDLEWAREPROCESS_H
