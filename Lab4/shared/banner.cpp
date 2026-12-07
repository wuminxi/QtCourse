#include "banner.h"

#include <QPainter>
#include <QPainterPath>
#include <QLinearGradient>
#include <QFont>

Banner::Banner(const QString &title, const QString &subtitle, QWidget *parent)
    : QWidget(parent), m_title(title), m_subtitle(subtitle)
{
    setMinimumHeight(86);
    setMaximumHeight(96);
}

void Banner::paintEvent(QPaintEvent *)
{
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing);

    QLinearGradient gradient(0, 0, width(), height());
    gradient.setColorAt(0.0, QColor("#dbeafe"));
    gradient.setColorAt(1.0, QColor("#e0e7ff"));
    p.setBrush(gradient);
    p.setPen(Qt::NoPen);
    p.drawRoundedRect(rect(), 14, 14);

    // 装饰气泡插画：大小不一的圆形与对话气泡
    p.setBrush(QColor("#93c5fd"));
    p.drawEllipse(width() - 150, 18, 34, 34);
    p.setBrush(QColor("#bfdbfe"));
    p.drawEllipse(width() - 104, 34, 22, 22);
    p.setBrush(QColor("#60a5fa"));
    p.drawEllipse(width() - 66, 22, 16, 16);

    QPainterPath bubble;
    const QRectF r(width() - 196, 24, 58, 34);
    bubble.addRoundedRect(r, 10, 10);
    QPainterPath tail;
    tail.moveTo(r.left() + 14, r.bottom() - 2);
    tail.lineTo(r.left() + 4, r.bottom() + 10);
    tail.lineTo(r.left() + 24, r.bottom() - 2);
    bubble.addPath(tail);
    p.setBrush(QColor("#ffffff"));
    p.setPen(QColor("#93c5fd"));
    p.drawPath(bubble);
    p.setPen(QColor("#3b82f6"));
    p.setFont(QFont("Microsoft YaHei", 10, QFont::Bold));
    p.drawText(r, Qt::AlignCenter, "Hi");

    // 标题与副标题
    p.setPen(QColor("#1e3a8a"));
    QFont titleFont("Microsoft YaHei", 15, QFont::Bold);
    p.setFont(titleFont);
    p.drawText(24, 38, m_title);
    p.setPen(QColor("#475569"));
    QFont subFont("Microsoft YaHei", 9);
    p.setFont(subFont);
    p.drawText(24, 62, m_subtitle);
}
