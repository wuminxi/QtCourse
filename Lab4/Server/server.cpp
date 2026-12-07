#include "server.h"
#include "clienthandler.h"
#include "banner.h"

static const char *APP_QSS = R"(
    QWidget { background-color: #f4f7fc; font-family: 'Microsoft YaHei'; font-size: 10pt; color: #334155; }
    QGroupBox { border: 1px solid #dbe3f0; border-radius: 12px; margin-top: 14px; padding-top: 10px; background: #ffffff; }
    QGroupBox::title { subcontrol-origin: margin; left: 12px; color: #1e3a8a; font-weight: bold; }
    QPushButton { background-color: qlineargradient(x1:0,y1:0,x2:0,y2:1,stop:0,#60a5fa,stop:1,#3b82f6); color: white; border: none; border-radius: 9px; padding: 8px 18px; }
    QPushButton:hover { background-color: qlineargradient(x1:0,y1:0,x2:0,y2:1,stop:0,#3b82f6,stop:1,#2563eb); }
    QPushButton:disabled { background-color: #94a3b8; }
    QLineEdit { background: #ffffff; border: 1px solid #cbd5e1; border-radius: 9px; padding: 7px 10px; }
    QLineEdit:focus { border: 1px solid #3b82f6; }
    QTextEdit, QListWidget { background: #f8fafc; border: 1px solid #dbe3f0; border-radius: 12px; padding: 6px; }
    QListWidget::item { padding: 7px 10px; border-radius: 8px; }
    QListWidget::item:selected { background: #dbeafe; color: #1e3a8a; }
    QLabel { color: #334155; }
)";

#include <QTcpServer>
#include <QTcpSocket>
#include <QHostAddress>
#include <QThread>
#include <QJsonObject>
#include <QJsonArray>
#include <QMutexLocker>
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

Server::~Server()
{
    stopServer();
}

void Server::setupUi()
{
    setWindowTitle(QStringLiteral("聊天室服务器"));
    resize(760, 520);
    setStyleSheet(QString::fromLatin1(APP_QSS));

    auto *mainLayout = new QVBoxLayout(this);
    mainLayout->setSpacing(10);
    mainLayout->setContentsMargins(12, 12, 12, 12);

    auto *banner = new Banner(QStringLiteral("聊天室服务器"),
                              QStringLiteral("多线程 TCP 并发 · 在线用户与运行日志"), this);
    mainLayout->addWidget(banner);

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
    m_userList->clear();
    QMutexLocker lk(&m_mutex);
    for (auto c : m_clients) {
        m_userList->addItem(c->name().isEmpty() ? QStringLiteral("(未命名)") : c->name());
    }
    lk.unlock();
}

void Server::broadcast(const QJsonObject &obj, ClientHandler *exclude)
{
    QMutexLocker lk(&m_mutex);
    for (auto c : m_clients) {
        if (c == exclude)
            continue;
        QMetaObject::invokeMethod(c, "sendJson", Qt::QueuedConnection, Q_ARG(QJsonObject, obj));
    }
}

ClientHandler *Server::findByName(const QString &name)
{
    QMutexLocker lk(&m_mutex);
    for (auto c : m_clients) {
        if (c->name() == name)
            return c;
    }
    return nullptr;
}

void Server::broadcastUserList()
{
    QJsonArray names;
    QMutexLocker lk(&m_mutex);
    for (auto c : m_clients)
        names.append(c->name());
    lk.unlock();

    QJsonObject obj;
    obj[QStringLiteral("type")] = QStringLiteral("userList");
    obj[QStringLiteral("users")] = names;
    broadcast(obj);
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
        startServer(port);
    } else {
        stopServer();
    }
}

void Server::startServer(quint16 port)
{
    if (!m_tcpServer) {
        m_tcpServer = new QTcpServer(this);
        connect(m_tcpServer, &QTcpServer::newConnection, this, &Server::onNewConnection);
    }
    if (!m_tcpServer->listen(QHostAddress::Any, port)) {
        appendLog(QStringLiteral("监听失败：%1").arg(m_tcpServer->errorString()));
        return;
    }
    m_portEdit->setText(QString::number(port));
    appendLog(QStringLiteral("服务器已启动，监听端口 %1。").arg(port));
    setRunning(true);
}

void Server::stopServer()
{
    if (m_tcpServer) {
        m_tcpServer->close();
    }
    QMutexLocker lk(&m_mutex);
    for (auto it = m_threads.begin(); it != m_threads.end(); ++it) {
        QThread *thread = it.value();
        thread->quit();
        thread->wait(500);
    }
    m_threads.clear();
    m_clients.clear();
    lk.unlock();
    refreshUserList();
    appendLog(QStringLiteral("服务器已停止，所有客户端连接已清理。"));
    setRunning(false);
}

void Server::onNewConnection()
{
    while (m_tcpServer->hasPendingConnections()) {
        QTcpSocket *socket = m_tcpServer->nextPendingConnection();

        auto *thread = new QThread(this);
        auto *handler = new ClientHandler(socket);
        handler->moveToThread(thread);
        socket->moveToThread(thread);

        connect(handler, &ClientHandler::messageReceived, this, &Server::onMessageReceived);
        connect(handler, &ClientHandler::disconnected, this, &Server::onHandlerDisconnected);
        connect(handler, &ClientHandler::logMessage, this, &Server::appendLog);
        connect(thread, &QThread::finished, handler, &ClientHandler::deleteLater);
        connect(thread, &QThread::finished, thread, &QThread::deleteLater);

        QMutexLocker lk(&m_mutex);
        m_clients.append(handler);
        m_threads.insert(handler, thread);
        lk.unlock();

        thread->start();
        appendLog(QStringLiteral("接入新连接，已分配独立工作线程。"));
    }
}

void Server::onMessageReceived(ClientHandler *sender, const QJsonObject &obj)
{
    const QString type = obj.value(QStringLiteral("type")).toString();

    if (type == QStringLiteral("login")) {
        QString name = obj.value(QStringLiteral("name")).toString().trimmed();
        if (name.isEmpty()) {
            QJsonObject ack;
            ack[QStringLiteral("type")] = QStringLiteral("loginAck");
            ack[QStringLiteral("ok")] = false;
            ack[QStringLiteral("reason")] = QStringLiteral("昵称不能为空");
            QMetaObject::invokeMethod(sender, "sendJson", Qt::QueuedConnection, Q_ARG(QJsonObject, ack));
            return;
        }
        if (findByName(name)) {
            QJsonObject ack;
            ack[QStringLiteral("type")] = QStringLiteral("loginAck");
            ack[QStringLiteral("ok")] = false;
            ack[QStringLiteral("reason")] = QStringLiteral("昵称已被占用");
            QMetaObject::invokeMethod(sender, "sendJson", Qt::QueuedConnection, Q_ARG(QJsonObject, ack));
            return;
        }

        sender->setName(name);
        appendLog(QStringLiteral("%1 加入聊天室。").arg(name));

        QJsonObject ack;
        ack[QStringLiteral("type")] = QStringLiteral("loginAck");
        ack[QStringLiteral("ok")] = true;
        QMetaObject::invokeMethod(sender, "sendJson", Qt::QueuedConnection, Q_ARG(QJsonObject, ack));

        refreshUserList();
        broadcastUserList();

        QJsonObject sys;
        sys[QStringLiteral("type")] = QStringLiteral("system");
        sys[QStringLiteral("text")] = QStringLiteral("%1 进入聊天室").arg(name);
        broadcast(sys);
        return;
    }

    if (type == QStringLiteral("chat")) {
        const QString text = obj.value(QStringLiteral("text")).toString();
        if (text.isEmpty())
            return;
        QJsonObject msg;
        msg[QStringLiteral("type")] = QStringLiteral("broadcast");
        msg[QStringLiteral("from")] = sender->name();
        msg[QStringLiteral("text")] = text;
        msg[QStringLiteral("time")] = QDateTime::currentDateTime().toString(QStringLiteral("HH:mm:ss"));
        broadcast(msg);
        appendLog(QStringLiteral("[%1] %2").arg(sender->name(), text));
        return;
    }

    if (type == QStringLiteral("private")) {
        const QString to = obj.value(QStringLiteral("to")).toString();
        const QString text = obj.value(QStringLiteral("text")).toString();
        ClientHandler *target = findByName(to);
        if (!target) {
            QJsonObject reply;
            reply[QStringLiteral("type")] = QStringLiteral("system");
            reply[QStringLiteral("text")] = QStringLiteral("用户 %1 不在线，私聊发送失败。").arg(to);
            QMetaObject::invokeMethod(sender, "sendJson", Qt::QueuedConnection, Q_ARG(QJsonObject, reply));
            return;
        }
        QJsonObject msg;
        msg[QStringLiteral("type")] = QStringLiteral("private");
        msg[QStringLiteral("from")] = sender->name();
        msg[QStringLiteral("text")] = text;
        QMetaObject::invokeMethod(target, "sendJson", Qt::QueuedConnection, Q_ARG(QJsonObject, msg));
        appendLog(QStringLiteral("私聊：%1 → %2：%3").arg(sender->name(), to, text));
        return;
    }

    appendLog(QStringLiteral("未知报文类型：%1").arg(type));
}

void Server::onHandlerDisconnected(ClientHandler *handler)
{
    cleanupHandler(handler);
}

void Server::cleanupHandler(ClientHandler *handler)
{
    QString name;
    QThread *thread = nullptr;
    {
        QMutexLocker lk(&m_mutex);
        if (!m_clients.contains(handler))
            return;
        name = handler->name();
        m_clients.removeAll(handler);
        thread = m_threads.take(handler);
    }

    if (thread) {
        thread->quit();
        thread->wait(500);
    }

    if (!name.isEmpty()) {
        appendLog(QStringLiteral("%1 离开聊天室。").arg(name));
        QJsonObject sys;
        sys[QStringLiteral("type")] = QStringLiteral("system");
        sys[QStringLiteral("text")] = QStringLiteral("%1 离开聊天室").arg(name);
        broadcast(sys);
    } else {
        appendLog(QStringLiteral("未登录的连接被清理。"));
    }

    refreshUserList();
    broadcastUserList();
    appendLog(QStringLiteral("连接已清理，当前在线 %1 人。").arg(m_clients.size()));
}
