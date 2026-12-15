#pragma once

#include "theme.h"

#include <QFrame>
#include <QLabel>
#include <QPainter>
#include <QPushButton>

namespace panel {

inline const QBrush &caseGrain()
{
    // A small repeatable satin texture on the case only. Reuse it across
    // repaints, including partial exposes and changes of colour scheme.
    static const QBrush grain = [] {
        QImage tile(256, 96, QImage::Format_ARGB32_Premultiplied);
        quint32 seed = 12345;
        for (int y = 0; y < tile.height(); ++y) {
            seed = seed * 1664525u + 1013904223u;
            const int streak = int(seed >> 28) - 8;
            int grainValue = 0;
            for (int x = 0; x < tile.width(); ++x) {
                seed = seed * 1664525u + 1013904223u;
                grainValue = (7 * grainValue + int(seed >> 26) - 32) / 8;
                const int v = streak + grainValue;
                tile.setPixel(x, y, v > 0 ? qRgba(v, v, v, v) : qRgba(0, 0, 0, -v));
            }
        }
        return QBrush(tile);
    }();
    return grain;
}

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

// Position the visible glyphs, excluding font leading and side bearings.
inline void centeredText(QPainter &p, QPointF center, const QString &caption)
{
    const QFontMetricsF metrics(p.font(), p.device());
    p.drawText(center - metrics.tightBoundingRect(caption).center(), caption);
}

class Key : public QPushButton {
public:
    using QPushButton::QPushButton;

protected:
    void paintEvent(QPaintEvent *) override
    {
        const bool panelKey = property("panelKey").toBool();
        const bool stacked = panelKey && !icon().isNull();
        const bool compact = height() < 48;
        const bool active = isChecked() && isEnabled();
        const bool autoscale = objectName() == QLatin1String("scopeAutoscale") && isEnabled();
        const bool light = palette().color(QPalette::Window).lightness() > 150;
        QColor accent = theme::color("#56cceb");
        if (property("accentChannel").isValid())
            accent = theme::channel(property("accentChannel").toInt());
        else if (property("triggerKey").toBool())
            accent = theme::color("#fb923c");
        else if (objectName() == QLatin1String("panelRun"))
            accent = theme::color("#86efac");

        QPainter p(this);
        p.setRenderHint(QPainter::Antialiasing);
        const QRectF face = QRectF(rect()).adjusted(0.9, 0.9, -0.9, -0.9);
        const qreal radius = panelKey ? 6 : 4;
        QLinearGradient surface(0, 0, 0, height());
        surface.setColorAt(0, autoscale ? QColor("#89454f") : theme::color("#293a46").lighter(light ? 106 : 142));
        surface.setColorAt(0.55, autoscale ? QColor("#69323b") : theme::color("#293a46"));
        surface.setColorAt(1, autoscale ? QColor("#50272d") : theme::color("#293a46").darker(118));
        QColor edge = autoscale ? QColor("#b36a71") : theme::color("#536775");
        if (active || hasFocus() || (underMouse() && isEnabled()))
            edge = accent;
        p.setBrush(surface);
        p.setPen(QPen(edge, active || hasFocus() ? 1.5 : 1));
        p.drawRoundedRect(face, radius, radius);
        p.setBrush(Qt::NoBrush);
        p.setPen(QColor(255, 255, 255, light ? 85 : 35));
        p.drawLine(face.topLeft() + QPointF(radius, 1.5), face.topRight() + QPointF(-radius, 1.5));
        if (isDown()) {
            p.setPen(Qt::NoPen);
            p.setBrush(QColor(0, 0, 0, 65));
            p.drawRoundedRect(face, radius, radius);
        }

        const QPointF center = face.center();
        QColor ink = autoscale ? QColor("#fff1f1") : theme::color("#eef5fa");
        if (active)
            ink = accent;
        if (!isEnabled())
            ink = theme::color("#8c9aa8");
        if (stacked || text().isEmpty()) {
            const int size = stacked ? qBound(14, height() - 25, 21) : iconSize().height();
            QPixmap glyph = icon().pixmap(QSize(size, size), devicePixelRatioF());
            if (!glyph.isNull()) {
                QPainter tint(&glyph);
                tint.setCompositionMode(QPainter::CompositionMode_SourceIn);
                tint.fillRect(glyph.rect(), ink);
                tint.end();
                const qreal offset = stacked ? (compact ? 7 : 9) : 0;
                const QSizeF logical = glyph.deviceIndependentSize();
                const QPointF origin = center - QPointF(logical.width() / 2, logical.height() / 2 + offset);
                p.drawPixmap(origin, glyph);
            }
        }
        if (!text().isEmpty()) {
            QFont label = font();
            label.setPixelSize(panelKey ? 11 : 12);
            label.setWeight(panelKey ? QFont::Bold : QFont::DemiBold);
            if (panelKey)
                label.setLetterSpacing(QFont::AbsoluteSpacing, 0.35);
            p.setFont(label);
            p.setPen(ink);
            const qreal offset = stacked ? (compact ? 9 : 12) : 0;
            centeredText(p, center + QPointF(0, offset), text());
        }
    }
};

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
        const QRectF area(contentsRect());
        p.setClipRect(area);
        const int space = text().lastIndexOf(QLatin1Char(' '));
        if (!property("dialValue").toBool() || space < 1) {
            centeredText(p, area.center(), text());
            return;
        }
        const QString number = text().left(space);
        const QString unit = text().mid(space + 1);
        QFont unitFont = theme::sansFont();
        unitFont.setPixelSize(12);
        unitFont.setWeight(QFont::DemiBold);
        const qreal numberWidth = QFontMetricsF(font(), this).tightBoundingRect(number).width();
        const qreal unitWidth = QFontMetricsF(unitFont, this).tightBoundingRect(unit).width();
        centeredText(p, area.center() - QPointF((unitWidth + 6) / 2, 0), number);
        p.setFont(unitFont);
        centeredText(p, area.center() + QPointF((numberWidth + 6) / 2, 1), unit);
    }
};

} // namespace panel
