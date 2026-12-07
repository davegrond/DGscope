#include "measstats.h"

#include <cmath>
#include <limits>

namespace measstats {
namespace {

constexpr qint64 kWindowMs = qint64(kWindowSeconds * 1000.0);
const double kNone = std::numeric_limits<double>::quiet_NaN();

} // namespace

const char *name(Stat stat)
{
    static const char *const names[StatCount] = {"gem.", "min", "max", "σ"};
    return stat >= 0 && stat < StatCount ? names[stat] : "";
}

QString text(double value, meas::Kind kind)
{
    if (!std::isfinite(value) || kind < 0 || kind >= meas::Count || kind == meas::Off
        || kind == meas::Fc)
        return QStringLiteral("--");
    // One synthetic result: the readout's own digits, prefix and unit.
    meas::Result r;
    r.valid = true;
    r.v[kind] = value;
    r.mask = 1u << kind;
    return meas::text(r, kind);
}

void Series::add(double seconds, double value)
{
    if (!std::isfinite(seconds) || !std::isfinite(value))
        return; // a gap in the readout is a gap in the window, not a zero
    const qint64 ms = qint64(std::llround(seconds * 1000.0));
    if (!m_samples.isEmpty() && ms < m_samples.last().ms)
        m_samples.clear(); // the clock went back: the old samples do not belong here
    m_samples.append({ms, value});
    int drop = 0;
    while (drop < m_samples.size() && ms - m_samples.at(drop).ms > kWindowMs)
        ++drop;
    if (drop)
        m_samples.remove(0, drop);
    if (m_samples.size() > kWindowSamples)
        m_samples.remove(0, int(m_samples.size()) - kWindowSamples);
}

double Series::value(Stat stat) const
{
    if (m_samples.isEmpty() || stat < 0 || stat >= StatCount)
        return kNone;
    double low = m_samples.first().value, high = low, sum = 0;
    for (const Sample &sample : m_samples) {
        low = std::min(low, sample.value);
        high = std::max(high, sample.value);
        sum += sample.value;
    }
    const double mean = sum / m_samples.size();
    switch (stat) {
    case Average:
        return mean;
    case Minimum:
        return low;
    case Maximum:
        return high;
    case Deviation: {
        double squares = 0;
        for (const Sample &sample : m_samples)
            squares += (sample.value - mean) * (sample.value - mean);
        return std::sqrt(squares / m_samples.size());
    }
    default:
        break;
    }
    return kNone;
}

QVector<double> Series::values() const
{
    QVector<double> out;
    out.reserve(m_samples.size());
    for (const Sample &sample : m_samples)
        out.append(sample.value);
    return out;
}

} // namespace measstats
