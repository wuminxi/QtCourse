#include "capture.h"

#include "database.h"
#include "logindialog.h"
#include "mainwindow.h"
#include "patientdialog.h"
#include "patientpage.h"

#include <QApplication>
#include <QDir>
#include <QEventLoop>
#include <QFileInfo>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QModelIndex>
#include <QPixmap>
#include <QSqlTableModel>
#include <QTableView>
#include <QTimer>

namespace {

void settle(int milliseconds)
{
    QEventLoop loop;
    QTimer::singleShot(milliseconds, &loop, &QEventLoop::quit);
    loop.exec();
}

bool saveWidget(QWidget *widget, const QString &path)
{
    QDir().mkpath(QFileInfo(path).absolutePath());
    settle(120);
    return widget->grab().save(path);
}

void saveMessageBox(QMessageBox::Icon icon, const QString &title, const QString &text,
                    const QString &path, QWidget *parent)
{
    QMessageBox box(icon, title, text, QMessageBox::NoButton, parent);
    box.addButton(QStringLiteral("确定"), QMessageBox::AcceptRole);
    box.show();
    settle(250);
    saveWidget(&box, path);
    box.close();
}

} // namespace

int runCapture(const QString &outputDir)
{
    QDir().mkpath(outputDir);

    // 1. 登录界面
    LoginDialog login;
    login.show();
    settle(350);
    saveWidget(&login, outputDir + QStringLiteral("/01_login.png"));
    login.close();

    // 2. 登录失败提示（错误凭据）
    saveMessageBox(QMessageBox::Warning, QStringLiteral("登录失败"),
                   QStringLiteral("用户名或密码错误，请重新输入。\n提示：测试账号 admin / 123456。"),
                   outputDir + QStringLiteral("/02_login_error.png"), nullptr);

    // 3. 数据库连接失败提示
    saveMessageBox(QMessageBox::Critical, QStringLiteral("数据库连接失败"),
                   QStringLiteral("数据库连接失败：unable to open database file\n"
                                  "数据库文件：Z:/not_exists_dir/hospital.db"),
                   outputDir + QStringLiteral("/03_db_error.png"), nullptr);

    MainWindow window(QStringLiteral("U001"), QStringLiteral("系统管理员"));
    window.show();
    settle(400);
    saveWidget(&window, outputDir + QStringLiteral("/04_welcome.png"));

    // 4. 科室管理页
    window.showPage(1);
    settle(250);
    saveWidget(&window, outputDir + QStringLiteral("/05_department.png"));

    // 5. 医生管理页
    window.showPage(2);
    settle(250);
    saveWidget(&window, outputDir + QStringLiteral("/06_doctor.png"));

    // 6. 患者列表
    window.showPage(3);
    settle(250);
    if (window.patientPage()->model()->rowCount() > 0)
        window.patientPage()->view()->selectRow(0);
    settle(150);
    saveWidget(&window, outputDir + QStringLiteral("/07_patient_list.png"));

    // 7. 查询结果（有结果）
    window.patientPage()->searchEdit()->setText(QStringLiteral("陈"));
    window.patientPage()->doSearch();
    settle(250);
    saveWidget(&window, outputDir + QStringLiteral("/08_patient_search.png"));

    // 8. 查询无结果
    window.patientPage()->searchEdit()->setText(QStringLiteral("欧阳不存在"));
    window.patientPage()->doSearch();
    settle(250);
    saveWidget(&window, outputDir + QStringLiteral("/09_patient_empty.png"));
    window.patientPage()->searchEdit()->clear();
    window.patientPage()->clearSearch();
    settle(150);

    // 9. 新增患者对话框
    PatientDialog addDialog(&window);
    addDialog.setWindowTitle(QStringLiteral("新增患者信息"));
    addDialog.setRecord({QStringLiteral("P0011"), QStringLiteral("441900199501021234"),
                         QStringLiteral("冯晓"), QStringLiteral("0"), QStringLiteral("1995/01/02"),
                         QStringLiteral("162.0"), QStringLiteral("53.5"),
                         QStringLiteral("13812345678"), QStringLiteral("31")}, false);
    addDialog.show();
    settle(300);
    saveWidget(&addDialog, outputDir + QStringLiteral("/10_patient_add.png"));
    addDialog.close();

    // 10. 必填校验提示（空姓名）
    PatientDialog invalidDialog(&window);
    invalidDialog.setRecord({QStringLiteral("P0012"), QStringLiteral("441900199501021234"),
                             QStringLiteral(""), QStringLiteral("1"), QStringLiteral("1995/01/02"),
                             QStringLiteral("0.0"), QStringLiteral("0.0"),
                             QStringLiteral("13812345678"), QStringLiteral("31")}, false);
    invalidDialog.setMessage(QStringLiteral("患者姓名不能为空，请补充姓名后再保存。"));
    invalidDialog.show();
    settle(300);
    saveWidget(&invalidDialog, outputDir + QStringLiteral("/11_patient_validate.png"));
    invalidDialog.close();

    // 11. 修改患者对话框
    if (window.patientPage()->model()->rowCount() > 0) {
        const int row = 0;
        QStringList current;
        for (int column = 0; column < 9; ++column)
            current.append(window.patientPage()->model()
                               ->data(window.patientPage()->model()->index(row, column), Qt::EditRole)
                               .toString());
        PatientDialog editDialog(&window);
        editDialog.setRecord(current, true);
        editDialog.setIdEditable(false);
        editDialog.show();
        settle(300);
        saveWidget(&editDialog, outputDir + QStringLiteral("/12_patient_edit.png"));
        editDialog.close();
    }

    // 12. 删除确认
    QMessageBox deleteBox(QMessageBox::Question, QStringLiteral("删除确认"),
                          QStringLiteral("确定删除患者“张伟（P0001）”的记录吗？\n删除后不可恢复。"),
                          QMessageBox::NoButton, &window);
    deleteBox.addButton(QStringLiteral("确定删除"), QMessageBox::AcceptRole);
    deleteBox.addButton(QStringLiteral("取消"), QMessageBox::RejectRole);
    deleteBox.show();
    settle(250);
    saveWidget(&deleteBox, outputDir + QStringLiteral("/13_delete_confirm.png"));
    deleteBox.close();

    window.close();
    return 0;
}
