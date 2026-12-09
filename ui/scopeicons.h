#pragma once

#include <QIconEngine>
#include <QPainter>
#include <QPolygonF>
#include <QPushButton>
#include <QVariant>
#include <QVector>

#include "theme.h"

class ScopeIconEngine : public QIconEngine {
public:
    explicit ScopeIconEngine(const QVector<QPolygonF> &lines) : m_lines(lines) {}
    QIconEngine *clone() const override { return new ScopeIconEngine(m_lines); }

    void paint(QPainter *painter, const QRect &rect, QIcon::Mode mode, QIcon::State) override
    {
        painter->save();
        painter->translate(rect.topLeft());
        painter->scale(rect.width() / 16.0, rect.height() / 16.0);
        painter->setRenderHint(QPainter::Antialiasing);
        const QColor ink = mode == QIcon::Disabled ? theme::color("#94a3b8") : theme::color("#ffffff");
        painter->setPen(QPen(ink, 1.45, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
        for (const auto &line : m_lines)
            painter->drawPolyline(line);
        painter->restore();
    }

    QPixmap pixmap(const QSize &size, QIcon::Mode mode, QIcon::State state) override
    {
        QPixmap result(size);
        result.fill(Qt::transparent);
        QPainter painter(&result);
        paint(&painter, QRect(QPoint(), size), mode, state);
        return result;
    }

private:
    QVector<QPolygonF> m_lines;
};

inline QIcon scopeIcon(std::initializer_list<std::initializer_list<QPointF>> strokes)
{
    QVector<QPolygonF> lines;
    lines.reserve(int(strokes.size()));
    for (const auto &stroke : strokes)
        lines.append(QPolygonF(QVector<QPointF>(stroke)));
    return QIcon(new ScopeIconEngine(lines));
}

inline void setScopeIconButton(QPushButton *button, const QString &name, const QIcon &icon,
                               const QString &help = {})
{
    button->setText(QString());
    button->setAccessibleName(name);
    button->setToolTip(help.isEmpty() ? name : name + QLatin1Char('\n') + help);
    button->setIcon(icon);
    button->setIconSize(QSize(theme::kScopeButtonIconSize, theme::kScopeButtonIconSize));
    button->setFixedSize(theme::kScopeButtonWidth, theme::kScopeButtonHeight);
    button->setProperty("functionIcon", true);
}
