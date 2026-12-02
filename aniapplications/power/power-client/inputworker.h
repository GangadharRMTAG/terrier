#ifndef INPUTWORKER_H
#define INPUTWORKER_H

#include <QObject>
#include <QThread>
#include <QTextStream>
#include <termios.h>
#include <unistd.h>

class InputWorker : public QObject
{
    Q_OBJECT
public:
    explicit InputWorker() {}

signals:
    void getChar(char key);
    void quitThreadRequest();

public slots:
    void process() {
        struct termios oldtermios;
        tcgetattr(STDIN_FILENO, &oldtermios);

        struct termios newtermios;
        tcgetattr(STDIN_FILENO, &newtermios);
        newtermios.c_lflag &= ~(ICANON | ECHO);
        tcsetattr(STDIN_FILENO, TCSANOW, &newtermios);

        for (;;) {
            char c = getchar();
            emit getChar(c);
            if (c == 'q')
                break;
        }

        tcsetattr(STDIN_FILENO, TCSANOW, &oldtermios);
        emit quitThreadRequest();
    }
};

#endif // INPUTWORKER_H
