#include "server.h"
#include "clienthandler.h"

#include <QTcpServer>
#include <QJsonObject>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QGroupBox>
#include <QTextEdit>
#include <QListWidget>
#include <QPushButton>
#include <QLineEdit>
#include <QLabel>
#include <QDateTime>

Server::Server(QWidget *parent)
    : QWidget(parent)
{
    setupUi();
    appendLog(QStringLiteral("服务端界面已初始化，槽函数与调试日志就绪。"));
}

Server::~Server() {}

void Server::setupUi()
{
    setWindowTitle(QStringLiteral("聊天室服务器"));
    resize(720, 480);

    auto *mainLayout = new QVBoxLayout(this);

    auto *topLayout = new QHBoxLayout;
    topLayout->addWidget(new QLabel(QStringLiteral("端口：")));
    m_portEdit = new QLineEdit(QStringLiteral("6666"));
    m_portEdit->setMaximumWidth(120);
    topLayout->addWidget(m_portEdit);

    m_startStopBtn = new QPushButton(QStringLiteral("启动服务器"));
    topLayout->addWidget(m_startStopBtn);

    m_stateLabel = new QLabel(QStringLiteral("状态：未启动"));
    topLayout->addWidget(m_stateLabel);
    topLayout->addStretch();
    mainLayout->addLayout(topLayout);

    auto *bodyLayout = new QHBoxLayout;
    m_logEdit = new QTextEdit;
    m_logEdit->setReadOnly(true);
    bodyLayout->addWidget(m_logEdit, 3);

    auto *rightBox = new QGroupBox(QStringLiteral("在线用户"));
    auto *rightLayout = new QVBoxLayout(rightBox);
    m_userList = new QListWidget;
    rightLayout->addWidget(m_userList);
    bodyLayout->addWidget(rightBox, 1);
    mainLayout->addLayout(bodyLayout);

    connect(m_startStopBtn, &QPushButton::clicked, this, &Server::onStartStopClicked);
}

void Server::appendLog(const QString &text)
{
    m_logEdit->append(QStringLiteral("[%1] %2")
                          .arg(QDateTime::currentDateTime().toString(QStringLiteral("HH:mm:ss")), text));
}

void Server::setRunning(bool running)
{
    m_running = running;
    m_stateLabel->setText(running ? QStringLiteral("状态：监听中") : QStringLiteral("状态：未启动"));
    m_startStopBtn->setText(running ? QStringLiteral("停止服务器") : QStringLiteral("启动服务器"));
    m_portEdit->setEnabled(!running);
}

void Server::refreshUserList()
{
    // 后续阶段接入用户列表刷新
}

void Server::onStartStopClicked()
{
    if (!m_running) {
        bool ok = false;
        quint16 port = static_cast<quint16>(m_portEdit->text().toUInt(&ok));
        if (!ok || port == 0) {
            appendLog(QStringLiteral("端口号无效，请输入 1-65535 之间的整数。"));
            return;
        }
        appendLog(QStringLiteral("启动按钮触发，端口 %1，监听逻辑将在下一阶段接入。").arg(port));
        // 阶段三：在此创建 QTcpServer 并 listen
        setRunning(true);
    } else {
        appendLog(QStringLiteral("停止按钮触发，关闭监听逻辑将在下一阶段接入。"));
        // 阶段三：在此关闭监听并清理客户端
        setRunning(false);
    }
}

void Server::onNewConnection()
{
    appendLog(QStringLiteral("onNewConnection 槽被触发（待接入 socket 接收）。"));
}

void Server::onMessageReceived(ClientHandler *, const QJsonObject &)
{
    appendLog(QStringLiteral("onMessageReceived 槽被触发（待接入 JSON 解析）。"));
}

void Server::onHandlerDisconnected(ClientHandler *)
{
    appendLog(QStringLiteral("onHandlerDisconnected 槽被触发（待接入断线清理）。"));
}
