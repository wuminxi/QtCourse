#include "server.h"
#include <QApplication>
#include <QCoreApplication>
#include <QStringList>

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);
    Server w;
    w.show();

    // 调试入口：ChatServer --port 6666 启动后自动监听指定端口
    const QStringList args = QCoreApplication::arguments();
    int idx = args.indexOf(QStringLiteral("--port"));
    if (idx >= 0 && idx + 1 < args.size()) {
        bool ok = false;
        quint16 port = static_cast<quint16>(args.at(idx + 1).toUInt(&ok));
        if (ok && port != 0)
            w.startServer(port);
    }

    return app.exec();
}
