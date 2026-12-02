#ifndef XRFDAEMONPROCESS_H
#define XRFDAEMONPROCESS_H

#include "../Common/xrfmiddlewareprocess.h"

class XrfDaemonProcess : public XrfMiddlewareProcess
{
    Q_OBJECT

public:
    XrfDaemonProcess(int &argc, char **argv, const QString &processName, int listenPort);
    virtual void processMessage(const XrfMiddlewareMessage &message, const QString &senderName);
    
};

#endif // XRFDAEMONPROCESS_H
