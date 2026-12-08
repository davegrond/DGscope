#pragma once

#include "core/eyediagram.h"

#include <QColor>
#include <QString>
#include <QWidget>

class EyeView : public QWidget {
public:
    explicit EyeView(QWidget *parent = nullptr);

    eye::Grid &grid() { return m_grid; }
    void clear();
    void setTraceColor(const QColor &colour);
    void setMessage(const QString &message);

protected:
    void paintEvent(QPaintEvent *) override;

private:
    eye::Grid m_grid;
    QColor m_colour;
    QString m_message;
};
