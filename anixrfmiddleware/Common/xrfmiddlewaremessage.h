#ifndef XRFMIDDLEWAREMESSAGE_H
#define XRFMIDDLEWAREMESSAGE_H

#include "Common_global.h"
#include <QObject>
#include <QString>
#include <QJsonObject>
#include "xrfoffsetdatetime.h"

class COMMON_EXPORT XrfMiddlewareMessage : public QObject
{
    Q_OBJECT
    Q_PROPERTY(QString command READ command WRITE setCommand NOTIFY commandChanged)
    Q_PROPERTY(int id READ id WRITE setId NOTIFY idChanged)
    Q_PROPERTY(XrfOffsetDateTime timestamp READ timestamp WRITE setTimestamp NOTIFY timestampChanged)

public:
    explicit XrfMiddlewareMessage(QObject *parent = nullptr);

    QString command() const;
    void setCommand(const QString &command);
    int id() const;
    void setId(int id);
    XrfOffsetDateTime timestamp() const;
    void setTimestamp(const XrfOffsetDateTime &timestamp);
    QJsonObject params() const;
    void setParams(const QJsonObject &params);

    virtual bool fromJsonObject(const QJsonObject &jsonObj);
    virtual QJsonObject toJsonObject() const;
    // Requires all three properties with valid types; failure leaves the object unchanged.
    virtual bool fromJson(const QString &json);
    // Timestamps are serialized as Qt::ISODateWithMs strings.
    virtual QString toJson() const;

signals:
    void commandChanged();
    void idChanged();
    void timestampChanged();
    void paramsChanged();

protected:
    QString _command;
    int _id = 0;
    XrfOffsetDateTime _timestamp;
    QJsonObject _params;
};

#endif // XRFMIDDLEWAREMESSAGE_H
