#include "testrunner.h"

#include "database.h"
#include "patientdialog.h"
#include "patientpage.h"

#include <QDateTime>
#include <QFile>
#include <QLabel>
#include <QLineEdit>
#include <QSqlDatabase>
#include <QSqlError>
#include <QSqlQuery>
#include <QSqlTableModel>
#include <QStringConverter>
#include <QStringList>
#include <QTextStream>

#include <algorithm>

namespace {

struct CaseResult {
    QString name;
    bool passed = false;
    QString detail;
};

QString newPatientId()
{
    return QStringLiteral("PS%1").arg(QDateTime::currentDateTime().toString(QStringLiteral("mmss")));
}

int countInDatabase(const QString &table)
{
    QSqlQuery query(Database::instance().db());
    if (query.exec(QStringLiteral("SELECT COUNT(*) FROM %1").arg(table)) && query.next())
        return query.value(0).toInt();
    return -1;
}

QString patientNameInDatabase(const QString &id)
{
    QSqlQuery query(Database::instance().db());
    query.prepare(QStringLiteral("SELECT NAME FROM Patient WHERE ID = ?"));
    query.addBindValue(id);
    if (query.exec() && query.next())
        return query.value(0).toString();
    return QString();
}

} // namespace

int runSelfTest(const QString &outputPath)
{
    QList<CaseResult> results;
    const auto addCase = [&results](const QString &name, bool passed, const QString &detail) {
        results.append({name, passed, detail});
    };

    auto *page = new PatientPage;
    const int baseline = countInDatabase(QStringLiteral("Patient"));

    // 场景 1：正确凭据可以登录
    {
        QString userId;
        QString fullName;
        const bool ok = Database::instance().verifyUser(QStringLiteral("admin"),
                                                        QStringLiteral("123456"), &userId, &fullName);
        addCase(QStringLiteral("正确用户名 / 密码登录"),
                ok && fullName == QStringLiteral("系统管理员"),
                ok ? QStringLiteral("登录成功，返回用户 %1（%2）").arg(userId, fullName)
                   : QStringLiteral("登录失败"));
    }

    // 场景 2：错误凭据必须被拒绝
    {
        QString userId;
        const bool wrongPassword = Database::instance().verifyUser(QStringLiteral("admin"),
                                                                   QStringLiteral("000000"), &userId);
        const bool wrongUser = Database::instance().verifyUser(QStringLiteral("guest"),
                                                               QStringLiteral("123456"), &userId);
        const bool emptyCredential = Database::instance().verifyUser(QString(), QString(), &userId);
        addCase(QStringLiteral("错误密码 / 不存在用户 / 空凭据"),
                !wrongPassword && !wrongUser && !emptyCredential,
                QStringLiteral("错误密码=%1，未知用户=%2，空凭据=%3（均返回登录失败）")
                    .arg(wrongPassword ? QStringLiteral("通过") : QStringLiteral("拒绝"),
                         wrongUser ? QStringLiteral("通过") : QStringLiteral("拒绝"),
                         emptyCredential ? QStringLiteral("通过") : QStringLiteral("拒绝")));
    }

    // 场景 3：新增记录必须检查必填字段
    {
        PatientDialog dialog;
        QStringList values = {QStringLiteral("PS0001"), QStringLiteral("441900200001011234"),
                              QStringLiteral(""), QStringLiteral("1"), QStringLiteral("2000/01/01"),
                              QStringLiteral("160.0"), QStringLiteral("50.0"), QStringLiteral("13800138000"),
                              QStringLiteral("26")};
        dialog.setRecord(values, false);
        const QString nameError = dialog.validateBeforeSave(false);

        values[2] = QStringLiteral("测试患者");
        values[7] = QStringLiteral("12345");
        dialog.setRecord(values, false);
        const QString phoneError = dialog.validateBeforeSave(false);

        addCase(QStringLiteral("必填字段与格式校验（空姓名 / 非法手机号）"),
                !nameError.isEmpty() && !phoneError.isEmpty(),
                QStringLiteral("空姓名提示：%1（%2）；非法手机号提示：%3")
                    .arg(nameError.isEmpty() ? QStringLiteral("未拦截") : QStringLiteral("已拦截"),
                         nameError,
                         phoneError.isEmpty() ? QStringLiteral("未拦截") : QStringLiteral("已拦截")));
    }

    // 场景 4：重复主键的新增必须失败，且不影响数据库记录数
    {
        const int before = countInDatabase(QStringLiteral("Patient"));
        QString error;
        const QStringList values = {QStringLiteral("P0001"), QStringLiteral("441900199805123412"),
                                    QStringLiteral("张伟"), QStringLiteral("1"),
                                    QStringLiteral("1998/05/12"), QStringLiteral("176.5"),
                                    QStringLiteral("72.0"), QStringLiteral("13800138001"),
                                    QStringLiteral("27")};
        const bool added = page->addPatient(values, &error);
        const int after = countInDatabase(QStringLiteral("Patient"));
        addCase(QStringLiteral("重复主键（编号 P0001）新增"),
                !added && before == after,
                added ? QStringLiteral("重复记录被错误写入") 
                      : QStringLiteral("被拒绝：%1，数据库记录数保持 %2 条").arg(error).arg(after));
    }

    // 场景 5：查询无结果时列表为空并给出提示
    {
        page->searchEdit()->setText(QStringLiteral("不存在的患者XYZ"));
        page->doSearch();
        const int viewRows = page->model()->rowCount();
        const QString label = page->resultLabel()->text();
        addCase(QStringLiteral("查询无结果（关键字：不存在的患者XYZ）"),
                viewRows == 0 && label.contains(QStringLiteral("0 条")),
                QStringLiteral("列表行数=%1，界面提示：%2").arg(viewRows).arg(label));
        page->searchEdit()->clear();
        page->clearSearch();
    }

    // 场景 6：修改后视图刷新，且数据库内容与界面一致
    {
        page->refresh();
        const QModelIndex first = page->model()->index(0, 0);
        const QString id = page->model()->data(first).toString();
        QStringList values;
        for (int column = 0; column < 9; ++column)
            values.append(page->model()->data(page->model()->index(0, column), Qt::EditRole).toString());
        values[2] = QStringLiteral("测试改名");
        const bool updated = page->updatePatient(0, values);
        page->refresh();
        const QString dbName = patientNameInDatabase(id);
        bool viewHasNewName = false;
        for (int row = 0; row < page->model()->rowCount(); ++row) {
            if (page->model()->data(page->model()->index(row, 0)).toString() == id
                && page->model()->data(page->model()->index(row, 2)).toString() == QStringLiteral("测试改名"))
                viewHasNewName = true;
        }
        addCase(QStringLiteral("修改后刷新（编号 %1 姓名改为“测试改名”）").arg(id),
                updated && dbName == QStringLiteral("测试改名") && viewHasNewName,
                QStringLiteral("数据库姓名=%1，视图同步=%2")
                    .arg(dbName, viewHasNewName ? QStringLiteral("是") : QStringLiteral("否")));
        values[2] = QStringLiteral("张伟");
        page->updatePatient(0, values);
        page->refresh();
    }

    // 场景 7：删除后数据库与视图同步减少
    {
        const QString id = newPatientId();
        QString error;
        const QStringList values = {id, QStringLiteral("441900200002021234"),
                                    QStringLiteral("删除测试"), QStringLiteral("0"),
                                    QStringLiteral("2000/02/02"), QStringLiteral("160.0"),
                                    QStringLiteral("50.0"), QStringLiteral("13900139000"),
                                    QStringLiteral("26")};
        const bool added = page->addPatient(values, &error);
        page->refresh();
        int row = -1;
        for (int i = 0; i < page->model()->rowCount(); ++i) {
            if (page->model()->data(page->model()->index(i, 0)).toString() == id)
                row = i;
        }
        const int beforeDelete = countInDatabase(QStringLiteral("Patient"));
        const bool removed = row >= 0 && page->deletePatient(row, &error);
        page->refresh();
        const int afterDelete = countInDatabase(QStringLiteral("Patient"));
        addCase(QStringLiteral("新增后删除（编号 %1）").arg(id),
                added && removed && afterDelete == beforeDelete - 1
                    && page->model()->rowCount() == afterDelete,
                QStringLiteral("删除前 %1 条，删除后 %2 条，视图行数 %3")
                    .arg(beforeDelete)
                    .arg(afterDelete)
                    .arg(page->model()->rowCount()));
    }

    // 场景 8：数据库连接失败时有明确错误信息
    {
        QString error;
        {
            QSqlDatabase bad = QSqlDatabase::addDatabase(QStringLiteral("QSQLITE"),
                                                         QStringLiteral("selftest_bad_connection"));
            bad.setDatabaseName(QStringLiteral("Z:/not_exists_dir/hospital.db"));
            const bool opened = bad.open();
            error = bad.lastError().text();
            if (opened)
                bad.close();
        }
        QSqlDatabase::removeDatabase(QStringLiteral("selftest_bad_connection"));
        addCase(QStringLiteral("数据库连接失败（非法路径）"),
                !error.isEmpty(),
                QStringLiteral("连接被拒绝，错误信息：%1").arg(error));
    }

    // 场景 9：连续增删改查后，数据库与视图记录数保持一致
    {
        const QString id = newPatientId() + QStringLiteral("A");
        QString error;
        QStringList values = {id, QStringLiteral("441900200003031234"),
                              QStringLiteral("一致性测试"), QStringLiteral("1"),
                              QStringLiteral("2000/03/03"), QStringLiteral("170.0"),
                              QStringLiteral("60.0"), QStringLiteral("13700137000"),
                              QStringLiteral("26")};
        const bool added = page->addPatient(values, &error);
        page->searchEdit()->setText(id);
        page->doSearch();
        const int viewAfterSearch = page->model()->rowCount();

        values[2] = QStringLiteral("一致性测试-已修改");
        const bool updated = page->updatePatient(0, values);
        page->clearSearch();

        const int dbAfterUpdate = countInDatabase(QStringLiteral("Patient"));
        const int viewAfterUpdate = page->model()->rowCount();

        page->refresh();
        int row = -1;
        for (int i = 0; i < page->model()->rowCount(); ++i) {
            if (page->model()->data(page->model()->index(i, 0)).toString() == id)
                row = i;
        }
        const bool removed = row >= 0 && page->deletePatient(row, &error);
        page->refresh();
        const int dbFinal = countInDatabase(QStringLiteral("Patient"));
        const int viewFinal = page->model()->rowCount();

        addCase(QStringLiteral("连续增、查、改、删后数据一致性"),
                added && viewAfterSearch == 1 && updated && removed
                    && dbAfterUpdate == viewAfterUpdate && dbFinal == viewFinal,
                QStringLiteral("新增后查询 %1 条；修改后数据库 %2 条 / 视图 %3 条；删除后数据库 %4 条 / 视图 %5 条")
                    .arg(viewAfterSearch)
                    .arg(dbAfterUpdate)
                    .arg(viewAfterUpdate)
                    .arg(dbFinal)
                    .arg(viewFinal));
    }

    // 场景 10：操作日志写入 History 表
    {
        const int before = countInDatabase(QStringLiteral("History"));
        Database::instance().logEvent(QStringLiteral("U001"), QStringLiteral("自动化测试日志写入"));
        const int after = countInDatabase(QStringLiteral("History"));
        addCase(QStringLiteral("操作日志写入 History 表"), after == before + 1,
                QStringLiteral("写入前 %1 条，写入后 %2 条").arg(before).arg(after));
    }

    delete page;

    const int passed = std::count_if(results.begin(), results.end(),
                                     [](const CaseResult &r) { return r.passed; });
    const int failed = results.size() - passed;

    QFile file(outputPath);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Text)) {
        return 2;
    }
    QTextStream out(&file);
    out.setEncoding(QStringConverter::Utf8);
    out << QStringLiteral("实验三 QtSQL 数据库模块与 View/Model 结构 —— 自动化数据与异常场景验证\n");
    out << QStringLiteral("生成时间：") << QDateTime::currentDateTime().toString(QStringLiteral("yyyy-MM-dd HH:mm:ss")) << QStringLiteral("\n");
    out << QStringLiteral("数据库：") << Database::instance().db().databaseName() << QStringLiteral("\n");
    out << QStringLiteral("初始患者记录数：") << baseline << QStringLiteral(" 条\n");
    out << QStringLiteral("=======================================================================\n");
    for (int i = 0; i < results.size(); ++i) {
        const CaseResult &r = results.at(i);
        out << QStringLiteral("[场景 %1] %2\n").arg(i + 1).arg(r.name);
        out << QStringLiteral("    结果：") << (r.passed ? QStringLiteral("PASS") : QStringLiteral("FAIL")) << QStringLiteral("\n");
        out << QStringLiteral("    说明：") << r.detail << QStringLiteral("\n\n");
    }
    out << QStringLiteral("=======================================================================\n");
    out << QStringLiteral("总计 %1 项，通过 %2 项，失败 %3 项").arg(results.size()).arg(passed).arg(failed) << QStringLiteral("\n");
    file.close();

    return failed == 0 ? 0 : 1;
}
