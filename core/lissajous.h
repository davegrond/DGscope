#pragma once

#include <cmath>
#include <vector>

// X-Y helper: compares two channels that were captured at the same instants.
// The frequency comes from the rising crossings of CH1; the phase and the
// amplitude ratio come from one Fourier term at that frequency in each channel,
// with a Hann window. A DC offset or a different vertical position therefore
// does not move the reading. Pure maths, so the regression test drives it with
// synthetic waves.
namespace lissajous {

struct Result {
    bool ok = false;       // both waves are periodic enough to measure
    double phaseDeg = 0.0; // positive: CH2 leads CH1, wrapped to +-180
    double gainDb = 0.0;   // 20 log10(CH2 / CH1) at the fundamental
    double freqHz = 0.0;   // from the crossings of CH1
};

namespace detail {

constexpr double kPi = 3.14159265358979323846;

struct Wave {
    std::vector<double> up; // times of rising crossings of the mean
};

inline bool crossings(const float *v, int n, double dt, Wave *out)
{
    if (!v || n < 16 || !(dt > 0.0) || !out)
        return false;
    double sum = 0.0;
    for (int i = 0; i < n; ++i)
        sum += v[i];
    const double mean = sum / n;
    out->up.clear();
    for (int i = 1; i < n; ++i) {
        const double a = v[i - 1] - mean;
        const double b = v[i] - mean;
        if (a < 0.0 && b >= 0.0) {
            const double share = b != a ? -a / (b - a) : 0.0;
            out->up.push_back((i - 1 + share) * dt);
        }
    }
    return out->up.size() >= 2;
}

// One Fourier term at `hz`, with a Hann window so the ends of the window do not
// leak into the result.
inline void term(const float *v, int n, double dt, double hz, double *re, double *im)
{
    double sr = 0.0;
    double si = 0.0;
    const double span = n > 1 ? double(n - 1) : 1.0;
    for (int i = 0; i < n; ++i) {
        const double w = 0.5 - 0.5 * std::cos(2.0 * kPi * i / span);
        const double angle = 2.0 * kPi * hz * i * dt;
        sr += w * v[i] * std::cos(angle);
        si -= w * v[i] * std::sin(angle);
    }
    *re = sr;
    *im = si;
}

} // namespace detail

// `x` and `y` hold the same number of samples, taken `dt` seconds apart.
inline Result measure(const float *x, const float *y, int n, double dt)
{
    Result result;
    detail::Wave a, b;
    if (!detail::crossings(x, n, dt, &a) || !detail::crossings(y, n, dt, &b))
        return result;
    const double period = (a.up.back() - a.up.front()) / double(a.up.size() - 1);
    if (!(period > 0.0))
        return result;
    const double hz = 1.0 / period;
    double xr = 0.0, xi = 0.0, yr = 0.0, yi = 0.0;
    detail::term(x, n, dt, hz, &xr, &xi);
    detail::term(y, n, dt, hz, &yr, &yi);
    const double ax = std::hypot(xr, xi);
    const double ay = std::hypot(yr, yi);
    if (!(ax > 1e-12) || !(ay > 1e-12))
        return result;
    // Y / X: the phase of CH2 against CH1 at the fundamental.
    const double cr = yr * xr + yi * xi;
    const double ci = yi * xr - yr * xi;
    result.phaseDeg = std::atan2(ci, cr) * 180.0 / detail::kPi;
    result.gainDb = 20.0 * std::log10(ay / ax);
    result.freqHz = hz;
    result.ok = true;
    return result;
}

} // namespace lissajous
