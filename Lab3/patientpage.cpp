#include "patientpage.h"

#include "database.h"
#include "patientdelegate.h"
#include "patientdialog.h"

#include <QAbstractButton>
#include <QDateTime>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QPushButton>
#include <QSqlError>
#include <QSqlQuery>
#include <QSqlRecord>
#include <QSqlTableModel>
#include <QTableView>
#include <QVBoxLayout>

namespace {

// 对 QSqlTableModel 做最小改造：性别列显示“男/女”，其余列保持数据库原始值
class PatientSqlModel : public QSqlTableModel
{
public:
    using QSqlTableModel::QSqlTableModel;

    QVariant data(const QModelIndex &index, int role) const override
    {
        if (role == Qt::DisplayRole && index.column() == 3) {
            const int sex = QSqlTableModel::data(index, Qt::EditRole).toInt();
            return sex == 1 ? QStringLiteral("男") : QStringLiteral("女");
        }
        if (role == Qt::TextAlignmentRole
            && (index.column() == 3 || index.column() == 5 || index.column() == 6
                || index.column() == 8)) {
            return int(Qt::AlignCenter);
        }
        return QSqlTableModel::data(index, role);
    }
};

} // namespace

PatientPage::PatientPage(QWidget *parent) : QWidget(parent)
{
    buildUi();
}

void PatientPage::buildUi()
{
    auto *root = new QVBoxLayout(this);
    root->setContentsMargins(18, 14, 18, 14);
    root->setSpacing(12);

    auto *searchRow = new QHBoxLayout;
    searchRow->setSpacing(10);

    auto *searchLabel = new QLabel(QStringLiteral("患者查询："), this);
    m_searchEdit = new QLineEdit(this);
    m_searchEdit->setObjectName(QStringLiteral("searchEdit"));
    m_searchEdit->setPlaceholderText(QStringLiteral("输入编号 / 姓名 / 身份证号 / 手机号后点击查找"));
    auto *searchButton = new QPushButton(QStringLiteral("查 找"), this);
    searchButton->setObjectName(QStringLiteral("primaryButton"));
    auto *resetButton = new QPushButton(QStringLiteral("重 置"), this);
    auto *refreshButton = new QPushButton(QStringLiteral("刷 新"), this);

    searchRow->addWidget(searchLabel);
    searchRow->addWidget(m_searchEdit, 1);
    searchRow->addWidget(searchButton);
    searchRow->addWidget(resetButton);
    searchRow->addWidget(refreshButton);
    root->addLayout(searchRow);

    auto *actionRow = new QHBoxLayout;
    actionRow->setSpacing(10);

    auto *addButton = new QPushButton(QStringLiteral("添加患者"), this);
    addButton->setObjectName(QStringLiteral("primaryButton"));
    auto *editButton = new QPushButton(QStringLiteral("修改患者"), this);
    auto *deleteButton = new QPushButton(QStringLiteral("删除患者"), this);
    deleteButton->setObjectName(QStringLiteral("dangerButton"));
    m_resultLabel = new QLabel(this);
    m_resultLabel->setObjectName(QStringLiteral("hintLabel"));

    actionRow->addWidget(addButton);
    actionRow->addWidget(editButton);
    actionRow->addWidget(deleteButton);
    actionRow->addStretch(1);
    actionRow->addWidget(m_resultLabel);
    root->addLayout(actionRow);

    m_model = new PatientSqlModel(this, Database::instance().db());
    m_model->setTable(QStringLiteral("Patient"));
    m_model->setEditStrategy(QSqlTableModel::OnManualSubmit);

    const QStringList headers = {QStringLiteral("编号 ID"), QStringLiteral("身份证号"),
                                 QStringLiteral("姓名"), QStringLiteral("性别"),
                                 QStringLiteral("出生日期"), QStringLiteral("身高(cm)"),
                                 QStringLiteral("体重(kg)"), QStringLiteral("手机号"),
                                 QStringLiteral("年龄"), QStringLiteral("创建时间")};
    for (int i = 0; i < headers.size(); ++i)
        m_model->setHeaderData(i, Qt::Horizontal, headers.at(i));

    m_model->select();

    m_view = new QTableView(this);
    m_view->setModel(m_model);
    m_delegate = new PatientDelegate(this);
    m_view->setItemDelegate(m_delegate);
    m_view->setAlternatingRowColors(true);
    m_view->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_view->setSelectionMode(QAbstractItemView::SingleSelection);
    m_view->setEditTriggers(QAbstractItemView::DoubleClicked | QAbstractItemView::EditKeyPressed);
    m_view->verticalHeader()->setVisible(false);
    m_view->horizontalHeader()->setStretchLastSection(true);
    m_view->horizontalHeader()->setDefaultSectionSize(90);
    m_view->setColumnWidth(0, 80);
    m_view->setColumnWidth(1, 150);
    m_view->setColumnWidth(2, 80);
    m_view->setColumnWidth(3, 58);
    m_view->setColumnWidth(4, 95);
    m_view->setColumnWidth(5, 80);
    m_view->setColumnWidth(6, 80);
    m_view->setColumnWidth(7, 115);
    m_view->setColumnWidth(8, 58);
    root->addWidget(m_view, 1);

    connect(searchButton, &QPushButton::clicked, this, &PatientPage::doSearch);
    connect(m_searchEdit, &QLineEdit::returnPressed, this, &PatientPage::doSearch);
    connect(resetButton, &QPushButton::clicked, this, &PatientPage::clearSearch);
    connect(addButton, &QPushButton::clicked, this, &PatientPage::openAddDialog);
    connect(editButton, &QPushButton::clicked, this, &PatientPage::openEditDialog);
    connect(deleteButton, &QPushButton::clicked, this, &PatientPage::deleteSelected);
    connect(refreshButton, &QPushButton::clicked, this, [this]() {
        refresh();
        emit statusMessage(QStringLiteral("患者列表已刷新，共 %1 条记录。").arg(m_model->rowCount()));
    });

    // 提交失败时给出错误提示并回滚
    connect(m_model, &QSqlTableModel::primeInsert, this, [this](int, QSqlRecord &record) {
        Q_UNUSED(record)
    });

    m_resultLabel->setText(QStringLiteral("共 %1 条患者记录").arg(m_model->rowCount()));
}

