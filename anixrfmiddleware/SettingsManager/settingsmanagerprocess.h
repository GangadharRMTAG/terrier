#ifndef SETTINGSMANAGERPROCESS_H
#define SETTINGSMANAGERPROCESS_H

#include <QJsonObject>
#include <QString>
#include "../Common/xrfmiddlewaremessage.h"
#include "../Common/xrfmiddlewareprocess.h"

#define SETTINGS_MANAGER_PORT    8862

class SettingsManagerProcess : public XrfMiddlewareProcess
{
    Q_OBJECT

public:
    SettingsManagerProcess(int &argc, char **argv, const QString &processName, int listenPort);
    QString currentUserId() const;
    int currentUserType() const;
    QJsonObject currentUserSettings() const;
    virtual void processMessage(const XrfMiddlewareMessage &message, const QString &senderName);

private:
    void handleLoginUser(const XrfMiddlewareMessage &message);
    bool loadUserSettings(QJsonObject *settings, QString *errorString) const;

    QString _currentUserId;
    int _currentUserType = -1;
    QJsonObject _currentUserSettings;
};

#endif // SETTINGSMANAGERPROCESS_H
