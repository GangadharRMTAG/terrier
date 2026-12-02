#include "xrfmiddlewareprocess.h"
#include <QDebug>

XrfMiddlewareProcess::XrfMiddlewareProcess(int &argc, char **argv, const QString &processName, int listenPort)
    : QCoreApplication(argc, argv),
      _processName(processName)
{
    qSetMessagePattern("[%{time yyyy-MM-ddTHH:mm:ss.zzz}] %{type} %{message}");
    _webSocketServer = new QWebSocketServer(_processName, QWebSocketServer::NonSecureMode, this);
    connect(_webSocketServer, &QWebSocketServer::newConnection, this, &XrfMiddlewareProcess::onNewIncomingConnection);
    connect(this, &QCoreApplication::aboutToQuit, _webSocketServer, &QWebSocketServer::close);
    connect(_webSocketServer, &QWebSocketServer::closed, _webSocketServer, &QWebSocketServer::deleteLater);
    if (!_webSocketServer->listen(QHostAddress::LocalHost, listenPort)) {
        qCritical() << "Failed to start WebSocket server.";
    } else {
        qInfo() << "WebSocket server started on port" << listenPort;
    }
    qInfo() << _processName << "initialized.";
}

QString XrfMiddlewareProcess::processName() const
{
    return _processName;
}

void XrfMiddlewareProcess::setProcessName(const QString &processName)
{
    if (_processName == processName)
        return;

    _processName = processName;
    emit processNameChanged();
}

void XrfMiddlewareProcess::connectToProcess(const QString &remoteProcessName, int port)
{
    if (_sockets.contains(remoteProcessName)) {
        qDebug() << "Not connecting to" << remoteProcessName << "- Already connected.";
        return;
    }
    QWebSocket *socket = new QWebSocket();
    socket->setObjectName(remoteProcessName);
    connect(socket, &QWebSocket::connected, this, &XrfMiddlewareProcess::onSocketConnected);
    connect(socket, &QWebSocket::disconnected, this, &XrfMiddlewareProcess::onSocketDisconnected);
    socket->open(QUrl(QString("ws://localhost:%1").arg(port)));
    _sockets.insert(remoteProcessName, socket);
}

void XrfMiddlewareProcess::processMessage(const XrfMiddlewareMessage &message, const QString &senderName)
{
    if (message.command() == "HandshakeOnConnect") {
        if (message.params()["processName"].isString()) {
            // Update the socket mapping with the remote process name.
            QString remoteProcessName = message.params()["processName"].toString();
            qInfo() << "Got handshake from" << remoteProcessName;
            QWebSocket *socket = _sockets.value(senderName, nullptr);
            if (socket) {
                socket->setObjectName(remoteProcessName);
                _sockets.remove(senderName);
                _sockets.insert(remoteProcessName, socket);
            }
        }
    }
}

void XrfMiddlewareProcess::onNewIncomingConnection()
{
    QWebSocket *socket = _webSocketServer->nextPendingConnection();
    QString clientName = QString("Client %1").arg(_sockets.count());
    socket->setObjectName(clientName);
    _sockets.insert(clientName, socket);
    qInfo() << clientName << "connected.";
    connect(socket, &QWebSocket::textMessageReceived, this, &XrfMiddlewareProcess::onTextMessageReceived);
    connect(socket, &QWebSocket::binaryMessageReceived, this, &XrfMiddlewareProcess::onBinaryMessageReceived);
    connect(socket, &QWebSocket::disconnected, this, &XrfMiddlewareProcess::onSocketDisconnected);
}

void XrfMiddlewareProcess::onTextMessageReceived(const QString &message)
{
    QWebSocket *socket = qobject_cast<QWebSocket *>(sender());
    if (socket) {
        QString sender = socket->objectName();
        qDebug() << "Received text message from" << sender << ":" << message;
        XrfMiddlewareMessage msg;
        if (msg.fromJson(message)) {
            processMessage(msg, sender);
        } else {
            qWarning() << "Invalid message received from" << sender << ":" << message;
        }
    }
}

void XrfMiddlewareProcess::onBinaryMessageReceived(const QByteArray &message)
{
    QWebSocket *socket = qobject_cast<QWebSocket *>(sender());
    if (socket) {
        qDebug() << "Received binary message:" << message;
    }
}

void XrfMiddlewareProcess::onSocketConnected()
{
    QWebSocket *socket = qobject_cast<QWebSocket *>(sender());
    if (socket) {
        qInfo() << _sockets.key(socket) << "connected.";
        connect(socket, &QWebSocket::textMessageReceived, this, &XrfMiddlewareProcess::onTextMessageReceived);
        connect(socket, &QWebSocket::binaryMessageReceived, this, &XrfMiddlewareProcess::onBinaryMessageReceived);
        connect(socket, &QWebSocket::disconnected, this, &XrfMiddlewareProcess::onSocketDisconnected);
    }
}

void XrfMiddlewareProcess::onSocketDisconnected()
{
    QWebSocket *socket = qobject_cast<QWebSocket *>(sender());
    if (socket) {
        // TODO lookup by key rather than searching map once clients are identifying themselves
        qInfo() << _sockets.key(socket) << "disconnected.";
        _sockets.remove(_sockets.key(socket));
        socket->deleteLater();
    }
}
