#pragma once

#include <QDial>
#include <QMouseEvent>
#include <QPainter>
#include <QPixmap>
#include <QTimer>
#include <QWheelEvent>

#include "theme.h"

#include <cmath>

class ScopeDial : public QDial {
public:
    explicit ScopeDial(QWidget *parent) : QDial(parent)
    {
        setFixedSize(56, 62);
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
        const double radius = qMin(width(), height()) / 2.0;
        p.translate(width() / 2.0, width() / 2.0);
        const double capRadius = radius - 7.3;
        const double rimRadius = capRadius + 2.4;
        const int range = maximum() - minimum() + (wrapping() ? 1 : 0);
        const double position = double(value() - minimum()) / qMax(1, range);
        const double angle = (wrapping() ? -180.0 : -120.0) + (wrapping() ? 360.0 : 240.0) * position;

        QColor accent = m_channel >= 0 ? theme::channel(m_channel)
            : theme::color(m_triggerAccent ? "#fb923c" : "#eef8ff");
        if (!isEnabled())
            accent.setAlpha(190);

        // Cast shadow falls below the mounting point, independent of the knob angle.
        p.save();
        p.translate(0.6, 11.0);
        p.scale(1.0, 0.88);
        QRadialGradient shadow(QPointF(), radius);
        shadow.setColorAt(0.52, QColor(0, 0, 0, 242));
        shadow.setColorAt(0.72, QColor(0, 0, 0, 185));
        shadow.setColorAt(0.88, QColor(0, 0, 0, 73));
        shadow.setColorAt(1, Qt::transparent);
        p.setPen(Qt::NoPen);
        p.setBrush(shadow);
        p.drawEllipse(QPointF(), radius, radius);
        p.restore();

        // A fixed light source illuminates the knurling and the recessed face.
        // Draw the scale separately so its fine divisions stay sharp at every DPI.
        for (int i = 0; i < 12; ++i) {
            const bool major = i % 3 == 0;
            p.save();
            p.rotate(i * 30.0);
            p.setPen(QPen(QColor(220, 227, 231), major ? 1.15 : 0.9,
                          Qt::SolidLine, Qt::RoundCap));
            p.drawLine(QPointF(0, -radius + 0.9), QPointF(0, -radius + (major ? 3.5 : 3.0)));
            p.restore();
        }

        static const QPixmap face(QStringLiteral(":/displays/dial-cap.png"));
        p.setRenderHint(QPainter::SmoothPixmapTransform);
        const qreal unit = rimRadius / 97.0;
        p.drawPixmap(QRectF(-100 * unit, -101 * unit, 200 * unit, 208 * unit),
                     face, QRectF(face.rect()));
        const QRectF rim(-rimRadius, -rimRadius, rimRadius * 2, rimRadius * 2);
        // Channel and trigger dials carry their accent ring permanently, also
        // before the meter answers (disabled controls): it keeps each channel
        // identifiable. The other dials flash it while they turn.
        const bool accentDial = m_channel >= 0 || m_triggerAccent;
        if (accentDial || (isEnabled() && m_turnPulse.isActive())) {
            QColor light = accent;
            light.setAlpha(isEnabled() ? 60 : 32);
            const QRectF ring = rim.adjusted(-0.6, -0.6, 0.6, 0.6);
            p.setBrush(Qt::NoBrush);
            p.setPen(QPen(light, 4.4, Qt::SolidLine, Qt::RoundCap));
            p.drawArc(ring, 4 * 16, 172 * 16);
            p.setPen(QPen(accent, 1.3, Qt::SolidLine, Qt::RoundCap));
            p.drawArc(ring, 4 * 16, 172 * 16);
        }

        p.save();
        p.rotate(angle);
        const double pointerHead = m_channel >= 0 ? -rimRadius + 0.2 : -capRadius + 1.5;
        const QLineF pointer(0, pointerHead, 0, -capRadius + 13.9);
        QColor halo = accent;
        halo.setAlpha(m_channel >= 0 || m_triggerAccent ? 26 : 10);
        p.setPen(QPen(halo, 3.8, Qt::SolidLine, Qt::RoundCap));
        p.drawLine(pointer);
        p.setPen(QPen(accent, 2.55, Qt::SolidLine, Qt::RoundCap));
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
