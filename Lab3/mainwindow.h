#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QString>

class QStackedWidget;
class QLabel;
class QPushButton;
class QWidget;
class PatientPage;
class RecordPage;

// 主窗口：QStackedWidget 管理欢迎页、科室页、医生页、患者页，工具栏由代码创建
class MainWindow : public QMainWindow
{
    Q_OBJECT
public:
    explicit MainWindow(const QString &userId, const QString &userName, QWidget *parent = nullptr);

    void showPage(int index);
    int currentPage() const;

    PatientPage *patientPage() const { return m_patientPage; }
    RecordPage *departmentPage() const { return m_departmentPage; }
    RecordPage *doctorPage() const { return m_doctorPage; }

    QPushButton *backButton() const { return m_backButton; }
    QLabel *pageTitleLabel() const { return m_titleLabel; }

public slots:
    void goBack();

private:
    void buildUi(const QString &userName);
    QWidget *buildWelcomePage();
    void updateHeader(int pageIndex);

    QStackedWidget *m_stack = nullptr;
    QLabel *m_titleLabel = nullptr;
    QLabel *m_userLabel = nullptr;
    QPushButton *m_backButton = nullptr;

    QWidget *m_welcomePage = nullptr;
    PatientPage *m_patientPage = nullptr;
    RecordPage *m_departmentPage = nullptr;
    RecordPage *m_doctorPage = nullptr;

    QString m_userId;
    QString m_userName;
};

#endif // MAINWINDOW_H
