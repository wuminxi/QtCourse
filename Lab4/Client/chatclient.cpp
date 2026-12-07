#include "chatclient.h"
#include "banner.h"

static const char *APP_QSS = R"(
    QWidget { background-color: #f4f7fc; font-family: 'Microsoft YaHei'; font-size: 10pt; color: #334155; }
    QGroupBox { border: 1px solid #dbe3f0; border-radius: 12px; margin-top: 14px; padding-top: 10px; background: #ffffff; }
    QGroupBox::title { subcontrol-origin: margin; left: 12px; color: #1e3a8a; font-weight: bold; }
    QPushButton { background-color: qlineargradient(x1:0,y1:0,x2:0,y2:1,stop:0,#60a5fa,stop:1,#3b82f6); color: white; border: none; border-radius: 9px; padding: 8px 18px; }
    QPushButton:hover { background-color: qlineargradient(x1:0,y1:0,x2:0,y2:1,stop:0,#3b82f6,stop:1,#2563eb); }
    QPushButton:disabled { background-color: #94a3b8; }
    QLineEdit, QComboBox { background: #ffffff; border: 1px solid #cbd5e1; border-radius: 9px; padding: 7px 10px; }
    QLineEdit:focus, QComboBox:focus { border: 1px solid #3b82f6; }
    QTextEdit, QListWidget { background: #f8fafc; border: 1px solid #dbe3f0; border-radius: 12px; padding: 6px; }
    QListWidget::item { padding: 7px 10px; border-radius: 8px; }
    QListWidget::item:selected { background: #dbeafe; color: #1e3a8a; }
    QLabel { color: #334155; }
)";

#include <QTcpSocket>
#include <QAbstractSocket>
#include <QHostAddress>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonArray>
#include <QJsonParseError>
#include <QJsonObject>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QGroupBox>
#include <QTextEdit>
#include <QListWidget>
#include <QLineEdit>
#include <QPushButton>
#include <QComboBox>
#include <QLabel>
#include <QCloseEvent>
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
    resize(760, 540);
    setStyleSheet(QString::fromLatin1(APP_QSS));

    auto *mainLayout = new QVBoxLayout(this);
    mainLayout->setSpacing(10);
    mainLayout->setContentsMargins(12, 12, 12, 12);

    auto *banner = new Banner(QStringLiteral("聊天室客户端"),
                              QStringLiteral("登录昵称 · 广播消息 · 私聊中转"), this);
    mainLayout->addWidget(banner);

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
    m_targetCombo = new QComboBox;
    m_targetCombo->addItem(QStringLiteral("全体成员"), QString());
    bottomLayout->addWidget(m_targetCombo);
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

void ChatClient::autoConnect(const QString &name, quint16 port)
{
    m_nameEdit->setText(name);
    m_portEdit->setText(QString::number(port));
    onConnectClicked();
}

void ChatClient::onConnectClicked()
{
    if (!m_connected) {
        m_selfName = m_nameEdit->text().trimmed();
        if (m_selfName.isEmpty()) {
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

void ChatClient::sendJson(const QJsonObject &obj)
{
    if (!m_socket)
        return;
    QByteArray data = QJsonDocument(obj).toJson(QJsonDocument::Compact);
    data.append('\n');
    m_socket->write(data);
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
    const QString to = m_targetCombo->currentData().toString();
    QJsonObject msg;
    if (to.isEmpty()) {
        msg[QStringLiteral("type")] = QStringLiteral("chat");
        msg[QStringLiteral("text")] = text;
    } else {
        msg[QStringLiteral("type")] = QStringLiteral("private");
        msg[QStringLiteral("to")] = to;
        msg[QStringLiteral("text")] = text;
    }
    sendJson(msg);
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

        QJsonParseError parseError;
        QJsonDocument doc = QJsonDocument::fromJson(line, &parseError);
        if (!doc.isObject()) {
            appendMessage(QString::fromUtf8(line));
            continue;
        }
        handleMessage(doc.object());
    }
}

void ChatClient::handleMessage(const QJsonObject &obj)
{
    const QString type = obj.value(QStringLiteral("type")).toString();

    if (type == QStringLiteral("loginAck")) {
        if (obj.value(QStringLiteral("ok")).toBool()) {
            appendMessage(QStringLiteral("登录成功，欢迎进入聊天室。"));
        } else {
            appendMessage(QStringLiteral("登录失败：%1").arg(obj.value(QStringLiteral("reason")).toString()));
            if (m_socket)
                m_socket->disconnectFromHost();
        }
    } else if (type == QStringLiteral("broadcast")) {
        appendMessage(QStringLiteral("%1 %2：%3")
                          .arg(obj.value(QStringLiteral("from")).toString(),
                               obj.value(QStringLiteral("time")).toString(),
                               obj.value(QStringLiteral("text")).toString()));
    } else if (type == QStringLiteral("system")) {
        appendMessage(QStringLiteral("【系统】%1").arg(obj.value(QStringLiteral("text")).toString()));
    } else if (type == QStringLiteral("private")) {
        appendMessage(QStringLiteral("【私聊 %1】%2")
                          .arg(obj.value(QStringLiteral("from")).toString(),
                               obj.value(QStringLiteral("text")).toString()));
    } else if (type == QStringLiteral("userList")) {
        m_userList->clear();
        const QString currentTo = m_targetCombo->currentData().toString();
        m_targetCombo->blockSignals(true);
        m_targetCombo->clear();
        m_targetCombo->addItem(QStringLiteral("全体成员"), QString());
        const QJsonArray users = obj.value(QStringLiteral("users")).toArray();
        for (const auto &value : users) {
            const QString name = value.toString();
            m_userList->addItem(name);
            if (name != m_selfName)
                m_targetCombo->addItem(name, name);
        }
        int idx = m_targetCombo->findData(currentTo);
        m_targetCombo->setCurrentIndex(idx >= 0 ? idx : 0);
        m_targetCombo->blockSignals(false);
    }
}

void ChatClient::onConnected()
{
    setConnected(true);
    appendMessage(QStringLiteral("已连接到服务器，正在上报昵称…"));
    QJsonObject login;
    login[QStringLiteral("type")] = QStringLiteral("login");
    login[QStringLiteral("name")] = m_selfName;
    sendJson(login);
}

void ChatClient::onDisconnected()
{
    m_buffer.clear();
    m_userList->clear();
    setConnected(false, QStringLiteral("服务器已断开"));
    appendMessage(QStringLiteral("与服务器的连接已断开。"));
}

void ChatClient::onErrorOccurred()
{
    if (!m_socket)
        return;
    const QString err = m_socket->errorString();
    // 主动断开时可能触发一次错误提示，仅在仍处于连接状态时弹窗说明
    if (m_connected) {
        setConnected(false, err);
        appendMessage(QStringLiteral("连接出错：%1").arg(err));
    }
}

void ChatClient::closeEvent(QCloseEvent *event)
{
    if (m_socket && m_socket->state() == QAbstractSocket::ConnectedState)
        m_socket->disconnectFromHost();
    QWidget::closeEvent(event);
}
