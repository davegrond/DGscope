#pragma once

#include "framepump.h"

#include <cmath>

// Find a confirmed edge near the expected trigger time. Hysteresis applies
// to edge detection only: the alignment uses the requested voltage level.
inline double softwareTriggerShift(const ChannelFrame &ch, double level, bool rising,
                                   double radius)
{
    const int n = ch.v.size();
    if (!ch.valid || n < 3 || !(ch.xinc > 0.0) || !(radius > 0.0)
        || !std::isfinite(ch.xorig) || !std::isfinite(level))
        return 0.0;

    const double first = (-radius - ch.xorig) / ch.xinc;
    const double last = (radius - ch.xorig) / ch.xinc;
    if (last < 0.0 || first > n - 1)
        return 0.0;
    // Include neighbors so an edge near the search limit can clear hysteresis.
    const int begin = int(qBound(0.0, std::floor(first) - 4, double(n - 1)));
    const int end = int(qBound(0.0, std::ceil(last) + 4, double(n - 1)));
    const bool peak = ch.isPeak();
    const double hysteresis = qMax(1e-12, qMax(1.5 * ch.yinc, 0.02 * ch.vdiv));
    const auto value = [&](int i) {
        const double voltage = peak ? 0.5 * (double(ch.v.at(i)) + ch.vHi.at(i)) : ch.v.at(i);
        return rising ? voltage - level : level - voltage;
    };

    double previous = value(begin);
    double crossing = 0.0, bestShift = 0.0, bestDistance = radius;
    bool armed = previous <= -hysteresis;
    bool candidate = false;
    for (int i = begin + 1; i <= end; ++i) {
        const double current = value(i);
        if (current <= -hysteresis) {
            armed = true;
            candidate = false;
        } else if (armed && previous <= 0.0 && current > 0.0) {
            crossing = ch.xorig + (i - 1 - previous / (current - previous)) * ch.xinc;
            candidate = true;
        }
        if (candidate && current >= hysteresis) {
            if (std::abs(crossing) <= bestDistance) {
                bestDistance = std::abs(crossing);
                bestShift = -crossing;
            }
            armed = candidate = false;
        }
        previous = current;
    }
    return bestShift;
}
