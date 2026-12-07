#ifndef SERVER_H
#define SERVER_H

#include <QWidget>
#include <QList>
#include <QHash>
#include <QMutex>
#include <QJsonObject>

class QTcpServer;
class QThread;
class ClientHandler;
class QTextEdit;
class QListWidget;
class QPushButton;
class QLineEdit;
class QLabel;

class Server : public QWidget
{
    Q_OBJECT
public:
    explicit Server(QWidget *parent = nullptr);
    ~Server();

public slots:
    void startServer(quint16 port);

private slots:
    void onStartStopClicked();
    void onNewConnection();
    void onMessageReceived(ClientHandler *sender, const QJsonObject &obj);
    void onHandlerDisconnected(ClientHandler *handler);

private:
    void setupUi();
    void appendLog(const QString &text);
    void setRunning(bool running);
    void refreshUserList();
    void cleanupHandler(ClientHandler *handler);
    void broadcast(const QJsonObject &obj, ClientHandler *exclude = nullptr);
    ClientHandler *findByName(const QString &name);
    void broadcastUserList();
    void stopServer();

    QTcpServer *m_tcpServer = nullptr;
    QList<ClientHandler *> m_clients;
    QHash<ClientHandler *, QThread *> m_threads;
    QMutex m_mutex;

    QLineEdit *m_portEdit = nullptr;
    QPushButton *m_startStopBtn = nullptr;
    QTextEdit *m_logEdit = nullptr;
    QListWidget *m_userList = nullptr;
    QLabel *m_stateLabel = nullptr;
    bool m_running = false;
};

#endif // SERVER_H
