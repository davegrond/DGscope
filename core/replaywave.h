#pragma once
#include <QVector>
#include <QtEndian>
#include <QByteArray>
#include <algorithm>
#include <cmath>

namespace replay {
inline int tableSize(int count, double hz, int minimum, int maximum, double maxRate)
{
    if (!std::isfinite(hz) || hz < 0.001 || hz > 1e7 || count < 2) return 0;
    if (maxRate > 0 && hz * maximum > maxRate)
        maximum = int(std::floor(maxRate / hz));
    return maximum < minimum ? 0 : qBound(minimum, count, maximum);
}

// Each output sample covers one time bin. Preserve a brief excursion from
// the surrounding signal even when it falls between uniform sample points.
inline QByteArray encode(const QVector<float> &v, int points)
{
    const int n = int(v.size());
    if (n < 2 || points < 2 || !std::all_of(v.begin(), v.end(), [](float x){ return std::isfinite(x); }))
        return {};
    const auto range = std::minmax_element(v.begin(), v.end());
    const double low = *range.first, span = double(*range.second) - low;
    QByteArray result(2 * points, '\0');
    for (int i = 0; i < points; ++i) {
        const qint64 index = qint64(i) * n;
        const int first = int(index / points);
        const int end = int((index + n) / points);
        double value = v[first];
        if (n < points) {
            value += double(index % points) / points * (double(v[qMin(first + 1, n - 1)]) - value);
        } else if (end > first + 1) {
            const auto bin = std::minmax_element(v.begin() + first, v.begin() + end);
            const double before = v[first ? first - 1 : end];
            const double after = v[end < n ? end : first - 1];
            const double baseline = (before + after) / 2;
            const double up = *bin.second - baseline, down = baseline - *bin.first;
            value = up == down ? v[(first + end - 1) / 2] : up > down ? *bin.second : *bin.first;
        }
        const int code = span > 0 ? qBound(0, qRound((value - low) * 4095 / span), 4095) : 2048;
        qToLittleEndian<quint16>(code, result.data() + 2 * i);
    }
    return result;
}
} // namespace replay
