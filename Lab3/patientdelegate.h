#ifndef PATIENTDELEGATE_H
#define PATIENTDELEGATE_H

#include <QStyledItemDelegate>

// 自定义代理：为患者表的不同列提供下拉框、日期框、数值框编辑器
class PatientDelegate : public QStyledItemDelegate
{
    Q_OBJECT
public:
    explicit PatientDelegate(QObject *parent = nullptr);

    QWidget *createEditor(QWidget *parent, const QStyleOptionViewItem &option,
                          const QModelIndex &index) const override;
    void setEditorData(QWidget *editor, const QModelIndex &index) const override;
    void setModelData(QWidget *editor, QAbstractItemModel *model,
                      const QModelIndex &index) const override;
    void updateEditorGeometry(QWidget *editor, const QStyleOptionViewItem &option,
                              const QModelIndex &index) const override;

    // 列索引约定，与 PatientPage 中的表头保持一致
    enum Column {
        Id = 0,
        IdCard = 1,
        Name = 2,
        Sex = 3,
        Dob = 4,
        Height = 5,
        Weight = 6,
        MobilePhone = 7,
        Age = 8,
        Created = 9
    };
};

#endif // PATIENTDELEGATE_H
