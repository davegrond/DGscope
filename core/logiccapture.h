#pragma once

#include "decode.h"
#include <QByteArray>
#include <QString>

namespace logic {
// sigrok binary format for an eight-input logic-only driver, D0 in bit 0.
constexpr int maxSamples = 1048576;
struct Capture {
    QByteArray data;
    int rate = 0;
    int trigger = -1;
    QString source;

    bool valid() const
    {
        return rate > 0 && rate <= 24000000 && !data.isEmpty() && data.size() <= maxSamples
            && trigger >= -1 && trigger < data.size();
    }
    double time(int sample) const { return (sample - qMax(0, trigger)) / double(rate); }

    int firstEdge(int channel, bool rising) const
    {
        if (channel < 0 || channel >= 8)
            return -1;
        const int mask = 1 << channel;
        for (int i = 1; i < data.size(); ++i)
            if (bool(data[i] & mask) == rising && bool(data[i-1] & mask) != rising)
                return i;
        return -1;
    }

    dec::Line line(int channel, bool invert) const
    {
        dec::Line result;
        if (!valid() || channel < 0 || channel >= 8)
            return result;
        result.samples = data.size();
        const int mask = 1 << channel;
        bool high = result.initial = bool(data[0] & mask) != invert;
        for (int i = 1; i < data.size(); ++i) {
            const bool next = bool(data[i] & mask) != invert;
            if (next != high) {
                result.edges.push_back({i, next});
                high = next;
            }
        }
        return result;
    }
};
} // namespace logic
