#include "chatclient.h"

#include <QTcpSocket>
#include <QAbstractSocket>
#include <QHostAddress>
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
        bool ok = false;
        quint16 port = static_cast<quint16>(m_portEdit->text().toUInt(&ok));
        if (!ok || port == 0) {
            appendMessage(QStringLiteral("端口号无效。"));
            return;
        }

        if (!m_socket) {
            m_socket = new QTcpSocket(this);
            connect(m_socket, &QTcpSocket::connected, this, &ChatClient::onConnected);
            connect(m_socket, &QTcpSocket::disconnected, this, &ChatClient::onDisconnected);
            connect(m_socket, &QTcpSocket::readyRead, this, &ChatClient::onReadyRead);
            connect(m_socket, &QAbstractSocket::errorOccurred, this, &ChatClient::onErrorOccurred);
        }
        appendMessage(QStringLiteral("正在连接服务器 127.0.0.1:%1 …").arg(port));
        m_socket->connectToHost(QHostAddress::LocalHost, port);
    } else {
        if (m_socket)
            m_socket->disconnectFromHost();
        setConnected(false);
    }
}

void ChatClient::onSendClicked()
{
    if (!m_connected || !m_socket) {
        appendMessage(QStringLiteral("尚未连接服务器，无法发送。"));
        return;
    }
    const QString text = m_msgEdit->text().trimmed();
    if (text.isEmpty())
        return;
    // 阶段四：先按原始文本上行；阶段六替换为 JSON 组包
    m_socket->write(text.toUtf8());
    m_socket->write("\n");
    m_msgEdit->clear();
}

void ChatClient::onReadyRead()
{
    if (!m_socket)
        return;
    m_buffer += m_socket->readAll();
    while (m_buffer.contains('\n')) {
        int idx = m_buffer.indexOf('\n');
        QByteArray line = m_buffer.left(idx);
        m_buffer.remove(0, idx + 1);
        if (line.trimmed().isEmpty())
            continue;
        // 阶段四：先按原始报文显示；阶段六替换为 JSON 解析
        appendMessage(QString::fromUtf8(line));
    }
}

void ChatClient::onConnected()
{
    setConnected(true);
    appendMessage(QStringLiteral("已连接到服务器。"));
}

void ChatClient::onDisconnected()
{
    m_buffer.clear();
    setConnected(false, QStringLiteral("服务器已断开"));
    appendMessage(QStringLiteral("与服务器的连接已断开。"));
}

void ChatClient::onErrorOccurred()
{
    if (!m_socket)
        return;
    const QString err = m_socket->errorString();
    setConnected(false, err);
    appendMessage(QStringLiteral("连接出错：%1").arg(err));
}
