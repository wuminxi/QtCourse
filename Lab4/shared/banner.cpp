#include "banner.h"

#include <QPainter>
#include <QPainterPath>
#include <QLinearGradient>
#include <QFont>
#include <cmath>

Banner::Banner(const QString &title, const QString &subtitle, QWidget *parent)
    : QWidget(parent), m_title(title), m_subtitle(subtitle)
{
    setMinimumHeight(100);
    setMaximumHeight(108);
}

static QPainterPath starPath(const QPointF &center, double r)
{
    QPainterPath path;
    for (int i = 0; i < 8; ++i) {
        double angle = i * M_PI / 4.0;
        double rad = (i % 2 == 0) ? r : r * 0.4;
        QPointF pt(center.x() + rad * cos(angle), center.y() - rad * sin(angle));
        if (i == 0)
            path.moveTo(pt);
        else
            path.lineTo(pt);
    }
    path.closeSubpath();
    return path;
}

void Banner::paintEvent(QPaintEvent *)
{
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing);

    // 渐变底色
    QLinearGradient gradient(0, 0, width(), height());
    gradient.setColorAt(0.0, QColor("#dbeafe"));
    gradient.setColorAt(1.0, QColor("#e0e7ff"));
    p.setBrush(gradient);
    p.setPen(Qt::NoPen);
    p.drawRoundedRect(rect(), 16, 16);

    const int W = width();

    auto circle = [&](const QPointF &c, double r) { p.drawEllipse(c, r, r); };

    // 点缀星星与小圆点
    p.setBrush(QColor("#fbbf24"));
    p.setPen(Qt::NoPen);
    p.drawPath(starPath(QPointF(W - 232.0, 20.0), 6.0));
    p.setBrush(QColor("#93c5fd"));
    circle(QPointF(W - 224.0, 74.0), 4.0);
    p.setBrush(QColor("#c4b5fd"));
    circle(QPointF(W - 46.0, 76.0), 5.0);

    // 后层小气泡：省略号
    QPainterPath bubble2;
    const QRectF r2(W - 92.0, 58.0, 42.0, 26.0);
    bubble2.addRoundedRect(r2, 9, 9);
    QPainterPath tail2;
    tail2.moveTo(r2.right() - 16.0, r2.bottom() - 2.0);
    tail2.lineTo(r2.right() - 4.0, r2.bottom() + 9.0);
    tail2.lineTo(r2.right() - 24.0, r2.bottom() - 2.0);
    bubble2.addPath(tail2);
    p.setBrush(QColor("#ffffff"));
    p.setPen(QColor("#bfdbfe"));
    p.drawPath(bubble2);
    p.setPen(QColor("#60a5fa"));
    p.setFont(QFont("Microsoft YaHei", 9, QFont::Bold));
    p.drawText(r2, Qt::AlignCenter, "···");

    // 主气泡：Hi!
    QPainterPath bubble1;
    const QRectF r1(W - 150.0, 16.0, 58.0, 34.0);
    bubble1.addRoundedRect(r1, 11, 11);
    QPainterPath tail1;
    tail1.moveTo(r1.left() + 16.0, r1.bottom() - 2.0);
    tail1.lineTo(r1.left() + 5.0, r1.bottom() + 10.0);
    tail1.lineTo(r1.left() + 26.0, r1.bottom() - 2.0);
    bubble1.addPath(tail1);
    p.setBrush(QColor("#ffffff"));
    p.setPen(QColor("#93c5fd"));
    p.drawPath(bubble1);
    p.setPen(QColor("#3b82f6"));
    p.setFont(QFont("Microsoft YaHei", 10, QFont::Bold));
    p.drawText(r1, Qt::AlignCenter, "Hi!");

    // 机器人吉祥物
    const QRectF head(W - 208.0, 30.0, 60.0, 52.0);
    // 天线
    p.setPen(QPen(QColor("#3b82f6"), 2));
    p.drawLine(QPointF(head.center().x(), head.top()),
               QPointF(head.center().x(), head.top() - 12.0));
    p.setBrush(QColor("#fbbf24"));
    p.setPen(Qt::NoPen);
    circle(QPointF(head.center().x(), head.top() - 15.0), 5.0);
    // 耳朵
    p.setBrush(QColor("#93c5fd"));
    circle(QPointF(head.left() - 4.0, head.center().y()), 5.0);
    circle(QPointF(head.right() + 4.0, head.center().y()), 5.0);
    // 头部
    p.setBrush(QColor("#ffffff"));
    p.setPen(QColor("#3b82f6"));
    p.drawRoundedRect(head, 16, 16);
    // 眼睛
    p.setBrush(QColor("#1e3a8a"));
    p.setPen(Qt::NoPen);
    circle(QPointF(head.left() + 19.0, head.center().y() - 4.0), 5.0);
    circle(QPointF(head.left() + 41.0, head.center().y() - 4.0), 5.0);
    p.setBrush(QColor("#ffffff"));
    circle(QPointF(head.left() + 20.5, head.center().y() - 5.5), 1.8);
    circle(QPointF(head.left() + 42.5, head.center().y() - 5.5), 1.8);
    // 微笑
    p.setPen(QPen(QColor("#1e3a8a"), 2));
    p.setBrush(Qt::NoBrush);
    p.drawArc(QRectF(head.left() + 18.0, head.center().y() + 2.0, 24.0, 14.0),
              200 * 16, 140 * 16);

    // 标题与副标题
    p.setPen(QColor("#1e3a8a"));
    QFont titleFont("Microsoft YaHei", 16, QFont::Bold);
    p.setFont(titleFont);
    p.drawText(26, 42, m_title);
    p.setPen(QColor("#475569"));
    QFont subFont("Microsoft YaHei", 9);
    p.setFont(subFont);
    p.drawText(26, 68, m_subtitle);
}
