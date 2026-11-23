#include "capture.h"
#include "database.h"
#include "logindialog.h"
#include "mainwindow.h"
#include "testrunner.h"

#include <QApplication>
#include <QFile>
#include <QMessageBox>
#include <QStyleFactory>

namespace {

QString argumentValue(const QStringList &args, const QString &key)
{
    const int index = args.indexOf(key);
    if (index >= 0 && index + 1 < args.size())
        return args.at(index + 1);
    return QString();
}

} // namespace

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);
    app.setApplicationName(QStringLiteral("医院诊疗信息管理系统"));
    app.setOrganizationName(QStringLiteral("东莞理工学院"));
    app.setStyle(QStyleFactory::create(QStringLiteral("Fusion")));

    QFile styleFile(QStringLiteral(":/style.qss"));
    if (styleFile.open(QIODevice::ReadOnly))
        app.setStyleSheet(QString::fromUtf8(styleFile.readAll()));

    const QStringList args = QApplication::arguments();
    QString dbPath = argumentValue(args, QStringLiteral("--db"));
    if (dbPath.isEmpty())
        dbPath = QCoreApplication::applicationDirPath() + QStringLiteral("/hospital.db");

    const QString selftestPath = argumentValue(args, QStringLiteral("--selftest"));
    const QString captureDir = argumentValue(args, QStringLiteral("--capture"));

    QString error;
    if (!Database::instance().open(dbPath, &error)) {
        if (!captureDir.isEmpty()) {
            // 截图模式下由 capture 模块统一生成异常提示截图
            QMessageBox::critical(nullptr, QStringLiteral("数据库连接失败"), error);
            return 1;
        }
        QMessageBox critical(QMessageBox::Critical, QStringLiteral("数据库连接失败"), error,
                             QMessageBox::Ok);
        critical.exec();
        return 1;
    }

    if (!selftestPath.isEmpty())
        return runSelfTest(selftestPath);

    if (!captureDir.isEmpty())
        return runCapture(captureDir);

    LoginDialog login;
    if (login.exec() != QDialog::Accepted)
        return 0;

    MainWindow window(login.currentUserId(), login.currentUserName());
    window.show();
    return app.exec();
}
