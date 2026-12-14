#pragma once

#include "theme.h"

#include <QFrame>
#include <QLabel>
#include <QPainter>

namespace panel {

// Paint inside the existing stylesheet border, without changing layout metrics.
inline void recess(QWidget *widget)
{
    QPainter p(widget);
    p.setRenderHint(QPainter::Antialiasing);
    const QRectF r = QRectF(widget->rect()).adjusted(2.5, 2.5, -2.5, -2.5);
    QLinearGradient lip(0, r.top(), 0, r.bottom());
    lip.setColorAt(0, QColor(0, 0, 0, 125));
    lip.setColorAt(0.35, QColor(0, 0, 0, 52));
    lip.setColorAt(1, QColor(255, 255, 255, 44));
    p.setPen(QPen(lip, 1));
    p.drawRoundedRect(r, 7, 7);
}

class Card final : public QFrame {
public:
    using QFrame::QFrame;
protected:
    void paintEvent(QPaintEvent *event) override {
        QFrame::paintEvent(event);
        recess(this);
    }
};

inline void glass(QPainter &p, const QRect &bounds)
{
    const QRectF r = QRectF(bounds).adjusted(1, 1, -1, -1);
    QColor ink = theme::color("#72dcff");
    QLinearGradient face(0, r.top(), 0, r.bottom());
    face.setColorAt(0, QColor(0, 0, 0, 88));
    face.setColorAt(0.10, QColor(255, 255, 255, 24));
    face.setColorAt(0.42, QColor(255, 255, 255, 8));
    ink.setAlpha(8);
    face.setColorAt(0.44, ink);
    ink.setAlpha(22);
    face.setColorAt(0.90, ink);
    face.setColorAt(1, QColor(0, 0, 0, 42));
    p.save();
    p.setRenderHint(QPainter::Antialiasing);
    p.setBrush(face);
    p.setPen(Qt::NoPen);
    p.drawRoundedRect(r, 3, 3);
    p.restore();
}

inline void digits(QPainter &p, QPointF origin, const QString &text)
{
    p.save();
    p.setOpacity(0.075);
    const QFontMetricsF fm(p.font(), p.device());
    for (int i = 0; i < text.size(); ++i) {
        if (text[i].isDigit())
            p.drawText(origin + QPointF(fm.horizontalAdvance(text, i), 0), QStringLiteral("8"));
    }
    p.restore();
    p.drawText(origin, text);
}

class Display final : public QLabel {
public:
    using QLabel::QLabel;
protected:
    void paintEvent(QPaintEvent *event) override {
        QFrame::paintEvent(event);
        QPainter p(this);
        glass(p, rect());
        if (text().isEmpty())
            return;
        p.setPen(palette().color(foregroundRole()));
        const QFontMetricsF fm(font(), this);
        const QRectF area(contentsRect());
        p.setClipRect(area);
        digits(p, QPointF(area.center().x() - fm.horizontalAdvance(text()) / 2,
                          area.center().y() - fm.tightBoundingRect(text()).center().y()), text());
    }
};

class Badge final : public QLabel {
public:
    using QLabel::QLabel;
protected:
    void paintEvent(QPaintEvent *) override {
        QPainter p(this);
        p.setRenderHint(QPainter::Antialiasing);
        const QRectF r = QRectF(rect()).adjusted(0.5, 0.5, -0.5, -0.5);
        QLinearGradient metal(0, 0, 0, height());
        metal.setColorAt(0, QColor("#fbfdff"));
        metal.setColorAt(0.47, QColor("#bdcbd3"));
        metal.setColorAt(0.52, QColor("#91a3ae"));
        metal.setColorAt(1, QColor("#dce6ec"));
        p.setPen(QPen(metal, 1));
        p.setBrush(QColor("#16222c"));
        p.drawRoundedRect(r, 5, 5);
        p.setPen(QPen(metal, 1));
        p.drawText(rect(), Qt::AlignCenter, text());
    }
};

} // namespace panel
