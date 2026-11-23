#ifndef LOGINDIALOG_H
#define LOGINDIALOG_H

#include <QDialog>

class QLineEdit;
class QLabel;
class QPushButton;

// 登录对话框：完成用户凭据校验、注册入口以及数据库异常提示
class LoginDialog : public QDialog
{
    Q_OBJECT
public:
    explicit LoginDialog(QWidget *parent = nullptr);

    QString currentUserId() const { return m_userId; }
    QString currentUserName() const { return m_userName; }

public slots:
    void attemptLogin();

private:
    void buildUi();
    void registerUser();

    QLineEdit *m_userEdit = nullptr;
    QLineEdit *m_passwordEdit = nullptr;
    QLabel *m_messageLabel = nullptr;
    QPushButton *m_loginButton = nullptr;
    QPushButton *m_registerButton = nullptr;

    QString m_userId;
    QString m_userName;
};

#endif // LOGINDIALOG_H
