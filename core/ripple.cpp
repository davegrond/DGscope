#include "ripple.h"

#include <algorithm>
#include <cmath>
#include <limits>

namespace ripple {
namespace {

constexpr int kMinSamples = 32;
constexpr int kMinCycles = 3;
constexpr double kMinResolutionCodes = 4.0;

double median(QVector<double> values)
{
    if (values.isEmpty())
        return 0.0;
    const int middle = values.size() / 2;
    std::nth_element(values.begin(), values.begin() + middle, values.end());
    const double upper = values[middle];
    if (values.size() % 2)
        return upper;
    std::nth_element(values.begin(), values.begin() + middle - 1, values.begin() + middle);
    return 0.5 * (values[middle - 1] + upper);
}

struct Samples {
    const QVector<float> &low;
    const QVector<float> *high = nullptr;

    double mid(int i) const
    {
        return !high ? low.at(i) : 0.5 * (double(low.at(i)) + high->at(i));
    }

    double top(int i) const
    {
        return !high ? low.at(i) : std::max(double(low.at(i)), double(high->at(i)));
    }

    double bottom(int i) const
    {
        return !high ? low.at(i) : std::min(double(low.at(i)), double(high->at(i)));
    }
};

QVector<double> risingCrossings(const QVector<double> &samples, double hysteresis)
{
    QVector<double> crossings;
    if (samples.size() < 2)
        return crossings;

    bool armed = samples.first() <= -hysteresis;
    double previous = samples.first();
    for (int i = 1; i < samples.size(); ++i) {
        const double current = samples.at(i);
        if (current <= -hysteresis) {
            armed = true;
        } else if (armed && current >= hysteresis) {
            const double span = current - previous;
            const double fraction = previous < 0.0 && span > 0.0
                                        ? std::clamp(-previous / span, 0.0, 1.0)
                                        : 0.0;
            crossings.append(double(i - 1) + fraction);
            armed = false;
        }
        previous = current;
    }
    return crossings;
}

} // namespace

Result analyze(const QVector<float> &samples, const QVector<float> &peaks,
               double sampleSec, const Limits &limits)
{
    Result result;
    const bool hasPeaks = !peaks.isEmpty() && peaks.size() == samples.size();
    const Samples input{samples, hasPeaks ? &peaks : nullptr};

    if (samples.size() < kMinSamples || !(sampleSec > 0.0) || !std::isfinite(sampleSec)) {
        result.reason = "no data";
        return result;
    }

    double low = std::numeric_limits<double>::infinity();
    double high = -std::numeric_limits<double>::infinity();
    for (int i = 0; i < samples.size(); ++i) {
        if (!std::isfinite(input.mid(i)) || !std::isfinite(input.top(i))
            || !std::isfinite(input.bottom(i))) {
            result.reason = "no data";
            return result;
        }
        low = std::min(low, input.bottom(i));
        high = std::max(high, input.top(i));
    }

    if (limits.known && limits.maxVolts > limits.minVolts) {
        const double margin = limits.lsb > 0.0 ? 0.5 * limits.lsb : 0.0;
        if (high >= limits.maxVolts - margin || low <= limits.minVolts + margin) {
            result.status = Status::Clipped;
            result.reason = "signal clipped";
            return result;
        }
    }

    // Remove only the DC level. A linear trend fit would absorb part of a
    // short capture with few cycles and stretch the measured period. The top
    // and bottom are measured on the original samples, so the markers stay at
    // real volts even when the rail drifts slowly.
    double sumY = 0.0;
    for (int i = 0; i < samples.size(); ++i)
        sumY += input.mid(i);
    const double dc = sumY / samples.size();

    QVector<double> centred(samples.size());
    QVector<double> magnitudes(samples.size());
    for (int i = 0; i < samples.size(); ++i) {
        centred[i] = input.mid(i) - dc;
        magnitudes[i] = std::abs(centred.at(i));
    }

    // A 90th percentile amplitude ignores a single spike and gives the
    // Schmitt trigger enough hysteresis to reject high-frequency noise.
    const int robustIndex = std::clamp(int(0.9 * (magnitudes.size() - 1)), 0,
                                       int(magnitudes.size()) - 1);
    std::nth_element(magnitudes.begin(), magnitudes.begin() + robustIndex, magnitudes.end());
    const double robustRange = magnitudes.at(robustIndex);
    if (!(robustRange > 0.0)) {
        result.status = Status::NoRipple;
        result.reason = "no periodic ripple";
        return result;
    }
    const double hysteresis = std::max({robustRange * 0.25, limits.lsb * 0.75, 1e-12});
    const QVector<double> crossings = risingCrossings(centred, hysteresis);
    if (crossings.size() < 2) {
        result.status = Status::NoRipple;
        result.reason = "no periodic ripple";
        return result;
    }
    // A full period needs a crossing on both sides, so three usable periods
    // need at least five rising edges.
    if (crossings.size() < kMinCycles + 2) {
        result.status = Status::TooFewCycles;
        result.reason = "too few cycles";
        return result;
    }

    QVector<double> intervals;
    intervals.reserve(crossings.size() - 1);
    for (int i = 1; i < crossings.size(); ++i) {
        const double interval = crossings.at(i) - crossings.at(i - 1);
        if (interval > 0.0 && std::isfinite(interval))
            intervals.append(interval);
    }
    if (intervals.size() < kMinCycles + 1) {
        result.status = Status::TooFewCycles;
        result.reason = "too few cycles";
        return result;
    }

    const double medianInterval = median(intervals);
    if (!(medianInterval > 0.0)) {
        result.status = Status::NoRipple;
        result.reason = "no periodic ripple";
        return result;
    }

    QVector<double> periods;
    QVector<double> tops;
    QVector<double> bottoms;
    for (int i = 1; i < crossings.size(); ++i) {
        const double interval = crossings.at(i) - crossings.at(i - 1);
        if (interval < 0.5 * medianInterval || interval > 2.0 * medianInterval)
            continue;

        const int first = std::max(0, int(std::ceil(crossings.at(i - 1))));
        const int last = std::min(int(samples.size()) - 1, int(std::floor(crossings.at(i))));
        if (last <= first)
            continue;

        double top = -std::numeric_limits<double>::infinity();
        double bottom = std::numeric_limits<double>::infinity();
        for (int sample = first; sample <= last; ++sample) {
            top = std::max(top, input.top(sample));
            bottom = std::min(bottom, input.bottom(sample));
        }
        if (!std::isfinite(top) || !std::isfinite(bottom) || top <= bottom)
            continue;

        periods.append(interval);
        tops.append(top);
        bottoms.append(bottom);
    }

    if (periods.size() < kMinCycles) {
        result.status = Status::NoRipple;
        result.reason = "no stable ripple";
        return result;
    }

    const double period = median(periods);
    if (!(period > 0.0)) {
        result.status = Status::NoRipple;
        result.reason = "no stable ripple";
        return result;
    }

    double mean = 0.0;
    for (double value : periods)
        mean += value;
    mean /= periods.size();
    double variance = 0.0;
    for (double value : periods) {
        const double delta = value - mean;
        variance += delta * delta;
    }
    variance /= periods.size();
    if (std::sqrt(std::max(0.0, variance)) > 0.35 * period) {
        result.status = Status::NoRipple;
        result.reason = "irregular ripple";
        return result;
    }

    const double top = median(tops);
    const double bottom = median(bottoms);
    const double vpp = top - bottom;
    if (!(vpp > 0.0) || !std::isfinite(vpp)) {
        result.status = Status::NoRipple;
        result.reason = "no stable ripple";
        return result;
    }

    if (limits.known && limits.lsb > 0.0 && vpp < kMinResolutionCodes * limits.lsb) {
        result.status = Status::LowResolution;
        result.reason = "ripple below the ADC resolution";
        return result;
    }

    result.status = Status::Valid;
    result.top = top;
    result.bottom = bottom;
    result.vpp = vpp;
    result.frequency = 1.0 / (period * sampleSec);
    result.cycles = periods.size();
    result.reason = "periodic ripple";
    return result;
}

const char *name(Status status)
{
    switch (status) {
    case Status::Unknown:
        return "no data";
    case Status::NoRipple:
        return "no ripple";
    case Status::TooFewCycles:
        return "too few cycles";
    case Status::LowResolution:
        return "low resolution";
    case Status::Clipped:
        return "clipped";
    case Status::Valid:
        return "valid";
    }
    return "unknown";
}

} // namespace ripple
