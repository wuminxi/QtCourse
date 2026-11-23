#include "patientdialog.h"

#include <QAbstractSpinBox>
#include <QComboBox>
#include <QDate>
#include <QDateEdit>
#include <QDialogButtonBox>
#include <QDoubleSpinBox>
#include <QFormLayout>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QRegularExpression>
#include <QSpinBox>
#include <QVBoxLayout>

PatientDialog::PatientDialog(QWidget *parent) : QDialog(parent)
{
    setWindowTitle(QStringLiteral("编辑患者信息"));
    setModal(true);
    setMinimumWidth(460);
    buildUi();
}

QStringList PatientDialog::columnOrder()
{
    return {QStringLiteral("ID"), QStringLiteral("ID_CARD"), QStringLiteral("NAME"),
            QStringLiteral("SEX"), QStringLiteral("DOB"), QStringLiteral("HEIGHT"),
            QStringLiteral("WEIGHT"), QStringLiteral("MOBILE_PHONE"), QStringLiteral("AGE"),
            QStringLiteral("CREATED_TIMESTAMP")};
}

void PatientDialog::buildUi()
{
    auto *root = new QVBoxLayout(this);
    root->setContentsMargins(26, 20, 26, 18);
    root->setSpacing(12);

    m_titleLabel = new QLabel(QStringLiteral("编辑患者信息"), this);
    m_titleLabel->setObjectName(QStringLiteral("dialogTitle"));
    root->addWidget(m_titleLabel);

    auto *form = new QFormLayout;
    form->setLabelAlignment(Qt::AlignRight | Qt::AlignVCenter);
    form->setHorizontalSpacing(14);
    form->setVerticalSpacing(10);

    m_idEdit = new QLineEdit(this);
    m_idEdit->setPlaceholderText(QStringLiteral("例如 P0011，保存后作为主键"));
    m_idCardEdit = new QLineEdit(this);
    m_idCardEdit->setPlaceholderText(QStringLiteral("18 位身份证号"));
    m_idCardEdit->setMaxLength(18);
    m_nameEdit = new QLineEdit(this);
    m_nameEdit->setMaxLength(30);

    m_sexCombo = new QComboBox(this);
    m_sexCombo->addItem(QStringLiteral("男"), 1);
    m_sexCombo->addItem(QStringLiteral("女"), 0);

    m_dobEdit = new QDateEdit(this);
    m_dobEdit->setCalendarPopup(true);
    m_dobEdit->setDisplayFormat(QStringLiteral("yyyy/MM/dd"));
    m_dobEdit->setDate(QDate(2000, 1, 1));

    m_heightSpin = new QDoubleSpinBox(this);
    m_heightSpin->setRange(0, 300);
    m_heightSpin->setButtonSymbols(QAbstractSpinBox::NoButtons);
    m_heightSpin->setDecimals(1);
    m_heightSpin->setSuffix(QStringLiteral(" cm"));

    m_weightSpin = new QDoubleSpinBox(this);
    m_weightSpin->setRange(0, 300);
    m_weightSpin->setButtonSymbols(QAbstractSpinBox::NoButtons);
    m_weightSpin->setDecimals(1);
    m_weightSpin->setSuffix(QStringLiteral(" kg"));

    m_phoneEdit = new QLineEdit(this);
    m_phoneEdit->setMaxLength(11);
    m_phoneEdit->setPlaceholderText(QStringLiteral("11 位手机号"));

    m_ageSpin = new QSpinBox(this);
    m_ageSpin->setRange(0, 150);
    m_ageSpin->setButtonSymbols(QAbstractSpinBox::NoButtons);
    m_ageSpin->setSuffix(QStringLiteral(" 岁"));

    form->addRow(QStringLiteral("编号 ID："), m_idEdit);
    form->addRow(QStringLiteral("姓　　名："), m_nameEdit);
    form->addRow(QStringLiteral("身 份 证："), m_idCardEdit);
    form->addRow(QStringLiteral("性　　别："), m_sexCombo);
    form->addRow(QStringLiteral("出生日期："), m_dobEdit);
    form->addRow(QStringLiteral("身　　高："), m_heightSpin);
    form->addRow(QStringLiteral("体　　重："), m_weightSpin);
    form->addRow(QStringLiteral("手 机 号："), m_phoneEdit);
    form->addRow(QStringLiteral("年　　龄："), m_ageSpin);
    root->addLayout(form);

    m_messageLabel = new QLabel(this);
    m_messageLabel->setObjectName(QStringLiteral("hintLabel"));
    m_messageLabel->setWordWrap(true);
    m_messageLabel->setMinimumHeight(18);
    root->addWidget(m_messageLabel);

    auto *buttons = new QDialogButtonBox(this);
    auto *saveButton = buttons->addButton(QStringLiteral("保 存"), QDialogButtonBox::AcceptRole);
    auto *cancelButton = buttons->addButton(QStringLiteral("取 消"), QDialogButtonBox::RejectRole);
    saveButton->setObjectName(QStringLiteral("primaryButton"));
    if (QPushButton *pb = qobject_cast<QPushButton *>(cancelButton))
        pb->setMinimumWidth(90);
    root->addWidget(buttons);

    connect(buttons, &QDialogButtonBox::accepted, this, [this]() {
        const QString error = validateBeforeSave(m_editing);
        if (!error.isEmpty()) {
            m_messageLabel->setText(error);
            return;
        }
        accept();
    });
    connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);

    // 出生日期变化时自动推算年龄，减少人工录入错误
    connect(m_dobEdit, &QDateEdit::dateChanged, this, [this](const QDate &date) {
        const QDate today = QDate::currentDate();
        int age = today.year() - date.year();
        if (today.month() < date.month()
            || (today.month() == date.month() && today.day() < date.day()))
            --age;
        if (age >= 0 && age <= 150)
            m_ageSpin->setValue(age);
    });
}

