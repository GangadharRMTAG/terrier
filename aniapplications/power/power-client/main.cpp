#include <QCoreApplication>
#include <QCommandLineParser>
#include <QCommandLineOption>

#include "powerclientcli.h"

int main(int argc, char *argv[])
{
    QCoreApplication a(argc, argv);
    a.setApplicationName("power-client");
    a.setApplicationVersion("1.0");

    QCommandLineParser parser;
    parser.setApplicationDescription("Command line program to test and interact with the power-manager.");
    parser.addHelpOption();
    parser.addVersionOption();
    QCommandLineOption essentialOption("e", "Mark this client 'essential and supports suspend' when connecting to power-manager.");
    parser.addOption(essentialOption);
    parser.process(a);

    bool isEssentialClientSupportingSuspend = parser.isSet(essentialOption);

    PowerClientCli powerClientCli(nullptr, isEssentialClientSupportingSuspend);
    QObject::connect(&powerClientCli, &PowerClientCli::quitApplication, &a, &QCoreApplication::quit);

    return a.exec();
}
