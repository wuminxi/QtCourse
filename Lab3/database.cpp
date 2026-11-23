#include "database.h"

#include <QDateTime>
#include <QSqlError>
#include <QSqlQuery>
#include <QUuid>
#include <QVariant>

Database::Database(QObject *parent) : QObject(parent)
{
}

Database::~Database()
{
    close();
}

Database &Database::instance()
{
    static Database inst;
    return inst;
}

QSqlDatabase Database::db() const
{
    return QSqlDatabase::database(m_connectionName);
}

bool Database::open(const QString &path, QString *errorMessage)
{
    if (!QSqlDatabase::isDriverAvailable(QStringLiteral("QSQLITE"))) {
        if (errorMessage)
            *errorMessage = QStringLiteral("当前 Qt 运行环境缺少 QSQLITE 驱动（plugins/sqldrivers/qsqlite.dll）");
        return false;
    }

    if (m_connectionName.isEmpty())
        m_connectionName = QStringLiteral("hospital_connection");

    if (!QSqlDatabase::contains(m_connectionName))
        QSqlDatabase::addDatabase(QStringLiteral("QSQLITE"), m_connectionName);

    QSqlDatabase database = QSqlDatabase::database(m_connectionName);
    database.setDatabaseName(path);

    if (!database.open()) {
        if (errorMessage)
            *errorMessage = QStringLiteral("数据库连接失败：%1\n数据库文件：%2")
                                .arg(database.lastError().text(), path);
        return false;
    }

    QSqlQuery pragma(database);
    pragma.exec(QStringLiteral("PRAGMA foreign_keys = ON"));

    if (!createTables(errorMessage))
        return false;

    seedData();
    return true;
}

void Database::close()
{
    if (m_connectionName.isEmpty())
        return;
    if (QSqlDatabase::contains(m_connectionName)) {
        QSqlDatabase database = QSqlDatabase::database(m_connectionName, false);
        if (database.isOpen())
            database.close();
    }
    QSqlDatabase::removeDatabase(m_connectionName);
    m_connectionName.clear();
}

bool Database::createTables(QString *errorMessage)
{
    struct TableDef {
        const char *name;
        const char *sql;
    };

    const QList<TableDef> tables = {
        {"Department",
         "CREATE TABLE IF NOT EXISTS Department ("
         "ID TEXT(32) PRIMARY KEY NOT NULL,"
         "NAME TEXT(30) NOT NULL)"},
        {"Doctor",
         "CREATE TABLE IF NOT EXISTS Doctor ("
         "ID TEXT(32) PRIMARY KEY NOT NULL,"
         "EMPLOYEE_NO TEXT(20) NOT NULL,"
         "NAME TEXT(30) NOT NULL,"
         "DEPARTMENT_ID TEXT(32),"
         "FOREIGN KEY (DEPARTMENT_ID) REFERENCES Department(ID))"},
        {"Patient",
         "CREATE TABLE IF NOT EXISTS Patient ("
         "ID TEXT(32) PRIMARY KEY NOT NULL,"
         "ID_CARD TEXT(20),"
         "NAME TEXT(30) NOT NULL,"
         "SEX INTEGER DEFAULT 1,"
         "DOB TEXT(10),"
         "HEIGHT REAL DEFAULT 0,"
         "WEIGHT REAL DEFAULT 0,"
         "MOBILE_PHONE TEXT(11),"
         "AGE INTEGER DEFAULT 0,"
         "CREATED_TIMESTAMP TEXT(19))"},
        {"User",
         "CREATE TABLE IF NOT EXISTS \"User\" ("
         "ID TEXT(32) PRIMARY KEY NOT NULL,"
         "FULLNAME TEXT(30) NOT NULL,"
         "USERNAME TEXT(30) NOT NULL,"
         "\"PASSWORD\" TEXT(30) NOT NULL)"},
        {"History",
         "CREATE TABLE IF NOT EXISTS History ("
         "ID TEXT(32) PRIMARY KEY NOT NULL,"
         "USER_ID TEXT(32),"
         "EVENT TEXT(120),"
         "TIMESTAMP TEXT(19),"
         "FOREIGN KEY (USER_ID) REFERENCES \"User\"(ID))"},
    };

    QSqlQuery query(db());
    for (const TableDef &table : tables) {
        if (!query.exec(QString::fromLatin1(table.sql))) {
            if (errorMessage)
                *errorMessage = QStringLiteral("创建数据表 %1 失败：%2")
                                    .arg(QString::fromLatin1(table.name), query.lastError().text());
            return false;
        }
    }

    // 索引：加速按姓名、手机号的通用查询
    query.exec(QStringLiteral("CREATE INDEX IF NOT EXISTS idx_patient_name ON Patient(NAME)"));
    query.exec(QStringLiteral("CREATE INDEX IF NOT EXISTS idx_patient_phone ON Patient(MOBILE_PHONE)"));
    return true;
}

