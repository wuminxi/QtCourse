#include "logindialog.h"

#include "database.h"

#include <QDialogButtonBox>
#include <QFormLayout>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QPushButton>
#include <QSqlError>
#include <QSqlQuery>
#include <QVBoxLayout>

LoginDialog::LoginDialog(QWidget *parent) : QDialog(parent)
{
    setWindowTitle(QStringLiteral("登录 - 医院诊疗信息管理系统"));
    setModal(true);
    resize(560, 420);
    buildUi();
}

void LoginDialog::buildUi()
{
    auto *root = new QVBoxLayout(this);
    root->setContentsMargins(48, 36, 48, 20);
    root->setSpacing(0);

    auto *brand = new QLabel(QStringLiteral("医院诊疗信息管理系统"), this);
    brand->setObjectName(QStringLiteral("welcomeTitle"));
    brand->setAlignment(Qt::AlignHCenter);

    auto *subTitle = new QLabel(QStringLiteral("Hospital Information Management System"), this);
    subTitle->setObjectName(QStringLiteral("welcomeSubTitle"));
    subTitle->setAlignment(Qt::AlignHCenter);

    root->addWidget(brand);
    root->addSpacing(6);
    root->addWidget(subTitle);
    root->addSpacing(28);

    auto *card = new QWidget(this);
    card->setObjectName(QStringLiteral("sectionCard"));
    auto *cardLayout = new QVBoxLayout(card);
    cardLayout->setContentsMargins(32, 26, 32, 26);
    cardLayout->setSpacing(14);

    auto *form = new QFormLayout;
    form->setLabelAlignment(Qt::AlignRight | Qt::AlignVCenter);
    form->setFormAlignment(Qt::AlignHCenter);
    form->setHorizontalSpacing(14);
    form->setVerticalSpacing(14);

    m_userEdit = new QLineEdit(card);
    m_userEdit->setPlaceholderText(QStringLiteral("请输入用户名，例如 admin"));
    m_userEdit->setText(QStringLiteral("admin"));
    m_userEdit->setMinimumWidth(260);

    m_passwordEdit = new QLineEdit(card);
    m_passwordEdit->setPlaceholderText(QStringLiteral("请输入密码"));
    m_passwordEdit->setEchoMode(QLineEdit::Password);
    m_passwordEdit->setText(QStringLiteral("123456"));

    form->addRow(QStringLiteral("用户名："), m_userEdit);
    form->addRow(QStringLiteral("密　码："), m_passwordEdit);
    cardLayout->addLayout(form);

    m_messageLabel = new QLabel(card);
    m_messageLabel->setObjectName(QStringLiteral("hintLabel"));
    m_messageLabel->setWordWrap(true);
    m_messageLabel->setMinimumHeight(20);
    cardLayout->addWidget(m_messageLabel);

    auto *buttonRow = new QHBoxLayout;
    buttonRow->setSpacing(16);
    m_registerButton = new QPushButton(QStringLiteral("注册账号"), card);
    m_loginButton = new QPushButton(QStringLiteral("登 录"), card);
    m_loginButton->setObjectName(QStringLiteral("primaryButton"));
    m_registerButton->setMinimumHeight(34);
    m_loginButton->setMinimumHeight(34);
    m_loginButton->setDefault(true);
    buttonRow->addWidget(m_registerButton);
    buttonRow->addWidget(m_loginButton);
    cardLayout->addLayout(buttonRow);

    root->addWidget(card);
    root->addStretch(1);

    auto *dev = new QLabel(QStringLiteral("开发者：吴敏希　学号：2024414290132　班级：2024级软卓2班"), this);
    dev->setObjectName(QStringLiteral("hintLabel"));
    dev->setAlignment(Qt::AlignHCenter);
    root->addWidget(dev);

    connect(m_loginButton, &QPushButton::clicked, this, &LoginDialog::attemptLogin);
    connect(m_passwordEdit, &QLineEdit::returnPressed, this, &LoginDialog::attemptLogin);
    connect(m_registerButton, &QPushButton::clicked, this, &LoginDialog::registerUser);
}

