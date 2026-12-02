#include "resultmanagerprocess.h"

int main(int argc, char *argv[])
{
    ResultManagerProcess app(argc, argv, "ResultManager", RESULT_MANAGER_PORT);

    return app.exec();
}
