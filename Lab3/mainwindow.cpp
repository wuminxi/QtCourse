#include "mainwindow.h"

#include "database.h"
#include "patientpage.h"
#include "recordpage.h"

#include <QFrame>
#include <QHBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QSqlQuery>
#include <QStackedWidget>
#include <QStatusBar>
#include <QVBoxLayout>

MainWindow::MainWindow(const QString &userId, const QString &userName, QWidget *parent)
    : QMainWindow(parent), m_userId(userId), m_userName(userName)
{
    setWindowTitle(QStringLiteral("医院诊疗信息管理系统 - 吴敏希 2024414290132"));
    resize(1080, 720);
    setMinimumSize(940, 640);
    buildUi(userName);
    updateHeader(0);
}

void MainWindow::buildUi(const QString &userName)
{
    auto *central = new QWidget(this);
    auto *root = new QVBoxLayout(central);
    root->setContentsMargins(0, 0, 0, 0);
    root->setSpacing(0);

    // 顶部工具栏：全部控件由代码创建（QLabel、QPushButton、弹簧）
    auto *header = new QWidget(central);
    header->setObjectName(QStringLiteral("headerBar"));
    header->setFixedHeight(54);
    auto *headerLayout = new QHBoxLayout(header);
    headerLayout->setContentsMargins(14, 8, 16, 8);
    headerLayout->setSpacing(12);

    m_backButton = new QPushButton(QStringLiteral("← 返回"), header);
    m_backButton->setObjectName(QStringLiteral("backButton"));
    m_backButton->setCursor(Qt::PointingHandCursor);

    m_titleLabel = new QLabel(header);
    m_titleLabel->setObjectName(QStringLiteral("pageTitle"));
    m_titleLabel->setAlignment(Qt::AlignCenter);
    m_titleLabel->setMinimumWidth(280);

    m_userLabel = new QLabel(QStringLiteral("当前用户：%1").arg(userName), header);
    m_userLabel->setObjectName(QStringLiteral("devLabel"));

    headerLayout->addWidget(m_backButton);
    headerLayout->addStretch(1);
    headerLayout->addWidget(m_titleLabel);
    headerLayout->addStretch(1);
    headerLayout->addWidget(m_userLabel);

    root->addWidget(header);

    m_stack = new QStackedWidget(central);
    m_welcomePage = buildWelcomePage();
    m_departmentPage = new RecordPage(QStringLiteral("科室信息管理"), QStringLiteral("Department"),
                                      {QStringLiteral("科室编号"), QStringLiteral("科室名称")},
                                      {{QStringLiteral("ID"), QStringLiteral("科室编号："), true},
                                       {QStringLiteral("NAME"), QStringLiteral("科室名称："), true}},
                                      central);
    m_doctorPage = new RecordPage(QStringLiteral("医生信息管理"), QStringLiteral("Doctor"),
                                  {QStringLiteral("医生编号"), QStringLiteral("工号"),
                                   QStringLiteral("姓名"), QStringLiteral("科室编号")},
                                  {{QStringLiteral("ID"), QStringLiteral("医生编号："), true},
                                   {QStringLiteral("EMPLOYEE_NO"), QStringLiteral("工号："), true},
                                   {QStringLiteral("NAME"), QStringLiteral("姓名："), true},
                                   {QStringLiteral("DEPARTMENT_ID"), QStringLiteral("所属科室编号："), true}},
                                  central);
    m_patientPage = new PatientPage(central);

    m_stack->addWidget(m_welcomePage);      // 0
    m_stack->addWidget(m_departmentPage);   // 1
    m_stack->addWidget(m_doctorPage);       // 2
    m_stack->addWidget(m_patientPage);      // 3
    root->addWidget(m_stack, 1);

    setCentralWidget(central);

    statusBar()->showMessage(QStringLiteral("开发者：吴敏希　学号：2024414290132　"
                                            "班级：2024级软卓2班　|　数据库：SQLite（Qt SQL 模块）"));

    connect(m_backButton, &QPushButton::clicked, this, &MainWindow::goBack);
    connect(m_departmentPage, &RecordPage::statusMessage, this, [this](const QString &text) {
        statusBar()->showMessage(text, 8000);
    });
    connect(m_doctorPage, &RecordPage::statusMessage, this, [this](const QString &text) {
        statusBar()->showMessage(text, 8000);
    });
    connect(m_patientPage, &PatientPage::statusMessage, this, [this](const QString &text) {
        statusBar()->showMessage(text, 8000);
    });
}