int PatientPage::patientCountInDatabase() const
{
    QSqlQuery query(Database::instance().db());
    if (query.exec(QStringLiteral("SELECT COUNT(*) FROM Patient")) && query.next())
        return query.value(0).toInt();
    return -1;
}

void PatientPage::refresh()
{
    m_model->select();
    m_resultLabel->setText(QStringLiteral("共 %1 条患者记录").arg(m_model->rowCount()));
}

void PatientPage::doSearch()
{
    const QString keyword = m_searchEdit->text().trimmed();
    if (keyword.isEmpty()) {
        QMessageBox::information(this, QStringLiteral("提示"), QStringLiteral("请输入查询关键字。"));
        return;
    }

    // 通用查询：使用 QSqlQuery + 绑定参数，避免 SQL 注入
    QSqlQuery query(Database::instance().db());
    query.prepare(QStringLiteral("SELECT ID FROM Patient "
                                 "WHERE ID LIKE ? OR NAME LIKE ? OR ID_CARD LIKE ? OR MOBILE_PHONE LIKE ? "
                                 "ORDER BY CREATED_TIMESTAMP DESC"));
    const QString like = QStringLiteral("%") + keyword + QStringLiteral("%");
    query.addBindValue(like);
    query.addBindValue(like);
    query.addBindValue(like);
    query.addBindValue(like);

    QStringList ids;
    if (query.exec()) {
        while (query.next())
            ids.append(query.value(0).toString());
    }

    if (ids.isEmpty()) {
        m_model->setFilter(QStringLiteral("1 = 0"));
        m_model->select();
        m_resultLabel->setText(QStringLiteral("未找到与“%1”匹配的患者记录（0 条）").arg(keyword));
        m_resultLabel->setStyleSheet(QStringLiteral("color:#b03a2e;font-weight:bold;"));
        Database::instance().logEvent(QStringLiteral("U001"),
                                      QStringLiteral("查询患者：%1，结果 0 条").arg(keyword));
        emit statusMessage(QStringLiteral("查询完成：0 条记录"));
        return;
    }

    QStringList quoted;
    for (const QString &id : ids)
        quoted.append(QStringLiteral("'") + id + QStringLiteral("'"));
    m_model->setFilter(QStringLiteral("ID IN (%1)").arg(quoted.join(QStringLiteral(","))));
    m_model->select();

    m_resultLabel->setStyleSheet(QStringLiteral("color:#1d6f42;font-weight:bold;"));
    m_resultLabel->setText(QStringLiteral("查询“%1”，共 %2 条记录").arg(keyword).arg(m_model->rowCount()));
    m_lastKeyword = keyword;
    Database::instance().logEvent(QStringLiteral("U001"),
                                  QStringLiteral("查询患者：%1，结果 %2 条").arg(keyword).arg(m_model->rowCount()));
    emit statusMessage(QStringLiteral("查询完成：%1 条记录").arg(m_model->rowCount()));
}

