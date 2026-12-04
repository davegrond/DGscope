#pragma once

#include <QDial>
#include <QMouseEvent>
#include <QPainter>
#include <QWheelEvent>

#include "theme.h"

#include <cmath>

class ScopeDial : public QDial {
public:
    explicit ScopeDial(QWidget *parent) : QDial(parent)
    {
        setFixedSize(52, 52);
        setRange(0, 59);
        setWrapping(true);
        setValue(30);
        setCursor(Qt::PointingHandCursor);
    }

    void setChannel(int channel) { m_channel = channel; }
    void setTriggerAccent() { m_triggerAccent = true; }

protected:
    void mousePressEvent(QMouseEvent *event) override
    {
        if (event->button() != Qt::LeftButton) {
            event->ignore();
            return;
        }

        setFocus(Qt::MouseFocusReason);
        m_pressPosition = localPosition(event);
        m_dragY = m_pressPosition.y();
        m_dragged = false;
        event->accept();
    }

    void mouseMoveEvent(QMouseEvent *event) override
    {
        if (!event->buttons().testFlag(Qt::LeftButton)) {
            event->ignore();
            return;
        }

        constexpr int pixelsPerStep = 6;
        const int steps = int((m_dragY - localPosition(event).y()) / pixelsPerStep);
        if (steps != 0) {
            m_dragged = true;
            m_dragY -= steps * pixelsPerStep;
            turn(steps);
        }
        event->accept();
    }

    void mouseReleaseEvent(QMouseEvent *event) override
    {
        if (event->button() != Qt::LeftButton) {
            event->ignore();
            return;
        }

        if (!m_dragged && rect().contains(localPosition(event).toPoint()))
            turn(m_pressPosition.x() < width() / 2.0 ? -1 : 1);
        event->accept();
    }

    void wheelEvent(QWheelEvent *event) override
    {
        constexpr int unitsPerStep = 120;
        const int delta = event->angleDelta().y();
        if (delta == 0) {
            event->ignore();
            return;
        }

        m_wheelRemainder += delta;
        turn(m_wheelRemainder / unitsPerStep);
        m_wheelRemainder %= unitsPerStep;
        event->accept();
    }

    void paintEvent(QPaintEvent *) override
    {
        QPainter p(this);
        p.setRenderHint(QPainter::Antialiasing);
        const QPointF centre = QRectF(rect()).center();
        p.translate(centre);
        const double radius = qMin(width(), height()) / 2.0;
        const double sweep = wrapping() ? 360.0 : 240.0;
        const double start = wrapping() ? -180.0 : -120.0;
        constexpr int markIntervals = 10;
        p.setPen(QPen(theme::color("#94a3b8"), 1.0, Qt::SolidLine, Qt::RoundCap));
        for (int i = 0; i <= markIntervals; ++i) {
            p.save();
            p.rotate(-120.0 + 240.0 * i / markIntervals);
            p.drawLine(QPointF(0, -radius + 2.6), QPointF(0, -radius + (i % 3 == 0 ? 6.0 : 4.8)));
            p.restore();
        }

        const double faceRadius = radius - 8.0;
        const QRectF faceRect(-faceRadius, -faceRadius, 2 * faceRadius, 2 * faceRadius);
        const QRectF seat = faceRect.adjusted(-2.6, -2.6, 2.6, 2.6);
        QLinearGradient recess(seat.topLeft(), seat.bottomRight());
        recess.setColorAt(0, theme::color("#111a22"));
        recess.setColorAt(1, theme::color("#708590"));
        p.setPen(Qt::NoPen);
        p.setBrush(recess);
        p.drawEllipse(seat);
        p.setBrush(theme::color(24, 38, 48, 170));
        p.drawEllipse(faceRect.translated(0.7, 1.65));

        QLinearGradient rim(faceRect.topLeft(), faceRect.bottomRight());
        rim.setColorAt(0, theme::color("#a3b4be"));
        rim.setColorAt(0.48, theme::color("#536775"));
        rim.setColorAt(1, theme::color("#182630"));
        p.setBrush(rim);
        p.drawEllipse(faceRect);

        const int range = maximum() - minimum() + (wrapping() ? 1 : 0);
        const double position = double(value() - minimum()) / qMax(1, range);
        const double angle = start + sweep * position;
        p.save();
        p.rotate(angle);
        p.setPen(QPen(theme::color("#182630"), 0.9, Qt::SolidLine, Qt::RoundCap));
        for (int tooth = 0; tooth < 18; ++tooth) {
            p.drawLine(QPointF(0, -faceRadius + 0.8), QPointF(0, -faceRadius + 3.2));
            p.rotate(20);
        }
        p.restore();

        const QRectF cap = faceRect.adjusted(3, 3, -3, -3);
        QRadialGradient face(QPointF(-5, -7), faceRadius * 1.45);
        face.setColorAt(0, theme::color("#7a929f"));
        face.setColorAt(0.43, theme::color("#536672"));
        face.setColorAt(1, theme::color("#182630"));
        p.setBrush(face);
        p.setPen(QPen(QBrush(rim), 0.8));
        p.drawEllipse(cap);

        p.save();
        p.rotate(angle);
        QColor accent = m_channel >= 0 ? theme::channel(m_channel)
            : theme::color(m_triggerAccent ? "#fb923c" : "#eef8ff");
        if (!isEnabled())
            accent.setAlpha(190);
        const QLineF pointer(0, -faceRadius + 3, 0, -faceRadius + 13);
        p.setPen(QPen(theme::color("#0b1120"), 5.0, Qt::SolidLine, Qt::RoundCap));
        p.drawLine(pointer);
        p.setPen(QPen(accent, 3.2, Qt::SolidLine, Qt::RoundCap));
        p.drawLine(pointer);
        p.restore();
        if (hasFocus()) {
            p.setPen(QPen(theme::color("#6ccce5"), 1));
            p.setBrush(Qt::NoBrush);
            p.drawEllipse(QPointF(), radius - 0.8, radius - 0.8);
        }
    }

private:
    static QPointF localPosition(const QMouseEvent *event)
    {
#if QT_VERSION >= QT_VERSION_CHECK(6, 0, 0)
        return event->position();
#else
        return event->localPos();
#endif
    }

    void turn(int steps)
    {
        if (!wrapping()) {
            setValue(qBound(minimum(), value() + steps * singleStep(), maximum()));
            return;
        }
        const int direction = steps < 0 ? -1 : 1;
        for (int i = 0; i < std::abs(steps); ++i) {
            const int next = value() + direction * singleStep();
            setValue(next < minimum() ? maximum() : next > maximum() ? minimum() : next);
        }
    }

    QPointF m_pressPosition;
    qreal m_dragY = 0;
    bool m_dragged = false;
    int m_wheelRemainder = 0;
    int m_channel = -1;
    bool m_triggerAccent = false;
};
