#ifndef CHATCLIENT_H
#define CHATCLIENT_H

#include <QWidget>
#include <QJsonObject>

class QTcpSocket;
class QTextEdit;
class QListWidget;
class QLineEdit;
class QPushButton;
class QComboBox;
class QLabel;

class ChatClient : public QWidget
{
    Q_OBJECT
public:
    explicit ChatClient(QWidget *parent = nullptr);
    void autoConnect(const QString &name, quint16 port);

private slots:
    void onConnectClicked();
    void onSendClicked();
    void onReadyRead();
    void onConnected();
    void onDisconnected();
    void onErrorOccurred();

protected:
    void closeEvent(QCloseEvent *event) override;

private:
    void setupUi();
    void appendMessage(const QString &text);
    void setConnected(bool connected, const QString &reason = QString());
    void sendJson(const QJsonObject &obj);
    void handleMessage(const QJsonObject &obj);

    QTcpSocket *m_socket = nullptr;
    QByteArray m_buffer;
    bool m_connected = false;
    QString m_selfName;

    QLineEdit *m_nameEdit = nullptr;
    QLineEdit *m_portEdit = nullptr;
    QLineEdit *m_msgEdit = nullptr;
    QPushButton *m_connectBtn = nullptr;
    QPushButton *m_sendBtn = nullptr;
    QListWidget *m_userList = nullptr;
    QComboBox *m_targetCombo = nullptr;
    QTextEdit *m_chatEdit = nullptr;
    QLabel *m_stateLabel = nullptr;
};

#endif // CHATCLIENT_H
