#include "chatclient.h"
#include <QApplication>
#include <QCoreApplication>
#include <QStringList>

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);
    ChatClient w;
    w.show();

    // 演示/调试入口：ChatClient --name Alice --port 6666 启动后自动连接
    const QStringList args = QCoreApplication::arguments();
    QString name;
    quint16 port = 6666;
    for (int i = 0; i + 1 < args.size(); ++i) {
        if (args.at(i) == "--name")
            name = args.at(i + 1);
        else if (args.at(i) == "--port")
            port = static_cast<quint16>(args.at(i + 1).toUInt());
    }
    if (!name.isEmpty())
        w.autoConnect(name, port);

    return app.exec();
}
