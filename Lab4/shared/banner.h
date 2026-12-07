#ifndef BANNER_H
#define BANNER_H

#include <QWidget>

class Banner : public QWidget
{
    Q_OBJECT
public:
    explicit Banner(const QString &title, const QString &subtitle, QWidget *parent = nullptr);

protected:
    void paintEvent(QPaintEvent *event) override;

private:
    QString m_title;
    QString m_subtitle;
};

#endif // BANNER_H