void LoginDialog::attemptLogin()
{
    const QString username = m_userEdit->text().trimmed();
    const QString password = m_passwordEdit->text();

    if (username.isEmpty() || password.isEmpty()) {
        m_messageLabel->setText(QStringLiteral("用户名和密码不能为空，请重新输入。"));
        QMessageBox::warning(this, QStringLiteral("登录失败"),
                             QStringLiteral("用户名和密码不能为空，请重新输入。"));
        return;
    }

    QString userId;
    QString fullName;
    if (!Database::instance().verifyUser(username, password, &userId, &fullName)) {
        m_messageLabel->setText(QStringLiteral("用户名或密码错误，请重新输入。"));
        Database::instance().logEvent(QStringLiteral("U000"),
                                      QStringLiteral("登录失败：用户名 %1").arg(username));
        QMessageBox::warning(this, QStringLiteral("登录失败"),
                             QStringLiteral("用户名或密码错误，请重新输入。\n"
                                            "提示：测试账号 admin / 123456。"));
        return;
    }

    m_userId = userId;
    m_userName = fullName;
    Database::instance().logEvent(userId, QStringLiteral("用户 %1 登录成功").arg(username));
    accept();
}

void LoginDialog::registerUser()
{
    QDialog dlg(this);
    dlg.setWindowTitle(QStringLiteral("注册新用户"));
    dlg.setMinimumWidth(380);

    auto *layout = new QVBoxLayout(&dlg);
    auto *form = new QFormLayout;
    auto *fullNameEdit = new QLineEdit(&dlg);
    auto *userNameEdit = new QLineEdit(&dlg);
    auto *passwordEdit = new QLineEdit(&dlg);
    passwordEdit->setEchoMode(QLineEdit::Password);
    auto *confirmEdit = new QLineEdit(&dlg);
    confirmEdit->setEchoMode(QLineEdit::Password);

    form->addRow(QStringLiteral("姓名："), fullNameEdit);
    form->addRow(QStringLiteral("用户名："), userNameEdit);
    form->addRow(QStringLiteral("密码："), passwordEdit);
    form->addRow(QStringLiteral("确认密码："), confirmEdit);
    layout->addLayout(form);

    auto *buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, &dlg);
    buttons->button(QDialogButtonBox::Ok)->setText(QStringLiteral("注册"));
    buttons->button(QDialogButtonBox::Cancel)->setText(QStringLiteral("取消"));
    layout->addWidget(buttons);

    connect(buttons, &QDialogButtonBox::rejected, &dlg, &QDialog::reject);
    connect(buttons, &QDialogButtonBox::accepted, &dlg, [&]() {
        if (fullNameEdit->text().trimmed().isEmpty() || userNameEdit->text().trimmed().isEmpty()
            || passwordEdit->text().isEmpty()) {
            QMessageBox::warning(&dlg, QStringLiteral("注册失败"), QStringLiteral("请填写完整的注册信息。"));
            return;
        }
        if (passwordEdit->text() != confirmEdit->text()) {
            QMessageBox::warning(&dlg, QStringLiteral("注册失败"), QStringLiteral("两次输入的密码不一致。"));
            return;
        }
        QSqlQuery query(Database::instance().db());
        query.prepare(QStringLiteral("SELECT COUNT(*) FROM \"User\" WHERE USERNAME = ?"));
        query.addBindValue(userNameEdit->text().trimmed());
        query.exec();
        if (query.next() && query.value(0).toInt() > 0) {
            QMessageBox::warning(&dlg, QStringLiteral("注册失败"), QStringLiteral("该用户名已存在，请更换。"));
            return;
        }
        query.prepare(QStringLiteral("INSERT INTO \"User\"(ID, FULLNAME, USERNAME, \"PASSWORD\") "
                                     "VALUES(?, ?, ?, ?)"));
        query.addBindValue(QStringLiteral("U") + Database::newId().left(7));
        query.addBindValue(fullNameEdit->text().trimmed());
        query.addBindValue(userNameEdit->text().trimmed());
        query.addBindValue(passwordEdit->text());
        if (!query.exec()) {
            QMessageBox::critical(&dlg, QStringLiteral("注册失败"), query.lastError().text());
            return;
        }
        m_userEdit->setText(userNameEdit->text().trimmed());
        m_messageLabel->setText(QStringLiteral("注册成功，请使用新账号登录。"));
        dlg.accept();
    });

    dlg.exec();
}
