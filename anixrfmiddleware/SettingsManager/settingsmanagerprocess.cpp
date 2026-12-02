#include "settingsmanagerprocess.h"

#include <QDebug>
#include <QFile>
#include <QJsonDocument>
#include <QJsonParseError>

SettingsManagerProcess::SettingsManagerProcess(int &argc, char **argv,const QString &processName, int listenPort)
    : XrfMiddlewareProcess(argc, argv, processName, listenPort)
{
}

QString SettingsManagerProcess::currentUserId() const
{
    return _currentUserId;
}

int SettingsManagerProcess::currentUserType() const
{
    return _currentUserType;
}

QJsonObject SettingsManagerProcess::currentUserSettings() const
{
    return _currentUserSettings;
}

void SettingsManagerProcess::processMessage(const XrfMiddlewareMessage &message,const QString &senderName)
{
    if (message.command() == QStringLiteral("Login")) {
        handleLoginUser(message);
        return;
    }

    XrfMiddlewareProcess::processMessage(message, senderName);
}

void SettingsManagerProcess::handleLoginUser(const XrfMiddlewareMessage &message)
{
    // Authentication is outside SettingsManager.
    const QJsonObject params = message.params();
    const QJsonValue userIdValue = params.value(QStringLiteral("userId"));
    const QJsonValue userTypeValue = params.value(QStringLiteral("userType"));

    if (!userIdValue.isString() || userIdValue.toString().trimmed().isEmpty()) {
        qWarning() << "SettingsManager received a Login command without a valid userId.";
        return;
    }

    const int userType = userTypeValue.toInt(-1);
    if (userType < 0) {
        qWarning() << "SettingsManager received a Login command without a valid userType.";
        return;
    }

    const QString userId = userIdValue.toString();
    QJsonObject userSettings;
    QString errorString;
    if (!loadUserSettings(&userSettings, &errorString)) {
        qWarning() << errorString;
        return;
    }

    _currentUserId = userId;
    _currentUserType = userType;
    _currentUserSettings = userSettings;

    qInfo() << "SettingsManager selected user" << _currentUserId
            << "with user type" << _currentUserType;
}

bool SettingsManagerProcess::loadUserSettings(QJsonObject *settings, QString *errorString) const
{
    QFile settingsFile(QStringLiteral(":/settings/global/factory.json"));
    if (!settingsFile.open(QIODevice::ReadOnly)) {
        *errorString = QStringLiteral("Unable to open the factory settings.");
        return false;
    }

    QJsonParseError parseError;
    const QJsonDocument document = QJsonDocument::fromJson(settingsFile.readAll(), &parseError);
    if (parseError.error != QJsonParseError::NoError || !document.isObject()) {
        *errorString = QStringLiteral("The factory settings are not valid JSON.");
        return false;
    }

    *settings = document.object();
    errorString->clear();
    return true;
}
