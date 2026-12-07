#ifndef CLIENTHANDLER_H
#define CLIENTHANDLER_H

#include <QObject>
#include <QJsonObject>
#include <QtGlobal>

class QTcpSocket;

class ClientHandler : public QObject
{
    Q_OBJECT
public:
    explicit ClientHandler(QTcpSocket *socket, QObject *parent = nullptr);

    QString name() const { return m_name; }
    void setName(const QString &name) { m_name = name; }

public slots:
    void sendJson(const QJsonObject &obj);

signals:
    void messageReceived(ClientHandler *sender, const QJsonObject &obj);
    void disconnected(ClientHandler *handler);
    void logMessage(const QString &msg);

public slots:
    void onReadyRead();
    void onDisconnected();

private:
    QTcpSocket *m_socket = nullptr;
    QString m_name;
    QByteArray m_buffer;
};

#endif // CLIENTHANDLER_H
