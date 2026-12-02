#include "xrfmiddlewaremessage.h"
#include <QDebug>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonParseError>
#include <cmath>
#include <limits>

XrfMiddlewareMessage::XrfMiddlewareMessage(QObject *parent)
    : QObject(parent),
    _params(QJsonObject())
{
}

QString XrfMiddlewareMessage::command() const
{
    return _command;
}

void XrfMiddlewareMessage::setCommand(const QString &command)
{
    if (_command == command)
        return;

    _command = command;
    emit commandChanged();
}

int XrfMiddlewareMessage::id() const
{
    return _id;
}

void XrfMiddlewareMessage::setId(int id)
{
    if (_id == id)
        return;

    _id = id;
    emit idChanged();
}

XrfOffsetDateTime XrfMiddlewareMessage::timestamp() const
{
    return _timestamp;
}

void XrfMiddlewareMessage::setTimestamp(const XrfOffsetDateTime &timestamp)
{
    if (_timestamp == timestamp)
        return;

    _timestamp = timestamp;
    emit timestampChanged();
}

bool XrfMiddlewareMessage::fromJsonObject(const QJsonObject &jsonObj)
{
    const QJsonValue commandValue = jsonObj.value(QStringLiteral("command"));
    const QJsonValue idValue = jsonObj.value(QStringLiteral("id"));
    const QJsonValue timestampValue = jsonObj.value(QStringLiteral("timestamp"));
    const QJsonObject paramsValue = jsonObj.value(QStringLiteral("params")).toObject();
    if (!commandValue.isString() || !idValue.isDouble() || !timestampValue.isString()) {
        qWarning() << "XrfMiddlewareMessage requires a string command, integer id and string timestamp.";
        return false;
    }

    const double id = idValue.toDouble();
    if (!std::isfinite(id) || std::trunc(id) != id
        || id < std::numeric_limits<int>::min() || id > std::numeric_limits<int>::max()) {
        qWarning() << "XrfMiddlewareMessage id must be an integer within the int range.";
        return false;
    }

    const XrfOffsetDateTime timestamp = XrfOffsetDateTime::fromString(timestampValue.toString());
    if (!timestamp.isValid()) {
        qWarning() << "XrfMiddlewareMessage timestamp must be a valid ISO date/time.";
        return false;
    }

    setCommand(commandValue.toString());
    setId(static_cast<int>(id));
    setTimestamp(timestamp);
    setParams(paramsValue);
    return true;
}

bool XrfMiddlewareMessage::fromJson(const QString &json)
{
    QJsonParseError error;
    const QJsonDocument document = QJsonDocument::fromJson(json.toUtf8(), &error);
    if (error.error != QJsonParseError::NoError) {
        qWarning() << "Failed to parse XrfMiddlewareMessage:" << error.errorString();
        return false;
    }
    if (!document.isObject()) {
        qWarning() << "XrfMiddlewareMessage must be a JSON object.";
        return false;
    }

    const QJsonObject object = document.object();
    return fromJsonObject(object);
}

QJsonObject XrfMiddlewareMessage::toJsonObject() const
{
    return QJsonObject{
        {QStringLiteral("command"), _command},
        {QStringLiteral("id"), _id},
        {QStringLiteral("timestamp"), _timestamp.toString(Qt::ISODateWithMs)},
        {QStringLiteral("params"), _params}
    };
}

QString XrfMiddlewareMessage::toJson() const
{
    return QString::fromUtf8(QJsonDocument(toJsonObject()).toJson(QJsonDocument::Compact));
}

QJsonObject XrfMiddlewareMessage::params() const
{
    return _params;
}

void XrfMiddlewareMessage::setParams(const QJsonObject &params)
{
    if (_params == params)
        return;

    _params = params;
    emit paramsChanged();
}
