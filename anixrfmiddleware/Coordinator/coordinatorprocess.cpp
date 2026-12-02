#include "coordinatorprocess.h"
#include "xrfapi_params/LoginParams.h"

const quint32 CLIENT_TYPE_CONTROLLER = 0x01;
const quint32 CLIENT_TYPE_LISTENER = 0x02;

const quint32 controllerOnly = CLIENT_TYPE_CONTROLLER;
const quint32 listenerOnly = CLIENT_TYPE_LISTENER;
const quint32 allowBoth = CLIENT_TYPE_CONTROLLER | CLIENT_TYPE_LISTENER;
const quint32 allowUnknown = 0x00;

struct CommandMapEntry {
    quint32 acceptedClientTypeFlags;
    void (CoordinatorProcess::*commandHandler)(const XrfApiMessage &, XrfApiMessage *);
};

// To add new commands, add a new value to XrfApiMessage::XrfCommandType and a corresponding entry in the commandMap.
// Then implement the corresponding command handler function in CoordinatorProcess.
// TODO: create a skill for copilot to automate this
QHash<XrfApiMessage::XrfCommandType, CommandMapEntry> commandMap = {
    { XrfApiMessage::ClientHandshake, { allowUnknown, &CoordinatorProcess::handleClientHandshake } },
    { XrfApiMessage::Login, { controllerOnly, &CoordinatorProcess::handleLogin } }
};

CoordinatorProcess::CoordinatorProcess(int &argc, char **argv, const QString &processName, int listenPort)
    : XrfMiddlewareProcess(argc, argv, processName, listenPort)
{
    QSettings settings("Wabtec", "Coordinator");
    QString defaultPasswordFilePath = QCoreApplication::applicationDirPath() + "/loginInfo.json";
    _passwordFilePath = settings.value("passwordFilePath", defaultPasswordFilePath).toString();
    _controllerSocket = nullptr;
    _xrfApiServer = new QWebSocketServer(QStringLiteral("XrfApiServer"), QWebSocketServer::NonSecureMode, this);
    connect(_xrfApiServer, &QWebSocketServer::newConnection, this, &CoordinatorProcess::onNewXrfApiIncomingConnection);
    connect(this, &QCoreApplication::aboutToQuit, _xrfApiServer, &QWebSocketServer::close);
    connect(_xrfApiServer, &QWebSocketServer::closed, _xrfApiServer, &QWebSocketServer::deleteLater);
    if (_xrfApiServer->listen(QHostAddress::Any, XRFAPI_PORT)) {
        qDebug() << "XrfApiServer is listening on port" << XRFAPI_PORT;
    } else {
        qDebug() << "Failed to start XrfApiServer on port" << XRFAPI_PORT;
    }
}

void CoordinatorProcess::processMessage(const XrfMiddlewareMessage &message, const QString &senderName)
{
    // Handle incoming messages from other middleware processes here.

    XrfMiddlewareProcess::processMessage(message, senderName);
}

void CoordinatorProcess::handleClientHandshake(const XrfApiMessage &request, XrfApiMessage *response)
{
    QWebSocket *socket = qobject_cast<QWebSocket *>(sender());
    QJsonObject params = request.params();
    response->setParams(params);
    if (params["clientType"].toString() == "Controller") {
        if (_controllerSocket == nullptr) {
            _controllerSocket = socket;
            _unknownClientSockets.removeAll(socket);
            qInfo() << "Controller client connected from:" << socket->peerAddress().toString();
        } else {
            qWarning() << "Controller client attempted to connect from:" << socket->peerAddress().toString() 
                       << "but a controller is already connected.";
            response->setErrorString("Controller client already connected.");
        }
    } else if (params["clientType"].toString() == "Listener") {
        _listenerSockets.append(socket);
        _unknownClientSockets.removeAll(socket);
        qInfo() << "Listener client connected from:" << socket->peerAddress().toString();
    }
}

