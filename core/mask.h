#pragma once

#include "framepump.h"

#include <QVector>

#include <algorithm>
#include <cmath>

// Mask test: a reference capture becomes a tolerance band over time, and a
// live capture is checked against it. Both use trigger-relative times, so the
// band lines up with the trace while the trigger does its work.
namespace mask {

struct Envelope {
    int columns = 0;
    double t0 = 0.0;
    double t1 = 0.0;
    double tolerance = 0.0;
    QVector<double> lo, hi;

    bool valid() const
    {
        return columns > 1 && t1 > t0 && lo.size() == columns && hi.size() == columns;
    }
};

inline Envelope build(const ChannelFrame &reference, int columns, double tolerance)
{
    Envelope e;
    if (!reference.valid || reference.v.size() < 2 || !(reference.xinc > 0) || columns < 2)
        return e;
    const double t0 = reference.xorig;
    const double t1 = reference.xorig + (reference.v.size() - 1) * reference.xinc;
    if (!(t1 > t0) || !std::isfinite(t0) || !std::isfinite(t1))
        return e;

    QVector<double> lo(columns, 1e300), hi(columns, -1e300);
    if (!reference.vHi.isEmpty() && reference.vHi.size() != reference.v.size())
        return e;
    for (int i = 0; i < reference.v.size(); ++i) {
        const float value = reference.v.at(i);
        const float high = reference.vHi.isEmpty() ? value : reference.vHi.at(i);
        if (!std::isfinite(value) || !std::isfinite(high) || high < value)
            return {};
        const double position = (reference.xorig + i * reference.xinc - t0) / (t1 - t0);
        const int c = std::clamp(int(std::lround(position * (columns - 1))), 0, columns - 1);
        lo[c] = std::min(lo[c], double(value));
        hi[c] = std::max(hi[c], double(high));
    }

    // A capture is normally denser than the band, but a sparse record can
    // leave empty columns; carry the nearest filled one instead of a gap.
    int last = -1;
    for (int c = 0; c < columns; ++c) {
        if (lo[c] > 1e299) {
            if (last < 0)
                continue;
            lo[c] = lo[last];
            hi[c] = hi[last];
        } else {
            last = c;
        }
    }
    int next = -1;
    for (int c = columns - 1; c >= 0; --c) {
        if (lo[c] > 1e299) {
            if (next < 0)
                lo[c] = hi[c] = 0.0;
            else {
                lo[c] = lo[next];
                hi[c] = hi[next];
            }
        } else {
            next = c;
        }
    }

    const double pad = std::max(0.0, tolerance);
    e.columns = columns;
    e.t0 = t0;
    e.t1 = t1;
    e.tolerance = pad;
    e.lo.resize(columns);
    e.hi.resize(columns);
    for (int c = 0; c < columns; ++c) {
        e.lo[c] = lo[c] - pad;
        e.hi[c] = hi[c] + pad;
    }
    return e;
}

struct Result {
    int samples = 0;
    int outside = 0;
    double worst = 0.0; // largest distance beyond the band, V
    bool valid() const { return samples > 0; }
    double ratio() const { return samples > 0 ? double(outside) / samples : 0.0; }
};

inline Result compare(const ChannelFrame &live, const Envelope &e)
{
    Result r;
    if (!e.valid() || !live.valid || !(live.xinc > 0) || !std::isfinite(live.xinc)
        || !std::isfinite(live.xorig))
        return r;
    const double span = e.t1 - e.t0;
    if (!live.vHi.isEmpty() && live.vHi.size() != live.v.size())
        return r;
    for (int i = 0; i < live.v.size(); ++i) {
        const double t = live.xorig + i * live.xinc;
        if (t < e.t0 || t > e.t1)
            continue;
        const float value = live.v.at(i);
        const float high = live.vHi.isEmpty() ? value : live.vHi.at(i);
        if (!std::isfinite(value) || !std::isfinite(high) || high < value)
            return {};
        const int c = std::clamp(int(std::lround((t - e.t0) / span * (e.columns - 1))), 0,
                                 e.columns - 1);
        ++r.samples;
        if (value < e.lo[c] || high > e.hi[c]) {
            ++r.outside;
            r.worst = std::max(r.worst, std::max(e.lo[c] - value, double(high) - e.hi[c]));
        }
    }
    return r;
}

} // namespace mask
