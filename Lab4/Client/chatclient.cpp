#include "chatclient.h"

#include <QTcpSocket>
#include <QJsonObject>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QGroupBox>
#include <QTextEdit>
#include <QListWidget>
#include <QLineEdit>
#include <QPushButton>
#include <QLabel>
#include <QDateTime>

ChatClient::ChatClient(QWidget *parent)
    : QWidget(parent)
{
    setupUi();
    appendMessage(QStringLiteral("已就绪，请输入昵称后连接服务器。"));
}

void ChatClient::setupUi()
{
    setWindowTitle(QStringLiteral("聊天室客户端"));
    resize(720, 500);

    auto *mainLayout = new QVBoxLayout(this);

    auto *topLayout = new QHBoxLayout;
    topLayout->addWidget(new QLabel(QStringLiteral("昵称：")));
    m_nameEdit = new QLineEdit;
    m_nameEdit->setMaximumWidth(140);
    topLayout->addWidget(m_nameEdit);
    topLayout->addWidget(new QLabel(QStringLiteral("端口：")));
    m_portEdit = new QLineEdit(QStringLiteral("6666"));
    m_portEdit->setMaximumWidth(100);
    topLayout->addWidget(m_portEdit);
    m_connectBtn = new QPushButton(QStringLiteral("连接服务器"));
    topLayout->addWidget(m_connectBtn);
    m_stateLabel = new QLabel(QStringLiteral("状态：未连接"));
    topLayout->addWidget(m_stateLabel);
    topLayout->addStretch();
    mainLayout->addLayout(topLayout);

    auto *bodyLayout = new QHBoxLayout;
    m_chatEdit = new QTextEdit;
    m_chatEdit->setReadOnly(true);
    bodyLayout->addWidget(m_chatEdit, 3);

    auto *rightBox = new QGroupBox(QStringLiteral("在线用户"));
    auto *rightLayout = new QVBoxLayout(rightBox);
    m_userList = new QListWidget;
    rightLayout->addWidget(m_userList);
    bodyLayout->addWidget(rightBox, 1);
    mainLayout->addLayout(bodyLayout);

    auto *bottomLayout = new QHBoxLayout;
    m_msgEdit = new QLineEdit;
    bottomLayout->addWidget(m_msgEdit, 1);
    m_sendBtn = new QPushButton(QStringLiteral("发送"));
    bottomLayout->addWidget(m_sendBtn);
    mainLayout->addLayout(bottomLayout);

    connect(m_connectBtn, &QPushButton::clicked, this, &ChatClient::onConnectClicked);
    connect(m_sendBtn, &QPushButton::clicked, this, &ChatClient::onSendClicked);
}

void ChatClient::appendMessage(const QString &text)
{
    m_chatEdit->append(QStringLiteral("[%1] %2")
                           .arg(QDateTime::currentDateTime().toString(QStringLiteral("HH:mm:ss")), text));
}

void ChatClient::setConnected(bool connected, const QString &reason)
{
    m_connected = connected;
    m_stateLabel->setText(connected ? QStringLiteral("状态：已连接")
                                    : QStringLiteral("状态：未连接") + (reason.isEmpty() ? QString() : QStringLiteral("（%1）").arg(reason)));
    m_connectBtn->setText(connected ? QStringLiteral("断开连接") : QStringLiteral("连接服务器"));
    m_nameEdit->setEnabled(!connected);
    m_portEdit->setEnabled(!connected);
    m_sendBtn->setEnabled(connected);
    m_msgEdit->setEnabled(connected);
}

void ChatClient::onConnectClicked()
{
    if (!m_connected) {
        if (m_nameEdit->text().trimmed().isEmpty()) {
            appendMessage(QStringLiteral("请先输入昵称。"));
            return;
        }
        appendMessage(QStringLiteral("连接按钮触发，socket 连接逻辑将在下一阶段接入。"));
        // 阶段四：在此创建 QTcpSocket 并 connectToHost
        setConnected(true);
    } else {
        appendMessage(QStringLiteral("断开按钮触发，socket 关闭逻辑将在下一阶段接入。"));
        // 阶段四：在此断开 socket
        setConnected(false);
    }
}

void ChatClient::onSendClicked()
{
    if (!m_connected) {
        appendMessage(QStringLiteral("尚未连接服务器，无法发送。"));
        return;
    }
    appendMessage(QStringLiteral("发送按钮触发，消息组包逻辑将在下一阶段接入。"));
}

void ChatClient::onReadyRead() {}
void ChatClient::onConnected() {}
void ChatClient::onDisconnected() {}
void ChatClient::onErrorOccurred() {}
