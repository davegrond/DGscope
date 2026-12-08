#pragma once

#include "core/waterfall.h"

#include <QVector>
#include <QWidget>

// The strip under the spectrum: one line per update, newest at the bottom.
// It shares the frequency axis with the plot above it and shows how long ago
// each line was captured.
class WaterfallView : public QWidget {
public:
    explicit WaterfallView(QWidget *parent = nullptr);

    void push(const QVector<double> &db, double maxHz);
    void clear();
    bool isEmpty() const { return m_history.isEmpty(); }

protected:
    void paintEvent(QPaintEvent *) override;
    void mouseMoveEvent(QMouseEvent *) override;
    void leaveEvent(QEvent *) override;

private:
    QVector<qint64> m_times;
    int m_nextTime = 0;
    waterfall::History m_history;
    double m_maxHz = 0.0;
    int m_hoverX = -1;
    int m_hoverY = -1;
};
