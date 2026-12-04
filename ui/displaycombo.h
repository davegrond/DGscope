#pragma once

#include <QComboBox>
#include <QStyleOptionComboBox>
#include <QStylePainter>

class DisplayCombo : public QComboBox {
public:
    explicit DisplayCombo(QWidget *parent) : QComboBox(parent)
    {
        setProperty("numericDisplay", true);
    }

protected:
    void paintEvent(QPaintEvent *) override
    {
        QStyleOptionComboBox option;
        initStyleOption(&option);
        QStylePainter painter(this);
        painter.drawComplexControl(QStyle::CC_ComboBox, option);
        const QRect field = style()->subControlRect(QStyle::CC_ComboBox, &option,
                                                     QStyle::SC_ComboBoxEditField, this);
        if (field.width() <= 4)
            return;
        const QString value = currentIndex() < 0 ? placeholderText() : option.currentText;
        const QString shown = fontMetrics().elidedText(value, Qt::ElideRight, field.width() - 4);
        const QRectF ink = QFontMetricsF(font()).tightBoundingRect(shown);
        painter.setClipRect(field);
        painter.setFont(font());
        painter.setPen(option.palette.color(QPalette::ButtonText));
        painter.drawText(QRectF(field).center() - ink.center(), shown);
    }
};
