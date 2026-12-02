#include "xrfdaemonprocess.h"

int main(int argc, char *argv[])
{
    XrfDaemonProcess app(argc, argv, "XrfDaemon", XRF_DAEMON_PORT);
    return app.exec();
}