QWidget *MainWindow::buildWelcomePage()
{
    auto *page = new QWidget;
    auto *layout = new QVBoxLayout(page);
    layout->setContentsMargins(48, 40, 48, 30);
    layout->setSpacing(0);

    auto *title = new QLabel(QStringLiteral("欢迎使用诊疗测试系统"), page);
    title->setObjectName(QStringLiteral("welcomeTitle"));
    title->setAlignment(Qt::AlignCenter);

    auto *subTitle = new QLabel(QStringLiteral("Hospital Information Management System · "
                                               "View / Model 架构演示"), page);
    subTitle->setObjectName(QStringLiteral("welcomeSubTitle"));
    subTitle->setAlignment(Qt::AlignCenter);

    layout->addWidget(title);
    layout->addSpacing(8);
    layout->addWidget(subTitle);
    layout->addSpacing(18);

    // 统计信息：直接查询数据库，保证与数据表一致
    int patientCount = 0;
    int doctorCount = 0;
    int departmentCount = 0;
    QSqlQuery query(Database::instance().db());
    if (query.exec(QStringLiteral("SELECT COUNT(*) FROM Patient")) && query.next())
        patientCount = query.value(0).toInt();
    if (query.exec(QStringLiteral("SELECT COUNT(*) FROM Doctor")) && query.next())
        doctorCount = query.value(0).toInt();
    if (query.exec(QStringLiteral("SELECT COUNT(*) FROM Department")) && query.next())
        departmentCount = query.value(0).toInt();

    auto *stats = new QLabel(QStringLiteral("当前数据库：%1 位患者　%2 位医生　%3 个科室")
                                 .arg(patientCount)
                                 .arg(doctorCount)
                                 .arg(departmentCount),
                             page);
    stats->setObjectName(QStringLiteral("welcomeSubTitle"));
    stats->setAlignment(Qt::AlignCenter);
    layout->addWidget(stats);
    layout->addSpacing(34);

    auto *cards = new QHBoxLayout;
    cards->setSpacing(28);
    cards->setAlignment(Qt::AlignCenter);

    const QStringList names = {QStringLiteral("科室管理"), QStringLiteral("医生管理"),
                               QStringLiteral("患者管理")};
    const QStringList counts = {QStringLiteral("共 %1 个科室").arg(departmentCount),
                                QStringLiteral("共 %1 位医生").arg(doctorCount),
                                QStringLiteral("共 %1 位患者").arg(patientCount)};
    for (int i = 0; i < names.size(); ++i) {
        auto *button = new QPushButton(QStringLiteral("%1\n%2").arg(names.at(i), counts.at(i)), page);
        button->setObjectName(QStringLiteral("navButton"));
        button->setCursor(Qt::PointingHandCursor);
        button->setFlat(false);
        cards->addWidget(button);
        connect(button, &QPushButton::clicked, this, [this, i]() { showPage(i + 1); });
    }
    layout->addLayout(cards);
    layout->addStretch(1);

    auto *devCard = new QFrame(page);
    devCard->setObjectName(QStringLiteral("sectionCard"));
    auto *devLayout = new QVBoxLayout(devCard);
    devLayout->setContentsMargins(20, 14, 20, 14);
    devLayout->setSpacing(4);
    auto *devTitle = new QLabel(QStringLiteral("开发者信息"), devCard);
    devTitle->setStyleSheet(QStringLiteral("font-weight:bold;color:#16407e;"));
    auto *devInfo = new QLabel(QStringLiteral("姓名：吴敏希　　学号：2024414290132　　"
                                              "班级：2024级软卓2班　　实验：实验三 QtSQL 数据库模块与 View/Model 结构"),
                               devCard);
    devInfo->setObjectName(QStringLiteral("hintLabel"));
    devLayout->addWidget(devTitle);
    devLayout->addWidget(devInfo);
    layout->addWidget(devCard);

    return page;
}

void MainWindow::showPage(int index)
{
    if (index < 0 || index >= m_stack->count())
        return;
    m_stack->setCurrentIndex(index);
    updateHeader(index);

    if (index == 3)
        m_patientPage->refresh();
    else if (index == 1)
        m_departmentPage->refresh();
    else if (index == 2)
        m_doctorPage->refresh();
}

int MainWindow::currentPage() const
{
    return m_stack->currentIndex();
}

void MainWindow::goBack()
{
    showPage(0);
}

void MainWindow::updateHeader(int pageIndex)
{
    const QStringList titles = {QStringLiteral("欢迎使用诊疗测试系统"),
                                QStringLiteral("科室信息管理"),
                                QStringLiteral("医生信息管理"),
                                QStringLiteral("患者信息管理")};
    m_titleLabel->setText(titles.value(pageIndex));
    m_backButton->setEnabled(pageIndex != 0);
}
