#include "resultmanagerprocess.h"

ResultManagerProcess::ResultManagerProcess(int &argc, char **argv, const QString &processName, int listenPort)
    : XrfMiddlewareProcess(argc, argv, processName, listenPort)
{
}

void ResultManagerProcess::processMessage(const XrfMiddlewareMessage &message, const QString &senderName)
{
    // Handle incoming result messages here.

    XrfMiddlewareProcess::processMessage(message, senderName);
}
