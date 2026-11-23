#ifndef RECORDPAGE_H
#define RECORDPAGE_H

#include <QStringList>
#include <QWidget>

class QTableView;
class QSqlTableModel;
class QLabel;
class QVBoxLayout;

// 通用记录管理页：用于科室、医生等列表型数据，统一使用 Model/View + 通用表单对话框
class RecordPage : public QWidget
{
    Q_OBJECT
public:
    struct FieldSpec {
        QString column;      // 数据库列名
        QString label;       // 界面显示名
        bool required = false;
        QStringList comboValues;   // 非空表示使用下拉框选择
        QString comboSourceTable;  // 下拉框数据来源表（取 ID/NAME 两列）
    };

    RecordPage(const QString &title, const QString &table, const QStringList &headers,
               const QList<FieldSpec> &fields, QWidget *parent = nullptr);

    QSqlTableModel *model() const { return m_model; }
    bool addRecord(QString *errorMessage = nullptr);
    bool editRecord(const QModelIndex &index, QString *errorMessage = nullptr);
    bool removeRecord(const QModelIndex &index, QString *errorMessage = nullptr);
    void refresh();

signals:
    void statusMessage(const QString &text);

private:
    void buildUi(const QString &title);

    QTableView *m_view = nullptr;
    QSqlTableModel *m_model = nullptr;
    QLabel *m_countLabel = nullptr;
    QList<FieldSpec> m_fields;
    QVBoxLayout *m_layout = nullptr;
    QString m_tableName;
};

#endif // RECORDPAGE_H
