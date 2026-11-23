#include "recordpage.h"

#include "database.h"

#include <QAbstractButton>
#include <QComboBox>
#include <QDialog>
#include <QDialogButtonBox>
#include <QFormLayout>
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

RecordPage::RecordPage(const QString &title, const QString &table, const QStringList &headers,
                       const QList<FieldSpec> &fields, QWidget *parent)
    : QWidget(parent), m_fields(fields), m_tableName(table)
{
    m_model = new QSqlTableModel(this, Database::instance().db());
    m_model->setTable(table);
    m_model->setEditStrategy(QSqlTableModel::OnManualSubmit);
    for (int i = 0; i < headers.size(); ++i)
        m_model->setHeaderData(i, Qt::Horizontal, headers.at(i));
    m_model->select();

    buildUi(title);
}

void RecordPage::buildUi(const QString &title)
{
    Q_UNUSED(title)
    auto *root = new QVBoxLayout(this);
    root->setContentsMargins(18, 14, 18, 14);
    root->setSpacing(12);
    m_layout = root;

    auto *toolRow = new QHBoxLayout;
    toolRow->setSpacing(10);

    auto *addButton = new QPushButton(QStringLiteral("新 增"), this);
    addButton->setObjectName(QStringLiteral("primaryButton"));
    auto *editButton = new QPushButton(QStringLiteral("修 改"), this);
    auto *removeButton = new QPushButton(QStringLiteral("删 除"), this);
    removeButton->setObjectName(QStringLiteral("dangerButton"));
    auto *refreshButton = new QPushButton(QStringLiteral("刷 新"), this);

    m_countLabel = new QLabel(this);
    m_countLabel->setObjectName(QStringLiteral("hintLabel"));

    toolRow->addWidget(m_countLabel);
    toolRow->addStretch(1);
    toolRow->addWidget(addButton);
    toolRow->addWidget(editButton);
    toolRow->addWidget(removeButton);
    toolRow->addWidget(refreshButton);
    root->addLayout(toolRow);
    m_countLabel->setText(QStringLiteral("共 %1 条记录").arg(m_model->rowCount()));

    m_view = new QTableView(this);
    m_view->setModel(m_model);
    m_view->setAlternatingRowColors(true);
    m_view->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_view->setSelectionMode(QAbstractItemView::SingleSelection);
    m_view->horizontalHeader()->setStretchLastSection(true);
    m_view->verticalHeader()->setVisible(false);
    m_view->setColumnWidth(0, 120);
    root->addWidget(m_view, 1);

    connect(refreshButton, &QPushButton::clicked, this, [this]() {
        refresh();
        emit statusMessage(QStringLiteral("列表已刷新，共 %1 条记录。").arg(m_model->rowCount()));
    });
    connect(addButton, &QPushButton::clicked, this, [this]() {
        QString error;
        if (!addRecord(&error))
            QMessageBox::warning(this, QStringLiteral("新增失败"), error);
        else
            emit statusMessage(QStringLiteral("新增记录成功。"));
    });
    connect(editButton, &QPushButton::clicked, this, [this]() {
        const QModelIndex index = m_view->currentIndex();
        if (!index.isValid()) {
            QMessageBox::information(this, QStringLiteral("提示"), QStringLiteral("请先选中要修改的记录。"));
            return;
        }
        QString error;
        if (!editRecord(index, &error))
            QMessageBox::warning(this, QStringLiteral("修改失败"), error);
        else
            emit statusMessage(QStringLiteral("记录修改成功。"));
    });
    connect(removeButton, &QPushButton::clicked, this, [this]() {
        const QModelIndex index = m_view->currentIndex();
        if (!index.isValid()) {
            QMessageBox::information(this, QStringLiteral("提示"), QStringLiteral("请先选中要删除的记录。"));
            return;
        }
        const QString name = m_model->data(m_model->index(index.row(), 1)).toString();
        QMessageBox box(QMessageBox::Question, QStringLiteral("删除确认"),
                        QStringLiteral("确定删除记录“%1”吗？\n删除后不可恢复。").arg(name),
                        QMessageBox::NoButton, this);
        QAbstractButton *confirmButton = box.addButton(QStringLiteral("确定删除"),
                                                       QMessageBox::AcceptRole);
        box.addButton(QStringLiteral("取消"), QMessageBox::RejectRole);
        box.exec();
        if (box.clickedButton() != confirmButton)
            return;
        QString error;
        if (!removeRecord(index, &error))
            QMessageBox::warning(this, QStringLiteral("删除失败"), error);
        else
            emit statusMessage(QStringLiteral("记录已删除。"));
    });
}

void RecordPage::refresh()
{
    m_model->select();
    if (m_countLabel)
        m_countLabel->setText(QStringLiteral("共 %1 条记录").arg(m_model->rowCount()));
}

