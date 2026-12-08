#include "core/logiclevel.h"

#include <algorithm>
#include <cmath>

#include <QtGlobal>

namespace logiclevel {
namespace {

constexpr int kMaxPoints = 2048;
constexpr double kLowMax = 0.8;    // TTL VIL
constexpr double kHighMin = 2.0;   // TTL VIH
constexpr double kHighMax = 5.5;   // above a 5 V TTL rail

double percentile(const QVector<float> &sorted, double p)
{
    if (sorted.isEmpty())
        return 0.0;
    const int i = qBound(0, int(p * (sorted.size() - 1)), sorted.size() - 1);
    return sorted[i];
}

int countEdges(const QVector<float> &samples, double low, double high)
{
    const double span = high - low;
    const double lo = low + 0.30 * span;
    const double hi = high - 0.30 * span;
    int state = -1; // -1 unknown, 0 low, 1 high
    int edges = 0;
    for (float x : samples) {
        if (x <= lo) {
            if (state == 1)
                ++edges;
            state = 0;
        } else if (x >= hi) {
            if (state == 0)
                ++edges;
            state = 1;
        }
    }
    return edges;
}

// Split the samples into contiguous high and low plateaus. The 30/70
// hysteresis is the one countEdges() already uses, so a slow or noisy edge
// does not create extra runs. Times are relative to the first sample.
void findRuns(Result &r, const QVector<float> &samples, int step, double sampleSec)
{
    const double sep = r.high - r.low;
    if (!(sep > 0.0) || !(sampleSec > 0.0) || samples.isEmpty())
        return;
    const double lo = r.low + 0.30 * sep;
    const double hi = r.high - 0.30 * sep;
    const double dt = qMax(1, step) * sampleSec;
    constexpr int kMinSamples = 3;
    constexpr int kMaxRuns = 512;

    const auto close = [&](int start, int end, bool high) {
        if (end - start + 1 < kMinSamples || r.runs.size() >= kMaxRuns)
            return;
        Run run;
        run.start = start * dt;
        run.end = end * dt;
        run.mid = 0.5 * (run.start + run.end);
        run.volts = high ? r.high : r.low;
        run.high = high;
        r.runs.append(run);
    };

    int state = -1; // -1 unknown, 0 low, 1 high
    int start = 0;
    for (int i = 0; i < samples.size(); ++i) {
        if (state != 1 && samples.at(i) >= hi) {
            if (state == 0)
                close(start, i - 1, false);
            state = 1;
            start = i;
        } else if (state != 0 && samples.at(i) <= lo) {
            if (state == 1)
                close(start, i - 1, true);
            state = 0;
            start = i;
        }
    }
    if (state >= 0)
        close(start, samples.size() - 1, state == 1);
}

Result staticLevel(double mean, double sigma)
{
    Result r;
    r.low = mean;
    r.high = mean;
    r.noise = sigma;
    if (mean >= kHighMin && mean <= kHighMax && sigma <= 0.05) {
        r.state = State::High;
        r.confidence = 1.0;
        r.reason = "static high";
    } else if (mean >= -0.3 && mean <= kLowMax && sigma <= 0.05) {
        r.state = State::Low;
        r.confidence = 1.0;
        r.reason = "static low";
    } else if (mean > kLowMax && mean < kHighMin) {
        r.state = State::NotTtl;
        r.reason = "level outside TTL";
    } else {
        r.state = State::Floating;
        r.reason = "no stable levels";
    }
    return r;
}

} // namespace

Result classify(const QVector<float> &volts, double sampleSec)
{
    Result r;
    if (!(sampleSec > 0.0)) {
        r.reason = "no time base";
        return r;
    }
    const int n = volts.size();
    if (n < 32) {
        r.reason = "too short";
        return r;
    }

    // The screen window is already decimated; cap the work for the deep
    // record and keep the histogram representative.
    const int step = qMax(1, n / kMaxPoints);
    QVector<float> s;
    s.reserve(n / step + 1);
    for (int i = 0; i < n; i += step)
        s.append(volts[i]);
    if (s.size() < 32) {
        r.reason = "too short";
        return r;
    }

    double mean = 0.0;
    for (float x : s)
        mean += x;
    mean /= s.size();
    r.mean = mean;

    double sigma = 0.0;
    for (float x : s)
        sigma += (x - mean) * (x - mean);
    sigma = std::sqrt(sigma / s.size());

    float mn = s.front();
    float mx = s.front();
    for (float x : s) {
        mn = qMin(mn, x);
        mx = qMax(mx, x);
    }
    if (mx - mn < 0.08)
        return staticLevel(mean, sigma);

    QVector<float> sorted = s;
    std::sort(sorted.begin(), sorted.end());
    double low = percentile(sorted, 0.10);
    double high = percentile(sorted, 0.90);

    // Two-means split: a TTL line has two tight plateaus, a sine or noise
    // does not. The centres are re-estimated a few times from the data.
    for (int it = 0; it < 12; ++it) {
        const double mid = (low + high) / 2.0;
        double sl = 0.0, sh = 0.0;
        int nl = 0, nh = 0;
        for (float x : s) {
            if (x < mid) {
                sl += x;
                ++nl;
            } else {
                sh += x;
                ++nh;
            }
        }
        if (nl == 0 || nh == 0)
            break;
        low = sl / nl;
        high = sh / nh;
    }

    const double mid = (low + high) / 2.0;
    double sl = 0.0, sh = 0.0, ql = 0.0, qh = 0.0;
    int nl = 0, nh = 0;
    for (float x : s) {
        if (x < mid) {
            sl += x;
            ql += double(x) * x;
            ++nl;
        } else {
            sh += x;
            qh += double(x) * x;
            ++nh;
        }
    }
    if (nl < 8 || nh < 8)
        return staticLevel(mean, sigma);

    low = sl / nl;
    high = sh / nh;
    double varLow = ql / nl - low * low;
    double varHigh = qh / nh - high * high;
    varLow = qMax(0.0, varLow);
    varHigh = qMax(0.0, varHigh);
    const double noise = std::sqrt((varLow * nl + varHigh * nh) / s.size());
    const double sep = high - low;

    if (sep < 0.2)
        return staticLevel(mean, sigma);

    r.low = low;
    r.high = high;
    r.noise = noise;

    const double fracLow = double(nl) / s.size();
    const double fracHigh = double(nh) / s.size();
    const double bandLo = low + 0.25 * sep;
    const double bandHi = high - 0.25 * sep;
    int inBand = 0;
    for (float x : s) {
        if (x > bandLo && x < bandHi)
            ++inBand;
    }
    const double midFrac = double(inBand) / s.size();
    const int edges = countEdges(s, low, high);

    // A digital line has two populated, quiet plateaus, fast transitions
    // and at least one complete pulse. A sine, triangle or noise leaves a
    // large part of its samples in the middle band.
    const bool digital = fracLow >= 0.01 && fracHigh >= 0.01
                         && noise <= qMax(0.08, 0.10 * sep)
                         && midFrac <= 0.15 && edges >= 2;
    if (!digital) {
        r.state = State::Floating;
        r.reason = edges == 0 ? "no transitions" : "no stable levels";
        return r;
    }

    findRuns(r, s, step, sampleSec);

    const double marginLow = kLowMax - low;
    const double marginHigh = high - kHighMin;
    const bool ttl = low >= -0.3 && low <= kLowMax
                     && high >= kHighMin && high <= kHighMax
                     && sep >= (kHighMin - kLowMax)
                     && 3.0 * noise <= qMin(marginLow, marginHigh);
    if (!ttl) {
        r.state = State::NotTtl;
        r.reason = "not TTL";
        return r;
    }

    const double margin = qMin(marginLow, marginHigh);
    const double clean = 1.0 - qBound(0.0, noise / qMax(sep, 0.5), 1.0);
    r.state = State::Square;
    r.confidence = qBound(0.0, margin / 0.8, 1.0) * qBound(0.0, clean, 1.0);
    r.reason = "TTL square";
    return r;
}

QString badge(State state)
{
    switch (state) {
    case State::High:
    case State::Square:
        return QStringLiteral("1");
    case State::Low:
        return QStringLiteral("0");
    case State::NotTtl:
    case State::Floating:
        return QStringLiteral("?");
    case State::Unknown:
        break;
    }
    return {};
}

QString runBadge(State state, bool high)
{
    if (state == State::Square)
        return high ? QStringLiteral("1") : QStringLiteral("0");
    return QStringLiteral("?");
}

const char *name(State state)
{
    switch (state) {
    case State::Unknown:
        return "unknown";
    case State::High:
        return "high";
    case State::Low:
        return "low";
    case State::Square:
        return "square";
    case State::NotTtl:
        return "not TTL";
    case State::Floating:
        return "floating";
    }
    return "unknown";
}

} // namespace logiclevel
