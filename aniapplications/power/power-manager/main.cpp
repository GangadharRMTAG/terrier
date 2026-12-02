#include <QCoreApplication>
#include <QDebug>
#include <unistd.h>

#include "powermanager.h"

int main(int argc, char *argv[])
{
    if (geteuid()) {
        qCritical() << "main() - This program needs to be run as the superuser in order to actually suspend";
        //return -1;
    }

    QCoreApplication a(argc, argv);

    PowerManager powerManager(5000);

    return a.exec();
}
