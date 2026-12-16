#pragma once

#include "decode.h"
#include <algorithm>
#include <cstdlib>

namespace dec {
struct ThresholdDiff {
    int same = 0, changed = 0, lost = 0, extra = 0, errors = 0;
    int64_t first = -1;
};

// Match by sample position so a dropped byte cannot shift the entire comparison.
inline ThresholdDiff compareThreshold(const Result &base, const Result &trial)
{
    ThresholdDiff d;
    auto mark = [&](int64_t start) {
        if (d.first < 0 || start < d.first)
            d.first = start;
    };
    for (const auto &event : trial.events)
        d.errors += (event.flags & ErrorFlags) != 0;
    size_t i = 0, j = 0;
    while (i < base.events.size() && j < trial.events.size()) {
        const auto &a = base.events[i];
        const auto &b = trial.events[j];
        const auto tolerance = std::max<int64_t>(0, std::min(a.end - a.start, b.end - b.start) / 4);
        if (a.start + tolerance < b.start) {
            mark(a.start);
            ++d.lost;
            ++i;
        } else if (b.start + tolerance < a.start) {
            mark(b.start);
            ++d.extra;
            ++j;
        } else {
            if (a.kind == b.kind && a.bits == b.bits && a.value == b.value && a.aux == b.aux
                && a.flags == b.flags && a.check == b.check && a.checkCalc == b.checkCalc
                && a.count == b.count && (!a.count || std::equal(base.payload(a),
                    base.payload(a) + a.count, trial.payload(b)))) {
                ++d.same;
            } else {
                ++d.changed;
                mark(a.start);
            }
            ++i;
            ++j;
        }
    }
    for (; i < base.events.size(); ++i) {
        mark(base.events[i].start);
        ++d.lost;
    }
    for (; j < trial.events.size(); ++j) {
        mark(trial.events[j].start);
        ++d.extra;
    }
    return d;
}
} // namespace dec
