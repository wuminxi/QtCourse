#include "aboutdialog.h"
#include <QVBoxLayout>
#include <QLabel>
#include <QPushButton>

AboutDialog::AboutDialog(QWidget *parent)
    : QDialog(parent)
{
    setWindowTitle(tr("关于"));
    setFixedSize(300, 200);

    QLabel *titleLabel = new QLabel(tr("<h3>简单文本编辑器</h3>"), this);
    titleLabel->setAlignment(Qt::AlignCenter);

    QLabel *infoLabel = new QLabel(
        tr("版本 1.0<br>"
           "Qt应用程序开发实验2<br><br>"
           "作者：吴敏希<br>"
           "2024级软件工程卓越计划2班<br>"
           "学号：2024414290132"), this);
    infoLabel->setAlignment(Qt::AlignCenter);

    QPushButton *okBtn = new QPushButton(tr("确定"), this);
    connect(okBtn, &QPushButton::clicked, this, &QDialog::accept);

    QVBoxLayout *layout = new QVBoxLayout(this);
    layout->addWidget(titleLabel);
    layout->addWidget(infoLabel);
    layout->addWidget(okBtn);
}
