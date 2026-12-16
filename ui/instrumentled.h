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

    static void paintLamp(QPainter &p, QPointF center, QColor accent, qreal radius)
    {
        p.save();
        p.setRenderHint(QPainter::Antialiasing);
        const qreal spread = radius * 2.8;
        QRadialGradient halo(center, spread);
        QColor glow = accent;
        glow.setAlpha(145);
        halo.setColorAt(0, glow);
        glow.setAlpha(0);
        halo.setColorAt(1, glow);
        p.setPen(Qt::NoPen);
        p.setBrush(halo);
        p.drawEllipse(center, spread, spread);
        QRadialGradient lens(center, radius, center - QPointF(0.45, 0.65));
        lens.setColorAt(0, Qt::white);
        lens.setColorAt(0.55, accent.lighter(138));
        lens.setColorAt(1, accent);
        p.setPen(QPen(QColor(0, 0, 0, 170), 0.65));
        p.setBrush(lens);
        p.drawEllipse(center, radius, radius);
        p.restore();
    }

protected:
    bool eventFilter(QObject *watched, QEvent *event) override
    {
        if (watched == m_button) {
            if (event->type() == QEvent::Resize || event->type() == QEvent::Show)
                moveToCorner();
            if (event->type() == QEvent::EnabledChange || event->type() == QEvent::Show)
                syncButton();
        }
        return QWidget::eventFilter(watched, event);
    }

    void paintEvent(QPaintEvent *) override
    {
        if (!m_lit && m_button && m_button->property("panelKey").toBool())
            return;
        QPainter painter(this);
        painter.setRenderHint(QPainter::Antialiasing);
        const QPointF center = QRectF(rect()).center();
        const QColor accent = theme::color(m_accent == Accent::Running ? "#4ade80"
                                          : m_accent == Accent::Autoscale ? "#ff7581" : "#56cceb");
        if (m_lit) {
            paintLamp(painter, center, accent, width() > 10 ? 3.2 : 2.4);
            return;
        }
        painter.setPen(QPen(theme::color("#060d1b"), 1.0));
        painter.setBrush(theme::color("#475569"));
        painter.drawEllipse(center, 2.4, 2.4);
    }

private:
    void moveToCorner()
    {
        const bool panel = m_button->property("panelKey").toBool();
        const int size = panel ? 18 : 10;
        setFixedSize(size, size);
        move(panel ? 1 : m_button->width() - size - 1, 1);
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