void PatientPage::clearSearch()
{
    m_searchEdit->clear();
    m_model->setFilter(QString());
    m_model->select();
    m_resultLabel->setStyleSheet(QString());
    m_resultLabel->setText(QStringLiteral("共 %1 条患者记录").arg(m_model->rowCount()));
    emit statusMessage(QStringLiteral("已清除查询条件，显示全部患者"));
}

void PatientPage::openAddDialog()
{
    PatientDialog dialog(this);
    dialog.setWindowTitle(QStringLiteral("新增患者信息"));
    dialog.setRecord({QString("P%1").arg(patientCountInDatabase() + 1, 4, 10, QChar('0')),
                      QString(), QString(), QStringLiteral("1"), QStringLiteral("2000/01/01"),
                      QStringLiteral("0"), QStringLiteral("0"), QString(), QStringLiteral("0")},
                     false);
    dialog.setIdEditable(true);
    if (dialog.exec() != QDialog::Accepted)
        return;

    QString error;
    if (!addPatient(dialog.record(), &error)) {
        QMessageBox::warning(this, QStringLiteral("新增失败"), error);
        return;
    }
    refresh();
    m_resultLabel->setText(QStringLiteral("新增成功，当前共 %1 条患者记录").arg(m_model->rowCount()));
    emit statusMessage(QStringLiteral("新增患者成功"));
}

bool PatientPage::addPatient(const QStringList &values, QString *errorMessage)
{
    if (values.size() < 9) {
        if (errorMessage)
            *errorMessage = QStringLiteral("患者信息不完整。");
        return false;
    }

    // 主键重复检查（数据库层面同样由 PRIMARY KEY 约束兜底）
    QSqlQuery check(Database::instance().db());
    check.prepare(QStringLiteral("SELECT COUNT(*) FROM Patient WHERE ID = ?"));
    check.addBindValue(values.at(0));
    check.exec();
    if (check.next() && check.value(0).toInt() > 0) {
        if (errorMessage)
            *errorMessage = QStringLiteral("编号 %1 已存在，请更换患者编号。").arg(values.at(0));
        return false;
    }

    QSqlRecord record = m_model->record();
    record.setValue(QStringLiteral("ID"), values.at(0));
    record.setValue(QStringLiteral("ID_CARD"), values.at(1));
    record.setValue(QStringLiteral("NAME"), values.at(2));
    record.setValue(QStringLiteral("SEX"), values.at(3).toInt());
    record.setValue(QStringLiteral("DOB"), values.at(4));
    record.setValue(QStringLiteral("HEIGHT"), values.at(5).toDouble());
    record.setValue(QStringLiteral("WEIGHT"), values.at(6).toDouble());
    record.setValue(QStringLiteral("MOBILE_PHONE"), values.at(7));
    record.setValue(QStringLiteral("AGE"), values.at(8).toInt());
    record.setValue(QStringLiteral("CREATED_TIMESTAMP"),
                    QDateTime::currentDateTime().toString(QStringLiteral("yyyy-MM-dd HH:mm:ss")));

    if (!m_model->insertRecord(m_model->rowCount(), record) || !m_model->submitAll()) {
        if (errorMessage)
            *errorMessage = QStringLiteral("写入数据库失败：%1").arg(m_model->lastError().text());
        m_model->revertAll();
        return false;
    }

    Database::instance().logEvent(QStringLiteral("U001"),
                                  QStringLiteral("新增患者：%1 %2").arg(values.at(0), values.at(2)));
    return true;
}