bool RecordPage::addRecord(QString *errorMessage)
{
    QDialog dlg(this);
    dlg.setWindowTitle(QStringLiteral("新增记录"));
    dlg.setMinimumWidth(380);

    auto *layout = new QVBoxLayout(&dlg);
    auto *form = new QFormLayout;
    QList<QWidget *> editors;
    for (const FieldSpec &field : m_fields) {
        QWidget *editor = nullptr;
        if (!field.comboValues.isEmpty()) {
            auto *combo = new QComboBox(&dlg);
            combo->addItems(field.comboValues);
            editor = combo;
        } else {
            auto *edit = new QLineEdit(&dlg);
            edit->setMaxLength(30);
            editor = edit;
        }
        editors.append(editor);
        form->addRow(field.label, editor);
    }
    layout->addLayout(form);

    auto *buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, &dlg);
    buttons->button(QDialogButtonBox::Ok)->setText(QStringLiteral("保存"));
    buttons->button(QDialogButtonBox::Cancel)->setText(QStringLiteral("取消"));
    layout->addWidget(buttons);
    connect(buttons, &QDialogButtonBox::rejected, &dlg, &QDialog::reject);

    QString error;
    connect(buttons, &QDialogButtonBox::accepted, &dlg, [&]() {
        for (int i = 0; i < m_fields.size(); ++i) {
            if (!m_fields.at(i).required)
                continue;
            QString value;
            if (auto *edit = qobject_cast<QLineEdit *>(editors.at(i)))
                value = edit->text().trimmed();
            else if (auto *combo = qobject_cast<QComboBox *>(editors.at(i)))
                value = combo->currentText().trimmed();
            if (value.isEmpty()) {
                error = QStringLiteral("“%1”为必填项，请填写后再保存。").arg(m_fields.at(i).label);
                return;
            }
        }
        dlg.accept();
    });

    if (dlg.exec() != QDialog::Accepted) {
        if (errorMessage)
            *errorMessage = error;
        return false;
    }

    QSqlRecord record = m_model->record();
    for (int i = 0; i < m_fields.size(); ++i) {
        const QString column = m_fields.at(i).column;
        const int columnIndex = record.indexOf(column);
        QString value;
        if (auto *edit = qobject_cast<QLineEdit *>(editors.at(i)))
            value = edit->text().trimmed();
        else if (auto *combo = qobject_cast<QComboBox *>(editors.at(i)))
            value = combo->currentText().trimmed();
        record.setValue(columnIndex, value);
    }

    if (!m_model->insertRecord(m_model->rowCount(), record) || !m_model->submitAll()) {
        if (errorMessage)
            *errorMessage = QStringLiteral("写入数据库失败：%1").arg(m_model->lastError().text());
        m_model->revertAll();
        return false;
    }
    refresh();
    return true;
}

bool RecordPage::editRecord(const QModelIndex &index, QString *errorMessage)
{
    if (!index.isValid())
        return false;

    QDialog dlg(this);
    dlg.setWindowTitle(QStringLiteral("修改记录"));
    dlg.setMinimumWidth(380);

    auto *layout = new QVBoxLayout(&dlg);
    auto *form = new QFormLayout;
    QList<QWidget *> editors;
    for (const FieldSpec &field : m_fields) {
        const QString current = m_model->data(m_model->index(index.row(),
                                                           m_model->record().indexOf(field.column)))
                                .toString();
        QWidget *editor = nullptr;
        if (!field.comboValues.isEmpty()) {
            auto *combo = new QComboBox(&dlg);
            combo->addItems(field.comboValues);
            combo->setCurrentText(current);
            editor = combo;
        } else {
            auto *edit = new QLineEdit(&dlg);
            edit->setText(current);
            edit->setMaxLength(30);
            editor = edit;
        }
        editors.append(editor);
        form->addRow(field.label, editor);
    }
    layout->addLayout(form);

    auto *buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, &dlg);
    buttons->button(QDialogButtonBox::Ok)->setText(QStringLiteral("保存"));
    buttons->button(QDialogButtonBox::Cancel)->setText(QStringLiteral("取消"));
    layout->addWidget(buttons);
    connect(buttons, &QDialogButtonBox::rejected, &dlg, &QDialog::reject);
    connect(buttons, &QDialogButtonBox::accepted, &dlg, &QDialog::accept);

    if (dlg.exec() != QDialog::Accepted)
        return false;

    const QSqlRecord baseRecord = m_model->record();
    for (int i = 0; i < m_fields.size(); ++i) {
        const QString column = m_fields.at(i).column;
        const int columnIndex = baseRecord.indexOf(column);
        QString value;
        if (auto *edit = qobject_cast<QLineEdit *>(editors.at(i)))
            value = edit->text().trimmed();
        else if (auto *combo = qobject_cast<QComboBox *>(editors.at(i)))
            value = combo->currentText().trimmed();
        if (m_fields.at(i).required && value.isEmpty()) {
            if (errorMessage)
                *errorMessage = QStringLiteral("“%1”不能为空。").arg(m_fields.at(i).label);
            return false;
        }
        m_model->setData(m_model->index(index.row(), columnIndex), value);
    }

    if (!m_model->submitAll()) {
        if (errorMessage)
            *errorMessage = QStringLiteral("提交修改失败：%1").arg(m_model->lastError().text());
        m_model->revertAll();
        refresh();
        return false;
    }
    refresh();
    return true;
}

bool RecordPage::removeRecord(const QModelIndex &index, QString *errorMessage)
{
    if (!index.isValid())
        return false;
    if (!m_model->removeRow(index.row())) {
        if (errorMessage)
            *errorMessage = QStringLiteral("删除失败：%1").arg(m_model->lastError().text());
        return false;
    }
    if (!m_model->submitAll()) {
        if (errorMessage)
            *errorMessage = QStringLiteral("提交删除失败：%1").arg(m_model->lastError().text());
        m_model->revertAll();
        refresh();
        return false;
    }
    refresh();
    return true;
}
