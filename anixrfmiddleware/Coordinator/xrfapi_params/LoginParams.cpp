#include "LoginParams.h"

#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonParseError>
#include <QJsonValue>

LoginParams::LoginParams(QObject *parent)
    : QObject(parent)
{
}

QString LoginParams::userId() const
{
    return m_userId;
}

void LoginParams::setUserId(const QString &userId)
{
    if (m_userId == userId)
        return;

    m_userId = userId;
    emit userIdChanged();
}

QString LoginParams::password() const
{
    return m_password;
}

void LoginParams::setPassword(const QString &password)
{
    if (m_password == password)
        return;

    m_password = password;
    emit passwordChanged();
}

bool LoginParams::fromJsonObject(const QJsonObject &jsonObject)
{
    const QJsonValue userIdValue = jsonObject.value(QStringLiteral("userId"));
    const QJsonValue passwordValue = jsonObject.value(QStringLiteral("password"));
    if (!userIdValue.isString() || !passwordValue.isString())
        return false;

    setUserId(userIdValue.toString());
    setPassword(passwordValue.toString());
    return true;
}

bool LoginParams::fromJson(const QString &json)
{
    QJsonParseError parseError;
    const QJsonDocument document = QJsonDocument::fromJson(json.toUtf8(), &parseError);
    if (parseError.error != QJsonParseError::NoError || !document.isObject())
        return false;

    const QJsonObject object = document.object();
    return fromJsonObject(object);
}

QJsonObject LoginParams::toJsonObject() const
{
    QJsonObject object;
    object.insert(QStringLiteral("userId"), m_userId);
    object.insert(QStringLiteral("password"), m_password);
    return object;
}

QString LoginParams::toJson() const
{
    QJsonObject object = toJsonObject();
    return QString::fromUtf8(QJsonDocument(object).toJson(QJsonDocument::Compact));
}
