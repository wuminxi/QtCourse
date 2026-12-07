#include "clienthandler.h"

#include <QTcpSocket>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonParseError>
#include <QAbstractSocket>

ClientHandler::ClientHandler(qintptr socketDescriptor, QObject *parent)
    : QObject(parent), m_fd(socketDescriptor) {}

void ClientHandler::initSocket()
{
    m_socket = new QTcpSocket(this);
    if (!m_socket->setSocketDescriptor(m_fd)) {
        emit logMessage(QStringLiteral("套接字描述符绑定失败：%1").arg(m_socket->errorString()));
        emit disconnected(this);
        return;
    }
    connect(m_socket, &QTcpSocket::readyRead, this, &ClientHandler::onReadyRead);
    connect(m_socket, &QTcpSocket::disconnected, this, &ClientHandler::onDisconnected);
    emit logMessage(QStringLiteral("新客户端套接字已就绪，地址 %1:%2")
                        .arg(m_socket->peerAddress().toString())
                        .arg(m_socket->peerPort()));
}

void ClientHandler::sendJson(const QJsonObject &obj)
{
    if (!m_socket || m_socket->state() != QAbstractSocket::ConnectedState)
        return;
    QByteArray data = QJsonDocument(obj).toJson(QJsonDocument::Compact);
    data.append('\n');
    m_socket->write(data);
}

void ClientHandler::onReadyRead()
{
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
            emit logMessage(QStringLiteral("收到无法解析的报文：%1").arg(QString::fromUtf8(line)));
            continue;
        }
        emit messageReceived(this, doc.object());
    }
}

void ClientHandler::onDisconnected()
{
    emit logMessage(QStringLiteral("客户端断开连接：%1")
                        .arg(m_name.isEmpty() ? QStringLiteral("未命名") : m_name));
    emit disconnected(this);
}
