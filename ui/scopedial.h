#pragma once

#include <QDial>
#include <QMouseEvent>
#include <QPainter>
#include <QTimer>
#include <QWheelEvent>

#include "theme.h"

#include <cmath>

class ScopeDial : public QDial {
public:
    explicit ScopeDial(QWidget *parent) : QDial(parent)
    {
        setFixedSize(56, 56);
        setRange(0, 59);
        setWrapping(true);
        setValue(30);
        setCursor(Qt::PointingHandCursor);
        m_turnPulse.setSingleShot(true);
        m_turnPulse.setInterval(180);
        connect(&m_turnPulse, &QTimer::timeout, this, QOverload<>::of(&ScopeDial::update));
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
        const double faceRadius = radius - 5.6;
        const QRectF disc(-faceRadius, -faceRadius, 2 * faceRadius, 2 * faceRadius);
        QColor accent = m_channel >= 0 ? theme::channel(m_channel)
            : theme::color(m_triggerAccent ? "#fb923c" : "#eef8ff");
        if (!isEnabled())
            accent.setAlpha(190);

        // A broad contact shadow under the skirt makes the cap read as raised.
        const QRectF shadowRect = disc.adjusted(-4.2, -1.6, 4.2, 5.8);
        QRadialGradient shadow(QPointF(0, 3.2), faceRadius + 5.5);
        shadow.setColorAt(0.65, QColor(0, 0, 0, 235));
        shadow.setColorAt(0.84, QColor(0, 0, 0, 205));
        shadow.setColorAt(1, Qt::transparent);
        p.setPen(Qt::NoPen);
        p.setBrush(shadow);
        p.drawEllipse(shadowRect);

        constexpr int markIntervals = 12;
        for (int i = 0; i <= markIntervals; ++i) {
            const bool major = i % 3 == 0;
            p.save();
            p.rotate(-120.0 + 240.0 * i / markIntervals);
            p.setPen(QPen(theme::color(major ? "#a3b4be" : "#708590"), major ? 1.05 : 0.7,
                          Qt::SolidLine, Qt::RoundCap));
            p.drawLine(QPointF(0, -radius + (major ? 1.0 : 2.4)),
                       QPointF(0, -radius + (major ? 5.2 : 4.7)));
            p.restore();
        }

        const QRectF skirt = disc.adjusted(-1.7, -0.8, 1.7, 3.8);
        QLinearGradient skirtFinish(skirt.topLeft(), skirt.bottomRight());
        skirtFinish.setColorAt(0, theme::color("#495a65"));
        skirtFinish.setColorAt(0.36, theme::color("#27323c"));
        skirtFinish.setColorAt(0.72, theme::color("#131d25"));
        skirtFinish.setColorAt(1, theme::color("#0b1120"));
        p.setBrush(skirtFinish);
        p.setPen(QPen(theme::color("#111a22"), 0.9));
        p.drawEllipse(skirt);

        const int range = maximum() - minimum() + (wrapping() ? 1 : 0);
        const double position = double(value() - minimum()) / qMax(1, range);
        const double angle = start + sweep * position;
        p.save();
        p.translate(0, 1.5);
        p.rotate(angle);
        const QPen ridge(theme::color("#495a65"), 0.8, Qt::SolidLine, Qt::RoundCap);
        const QPen groove(theme::color("#0b1120"), 1.25, Qt::SolidLine, Qt::RoundCap);
        for (int tooth = 0; tooth < 24; ++tooth) {
            p.setPen(groove);
            p.drawLine(QPointF(0, -faceRadius - 1.5), QPointF(0, -faceRadius + 2.5));
            p.setPen(ridge);
            p.drawLine(QPointF(1.0, -faceRadius - 1.1), QPointF(1.0, -faceRadius + 1.2));
            p.rotate(15);
        }
        p.restore();

        const QRectF cap = disc.adjusted(1.0, 1.0, -1.0, -1.0);
        QLinearGradient bevel(cap.topLeft(), cap.bottomRight());
        bevel.setColorAt(0, theme::color("#a3b4be"));
        bevel.setColorAt(0.27, theme::color("#748590"));
        bevel.setColorAt(0.55, theme::color("#536775"));
        bevel.setColorAt(1, theme::color("#222d36"));
        QLinearGradient finish(0, cap.top(), 0, cap.bottom());
        finish.setColorAt(0, theme::color("#536672"));
        finish.setColorAt(0.24, theme::color("#394d5a"));
        finish.setColorAt(0.50, theme::color("#202b34"));
        finish.setColorAt(0.67, theme::color("#293a46"));
        finish.setColorAt(0.88, theme::color("#394d5a"));
        finish.setColorAt(1, theme::color("#495a65"));
        p.setPen(QPen(QBrush(bevel), 1.1));
        p.setBrush(finish);
        p.drawEllipse(cap);

        // Thin specular edge on the light-facing part of the face.
        p.setBrush(Qt::NoBrush);
        p.setPen(QPen(theme::color("#a3b4be"), 1.1, Qt::SolidLine, Qt::RoundCap));
        p.drawArc(cap.adjusted(0.25, 0.25, -0.25, -0.25), 42 * 16, 107 * 16);
        if (isEnabled() && (m_triggerAccent || m_turnPulse.isActive())) {
            QColor light = accent;
            light.setAlpha(54);
            const QRectF ring = disc.adjusted(-1.2, -1.2, 1.2, 1.2);
            p.setPen(QPen(light, 3.6, Qt::SolidLine, Qt::RoundCap));
            p.drawArc(ring, 4 * 16, 172 * 16);
            p.setPen(QPen(accent, 1.25, Qt::SolidLine, Qt::RoundCap));
            p.drawArc(ring, 4 * 16, 172 * 16);
        }

        p.save();
        p.rotate(angle);
        const QLineF pointer(0, -faceRadius + 2.8, 0, -faceRadius + 15.5);
        p.setPen(QPen(theme::color("#0b1120"), 3.6, Qt::SolidLine, Qt::RoundCap));
        p.drawLine(pointer);
        p.setPen(QPen(accent, 2.1, Qt::SolidLine, Qt::RoundCap));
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
        const int previous = value();
        if (!wrapping()) {
            setValue(qBound(minimum(), value() + steps * singleStep(), maximum()));
        } else {
            const int direction = steps < 0 ? -1 : 1;
            for (int i = 0; i < std::abs(steps); ++i) {
                const int next = value() + direction * singleStep();
                setValue(next < minimum() ? maximum() : next > maximum() ? minimum() : next);
            }
        }
        if (value() != previous) {
            m_turnPulse.start();
            update();
        }
    }

    QTimer m_turnPulse;
    QPointF m_pressPosition;
    qreal m_dragY = 0;
    bool m_dragged = false;
    int m_wheelRemainder = 0;
    int m_channel = -1;
    bool m_triggerAccent = false;
};
