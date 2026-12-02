#include <QDebug>

#include <unistd.h>

#include "powerclientcli.h"
#include "inputworker.h"


PowerClientCli::PowerClientCli(QObject *parent, bool isEssentialClientSupportingSuspend)
    : QObject{parent}
{
    InputWorker *inputWorker = new InputWorker();
    inputWorker->moveToThread(&inputThread);
    connect(&inputThread, &QThread::started, inputWorker, &InputWorker::process);
    connect(inputWorker, &InputWorker::getChar, this, &PowerClientCli::onKeyPressed);
    connect(inputWorker, &InputWorker::quitThreadRequest, this, &PowerClientCli::onQuitInputThread);
    inputThread.start();

    // Construct the identity string of this power client
    QString identity = QString("power-client-cli-%1").arg(getpid()); // Append PID to differentiate among multiple CLI clients for testing purposes

    // Create the power client and connect signals
    powerClient = new PowerClient(QUrl("ws://127.0.0.1:5000"), identity, this, isEssentialClientSupportingSuspend);

    // Connect the signals
    connect(powerClient, &PowerClient::connectedToPowerManager, this, &PowerClientCli::onConnectedToPowerManager);
    connect(powerClient, &PowerClient::disconnectedFromPowerManager, this, &PowerClientCli::onDisconnectedFromPowerManager);
    connect(powerClient, &PowerClient::prepareForSuspend, this, &PowerClientCli::onPrepareForSuspend);
    connect(powerClient, &PowerClient::resumeFromSuspend, this, &PowerClientCli::onResumeFromSuspend);
    connect(powerClient, &PowerClient::userSuspendFailed, this, &PowerClientCli::onUserSuspendFailed);

    qInfo() << "'q' - quitApplication()";
    qInfo() << "'c' - connectToPowerManager()";
    qInfo() << "'d' - disconnectFromPowerManager()";
    qInfo() << "'w' - takeWakelock()";
    qInfo() << "'r' - releaseWakelock()";
    qInfo() << "'a' - indicateActivity()";
    qInfo() << "'u' - attemptUserSuspend()";
    qInfo() << "'p' - indicatePrepared()";
    qInfo() << "'t' - setSuspendAfterIdleTime(60)";
    qInfo() << "'T' - setSuspendAfterIdleTime(300)";
    qInfo() << "'+' - setAlwaysOn(true)";
    qInfo() << "'-' - setAlwaysOn(false)";
}

void PowerClientCli::onKeyPressed(char key)
{
    if (key > 31)
        qDebug() << "PowerClientCli::onKeyPressed" << key;
    else
        qDebug() << "PowerClientCli::onKeyPressed" << (int)key;

    switch (key) {
    case 'c':
        qDebug() << "PowerClientCli::onKeyPressed() - Calling connectToPowerManager()";
        powerClient->connectToPowerManager();
        break;
    case 'd':
        qDebug() << "PowerClientCli::onKeyPressed() - Calling disconnectFromPowerManager()";
        powerClient->disconnectFromPowerManager();
        break;
    case 'w':
        qDebug() << "PowerClientCli::onKeyPressed() - Calling takeWakelock()";
        powerClient->takeWakelock();
        break;
    case 'r':
        qDebug() << "PowerClientCli::onKeyPressed() - Calling releaseWakelock()";
        powerClient->releaseWakelock();
        break;
    case 'a':
        qDebug() << "PowerClientCli::onKeyPressed() - Calling indicateActivity()";
        powerClient->indicateActivity();
        break;
    case 'u':
        qDebug() << "PowerClientCli::onKeyPressed() - Calling attemptUserSuspend()";
        powerClient->attemptUserSuspend();
        break;
    case 'p':
        qDebug() << "PowerClientCli::onKeyPressed() - Calling indicatePrepared()";
        powerClient->indicatePrepared();
        break;
    case 't':
        qDebug() << "PowerClientCli::onKeyPressed() - Calling setSuspendAfterIdleTime(60)";
        powerClient->setSuspendAfterIdleTime(60);
        break;
    case 'T':
        qDebug() << "PowerClientCli::onKeyPressed() - Calling setSuspendAfterIdleTime(300)";
        powerClient->setSuspendAfterIdleTime(300);
        break;
    case '+':
        qDebug() << "PowerClientCli::onKeyPressed() - Calling setAlwaysOn(true)";
        powerClient->setAlwaysOn(true);
        break;
    case '-':
        qDebug() << "PowerClientCli::onKeyPressed() - Calling setAlwaysOn(false)";
        powerClient->setAlwaysOn(false);
        break;
    }
}

void PowerClientCli::onQuitInputThread()
{
    qDebug() << "PowerClientCli::onQuitInputThread()";
    inputThread.quit();
    inputThread.requestInterruption();
    inputThread.wait();
    emit quitApplication();
}

void PowerClientCli::onConnectedToPowerManager()
{
    qDebug() << "PowerClientCli::onConnectedToPowerManager()";
}

void PowerClientCli::onDisconnectedFromPowerManager()
{
    qDebug() << "PowerClientCli::onDisconnectedFromPowerManager()";
}

void PowerClientCli::onPrepareForSuspend(quint16 remainingTime)
{
    qDebug() << "PowerClientCli::onPrepareForSuspend(" << remainingTime << ")";

    // When this signal is received, the client should do what it needs to do before a suspend (de-initialize
    // hardware, unmount network drives, etc...) Once everything is prepared, a well-behaved client will send
    // call indicatePrepared() instead of just waiting for the suspend timer to run out.
    qDebug() << "PowerClientCli::onPrepareForSuspend() - Simulating saving data and de-initializing hardware...";
}

void PowerClientCli::onResumeFromSuspend()
{
    qDebug() << "PowerClientCli::onResumeFromSuspend()";

    // When this signal is received, the client should do what it needs to do after resuming from a suspend
    // (check the wake reason, re-initialize hardware, re-establish network drives, etc...)

    qDebug() << "PowerClientCli::onResumeFromSuspend() - Simulating re-initializing hardware...";
}

void PowerClientCli::onUserSuspendFailed(bool isClientWakelockHeld, bool isInternalWakelockHeld)
{
    qDebug() << "PowerClientCli::onUserSuspendFailed - isClientWakelockHeld:" << isClientWakelockHeld << "isInternalWakelockHeld:" << isInternalWakelockHeld;
}
