#include <QGuiApplication>
#include <QQmlApplicationEngine>
#include <QQmlContext>

#include "bluetoothmanager.h"

int main(int argc, char *argv[])
{
    QCoreApplication::setAttribute(Qt::AA_DisableShaderDiskCache);
    
    // Force standard platform optimization setups suited for embedded Linux frameworks (e.g., eglfs / wayland)
    QGuiApplication app(argc, argv);

    app.setApplicationName("Embedded Bluetooth Console");
    app.setOrganizationName("EmbeddedBlueprint");

    // Instantiating the master core communication service
    BluetoothManager btManager;

    QQmlApplicationEngine engine;

    // Expose the instantiated C++ framework instance safely inside your QML rendering environment
    engine.rootContext()->setContextProperty("btManager", &btManager);

    const QUrl url(QStringLiteral("qrc:/EmbeddedBluetooth/src/Main.qml"));
    QObject::connect(&engine, &QQmlApplicationEngine::objectCreated,
                     &app, [url](QObject *obj, const QUrl &objUrl) {
        if (!obj && url == objUrl)
            QCoreApplication::exit(-1);
    }, Qt::QueuedConnection);
    
    engine.load(url);

    qInfo() << "When using a printer, be sure it is in ZPL mode by running the following commands:";
    qInfo() << "echo '! U1 setvar \"device.languages\" \"zpl\"' > /dev/rfcomm0";
    qInfo() << "echo '! U1 do \"device.reset\" \"\"' > /dev/rfcomm0";
    qInfo() << "If things get messed up, you can do a:";
    qInfo() << "sudo rfcomm release all";
    qInfo() << "If the GUI looks garbled, run with: QT_QUICK_BACKEND=software EmbeddedBluetoothConsole";

    return app.exec();
}
