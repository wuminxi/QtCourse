#include "clienthandler.h"

#include <QTcpSocket>
#include <QAbstractSocket>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonParseError>

ClientHandler::ClientHandler(QTcpSocket *socket, QObject *parent)
    : QObject(parent), m_socket(socket)
{
    m_socket->setParent(this);
    connect(m_socket, &QTcpSocket::readyRead, this, &ClientHandler::onReadyRead);
    connect(m_socket, &QTcpSocket::disconnected, this, &ClientHandler::onDisconnected);
    connect(m_socket, &QAbstractSocket::errorOccurred, this,
            [this](QAbstractSocket::SocketError) {
                emit logMessage(QStringLiteral("套接字提示：%1").arg(m_socket->errorString()));
            });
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
