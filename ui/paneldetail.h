#pragma once

#include "theme.h"
#include "instrumentled.h"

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

inline void paintCase(QWidget *widget, const QRect &dirty, bool rounded)
{
    constexpr qreal kCaseRadius = 24.0;
    QPainter painter(widget);
    painter.setCompositionMode(QPainter::CompositionMode_Source);
    painter.fillRect(dirty, Qt::transparent);
    painter.setCompositionMode(QPainter::CompositionMode_SourceOver);

    const QBrush &grain = panel::caseGrain();
    if (!rounded) {
        painter.fillRect(dirty, theme::color("#27323c"));
        painter.fillRect(dirty, grain);
        return;
    }

    painter.setRenderHint(QPainter::Antialiasing);
    const QRectF body = QRectF(widget->rect()).adjusted(0.5, 0.5, -0.5, -0.5);
    QLinearGradient caseFinish(0, body.top(), 0, body.bottom());
    caseFinish.setColorAt(0.0, theme::color("#293a46"));
    caseFinish.setColorAt(0.075, theme::color("#202b34"));
    caseFinish.setColorAt(0.90, theme::color("#202b34"));
    caseFinish.setColorAt(1.0, theme::color("#293a46"));
    QLinearGradient rim(0, body.top(), 0, body.bottom());
    rim.setColorAt(0.0, theme::color("#748590"));
    rim.setColorAt(0.25, theme::color("#495b68"));
    rim.setColorAt(1.0, theme::color("#111a22"));
    painter.setBrush(caseFinish);
    painter.setPen(QPen(QBrush(rim), 1.0));
    painter.drawRoundedRect(body, kCaseRadius, kCaseRadius);
    painter.setPen(Qt::NoPen);
    painter.setBrush(grain);
    painter.drawRoundedRect(body, kCaseRadius, kCaseRadius);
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

inline void digits(QPainter &p, QPointF origin, const QString &text, qreal inactiveOpacity = 0.075)
{
    p.save();
    p.setOpacity(inactiveOpacity);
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

        // These keys are also refreshed with signals blocked. Paint directly
        // from the checked state so remote changes never leave a stale light.
        if (isCheckable() && !panelKey)
            InstrumentLed::paintLamp(p, QPointF(6, 6), accent, 2.15, active);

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
            while (label.pixelSize() > 8 && QFontMetricsF(label).horizontalAdvance(text()) > width() - 6)
                label.setPixelSize(label.pixelSize() - 1);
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
    void paintEvent(QPaintEvent *) override
    {
        QPainter p(this);
        p.setRenderHint(QPainter::Antialiasing);
        const QRectF frame = QRectF(rect()).adjusted(0.5, 0.5, -0.5, -0.5);
        const QRectF glass = frame.adjusted(2, 2, -2, -2);
        const auto mode = theme::selected();
        const bool reflective = mode == theme::Mode::White || mode == theme::Mode::WarmLight;
        // Dark glass takes its tint from the surrounding panel.
        const QColor panelColor = theme::color("#162631");
        const QColor backlight = reflective ? QColor("#adbda1") : panelColor.darker(215);
        // A dark upper lip and a light lower edge recess the LCD into the case.
        QLinearGradient rim(0, 0, 0, height());
        rim.setColorAt(0, QColor("#04090b"));
        rim.setColorAt(1, reflective ? QColor("#60717a") : theme::color("#536775"));
        p.setPen(QPen(rim, 1));
        p.setBrush(reflective ? QColor("#080f11") : QColor("#030609"));
        p.drawRoundedRect(frame, 3, 3);
        QLinearGradient polarizer(glass.topLeft(), glass.bottomLeft());
        polarizer.setColorAt(0, reflective ? QColor("#72816d") : backlight.darker(175));
        polarizer.setColorAt(3.0 / glass.height(), backlight);
        polarizer.setColorAt(1, reflective ? QColor("#bac9ac") : panelColor.darker(155));
        p.setPen(Qt::NoPen);
        p.setBrush(polarizer);
        p.drawRoundedRect(glass, 1.5, 1.5);

        // Reflect the upper edge of the glass beneath the segment layer.
        QLinearGradient film(0, 2, 0, height() - 2);
        film.setColorAt(0, QColor(0, 0, 0, 175));
        film.setColorAt(0.20, QColor(172, 210, 231, 25));
        film.setColorAt(0.45, QColor(204, 232, 255, 10));
        film.setColorAt(0.47, QColor(170, 220, 255, 1));
        film.setColorAt(0.92, QColor(120, 182, 214, 11));
        film.setColorAt(1, QColor(0, 0, 0, 90));
        p.setBrush(film);
        p.setPen(QPen(QColor(119, 163, 188, 65), 0.5));
        p.drawRoundedRect(glass, 1.5, 1.5);
        if (text().isEmpty())
            return;

        const QRectF area = glass.adjusted(2, 1, -2, -1);
        p.setClipRect(area);
        p.setPen(reflective ? QColor("#152319") : theme::color("#eef5fa"));
        const int space = text().lastIndexOf(QLatin1Char(' '));
        const QString number = text().left(space);
        const QString unit = space < 0 ? QString() : text().mid(space + 1);
        QFont unitFont = theme::sansFont();
        unitFont.setPixelSize(10);
        unitFont.setWeight(QFont::DemiBold);
        const qreal suffix = unit.isEmpty() ? 0 : QFontMetricsF(unitFont, this).tightBoundingRect(unit).width() + 6;
        QFont segments(theme::segmentFamily());
        segments.setHintingPreference(QFont::PreferNoHinting);
        QRectF bounds;
        for (int size = height() - 2; size >= 9; --size) {
            segments.setPixelSize(size);
            bounds = QFontMetricsF(segments, this).tightBoundingRect(number);
            if (bounds.width() + suffix <= area.width() && bounds.height() <= area.height())
                break;
        }
        p.setFont(segments);
        const QPointF origin = area.center() - QPointF(suffix / 2, 0) - bounds.center();
        digits(p, origin, number, 0.13);
        if (!unit.isEmpty()) {
            p.setFont(unitFont);
            centeredText(p, area.center() + QPointF((bounds.width() + 6) / 2, 1), unit);
        }
    }
};

} // namespace panel
