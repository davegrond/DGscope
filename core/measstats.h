#pragma once

#include "core/measure.h"

#include <QVector>

// Rolling statistics for one selected readout. The numbers and the trend line
// use the same samples, so a spike shows up in both, and every value goes
// through meas::text(), so "gem." carries the same unit and digits as the
// readout next to it.
namespace measstats {

// How much history a window keeps. The bar updates four times a second, so
// the sample cap only matters when frames arrive faster than that.
constexpr double kWindowSeconds = 10.0;
constexpr int kWindowSamples = 240;

enum Stat { Average, Minimum, Maximum, Deviation, StatCount };

const char *name(Stat stat); // column name, such as "gem."
// The value with the readout's own unit and digit rule, or "--" when the
// window is empty (NaN).
QString text(double value, meas::Kind kind);

// The samples of one readout over the last kWindowSeconds.
class Series {
public:
    void add(double seconds, double value);
    void clear() { m_samples.clear(); }
    bool empty() const { return m_samples.isEmpty(); }
    int count() const { return int(m_samples.size()); }
    double value(Stat stat) const;  // NaN when the window is empty
    QVector<double> values() const; // oldest first, for the trend line

private:
    struct Sample {
        qint64 ms;
        double value;
    };
    QVector<Sample> m_samples;
};

} // namespace measstats
