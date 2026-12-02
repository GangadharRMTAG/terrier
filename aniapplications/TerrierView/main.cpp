#include <QGuiApplication>
#include <QQmlApplicationEngine>
#include <QQmlContext>
#include <QCommandLineParser>
#include "pipeline_controller.h"

int main(int argc, char *argv[])
{
    // Add this before QGuiApplication to completely disable the buggy disk cache
    QCoreApplication::setAttribute(Qt::AA_DisableShaderDiskCache);

    QGuiApplication app(argc, argv);

    // Set up standard argument parsing
    QCommandLineParser parser;
    parser.setApplicationDescription("TI AM62x Video Stream Capture Application");
    parser.addHelpOption();

    // Add a custom option for the format argument (e.g. --format bggr)
    QCommandLineOption formatOption(QStringList() << "f" << "format",
                                    "Specify the camera bayer input format (e.g., bggr, rggb).", "format", "bggr");
    parser.addOption(formatOption);
    parser.process(app);

    QString bayerFormat = parser.value(formatOption);

    qInfo() << "bayerFormat = " << bayerFormat;

    // Pass the parsed string config down into the controller constructor allocation
    PipelineController controller(bayerFormat);

    QQmlApplicationEngine engine;

    engine.rootContext()->setContextProperty("pipelineCtrl", &controller);

    const QUrl url(QStringLiteral("qrc:/main.qml"));

    QObject::connect(&engine, &QQmlApplicationEngine::objectCreated,
                     &app, [url](QObject *obj, const QUrl &objUrl) {
        if (!obj && url == objUrl)
            QCoreApplication::exit(-1);
    }, Qt::QueuedConnection);

    engine.load(url);

    return app.exec();
}
