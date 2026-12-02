#include "xrfapimessage.h"
#include <QMetaEnum>

XrfApiMessage::XrfCommandType XrfApiMessage::commandType() const
{
    static QMetaEnum metaEnum = QMetaEnum::fromType<XrfCommandType>();
    return static_cast<XrfCommandType>(metaEnum.keyToValue(_command.toUtf8().constData()));
}

void XrfApiMessage::setCommandType(XrfCommandType command)
{
    static QMetaEnum metaEnum = QMetaEnum::fromType<XrfCommandType>();
    QString commandString = metaEnum.valueToKey(command);
    _command = commandString;
}

QString XrfApiMessage::errorString() const
{
    return _errorString;
}

void XrfApiMessage::setErrorString(const QString &errorString)
{
    _errorString = errorString;
}

XrfApiMessage::XrfApiMessage(QObject *parent)
    : XrfMiddlewareMessage(parent)
{
    _errorString.clear();
}

bool XrfApiMessage::fromJsonObject(const QJsonObject &jsonObj)
{
    if (!XrfMiddlewareMessage::fromJsonObject(jsonObj))
        return false;
    if (jsonObj.contains(QStringLiteral("errorString")) && jsonObj.value(QStringLiteral("errorString")).isString()) {
        _errorString = jsonObj.value(QStringLiteral("errorString")).toString();
    }
    return true;
}

QJsonObject XrfApiMessage::toJsonObject() const
{
    QJsonObject object = XrfMiddlewareMessage::toJsonObject();
    object.insert(QStringLiteral("errorString"), _errorString);
    return object;
}