void Database::seedData()
{
    QSqlQuery query(db());

    query.exec(QStringLiteral("SELECT COUNT(*) FROM \"User\""));
    if (query.next() && query.value(0).toInt() == 0) {
        const QStringList users = {
            QStringLiteral("INSERT INTO \"User\"(ID, FULLNAME, USERNAME, \"PASSWORD\") VALUES"
                           "('U001','系统管理员','admin','123456')"),
            QStringLiteral("INSERT INTO \"User\"(ID, FULLNAME, USERNAME, \"PASSWORD\") VALUES"
                           "('U002','李国华','doctor','123456')"),
            QStringLiteral("INSERT INTO \"User\"(ID, FULLNAME, USERNAME, \"PASSWORD\") VALUES"
                           "('U003','吴敏希','wuminxi','2024414290132')"),
        };
        for (const QString &sql : users)
            query.exec(sql);
    }

    query.exec(QStringLiteral("SELECT COUNT(*) FROM Department"));
    if (query.next() && query.value(0).toInt() == 0) {
        const QStringList departments = {
            QStringLiteral("('D01','内科')"),
            QStringLiteral("('D02','外科')"),
            QStringLiteral("('D03','儿科')"),
            QStringLiteral("('D04','骨科')"),
        };
        QString sql = QStringLiteral("INSERT INTO Department(ID, NAME) VALUES ");
        sql += departments.join(QStringLiteral(","));
        query.exec(sql);
    }

    query.exec(QStringLiteral("SELECT COUNT(*) FROM Doctor"));
    if (query.next() && query.value(0).toInt() == 0) {
        const QStringList doctors = {
            QStringLiteral("('DOC01','E1001','李国华','D01')"),
            QStringLiteral("('DOC02','E1002','陈志远','D02')"),
            QStringLiteral("('DOC03','E1003','赵晓彤','D03')"),
            QStringLiteral("('DOC04','E1004','周建明','D04')"),
            QStringLiteral("('DOC05','E1005','孙雅静','D01')"),
        };
        QString sql = QStringLiteral("INSERT INTO Doctor(ID, EMPLOYEE_NO, NAME, DEPARTMENT_ID) VALUES ");
        sql += doctors.join(QStringLiteral(","));
        query.exec(sql);
    }

    query.exec(QStringLiteral("SELECT COUNT(*) FROM Patient"));
    if (query.next() && query.value(0).toInt() == 0) {
        const QStringList patients = {
            QStringLiteral("('P0001','441900199805123412','张伟',1,'1998/05/12',176.5,72.0,'13800138001',27,'2026-11-23 09:10:00')"),
            QStringLiteral("('P0002','441900200103084625','李娜',0,'2001/03/08',163.0,52.5,'13900139002',25,'2026-11-23 09:16:00')"),
            QStringLiteral("('P0003','441900197611204319','王强',1,'1976/11/20',170.0,80.0,'13700137003',50,'2026-11-23 09:25:00')"),
            QStringLiteral("('P0004','441900199312051873','陈静',0,'1993/12/05',158.0,48.0,'13600136004',32,'2026-11-23 09:38:00')"),
            QStringLiteral("('P0005','441900201005162211','刘洋',1,'2010/05/16',150.0,40.0,'13500135005',16,'2026-11-23 09:52:00')"),
            QStringLiteral("('P0006','441900198709231426','赵敏',0,'1987/09/23',165.0,56.0,'13400134006',39,'2026-11-23 10:05:00')"),
            QStringLiteral("('P0007','441900199901307712','孙磊',1,'1999/01/30',182.0,76.0,'13300133007',27,'2026-11-23 10:21:00')"),
            QStringLiteral("('P0008','441900196805041025','周丽',0,'1968/05/04',155.0,60.0,'13200132008',58,'2026-11-23 10:33:00')"),
            QStringLiteral("('P0009','441900200208178834','吴迪',1,'2002/08/17',178.0,68.0,'13100131009',24,'2026-11-23 10:47:00')"),
            QStringLiteral("('P0010','441900201407211236','郑小雨',0,'2014/07/21',138.0,32.0,'13000130010',12,'2026-11-23 11:02:00')"),
        };
        QString sql = QStringLiteral("INSERT INTO Patient(ID, ID_CARD, NAME, SEX, DOB, HEIGHT, WEIGHT, "
                                     "MOBILE_PHONE, AGE, CREATED_TIMESTAMP) VALUES ");
        sql += patients.join(QStringLiteral(","));
        query.exec(sql);
    }
}

QString Database::newId()
{
    return QUuid::createUuid().toString(QUuid::WithoutBraces).left(32);
}

bool Database::verifyUser(const QString &username, const QString &password,
                          QString *userId, QString *fullName)
{
    QSqlQuery query(db());
    query.prepare(QStringLiteral("SELECT ID, FULLNAME FROM \"User\" "
                                 "WHERE USERNAME = ? AND \"PASSWORD\" = ?"));
    query.addBindValue(username);
    query.addBindValue(password);
    if (!query.exec()) {
        return false;
    }
    if (query.next()) {
        if (userId)
            *userId = query.value(0).toString();
        if (fullName)
            *fullName = query.value(1).toString();
        return true;
    }
    return false;
}

void Database::logEvent(const QString &userId, const QString &event)
{
    QSqlQuery query(db());
    query.prepare(QStringLiteral("INSERT INTO History(ID, USER_ID, EVENT, TIMESTAMP) "
                                 "VALUES(?, ?, ?, ?)"));
    query.addBindValue(newId());
    query.addBindValue(userId.isEmpty() ? QStringLiteral("U001") : userId);
    query.addBindValue(event.left(120));
    query.addBindValue(QDateTime::currentDateTime().toString(QStringLiteral("yyyy-MM-dd HH:mm:ss")));
    query.exec();
}