void PatientDialog::setIdEditable(bool editable)
{
    m_idEdit->setReadOnly(!editable);
    m_idEdit->setEnabled(editable);
}

void PatientDialog::setMessage(const QString &text)
{
    m_messageLabel->setText(text);
}

void PatientDialog::setRecord(const QStringList &values, bool editing)
{
    m_editing = editing;
    m_titleLabel->setText(editing ? QStringLiteral("修改患者信息") : QStringLiteral("新增患者信息"));
    if (values.size() < 9)
        return;

    m_idEdit->setText(values.at(0));
    m_idCardEdit->setText(values.at(1));
    m_nameEdit->setText(values.at(2));

    const int sex = values.at(3).toInt();
    m_sexCombo->setCurrentIndex(m_sexCombo->findData(sex) >= 0 ? m_sexCombo->findData(sex) : 0);

    const QDate dob = QDate::fromString(values.at(4), QStringLiteral("yyyy/MM/dd"));
    if (dob.isValid())
        m_dobEdit->setDate(dob);

    m_heightSpin->setValue(values.at(5).toDouble());
    m_weightSpin->setValue(values.at(6).toDouble());
    m_phoneEdit->setText(values.at(7));
    m_ageSpin->setValue(values.at(8).toInt());
}

QStringList PatientDialog::record() const
{
    return {m_idEdit->text().trimmed(),
            m_idCardEdit->text().trimmed(),
            m_nameEdit->text().trimmed(),
            QString::number(m_sexCombo->currentData().toInt()),
            m_dobEdit->date().toString(QStringLiteral("yyyy/MM/dd")),
            QString::number(m_heightSpin->value(), 'f', 1),
            QString::number(m_weightSpin->value(), 'f', 1),
            m_phoneEdit->text().trimmed(),
            QString::number(m_ageSpin->value())};
}

QString PatientDialog::validateBeforeSave(bool editing) const
{
    if (m_idEdit->text().trimmed().isEmpty())
        return QStringLiteral("编号 ID 不能为空，请先填写患者编号。");
    if (m_nameEdit->text().trimmed().isEmpty())
        return QStringLiteral("患者姓名不能为空，请补充姓名后再保存。");

    const QString idCard = m_idCardEdit->text().trimmed();
    if (idCard.size() != 18
        || !QRegularExpression(QStringLiteral("^[0-9]{17}[0-9Xx]$")).match(idCard).hasMatch())
        return QStringLiteral("身份证号必须为 18 位（前 17 位数字，末位数字或 X）。");

    const QString phone = m_phoneEdit->text().trimmed();
    if (!QRegularExpression(QStringLiteral("^1[3-9][0-9]{9}$")).match(phone).hasMatch())
        return QStringLiteral("手机号必须为 11 位有效号码（1 开头的 11 位数字）。");

    if (m_heightSpin->value() <= 0 || m_heightSpin->value() > 260)
        return QStringLiteral("身高需在 0~260 cm 之间。");
    if (m_weightSpin->value() <= 0 || m_weightSpin->value() > 250)
        return QStringLiteral("体重需在 0~250 kg 之间。");

    Q_UNUSED(editing)
    return QString();
}
