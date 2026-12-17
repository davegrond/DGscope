#pragma once

#include <functional>
#include <QString>
#include <QRegularExpression>

struct ToolUnit {
    QString text, base;
    double factor = 1;

    static ToolUnit fromField(const QString &field)
    {
        static const QRegularExpression pattern(
            QStringLiteral("\\(([pnuµmkM]?)(Ω|Hz|V|A|F|Vpp|Vrms|°C|%)\\)$"));
        const auto match = pattern.match(field);
        if (!match.hasMatch())
            return {};
        const auto prefix = match.captured(1), unit = match.captured(2);
        if (unit == "%" && !field.startsWith("Duty ") && !field.startsWith("D "))
            return {};
        const double scale = prefix == "p" ? 1e-12 : prefix == "n" ? 1e-9
            : prefix == "µ" || prefix == "u" ? 1e-6 : prefix == "m" ? 1e-3
            : prefix == "k" ? 1e3 : prefix == "M" ? 1e6 : 1;
        return {prefix + unit, unit, scale};
    }
};

class QWidget;

QWidget *makeToolset(QWidget *parent, std::function<void()> closePage,
                     std::function<void(QWidget *)> preparePage);
