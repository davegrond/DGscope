#pragma once

#include "framepump.h"

#include <QColor>
#include <QImage>
#include <QVector>

#include <algorithm>
#include <cmath>

// Eye diagram: fold the samples of successive captures on a bit period so all
// unit intervals land on top of each other. The crossing histogram next to it
// shows how much the edges wander.
namespace eye {

struct Grid {
    int width = 480;
    int height = 280;
    int bins = 64;
    QVector<float> cells; // width * height
    QVector<float> hist;  // bins, crossing phase in UI around the ideal edge
    double period = 0.0;  // seconds per unit interval
    double bottom = 0.0, top = 0.0; // vertical range of the last frame, V
    int frames = 0;

    void reset(int w = 480, int h = 280, int hb = 64)
    {
        width = std::max(2, w);
        height = std::max(2, h);
        bins = std::max(4, hb);
        cells.assign(width * height, 0.0f);
        hist.assign(bins, 0.0f);
        period = 0.0;
        bottom = top = 0.0;
        frames = 0;
    }

    bool ready() const { return cells.size() == width * height && frames > 0; }
};

// Median interval between rising edges, when the train is regular enough.
inline double estimatePeriod(const ChannelFrame &ch)
{
    if (!ch.valid || ch.v.size() < 8 || !(ch.xinc > 0))
        return 0.0;
    double low = 1e300, high = -1e300;
    for (float value : ch.v) {
        if (!std::isfinite(value))
            continue;
        low = std::min(low, double(value));
        high = std::max(high, double(value));
    }
    if (!(high - low > 0))
        return 0.0;
    const double mid = (low + high) / 2.0;
    QVector<double> edges;
    for (int i = 1; i < ch.v.size(); ++i) {
        const double a = ch.v.at(i - 1), b = ch.v.at(i);
        if (!std::isfinite(a) || !std::isfinite(b))
            continue;
        if (a < mid && b >= mid) {
            const double fraction = b > a ? (mid - a) / (b - a) : 0.0;
            edges.append(ch.xorig + (i - 1 + fraction) * ch.xinc);
        }
    }
    if (edges.size() < 4)
        return 0.0;
    QVector<double> gaps;
    gaps.reserve(edges.size() - 1);
    for (int i = 1; i < edges.size(); ++i)
        gaps.append(edges.at(i) - edges.at(i - 1));
    std::sort(gaps.begin(), gaps.end());
    const double median = gaps.at(gaps.size() / 2);
    if (!(median > 0))
        return 0.0;
    int close = 0;
    for (double gap : gaps)
        if (std::abs(gap - median) <= median * 0.15)
            ++close;
    if (close < int(gaps.size() * 0.6))
        return 0.0;
    return median;
}

// Add one capture. t0 is the first rising edge in this capture, so the eye
// stays put while the trigger keeps its edge in view. Returns false when the
// frame has no usable edge.
inline bool add(Grid &grid, const ChannelFrame &ch, double period)
{
    if (!grid.cells.size())
        grid.reset(grid.width, grid.height, grid.bins);
    if (!ch.valid || ch.v.size() < 8 || !(ch.xinc > 0) || !(period > 0))
        return false;

    double low = 1e300, high = -1e300;
    for (float value : ch.v) {
        if (!std::isfinite(value))
            continue;
        low = std::min(low, double(value));
        high = std::max(high, double(value));
    }
    if (!(high - low > 0))
        return false;
    const double mid = (low + high) / 2.0;
    const double pad = (high - low) * 0.12;
    grid.bottom = low - pad;
    grid.top = high + pad;
    grid.period = period;

    for (float &cell : grid.cells)
        cell *= 0.965f;

    double t0 = 0.0;
    bool haveT0 = false;
    for (int i = 1; i < ch.v.size() && !haveT0; ++i) {
        const double a = ch.v.at(i - 1), b = ch.v.at(i);
        if (std::isfinite(a) && std::isfinite(b) && a < mid && b >= mid) {
            const double fraction = b > a ? (mid - a) / (b - a) : 0.0;
            t0 = ch.xorig + (i - 1 + fraction) * ch.xinc;
            haveT0 = true;
        }
    }
    if (!haveT0)
        return false;

    const double span = grid.top - grid.bottom;
    const int stride = std::max(1, int(ch.v.size()) / 20000);
    for (int i = 0; i < ch.v.size(); i += stride) {
        const double value = ch.v.at(i);
        if (!std::isfinite(value))
            continue;
        double phase = std::fmod(ch.xorig + i * ch.xinc - t0, 2.0 * period);
        if (phase < 0)
            phase += 2.0 * period;
        const int x = std::clamp(int(phase / (2.0 * period) * grid.width), 0, grid.width - 1);
        const int y = std::clamp(int((1.0 - (value - grid.bottom) / span) * (grid.height - 1)), 0,
                                 grid.height - 1);
        grid.cells[y * grid.width + x] += 1.0f;
    }

    // Jitter: each rising edge against the nearest ideal edge of the train.
    for (int i = 1; i < ch.v.size(); ++i) {
        const double a = ch.v.at(i - 1), b = ch.v.at(i);
        if (!std::isfinite(a) || !std::isfinite(b) || !(a < mid && b >= mid))
            continue;
        const double fraction = b > a ? (mid - a) / (b - a) : 0.0;
        const double edge = ch.xorig + (i - 1 + fraction) * ch.xinc;
        double phase = std::fmod(edge - t0, period) / period;
        if (phase > 0.5)
            phase -= 1.0;
        const int bin = std::clamp(int((phase + 0.5) * grid.bins), 0, grid.bins - 1);
        grid.hist[bin] += 1.0f;
    }

    ++grid.frames;
    return true;
}

inline QImage render(const Grid &grid, const QColor &trace, const QColor &background)
{
    QImage picture(grid.width, grid.height, QImage::Format_RGB32);
    picture.fill(background);
    float strongest = 0.0f;
    for (float cell : grid.cells)
        strongest = std::max(strongest, cell);
    if (!(strongest > 0))
        return picture;
    const double norm = 1.0 / std::sqrt(double(strongest));
    for (int y = 0; y < grid.height; ++y) {
        for (int x = 0; x < grid.width; ++x) {
            const double level = std::sqrt(double(grid.cells.at(y * grid.width + x))) * norm;
            if (level <= 0.02)
                continue;
            const double t = std::clamp(level, 0.0, 1.0);
            picture.setPixelColor(x, y,
                QColor::fromRgbF(background.redF() + (trace.redF() - background.redF()) * t,
                                 background.greenF() + (trace.greenF() - background.greenF()) * t,
                                 background.blueF() + (trace.blueF() - background.blueF()) * t));
        }
    }
    return picture;
}

} // namespace eye
