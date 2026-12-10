#pragma once

#include <QDialog>
#include <QPointF>
#include <QVector>

#include "core/framepump.h"
#include "core/lissajous.h"

// X-Y (Lissajous) window: CH1 on the X axis, CH2 on the Y axis, both from the
// same capture instants. It keeps its own copy of the points, so it can be open
// while the meter keeps running. The footer reads the phase of CH2 against CH1,
// the amplitude ratio in dB and the frequency found in CH1.
class XyDialog : public QDialog {
public:
    explicit XyDialog(QWidget *parent = nullptr);
    void setFrame(const WaveFrame &frame);
    void clear(); // link closed or no frame yet

protected:
    void paintEvent(QPaintEvent *event) override;

private:
    QVector<QPointF> m_points; // x = CH1 volts, y = CH2 volts
    lissajous::Result m_stat;
    double m_xDiv = 0.0;
    double m_yDiv = 0.0;
    bool m_ready = false;
};
