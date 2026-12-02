#include <QCoreApplication>
#include "settingsmanagerprocess.h"

int main(int argc, char *argv[])
{
    SettingsManagerProcess app(argc, argv, "SettingsManager", SETTINGS_MANAGER_PORT);

    return app.exec();
}
