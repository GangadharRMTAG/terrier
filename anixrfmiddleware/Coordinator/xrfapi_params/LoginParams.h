#pragma once

#include <QObject>
#include <QString>

class LoginParams : public QObject
{
    Q_OBJECT
    Q_PROPERTY(QString userId READ userId WRITE setUserId NOTIFY userIdChanged)
    Q_PROPERTY(QString password READ password WRITE setPassword NOTIFY passwordChanged)

public:
    explicit LoginParams(QObject *parent = nullptr);

    QString userId() const;
    void setUserId(const QString &userId);

    QString password() const;
    void setPassword(const QString &password);

    bool fromJsonObject(const QJsonObject &jsonObject);
    bool fromJson(const QString &json);
    QJsonObject toJsonObject() const;
    QString toJson() const;

signals:
    void userIdChanged();
    void passwordChanged();

private:
    QString m_userId;
    QString m_password;
};
