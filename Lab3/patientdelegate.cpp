#include "patientdelegate.h"

#include <QAbstractSpinBox>
#include <QComboBox>
#include <QDate>
#include <QDateEdit>
#include <QDoubleSpinBox>
#include <QSpinBox>

PatientDelegate::PatientDelegate(QObject *parent) : QStyledItemDelegate(parent)
{
}

QWidget *PatientDelegate::createEditor(QWidget *parent, const QStyleOptionViewItem &option,
                                       const QModelIndex &index) const
{
    Q_UNUSED(option)

    switch (index.column()) {
    case Sex: {
        auto *combo = new QComboBox(parent);
        combo->addItem(QStringLiteral("男"), 1);
        combo->addItem(QStringLiteral("女"), 0);
        return combo;
    }
    case Dob: {
        auto *dateEdit = new QDateEdit(parent);
        dateEdit->setCalendarPopup(true);
        dateEdit->setDisplayFormat(QStringLiteral("yyyy/MM/dd"));
        return dateEdit;
    }
    case Height:
    case Weight: {
        auto *spin = new QDoubleSpinBox(parent);
        spin->setDecimals(1);
        spin->setRange(0, 300);
        spin->setSuffix(QStringLiteral(""));
        spin->setButtonSymbols(QAbstractSpinBox::NoButtons);
        return spin;
    }
    case Age: {
        auto *spin = new QSpinBox(parent);
        spin->setRange(0, 150);
        spin->setButtonSymbols(QAbstractSpinBox::NoButtons);
        return spin;
    }
    default:
        return QStyledItemDelegate::createEditor(parent, option, index);
    }
}

void PatientDelegate::setEditorData(QWidget *editor, const QModelIndex &index) const
{
    switch (index.column()) {
    case Sex: {
        auto *combo = qobject_cast<QComboBox *>(editor);
        if (!combo)
            break;
        const int sex = index.data(Qt::EditRole).toInt();
        combo->setCurrentIndex(combo->findData(sex));
        return;
    }
    case Dob: {
        auto *dateEdit = qobject_cast<QDateEdit *>(editor);
        if (!dateEdit)
            break;
        QDate date = QDate::fromString(index.data(Qt::EditRole).toString(), QStringLiteral("yyyy/MM/dd"));
        if (!date.isValid())
            date = QDate::currentDate();
        dateEdit->setDate(date);
        return;
    }
    case Height:
    case Weight: {
        auto *spin = qobject_cast<QDoubleSpinBox *>(editor);
        if (!spin)
            break;
        spin->setValue(index.data(Qt::EditRole).toDouble());
        return;
    }
    case Age: {
        auto *spin = qobject_cast<QSpinBox *>(editor);
        if (!spin)
            break;
        spin->setValue(index.data(Qt::EditRole).toInt());
        return;
    }
    default:
        QStyledItemDelegate::setEditorData(editor, index);
    }
}

void PatientDelegate::setModelData(QWidget *editor, QAbstractItemModel *model,
                                   const QModelIndex &index) const
{
    switch (index.column()) {
    case Sex: {
        auto *combo = qobject_cast<QComboBox *>(editor);
        if (!combo)
            break;
        model->setData(index, combo->currentData().toInt(), Qt::EditRole);
        return;
    }
    case Dob: {
        auto *dateEdit = qobject_cast<QDateEdit *>(editor);
        if (!dateEdit)
            break;
        model->setData(index, dateEdit->date().toString(QStringLiteral("yyyy/MM/dd")), Qt::EditRole);
        return;
    }
    case Height:
    case Weight: {
        auto *spin = qobject_cast<QDoubleSpinBox *>(editor);
        if (!spin)
            break;
        model->setData(index, spin->value(), Qt::EditRole);
        return;
    }
    case Age: {
        auto *spin = qobject_cast<QSpinBox *>(editor);
        if (!spin)
            break;
        model->setData(index, spin->value(), Qt::EditRole);
        return;
    }
    default:
        QStyledItemDelegate::setModelData(editor, model, index);
    }
}

void PatientDelegate::updateEditorGeometry(QWidget *editor, const QStyleOptionViewItem &option,
                                           const QModelIndex &index) const
{
    Q_UNUSED(index)
    editor->setGeometry(option.rect);
}
