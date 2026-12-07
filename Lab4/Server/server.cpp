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
    appendLog(QStringLiteral("服务端界面已初始化，等待网络模块接入。"));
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

void Server::refreshUserList()
{
    // 后续阶段接入用户列表刷新
}

void Server::onStartStopClicked()
{
    appendLog(QStringLiteral("启动/停止逻辑待实现。"));
}

void Server::onNewConnection() {}

void Server::onMessageReceived(ClientHandler *, const QJsonObject &) {}

void Server::onHandlerDisconnected(ClientHandler *) {}
