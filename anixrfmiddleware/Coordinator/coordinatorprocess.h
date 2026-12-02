#ifndef COORDINATORPROCESS_H
#define COORDINATORPROCESS_H

#include <QString>
#include "../Common/xrfmiddlewaremessage.h"
#include "../Common/xrfapimessage.h"
#include "../Common/xrfmiddlewareprocess.h"

#define XRFAPI_PORT         7860

class CoordinatorProcess : public XrfMiddlewareProcess
{
    Q_OBJECT
public:
    CoordinatorProcess(int &argc, char **argv, const QString &processName, int listenPort);
    virtual void processMessage(const XrfMiddlewareMessage &message, const QString &senderName);

    void handleClientHandshake(const XrfApiMessage &request, XrfApiMessage *response);
    void handleLogin(const XrfApiMessage &request, XrfApiMessage *response);

private slots:
    void onNewXrfApiIncomingConnection();
    void onXrfApiTextMessageReceived(const QString &message);
    void onXrfApiBinaryMessageReceived(const QByteArray &message);
    void onXrfApiSocketDisconnected();

private:
    QJsonArray loadPasswordFile();

    QWebSocketServer * _xrfApiServer;
    QWebSocket * _controllerSocket;
    QList<QWebSocket *> _listenerSockets;
    QList<QWebSocket *> _unknownClientSockets;
    QString _passwordFilePath;
    int _failedLoginAttempts;
    QDateTime _timeOfLastFailedLoginAttempt;
    QDateTime _nextLoginAttemptAllowedTime;
};

#endif // COORDINATORPROCESS_H
