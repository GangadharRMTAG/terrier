#include "xrfdaemonprocess.h"

XrfDaemonProcess::XrfDaemonProcess(int &argc, char **argv, const QString &processName, int listenPort)
    : XrfMiddlewareProcess(argc, argv, processName, listenPort)
{
    // Do any additional initialization for the daemon process here
}

void XrfDaemonProcess::processMessage(const XrfMiddlewareMessage &message, const QString &senderName)
{
    // Handle incoming messages for the daemon process here
    // Look at message->command() or message->id() to determine which message type it is
    // Example:
    if (message.command() == "ArmTrigger") {
        // Handle the ArmTrigger command here
    }

    // Echo back the received message for now
    _sockets[senderName]->sendTextMessage(message.toJson());
}