void CoordinatorProcess::handleLogin(const XrfApiMessage &request, XrfApiMessage *response)
{
    // Check if the next login attempt is allowed based on previous failed attempts
    if (_nextLoginAttemptAllowedTime.isValid() && QDateTime::currentDateTime() < _nextLoginAttemptAllowedTime) {
        response->setErrorString("Login attempts are temporarily locked. Please try again later.");
        return;
    }
    QJsonObject params = request.params();
    LoginParams loginParams;
    if (!loginParams.fromJsonObject(params)) {
        response->setErrorString("Invalid login parameters.");
        return;
    }
    QString username = loginParams.userId();
    QString password = loginParams.password();
    QJsonArray userInfoArray = loadPasswordFile();
    bool validLogin = false;
    for (const QJsonValue &value : userInfoArray) {
        QJsonObject obj = value.toObject();
        if (obj.value("userId").toString() == username && obj.value("password").toString() == password) {
            validLogin = true;
            // Reset failed login attempts on successful login
            _failedLoginAttempts = 0;
            _nextLoginAttemptAllowedTime = QDateTime();

            // Make the call to Settings manager to load the user's settings here
            
            break;
        }
    }
    if (!validLogin) {
        response->setErrorString("Invalid username or password.");
        _failedLoginAttempts++;
        _timeOfLastFailedLoginAttempt = QDateTime::currentDateTime();
        if (_failedLoginAttempts == 3) {
            _nextLoginAttemptAllowedTime = _timeOfLastFailedLoginAttempt.addSecs(5 * 60); // 5 minute lockout
        } else if (_failedLoginAttempts == 4) {
            _nextLoginAttemptAllowedTime = _timeOfLastFailedLoginAttempt.addSecs(15 * 60); // 15 minute lockout
        } else if (_failedLoginAttempts == 5) {
            _nextLoginAttemptAllowedTime = _timeOfLastFailedLoginAttempt.addSecs(60 * 60); // 1 hour lockout
        } else if (_failedLoginAttempts == 6) {
            _nextLoginAttemptAllowedTime = _timeOfLastFailedLoginAttempt.addSecs(4 * 60 * 60); // 4 hour lockout
        }
        return;
    }
    qInfo() << "User" << username << "logged in successfully.";
}

void CoordinatorProcess::onXrfApiTextMessageReceived(const QString &message)
{
    XrfApiMessage apiMessage;
    XrfApiMessage response;
    if (apiMessage.fromJson(message)) {
        XrfApiMessage::XrfCommandType cmd = apiMessage.commandType();
        response.setCommandType(cmd);
        response.setId(apiMessage.id());
        response.setTimestamp(XrfOffsetDateTime(QDateTime::currentDateTimeUtc()));
        QWebSocket *socket = qobject_cast<QWebSocket *>(sender());
        bool clientIsController = (_controllerSocket == socket);
        bool clientIsListener = (_listenerSockets.contains(socket));
        void (CoordinatorProcess::*commandHandler)(const XrfApiMessage &, XrfApiMessage *) = commandMap[cmd].commandHandler;
        if (clientIsController && commandMap[cmd].acceptedClientTypeFlags & CLIENT_TYPE_CONTROLLER) {
            (this->*commandHandler)(apiMessage, &response);
        } else if (clientIsListener && commandMap[cmd].acceptedClientTypeFlags & CLIENT_TYPE_LISTENER) {
            (this->*commandHandler)(apiMessage, &response);
        } else if (!clientIsController && !clientIsListener && commandMap[cmd].acceptedClientTypeFlags == allowUnknown) {
            (this->*commandHandler)(apiMessage, &response);
        }
        if (socket) {
            socket->sendTextMessage(response.toJson());
        }
    }
}

void CoordinatorProcess::onXrfApiBinaryMessageReceived(const QByteArray &message)
{
    QString messageString = QString::fromUtf8(message);
    onXrfApiTextMessageReceived(messageString);
}

void CoordinatorProcess::onXrfApiSocketDisconnected()
{
    QWebSocket *socket = qobject_cast<QWebSocket *>(sender());
    if (socket) {
        if (_controllerSocket == socket) {
            _controllerSocket = nullptr;
            qInfo() << "Controller client disconnected from:" << socket->peerAddress().toString();
        }
        if (_listenerSockets.removeAll(socket) > 0)
            qInfo() << "Listener client disconnected from:" << socket->peerAddress().toString();
        if (_unknownClientSockets.removeAll(socket) > 0)
            qInfo() << "Unknown client disconnected from:" << socket->peerAddress().toString();
        socket->deleteLater();
    }
}

QJsonArray CoordinatorProcess::loadPasswordFile()
{
    QFile passwordFile(_passwordFilePath);
    if (!passwordFile.open(QIODevice::ReadOnly | QIODevice::Text)) {
        qWarning() << "Failed to open password file.";
        return QJsonArray();
    }
    QByteArray fileData = passwordFile.readAll();
    passwordFile.close();
    QJsonDocument jsonDoc = QJsonDocument::fromJson(fileData);
    if (!jsonDoc.isArray()) {
        qWarning() << "Invalid password file format.";
        return QJsonArray();
    }
    QJsonArray userInfoArray = jsonDoc.array();
    return userInfoArray;
}

void CoordinatorProcess::onNewXrfApiIncomingConnection() 
{
    QWebSocket *newSocket = _xrfApiServer->nextPendingConnection();
    connect(newSocket, &QWebSocket::textMessageReceived, this, &CoordinatorProcess::onXrfApiTextMessageReceived);
    connect(newSocket, &QWebSocket::binaryMessageReceived, this, &CoordinatorProcess::onXrfApiBinaryMessageReceived);
    connect(newSocket, &QWebSocket::disconnected, this, &CoordinatorProcess::onXrfApiSocketDisconnected);

    // Add the new socket to the unknown client list for now
    _unknownClientSockets.append(newSocket);
}
