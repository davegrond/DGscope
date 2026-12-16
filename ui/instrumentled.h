#pragma once

#include "theme.h"

#include <QAbstractButton>
#include <QEvent>
#include <QPainter>
#include <QVariant>

class InstrumentLed : public QWidget {
public:
    enum class Accent { Active, Running, Autoscale };

    explicit InstrumentLed(QWidget *parent, Accent accent = Accent::Active)
        : QWidget(parent), m_accent(accent)
    {
        setFixedSize(7, 7);
        setAttribute(Qt::WA_TransparentForMouseEvents);
        setProperty("lit", false);
    }

    static InstrumentLed *onButton(QAbstractButton *button, Accent accent = Accent::Active, bool followsCheck = true)
    {
        auto *led = new InstrumentLed(button, accent);
        led->setObjectName(QStringLiteral("functionLed"));
        led->m_button = button;
        led->m_followsCheck = followsCheck;
        button->installEventFilter(led);
        if (followsCheck)
            connect(button, &QAbstractButton::toggled, led, [led] { led->syncButton(); });
        led->moveToCorner();
        led->syncButton();
        return led;
    }

    void setLit(bool lit)
    {
        if (m_lit == lit)
            return;
        m_lit = lit;
        setProperty("lit", lit);
        update();
    }

    static void paintLamp(QPainter &p, QPointF center, QColor accent, qreal radius, bool lit)
    {
        p.save();
        p.setRenderHint(QPainter::Antialiasing);
        p.translate(center);
        p.scale(radius, radius);
        p.setPen(Qt::NoPen);
        const auto disc = [&p](const QBrush &brush, qreal r) {
            p.setBrush(brush);
            p.drawEllipse(QPointF(), r, r);
        };

        // The socket catches light on its lower lip, opposite the lens highlight.
        QLinearGradient socket(-0.45, -1.2, 0.45, 1.2);
        socket.setColorAt(0, QColor("#04090d"));
        socket.setColorAt(0.55, QColor("#17232c"));
        socket.setColorAt(1, QColor("#acbdc6"));
        disc(socket, 1.24);
        disc(QColor("#060c12"), 1.06);

        // A darkened theme can change the ink used for labels. Preserve its
        // hue but keep the emitter luminous even on a white panel.
        accent = accent.toHsv();
        accent.setHsv(accent.hsvHue(), accent.hsvSaturation(), 255);
        if (lit) {
            QRadialGradient halo(QPointF(), 2.7);
            QColor glow = accent;
            glow.setAlpha(145);
            halo.setColorAt(0, glow);
            glow.setAlpha(0);
            halo.setColorAt(1, glow);
            disc(halo, 2.7);
        }

        QRadialGradient lens(QPointF(), 1.0, QPointF(-0.12, -0.10));
        if (lit) {
            lens.setColorAt(0, QColor("#fffef6"));
            lens.setColorAt(0.35, accent.lighter(145));
            lens.setColorAt(0.74, accent);
            lens.setColorAt(1, accent.darker(175));
        } else {
            lens.setColorAt(0, QColor("#303a43"));
            lens.setColorAt(0.68, QColor("#182028"));
            lens.setColorAt(1, QColor("#080d11"));
        }
        disc(lens, 0.94);
        p.setBrush(QColor(246, 254, 255, lit ? 230 : 162));
        p.drawEllipse(QPointF(-0.28, -0.44), 0.34, 0.18);
        p.restore();
    }

protected:
    bool eventFilter(QObject *watched, QEvent *event) override
    {
        if (watched == m_button) {
            if (event->type() == QEvent::Resize || event->type() == QEvent::Show)
                moveToCorner();
            // Some dialogs clear a check with signals blocked when closing.
            if (event->type() == QEvent::EnabledChange || event->type() == QEvent::Show
                || event->type() == QEvent::Paint)
                syncButton();
        }
        return QWidget::eventFilter(watched, event);
    }

    void paintEvent(QPaintEvent *) override
    {
        QPainter painter(this);
        const QColor accent(m_accent == Accent::Running ? "#4ade80"
                            : m_accent == Accent::Autoscale ? "#ff5868" : "#47d5ff");
        const qreal radius = width() > 10 ? 4.0 : width() > 8 ? 2.65 : 2.0;
        paintLamp(painter, QRectF(rect()).center(), accent, radius, m_lit);
    }

private:
    void moveToCorner()
    {
        const bool panel = m_button->property("panelKey").toBool();
        const bool strip = m_button->property("cls").toString() == QLatin1String("measMath");
        const int size = panel ? 22 : strip ? 8 : 10;
        setFixedSize(size, size);
        move(panel ? 1 : m_button->width() - size - 1, strip ? 0 : 1);
    }
    void syncButton()
    {
        if (m_followsCheck)
            setLit(m_button->isChecked() && m_button->isEnabled());
    }

    QAbstractButton *m_button = nullptr;
    const Accent m_accent;
    bool m_lit = false;
    bool m_followsCheck = false;
};
