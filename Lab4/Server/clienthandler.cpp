#include "clienthandler.h"

#include <QTcpSocket>
#include <QJsonDocument>
#include <QJsonObject>

ClientHandler::ClientHandler(qintptr socketDescriptor, QObject *parent)
    : QObject(parent)
{
    Q_UNUSED(socketDescriptor)
    // 阶段三创建 socket 并绑定描述符
}

void ClientHandler::sendJson(const QJsonObject &obj)
{
    Q_UNUSED(obj)
}

void ClientHandler::onReadyRead() {}

void ClientHandler::onDisconnected() {}
