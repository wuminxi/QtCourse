#include "chatclient.h"
#include <QApplication>

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);
    ChatClient w;
    w.show();
    return app.exec();
}
