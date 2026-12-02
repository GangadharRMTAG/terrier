/**
 * @file      main.cpp
 * @brief     Application entry point; configures the platform and loads the Terrier QML module.
 * @author    Gangadhar Thalange
 * @copyright Copyright (c) 2026 Wabtec Corporation. All rights reserved.
 */

#include <QApplication>
#include <QQmlApplicationEngine>

/**
 * @brief Application entry point.
 * @details Sets the EGLFS/evdev environment for the 480x800 rotated display, creates
 * the QApplication and QML engine and loads @c Main from the @c Terrier QML module.
 * The process exits with -1 if the root QML object cannot be created.
 * @param argc Argument count.
 * @param argv Argument vector.
 * @return Application exit code.
 */
int main(int argc, char *argv[])
{
    qputenv("FB_MULTI_BUFFER", QByteArray("4"));
    qputenv("QT_QPA_EVDEV_TOUCHSCREEN_PARAMETERS", QByteArray("rotate=90"));
    qputenv("QT_QPA_EGLFS_PHYSICAL_WIDTH", QByteArray("480"));
    qputenv("QT_QPA_EGLFS_PHYSICAL_HEIGHT", QByteArray("800"));
    qputenv("QT_QPA_EGLFS_FB", QByteArray("/dev/fb1"));
    qputenv("QT_QPA_EGLFS_DEPTH", QByteArray("32"));

#if QT_VERSION < QT_VERSION_CHECK(6, 0, 0)
    QCoreApplication::setAttribute(Qt::AA_EnableHighDpiScaling);
#endif
    QApplication app(argc, argv);

    QQmlApplicationEngine engine;
    QObject::connect(&engine, &QQmlApplicationEngine::objectCreationFailed,
                     &app, []() { QCoreApplication::exit(-1); },
                     Qt::QueuedConnection);
    // AppInterface, Styles and ActionDefinitions are singletons of the
    // Terrier QML module (see qt_add_qml_module in CMakeLists.txt).
    engine.loadFromModule("Terrier", "Main");

    int rval = app.exec();

    qDebug()<<"Terrier Application quitting";
    return rval;

}
