#ifndef PATIENTPAGE_H
#define PATIENTPAGE_H

#include <QWidget>
#include <QStringList>

class QTableView;
class QSqlTableModel;
class QLineEdit;
class QLabel;
class QPushButton;
class PatientDelegate;

// 患者管理页：QSqlTableModel + 自定义代理 + QSqlQuery 通用查询
class PatientPage : public QWidget
{
    Q_OBJECT
public:
    explicit PatientPage(QWidget *parent = nullptr);

    QSqlTableModel *model() const { return m_model; }
    QTableView *view() const { return m_view; }
    QLineEdit *searchEdit() const { return m_searchEdit; }
    QLabel *resultLabel() const { return m_resultLabel; }

    int patientCountInDatabase() const;
    bool addPatient(const QStringList &values, QString *errorMessage = nullptr);
    bool updatePatient(int row, const QStringList &values, QString *errorMessage = nullptr);
    bool deletePatient(int row, QString *errorMessage = nullptr);
    void refresh();

public slots:
    void doSearch();
    void clearSearch();

signals:
    void statusMessage(const QString &text);

private:
    void buildUi();
    void openAddDialog();
    void openEditDialog();
    void deleteSelected();

    QTableView *m_view = nullptr;
    QSqlTableModel *m_model = nullptr;
    QLineEdit *m_searchEdit = nullptr;
    QLabel *m_resultLabel = nullptr;
    PatientDelegate *m_delegate = nullptr;
    QString m_lastKeyword;
};

#endif // PATIENTPAGE_H
