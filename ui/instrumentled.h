#pragma once

#include "theme.h"

#include <QEvent>
#include <QPainter>
#include <QPushButton>
#include <QVariant>

class InstrumentLed : public QWidget {
public:
    enum class Accent { Active, Running, Autoscale, Panel };

    explicit InstrumentLed(QWidget *parent, Accent accent = Accent::Active)
        : QWidget(parent), m_accent(accent)
    {
        setFixedSize(10, 10);
        setAttribute(Qt::WA_TransparentForMouseEvents);
        setProperty("lit", false);
    }

    static InstrumentLed *onButton(QPushButton *button, Accent accent = Accent::Active, bool followsCheck = true)
    {
        auto *led = new InstrumentLed(button, accent);
        led->setObjectName(QStringLiteral("functionLed"));
        led->m_button = button;
        led->m_followsCheck = followsCheck;
        button->installEventFilter(led);
        if (followsCheck)
            connect(button, &QPushButton::toggled, led, [led] { led->syncButton(); });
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
        QPainter painter(this);
        painter.setRenderHint(QPainter::Antialiasing);
        const QPointF center = QRectF(rect()).center();
        const QColor accent = theme::color(m_accent == Accent::Running ? "#4ade80"
                                          : m_accent == Accent::Autoscale || m_accent == Accent::Panel
                                              ? "#ff7581" : "#56cceb");
        if (m_lit) {
            QColor glow = accent;
            glow.setAlpha(110);
            QRadialGradient halo(center, 5);
            halo.setColorAt(0, glow);
            glow.setAlpha(0);
            halo.setColorAt(1, glow);
            painter.setPen(Qt::NoPen);
            painter.setBrush(halo);
            painter.drawEllipse(center, 5, 5);
        }
        painter.setPen(QPen(theme::color("#182630"), 0.8));
        painter.setBrush(m_lit ? accent : theme::color("#475569"));
        painter.drawEllipse(center, 2.8, 2.8);
    }

private:
    void moveToCorner() { move(m_button->width() - width() - 3, 1); }
    void syncButton()
    {
        if (m_followsCheck)
            setLit(m_button->isChecked() && m_button->isEnabled());
    }

    QPushButton *m_button = nullptr;
    const Accent m_accent;
    bool m_lit = false;
    bool m_followsCheck = false;
};
