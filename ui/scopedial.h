#pragma once

#include <QDial>
#include <QPointer>
#include <QVariantAnimation>
#include <QMouseEvent>
#include <QPainter>
#include <QPixmap>
#include <QWheelEvent>

#include "theme.h"

#include <cmath>

// A transparent child keeps the LCD style and its text layout untouched.
class DialLight final : public QWidget {
public:
    explicit DialLight(QWidget *display) : QWidget(display) {
        setAttribute(Qt::WA_TransparentForMouseEvents);
        hide();
    }
    void illuminate(QColor color) {
        m_color = color;
        setGeometry(parentWidget()->rect());
        setVisible(color.alpha() > 0);
        update();
    }
protected:
    void paintEvent(QPaintEvent *) override {
        QPainter p(this);
        p.setRenderHint(QPainter::Antialiasing);
        p.setPen(QPen(m_color, 1.5));
        QColor tint = m_color;
        tint.setAlpha(tint.alpha() / 6);
        p.setBrush(tint);
        p.drawRoundedRect(QRectF(rect()).adjusted(1, 1, -1, -1), 4, 4);
    }
private:
    QColor m_color;
};

class ScopeDial : public QDial {
public:
    explicit ScopeDial(QWidget *parent) : QDial(parent)
    {
        setMinimumSize(56, 62);
        setMaximumSize(56, 62);
        setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Preferred);
        setRange(0, 59);
        setWrapping(true);
        setValue(30);
        setCursor(Qt::PointingHandCursor);
        m_fade.setDuration(420);
        m_fade.setStartValue(160);
        m_fade.setEndValue(0);
        m_fade.setEasingCurve(QEasingCurve::OutQuad);
        connect(&m_fade, &QVariantAnimation::valueChanged, this, [this](const QVariant &v) {
            setLight(v.toInt());
        });
        connect(this, &QDial::valueChanged, this, [this] {
            if (m_feedback && isVisible() && isEnabled()) {
                m_fade.stop();
                setLight(160);
                m_fade.start();
            }
        });
    }

    // A tall panel must still be able to shrink back to the compact layout.
    QSize sizeHint() const override { return maximumSize(); }
    QSize minimumSizeHint() const override { return minimumSize(); }

    void linkDisplay(QWidget *display) { m_display = new DialLight(display); }
    void setFeedback(bool enabled) {
        m_feedback = enabled;
        if (!enabled) {
            m_fade.stop();
            setLight(0);
        }
    }
    void setChannel(int channel) { m_channel = channel; }
    void setTriggerAccent() { m_triggerAccent = true; }
    // The meter's Left/Right work the other way round than a knob: left is
    // faster. Only the click halves follow it; drag and wheel keep theirs.
    void setClickReversed(bool reversed) { m_clickReversed = reversed; }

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

        if (!m_dragged && rect().contains(localPosition(event).toPoint())) {
            const int side = m_pressPosition.x() < width() / 2.0 ? -1 : 1;
            turn(m_clickReversed ? -side : side);
        }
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
        const bool light = theme::selected() == theme::Mode::White || theme::selected() == theme::Mode::WarmLight;
        // Reserve three pixels below the scale for the shadow, even in a short row.
        const double radius = qMin(width(), height() - 3) / 2.0;
        p.translate(width() / 2.0, (height() - 3) / 2.0);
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
        p.translate(0, 3.0 + radius * 0.14);
        if (light)
            p.setOpacity(0.38);
        p.scale(1.0, 0.88);
        QRadialGradient shadow(QPointF(), radius);
        shadow.setColorAt(0.52, QColor(0, 0, 0, 242));
        shadow.setColorAt(0.72, QColor(0, 0, 0, 185));
        shadow.setColorAt(0.88, QColor(0, 0, 0, 94));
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
            p.setPen(QPen(light ? theme::color("#94a3b8") : QColor(220, 227, 231), major ? 1.15 : 0.9,
                          Qt::SolidLine, Qt::RoundCap));
            p.drawLine(QPointF(0, -radius + 0.9), QPointF(0, -radius + (major ? 3.5 : 3.0)));
            p.restore();
        }

        // The narrow luminous arc follows the pointer, including wrap-around.
        if (isEnabled()) {
            p.save();
            p.rotate(angle);
            p.setBrush(Qt::NoBrush);
            const qreal r = radius - 4.5;
            const QRectF scale(-r, -r, 2 * r, 2 * r);
            QColor glow = accent;
            glow.setAlpha(58);
            p.setPen(QPen(glow, 4, Qt::SolidLine, Qt::RoundCap));
            p.drawArc(scale, 73 * 16, 34 * 16);
            p.setPen(QPen(accent, 1.45, Qt::SolidLine, Qt::RoundCap));
            p.drawArc(scale, 76 * 16, 28 * 16);
            p.drawLine(QPointF(0, -r), QPointF(0, -radius + 1));
            p.restore();
        }

        if (light) {
            const QColor edge = theme::color("#94a3b8");
            const QColor metal = theme::color("#202b34");
            QLinearGradient rim(0, -rimRadius, 0, rimRadius);
            rim.setColorAt(0, Qt::white);
            rim.setColorAt(0.32, edge);
            rim.setColorAt(0.72, metal);
            rim.setColorAt(1, edge);
            p.setPen(QPen(edge, 0.6));
            p.setBrush(rim);
            p.drawEllipse(QPointF(), rimRadius, rimRadius);
            p.save();
            for (int i = 0; i < 48; ++i) {
                p.drawLine(QPointF(0, -rimRadius), QPointF(0, -capRadius));
                p.rotate(7.5);
            }
            p.restore();
            QLinearGradient face(0, -capRadius, 0, capRadius);
            face.setColorAt(0, Qt::white);
            face.setColorAt(0.35, metal);
            face.setColorAt(0.68, metal.darker(118));
            face.setColorAt(1, Qt::white);
            p.setPen(QPen(edge, 1.2));
            p.setBrush(face);
            p.drawEllipse(QPointF(), capRadius, capRadius);
        } else {
            static const QPixmap face(QStringLiteral(":/displays/dial-cap.png"));
            p.setRenderHint(QPainter::SmoothPixmapTransform);
            const qreal unit = rimRadius / 97.0;
            p.drawPixmap(QRectF(-100 * unit, -101 * unit, 200 * unit, 208 * unit),
                         face, QRectF(face.rect()));
        }
        // Cut alternating highlights into the rim. Lighting stays fixed
        // relative to the case as the knurling turns with the spindle.
        p.save();
        const int cuts = qRound(rimRadius * 2.4);
        p.rotate(angle);
        for (int i = 0; i < cuts; ++i) {
            const double degrees = angle + i * 360.0 / cuts;
            const double shine = 0.5 + 0.5 * std::cos((degrees + 24) * 0.01745329252);
            p.setPen(QPen(QColor(0, 0, 0, 110), 1.2));
            p.drawLine(QPointF(0, -rimRadius), QPointF(0, -capRadius - 0.4));
            p.setPen(QPen(QColor(255, 255, 255, int(22 + 105 * shine)), 0.7));
            p.drawLine(QPointF(0.7, -rimRadius), QPointF(0.7, -capRadius - 0.4));
            p.rotate(360.0 / cuts);
        }
        p.restore();
        QLinearGradient reflection(-capRadius * 0.35, -capRadius, capRadius * 0.35, capRadius);
        reflection.setColorAt(0, QColor(255, 255, 255, 48));
        reflection.setColorAt(0.46, QColor(255, 255, 255, 0));
        reflection.setColorAt(0.74, QColor(0, 0, 0, 28));
        reflection.setColorAt(1, QColor(255, 255, 255, 26));
        p.setPen(QPen(QColor(0, 0, 0, 135), 1));
        p.setBrush(reflection);
        p.drawEllipse(QPointF(), capRadius, capRadius);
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
        if (m_light.alpha() > 0) {
            p.setBrush(Qt::NoBrush);
            QColor halo = m_light;
            halo.setAlpha(m_light.alpha() / 4);
            p.setPen(QPen(halo, 5));
            p.drawEllipse(QPointF(), rimRadius, rimRadius);
            p.setPen(QPen(m_light, 1.4));
            p.drawEllipse(QPointF(), rimRadius, rimRadius);
        }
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
        } else {
            const int direction = steps < 0 ? -1 : 1;
            for (int i = 0; i < std::abs(steps); ++i) {
                const int next = value() + direction * singleStep();
                setValue(next < minimum() ? maximum() : next > maximum() ? minimum() : next);
            }
        }
    }

    void setLight(int alpha) {
        m_light = m_channel >= 0 ? theme::channel(m_channel)
                                : theme::color(m_triggerAccent ? "#fb923c" : "#6ccce5");
        m_light.setAlpha(alpha);
        if (m_display)
            m_display->illuminate(m_light);
        update();
    }
    QPointer<DialLight> m_display;
    QVariantAnimation m_fade;
    QColor m_light = Qt::transparent;
    bool m_feedback = true;
    QPointF m_pressPosition;
    qreal m_dragY = 0;
    bool m_dragged = false;
    int m_wheelRemainder = 0;
    int m_channel = -1;
    bool m_triggerAccent = false;
    bool m_clickReversed = false;
};
