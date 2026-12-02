#ifndef RESULTMANAGERPROCESS_H
#define RESULTMANAGERPROCESS_H

#include "../Common/xrfmiddlewareprocess.h"

class ResultManagerProcess : public XrfMiddlewareProcess
{
    Q_OBJECT

public:
    ResultManagerProcess(int &argc, char **argv, const QString &processName, int listenPort);
    virtual void processMessage(const XrfMiddlewareMessage &message, const QString &senderName);
};

#endif // RESULTMANAGERPROCESS_H