void PatientPage::openEditDialog()
{
    const QModelIndex index = m_view->currentIndex();
    if (!index.isValid()) {
        QMessageBox::information(this, QStringLiteral("提示"), QStringLiteral("请先在列表中选择要修改的患者。"));
        return;
    }

    const int row = index.row();
    const QStringList current = {
        m_model->data(m_model->index(row, 0)).toString(),
        m_model->data(m_model->index(row, 1)).toString(),
        m_model->data(m_model->index(row, 2)).toString(),
        m_model->data(m_model->index(row, 3), Qt::EditRole).toString(),
        m_model->data(m_model->index(row, 4)).toString(),
        m_model->data(m_model->index(row, 5)).toString(),
        m_model->data(m_model->index(row, 6)).toString(),
        m_model->data(m_model->index(row, 7)).toString(),
        m_model->data(m_model->index(row, 8)).toString()};

    PatientDialog dialog(this);
    dialog.setRecord(current, true);
    dialog.setIdEditable(false);
    if (dialog.exec() != QDialog::Accepted)
        return;

    QString error;
    if (!updatePatient(row, dialog.record(), &error)) {
        QMessageBox::warning(this, QStringLiteral("修改失败"), error);
        return;
    }

    refresh();
    emit statusMessage(QStringLiteral("患者信息修改成功，列表已刷新"));
}

bool PatientPage::updatePatient(int row, const QStringList &values, QString *errorMessage)
{
    if (values.size() < 9) {
        if (errorMessage)
            *errorMessage = QStringLiteral("患者信息不完整。");
        return false;
    }

    m_model->setData(m_model->index(row, 1), values.at(1));
    m_model->setData(m_model->index(row, 2), values.at(2));
    m_model->setData(m_model->index(row, 3), values.at(3).toInt());
    m_model->setData(m_model->index(row, 4), values.at(4));
    m_model->setData(m_model->index(row, 5), values.at(5).toDouble());
    m_model->setData(m_model->index(row, 6), values.at(6).toDouble());
    m_model->setData(m_model->index(row, 7), values.at(7));
    m_model->setData(m_model->index(row, 8), values.at(8).toInt());

    if (!m_model->submitAll()) {
        if (errorMessage)
            *errorMessage = QStringLiteral("提交修改失败：%1").arg(m_model->lastError().text());
        m_model->revertAll();
        m_model->select();
        return false;
    }

    Database::instance().logEvent(QStringLiteral("U001"),
                                  QStringLiteral("修改患者：%1 %2").arg(values.at(0), values.at(2)));
    return true;
}

void PatientPage::deleteSelected()
{
    const QModelIndex index = m_view->currentIndex();
    if (!index.isValid()) {
        QMessageBox::information(this, QStringLiteral("提示"), QStringLiteral("请先选择要删除的患者记录。"));
        return;
    }

    const int row = index.row();
    const QString id = m_model->data(m_model->index(row, 0)).toString();
    const QString name = m_model->data(m_model->index(row, 2)).toString();

    QMessageBox box(QMessageBox::Question, QStringLiteral("删除确认"),
                    QStringLiteral("确定删除患者“%1（%2）”的记录吗？\n删除后不可恢复。").arg(name, id),
                    QMessageBox::NoButton, this);
    QAbstractButton *confirmButton = box.addButton(QStringLiteral("确定删除"),
                                                   QMessageBox::AcceptRole);
    box.addButton(QStringLiteral("取消"), QMessageBox::RejectRole);
    box.exec();
    if (box.clickedButton() != confirmButton) {
        emit statusMessage(QStringLiteral("已取消删除操作"));
        return;
    }

    QString error;
    if (!deletePatient(row, &error)) {
        QMessageBox::warning(this, QStringLiteral("删除失败"), error);
        return;
    }
    refresh();
    emit statusMessage(QStringLiteral("患者记录已删除，当前共 %1 条").arg(m_model->rowCount()));
}

bool PatientPage::deletePatient(int row, QString *errorMessage)
{
    if (!m_model->removeRow(row)) {
        if (errorMessage)
            *errorMessage = QStringLiteral("删除失败：%1").arg(m_model->lastError().text());
        return false;
    }
    if (!m_model->submitAll()) {
        if (errorMessage)
            *errorMessage = QStringLiteral("提交删除失败：%1").arg(m_model->lastError().text());
        m_model->revertAll();
        m_model->select();
        return false;
    }
    Database::instance().logEvent(QStringLiteral("U001"), QStringLiteral("删除患者记录（第 %1 行）").arg(row + 1));
    return true;
}
