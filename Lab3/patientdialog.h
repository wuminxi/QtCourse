#ifndef PATIENTDIALOG_H
#define PATIENTDIALOG_H

#include <QDialog>
#include <QStringList>

class QLineEdit;
class QComboBox;
class QDateEdit;
class QDoubleSpinBox;
class QSpinBox;
class QLabel;

// 患者信息编辑对话框：新增与修改共用，负责必填校验和重复主键检查
class PatientDialog : public QDialog
{
    Q_OBJECT
public:
    explicit PatientDialog(QWidget *parent = nullptr);

    void setRecord(const QStringList &values, bool editing);
    QStringList record() const;

    // 返回空字符串表示通过校验，否则返回提示信息
    QString validateBeforeSave(bool editing) const;

    void setIdEditable(bool editable);
    void setMessage(const QString &text);

    static QStringList columnOrder();

private:
    void buildUi();

    QLineEdit *m_idEdit = nullptr;
    QLineEdit *m_idCardEdit = nullptr;
    QLineEdit *m_nameEdit = nullptr;
    QComboBox *m_sexCombo = nullptr;
    QDateEdit *m_dobEdit = nullptr;
    QDoubleSpinBox *m_heightSpin = nullptr;
    QDoubleSpinBox *m_weightSpin = nullptr;
    QLineEdit *m_phoneEdit = nullptr;
    QSpinBox *m_ageSpin = nullptr;
    QLabel *m_messageLabel = nullptr;
    QLabel *m_titleLabel = nullptr;
    bool m_editing = false;
};

#endif // PATIENTDIALOG_H
