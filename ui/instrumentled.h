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
                                          : m_accent == Accent::Autoscale ? "#ff7581" : "#56cceb");
        if (width() > 7) {
            paintLens(painter, center, accent);
            return;
        }
        if (m_lit) {
            QColor glow = accent;
            glow.setAlpha(120);
            QRadialGradient halo(center, 4.5);
            halo.setColorAt(0, glow);
            glow.setAlpha(0);
            halo.setColorAt(1, glow);
            painter.setPen(Qt::NoPen);
            painter.setBrush(halo);
            painter.drawEllipse(center, 4.5, 4.5);
        }
        // A dark ring keeps the 5 px lamp readable on the flat key face.
        painter.setPen(QPen(theme::color("#060d1b"), 1.0));
        painter.setBrush(m_lit ? accent : theme::color("#475569"));
        painter.drawEllipse(center, 2.4, 2.4);
    }

private:
    void paintLens(QPainter &p, QPointF c, QColor accent) const
    {
        p.setPen(Qt::NoPen);
        if (m_lit) {
            QRadialGradient halo(c, 10);
            accent.setAlpha(170);
            halo.setColorAt(.4, accent);
            accent.setAlpha(0);
            halo.setColorAt(1, accent);
            p.setBrush(halo);
            p.drawEllipse(c, 10, 10);
            accent.setAlpha(255);
        }
        QLinearGradient bezel(c.x(), c.y()-6, c.x(), c.y()+6);
        bezel.setColorAt(0, QColor("#03080e"));
        bezel.setColorAt(.55, QColor("#17232c"));
        bezel.setColorAt(1, QColor("#acbbc2"));
        p.setBrush(bezel);
        p.drawEllipse(c, 6, 6);
        QRadialGradient lens(c, 5, c + QPointF(-1, -1.5));
        lens.setColorAt(0, m_lit ? accent.lighter(175) : QColor("#647685"));
        lens.setColorAt(.6, m_lit ? accent : QColor("#34424c"));
        lens.setColorAt(1, m_lit ? accent.darker(210) : QColor("#080f16"));
        p.setBrush(lens);
        p.drawEllipse(c, 5, 5);
        p.setBrush(QColor(255,255,255,m_lit ? 235 : 155));
        p.drawEllipse(c + QPointF(-1.5,-2), 1.55, .95);
    }

    void moveToCorner()
    {
        const bool large = m_button->property("panelKey").toBool()
                        || m_button->property("largeLamp").toBool();
        const int size = large ? 20 : 7;
        const int inset = large ? 2 : 3;
        setFixedSize(size, size);
        move(m_button->width() - size - inset, inset);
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
