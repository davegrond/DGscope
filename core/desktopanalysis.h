#pragma once

#include "framepump.h"

#include <algorithm>
#include <cmath>
#include <complex>

namespace desktopAnalysis {

constexpr double pi = 3.14159265358979323846;

// The spectrum plot is about a thousand pixels wide, so bins beyond this are
// never resolved on screen. The record path hands in the whole 64K record; a
// transform that size ran on the UI thread and cost tens of milliseconds per
// refresh, so the analysis window is capped here (the record itself stays 64K).
constexpr int kMaxSpectrumSamples = 8192;

struct Spectrum {
    QVector<double> hz, dbv;
    int peak = -1;
    double binHz = 0.0;
};

inline Spectrum spectrum(const ChannelFrame &channel)
{
    Spectrum result;
    if (!channel.valid || channel.isPeak() || !(channel.xinc > 0) || !std::isfinite(channel.xinc))
        return result;
    int n = 1;
    while (n * 2 <= channel.v.size() && n < kMaxSpectrumSamples)
        n *= 2;
    if (n < 32)
        return result;

    const int first = (channel.v.size() - n) / 2;
    double mean = 0.0, sumWindow = 0.0;
    for (int i = 0; i < n; ++i) {
        const double value = channel.v[first + i];
        if (!std::isfinite(value))
            return result;
        mean += value;
    }
    mean /= n;

    QVector<std::complex<double>> bins(n);
    for (int i = 0, bitReversed = 0; i < n; ++i) {
        const double w = 0.5 - 0.5 * std::cos(2 * pi * i / n);
        sumWindow += w;
        bins[bitReversed] = (channel.v[first + i] - mean) * w;
        int bit = n / 2;
        while (bit && (bitReversed & bit)) {
            bitReversed ^= bit;
            bit /= 2;
        }
        bitReversed ^= bit;
    }
    for (int size = 2; size <= n; size *= 2) {
        const auto rotation = std::polar(1.0, -2 * pi / size);
        for (int i = 0; i < n; i += size) {
            std::complex<double> phase(1.0, 0.0);
            for (int j = 0; j < size / 2; ++j) {
                const auto a = bins[i + j], b = phase * bins[i + j + size / 2];
                bins[i + j] = a + b;
                bins[i + j + size / 2] = a - b;
                phase *= rotation;
            }
        }
    }
    result.binHz = 1.0 / (n * channel.xinc);
    result.hz.reserve(n / 2 - 1);
    result.dbv.reserve(n / 2 - 1);
    double strongest = -150.0;
    for (int k = 1; k < n / 2; ++k) {
        const double rms = std::sqrt(2.0) * std::abs(bins[k]) / sumWindow;
        const double dbv = 20 * std::log10(std::max(rms, 1e-8));
        if (dbv > strongest) {
            strongest = dbv;
            result.peak = result.hz.size();
        }
        result.hz.append(k * result.binHz);
        result.dbv.append(dbv);
    }
    return result;
}

// Fit DC plus a sinusoid at the generator frequency. Per-channel offsets and
// the capture's start phase cancel when dividing the two calibrated phasors.
inline std::complex<double> fundamental(const ChannelFrame &ch, double hz, double origin)
{
    const int n = ch.v.size();
    if (!ch.valid || ch.isPeak() || n < 32 || !(ch.xinc > 0) || !(ch.yinc > 0)
        || hz * ch.xinc > 0.2 || hz * ch.xinc * n < 1.8)
        return {};

    const double angle = 2 * pi * hz * ch.xinc;
    auto phase = std::polar(1.0, 2 * pi * hz * (ch.xorig - origin));
    const auto step = std::polar(1.0, angle);
    double c = 0, s = 0, cc = 0, ss = 0, cs = 0, y = 0, yy = 0, yc = 0, ys = 0;
    for (float sample : ch.v) {
        const double adc = sample / ch.yinc + ch.yorg + ch.yref;
        if (!std::isfinite(adc) || adc <= 0.5 || adc >= 254.5)
            return {};
        const double cr = phase.real(), si = phase.imag();
        c += cr; s += si; cc += cr * cr; ss += si * si; cs += cr * si;
        y += sample; yy += sample * sample; yc += sample * cr; ys += sample * si;
        phase *= step;
    }
    cc -= c * c / n;
    ss -= s * s / n;
    cs -= c * s / n;
    yc -= y * c / n;
    ys -= y * s / n;
    const double determinant = cc * ss - cs * cs;
    if (!(determinant > 0))
        return {};
    const double a = (ss * yc - cs * ys) / determinant;
    const double b = (cc * ys - cs * yc) / determinant;
    const double explained = a * yc + b * ys;
    if (!(explained > 0 && explained >= 0.60 * (yy - y * y / n)) || std::hypot(a, b) < 1.5 * ch.yinc)
        return {};
    return {a, -b};
}

} // namespace desktopAnalysis
