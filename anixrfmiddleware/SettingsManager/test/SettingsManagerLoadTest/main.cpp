#include <QFile>
#include <QTimer>
#include <QWebSocket>

#include "../../settingsmanagerprocess.h"

int main(int argc, char *argv[])
{
    constexpr int testPort = 18862;
    SettingsManagerProcess process(argc, argv, QStringLiteral("SettingsManagerLoadTest"), testPort);
    QWebSocket client;

    QObject::connect(&client, &QWebSocket::connected, &process, [&process, &client]() {
        QFile loginMessageFile(QStringLiteral(":/messages/Login.json"));
        if (!loginMessageFile.open(QIODevice::ReadOnly)) {
            process.exit(1);
            return;
        }

        client.sendTextMessage(QString::fromUtf8(loginMessageFile.readAll()));

        QTimer::singleShot(100, &process, [&process]() {
            if (process.currentUserId() != QStringLiteral("Factory")) {
                process.exit(2);
                return;
            }
            if (process.currentUserType() != 0) {
                process.exit(3);
                return;
            }
            const QJsonObject globalSettings = process.currentUserSettings()
                                                       .value(QStringLiteral("global"))
                                                       .toObject();
            if (globalSettings.value(QStringLiteral("methodId")).toString()
                != QStringLiteral("geoChem")) {
                process.exit(4);
                return;
            }

            process.exit(0);
        });
    });

    QObject::connect(&client, &QWebSocket::errorOccurred, &process,
                     [&process](QAbstractSocket::SocketError) {
                         process.exit(5);
                     });

    QTimer::singleShot(5000, &process, [&process]() {
        process.exit(6);
    });

    client.open(QUrl(QStringLiteral("ws://127.0.0.1:%1").arg(testPort)));

    return process.exec();
}
