#ifndef XRFAPIMESSAGE_H
#define XRFAPIMESSAGE_H

#include "xrfmiddlewaremessage.h"

class COMMON_EXPORT XrfApiMessage : public XrfMiddlewareMessage
{
    Q_OBJECT
    Q_PROPERTY(QString errorString READ errorString WRITE setErrorString)

public:
    enum XrfCommandType {
        None = 0,
        ClientHandshake = 1,
        CoordinatorCommandsStart = 300,
        Login = 301,
        ENDCOMMAND                                  // This must always be the last command type in the enum
    };
    Q_ENUM(XrfCommandType)
    
    XrfCommandType commandType() const;
    void setCommandType(XrfCommandType command);
    QString errorString() const;
    void setErrorString(const QString &errorString);

    explicit XrfApiMessage(QObject *parent = nullptr);
    virtual bool fromJsonObject(const QJsonObject &jsonObj) override;
    virtual QJsonObject toJsonObject() const override;
    
protected:
    QString _errorString;
};

#endif // XRFAPIMESSAGE_H
