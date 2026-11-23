#ifndef DATABASE_H
#define DATABASE_H

#include <QObject>
#include <QSqlDatabase>
#include <QString>

// 数据库单例：负责连接、建表、初始化数据以及用户校验、操作日志写入
class Database : public QObject
{
    Q_OBJECT
public:
    static Database &instance();

    bool open(const QString &path, QString *errorMessage = nullptr);
    void close();

    QSqlDatabase db() const;

    bool verifyUser(const QString &username, const QString &password,
                    QString *userId = nullptr, QString *fullName = nullptr);

    void logEvent(const QString &userId, const QString &event);

    static QString newId();

private:
    explicit Database(QObject *parent = nullptr);
    ~Database() override;

    bool createTables(QString *errorMessage);
    void seedData();

    QString m_connectionName;
};

#endif // DATABASE_H
