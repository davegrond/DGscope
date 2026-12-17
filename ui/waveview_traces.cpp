#include "waveview.h"
#include "core/lanczos.h"
#include "theme.h"

#include <QPainter>
#include <QPainterPath>
#include <algorithm>
#include <cmath>
#include <iterator>

// A thick line as one filled outline, for an antialiased fillPath. Wide AA
// pens on a 1000+ point polyline cost about 210 ms per frame on the Mac:
// the stroker's round joins make a huge self-overlapping outline that the
// rasterizer then fills (Mac port, 2026-11-20, `sample` profile, zoomed in
// with sinc). Sample the polyline once at half-pixel intervals and reuse
// those extrema for the fine core and all phosphor layers.
void WaveView::drawTraceBands(QPainter &p, const QPolygonF &poly, const QColor &color, bool glow)
{
    const qreal dpr = p.device() ? p.device()->devicePixelRatioF() : 1.0;
    const double step = 1.0 / qMax<qreal>(2.0, dpr);
    double xMin = poly.first().x(), xMax = xMin;
    for (const QPointF &pt : poly) {
        xMin = qMin(xMin, pt.x());
        xMax = qMax(xMax, pt.x());
    }
    const int cols = qMax(1, int(std::ceil((xMax - xMin) / step)));
    m_traceScratch.lo.fill(1e300, cols);
    m_traceScratch.hi.fill(-1e300, cols);
    m_traceScratch.nextLo.resize(cols);
    m_traceScratch.nextHi.resize(cols);
    auto *lo = m_traceScratch.lo.data();
    auto *hi = m_traceScratch.hi.data();
    auto *nextLo = m_traceScratch.nextLo.data();
    auto *nextHi = m_traceScratch.nextHi.data();
    for (int k = 1; k < poly.size(); ++k) {
        QPointF a = poly[k - 1], b = poly[k];
        if (a.x() > b.x())
            std::swap(a, b);
        const double xa = (a.x() - xMin) / step, xb = (b.x() - xMin) / step;
        const int c0 = qBound(0, int(std::floor(xa)), cols - 1);
        const int c1 = qBound(0, int(std::floor(xb)), cols - 1);
        const double dx = xb - xa;
        for (int c = c0; c <= c1; ++c) {
            double ya = a.y(), yb = b.y();
            if (dx > 1e-9) {
                const double l = qMax(xa, double(c));
                const double r = qMin(xb, double(c + 1));
                ya = a.y() + (b.y() - a.y()) * (l - xa) / dx;
                yb = a.y() + (b.y() - a.y()) * (r - xa) / dx;
            }
            lo[c] = qMin(lo[c], qMin(ya, yb));
            hi[c] = qMax(hi[c], qMax(ya, yb));
        }
    }
    // Build wider bands from narrower extrema. Three overlapping windows
    // cover the next radius, so the cost per column is independent of width.
    struct Band { double width; int alpha; };
    static constexpr Band bands[] = {
        {0.5, 255}, {0.82, 175}, {1.45, 58}, {2.4, 24}, {4.0, 13}, {6.0, 8}, {9.0, 4}
    };
    const int count = glow ? int(std::size(bands)) : 2;
    m_traceScratch.outlines.resize(count);
    int previous = 0;
    for (int i = 0; i < count; ++i) {
        const double hw = bands[i].width;
        const int radius = int(std::ceil(hw / step));
        while (previous < radius) {
            const int delta = qMin(previous * 2 + 1, radius - previous);
            for (int c = 0; c < cols; ++c) {
                const int left = qMax(0, c - delta);
                const int right = qMin(cols - 1, c + delta);
                nextLo[c] = qMin(lo[c], qMin(lo[left], lo[right]));
                nextHi[c] = qMax(hi[c], qMax(hi[left], hi[right]));
            }
            std::swap(lo, nextLo);
            std::swap(hi, nextHi);
            previous += delta;
        }
        auto &out = m_traceScratch.outlines[i];
        out.clear();
        out.reserve(2 * cols + 4);
        out.append(QPointF(xMin - hw, lo[0] - hw));
        for (int c = 0; c < cols; ++c) {
            if (c && c + 1 < cols && lo[c - 1] == lo[c] && lo[c] == lo[c + 1])
                continue;
            out.append(QPointF(xMin + (c + 0.5) * step, lo[c] - hw));
        }
        out.append(QPointF(xMax + hw, lo[cols - 1] - hw));
        out.append(QPointF(xMax + hw, hi[cols - 1] + hw));
        for (int c = cols - 1; c >= 0; --c) {
            if (c && c + 1 < cols && hi[c - 1] == hi[c] && hi[c] == hi[c + 1])
                continue;
            out.append(QPointF(xMin + (c + 0.5) * step, hi[c] + hw));
        }
        out.append(QPointF(xMin - hw, hi[0] + hw));
    }
    p.setPen(Qt::NoPen);
    const bool light = theme::color(theme::kScopePlotBackground).lightness() > 128;
    const QColor core = light ? color.darker(120) : color.lighter(138);
    for (int i = count - 1; i >= 0; --i) {
        QColor ink = i == 0 ? core : color;
        ink.setAlpha(bands[i].alpha);
        p.setBrush(ink);
        p.drawPolygon(m_traceScratch.outlines[i]);
    }
    p.setBrush(Qt::NoBrush);
}

void WaveView::drawTraces(QPainter &p, const Grid &g)
{
    if (g.w <= 0 || g.h <= 0 || m_span <= 0.0)
        return;
    const int cy = g.y + g.h / 2;
    const double t0 = m_center - m_span / 2.0, t1 = m_center + m_span / 2.0;

    // Raw render paths:
    //  - sparse RAW samples (stride 1) + sinc mode: Lanczos-windowed
    //    sin(x)/x reconstruction, one point per pixel column, evaluated
    //    ONLY between the first and last real sample. Beyond the data the
    //    truncated kernel decays toward 0, which drew a fake line back to
    //    0 at the right edge.
    //  - dense samples (< 0.8 px apart, raw or decimated): per-pixel-column
    //    min/max envelope, so peaks never vanish - regardless of sinc mode.
    //  - sparse decimated (stride > 1) or Line mode: plain polyline. Peak-picking
    //    decimation is firmware work (batch 11 item 2).
    p.save();
    p.setRenderHint(QPainter::Antialiasing, true);
    p.setClipRect(QRect(g.x, g.y, g.w, g.h));
    const double rollShift = rollActive() ? m_rollShift : 0.0;
    for (int c = 0; c < 2; ++c) {
        // A mutable QVector subscript would detach the whole capture just to
        // read one sample. Apply the display shift to the time origin only.
        const ChannelFrame &cf = m_stableClock.isValid() ? m_stable[c] : m_frame.ch[c];
        if (!cf.valid || cf.v.isEmpty() || cf.xinc <= 0.0 || cf.yinc <= 0.0)
            continue;
        p.setOpacity(traceOpacity(c));
        const double origin = cf.xorig - rollShift
            + (m_useStableTrigger && !m_stableClock.isValid() ? m_frame.viewTriggerShift : 0.0);
        const double vdiv = chanVdiv(c);
        const double off = chanOffs(c); // screen divs = (v + off) / vdiv
        const int n = cf.v.size();
        const double pxPerSample = (cf.xinc / m_span) * g.w;
        const int i0 = qMax(0, int(std::ceil((t0 - origin) / cf.xinc)));
        const int i1 = qMin(n - 1, int(std::floor((t1 - origin) / cf.xinc)));
        // The line path takes one sample past each screen edge, so the
        // segment into the edge is drawn (clipped), and a zoom between two
        // samples still shows the line. j0..j1 is that wider range.
        const int j0 = qMax(0, int(std::floor((t0 - origin) / cf.xinc)));
        const int j1 = qMin(n - 1, int(std::ceil((t1 - origin) / cf.xinc)));
        if (j1 < j0)
            continue;

        QPolygonF poly;
        // Envelope columns as separate lines, drawn with drawLines() and no
        // antialiasing. As one QPainterPath with wide AA pens it took 1.6 s
        // per frame at about 1400 columns (test run 6 "traces" readout).
        QVector<QLineF> envelope;
        const bool peak = cf.isPeak();
        const auto sample = [&](int i) -> double {
            return peak ? (double(cf.v.at(i)) + cf.vHi.at(i)) / 2.0 : cf.v.at(i);
        };
        if (m_smooth && pxPerSample <= 1.0) {
            // Centered five-pixel mean. Use the midpoints of min/max
            // buckets when the firmware has already decimated the data.
            const double halfWindow = 2.5 / pxPerSample;
            const double u0 = (t0 - origin) / cf.xinc;
            int first = int(std::max(0.0, j0 - std::ceil(halfWindow)));
            int next = first;
            double sum = 0.0;
            poly.reserve(g.w + 1);
            for (int px = 0; px <= g.w; ++px) {
                const double u = u0 + px / pxPerSample;
                if (u < 0.0)
                    continue;
                if (u > n - 1)
                    break;
                const int lo = int(std::max(0.0, std::ceil(u - halfWindow)));
                const int hi = int(std::min(double(n - 1), std::floor(u + halfWindow)));
                while (next <= hi)
                    sum += sample(next++);
                while (first < lo)
                    sum -= sample(first++);
                const double y = sum / (next - first);
                poly.append(QPointF(g.x + px, cy - ((y + off) / vdiv) * (g.h / 8.0)));
            }
        } else if (peak && !m_smooth) {
            // 0.18.0 WAV:POIN:MODE PEAK: each bucket carries exact [min, max]
            // volts over its stride window. Draw directly as a per-pixel-column
            // envelope so narrow pulses and high-freq carriers never alias away.
            if (pxPerSample < 1.0) {
                int col = -1;
                double yMin = 0.0, yMax = 0.0;
                double prevMin = 0.0, prevMax = 0.0;
                bool havePrev = false;
                auto seal = [&](int colIdx) {
                    if (havePrev) {
                        if (prevMax < yMin)
                            yMin = prevMax;
                        else if (prevMin > yMax)
                            yMax = prevMin;
                    }
                    const double x = g.x + colIdx + 0.5;
                    envelope.append(QLineF(x, yMin, x, yMax));
                    prevMin = yMin;
                    prevMax = yMax;
                    havePrev = true;
                };
                for (int i = i0; i <= i1; ++i) {
                    const double x = g.x + g.w * (origin + double(i) * cf.xinc - t0)
                                             / m_span;
                    const int px = int(std::floor(x - g.x));
                    if (px < 0)
                        continue;
                    if (px > g.w)
                        break;
                    // Screen y is inverted: vHi (max V) -> smaller y (top).
                    const double yTop = cy - ((cf.vHi[i] + off) / vdiv) * (g.h / 8.0);
                    const double yBot = cy - ((cf.v[i] + off) / vdiv) * (g.h / 8.0);
                    if (px != col) {
                        if (col >= 0)
                            seal(col);
                        col = px;
                        yMin = yTop;
                        yMax = yBot;
                    } else {
                        yMin = qMin(yMin, yTop);
                        yMax = qMax(yMax, yBot);
                    }
                }
                if (col >= 0)
                    seal(col);
            } else {
                // Wide window with >= 1 px per bucket: interpolate upper/lower
                // envelope linearly across columns so the band stays continuous.
                for (int i = j0; i < j1; ++i) {
                    const double xa = g.w * (origin + double(i) * cf.xinc - t0) / m_span;
                    const double xb = g.w * (origin + double(i + 1) * cf.xinc - t0) / m_span;
                    const double ta = cy - ((cf.vHi[i] + off) / vdiv) * (g.h / 8.0);
                    const double ba = cy - ((cf.v[i] + off) / vdiv) * (g.h / 8.0);
                    const double tb = cy - ((cf.vHi[i + 1] + off) / vdiv) * (g.h / 8.0);
                    const double bb = cy - ((cf.v[i + 1] + off) / vdiv) * (g.h / 8.0);
                    const int c0 = qMax(0, int(std::floor(xa)));
                    const int c1 = qMin(g.w, int(std::ceil(xb)));
                    const double dx = xb - xa;
                    for (int px = c0; px <= c1; ++px) {
                        const double u = dx > 1e-9 ? qBound(0.0, (double(px) - xa) / dx, 1.0) : 0.0;
                        const double yTop = ta + (tb - ta) * u;
                        const double yBot = ba + (bb - ba) * u;
                        envelope.append(QLineF(g.x + px + 0.5, yTop, g.x + px + 0.5, yBot));
                    }
                }
            }
        } else if (!peak && cf.stride == 1 && m_renderSinc && pxPerSample >= 0.8) {
            // Reconstruct y(t) = sum v[i]*lanczos((t-t_i)/xinc) for pixel
            // columns whose t lies inside the sampled interval.
            const double u0 = (t0 - origin) / cf.xinc;
            const double du = (t1 - t0) / cf.xinc / g.w; // u per pixel
            for (int px = 0; px <= g.w; ++px) {
                const double u = u0 + du * px;
                if (u < 0.0)
                    continue; // before the first sample
                if (u > n - 1)
                    break;   // past the last sample: no extrapolation
                // Same curve the pump aligns the trigger crossing on.
                const double y = lanczosCurve(cf.v, u);
                poly.append(QPointF(g.x + px, cy - ((y + off) / vdiv) * (g.h / 8.0)));
            }
        } else if (pxPerSample < 0.8) {
            // Any dense data, decimated too: a polyline of thousands of
            // overlapping segments with wide antialiased pens cost the GUI
            // thread so much that render fell to 0.2 f/s at wide zoom (test
            // run, 3576 pts/ch). Columns cap the work at the plot width.
            // Min/max envelope: one vertical segment per pixel column. Each
            // column starts from the previous column's last sample, so
            // neighbors overlap and the trace stays continuous. Without it,
            // at 1-2 samples per column the segments did not touch and a
            // sine fell apart into dashes.
            int col = -1;
            double yMin = 0.0, yMax = 0.0, yLast = 0.0;
            bool haveLast = false;
            auto seal = [&](int colIdx) {
                const double x = g.x + colIdx + 0.5;
                envelope.append(QLineF(x, yMin, x, yMax));
            };
            for (int i = i0; i <= i1; ++i) {
                const double x = g.x + g.w * (origin + double(i) * cf.xinc - t0)
                                         / m_span;
                const int px = int(std::floor(x - g.x));
                if (px < 0)
                    continue;
                if (px > g.w)
                    break;
                const double y = cy - ((cf.v[i] + off) / vdiv) * (g.h / 8.0);
                if (px != col) {
                    if (col >= 0)
                        seal(col);
                    col = px;
                    yMin = yMax = haveLast ? yLast : y;
                }
                yMin = qMin(yMin, y);
                yMax = qMax(yMax, y);
                yLast = y;
                haveLast = true;
            }
            if (col >= 0)
                seal(col);
        } else {
            poly.reserve(j1 - j0 + 1);
            for (int i = j0; i <= j1; ++i) {
                const double t = origin + double(i) * cf.xinc;
                const double x = g.x + g.w * (t - t0) / m_span;
                const double y = cy - ((sample(i) + off) / vdiv) * (g.h / 8.0);
                poly.append(QPointF(x, y));
            }
        }

        // Glow pass then crisp pass.
        QColor glowC = theme::channel(c);
        glowC.setAlpha(34);
        // A busy polyline (many tall segments) is slow to stroke with wide
        // AA pens: one draw took 1.8 s on a zoom-in at about 1 px per
        // sample (test run 9). Past a total vertical travel of 20 plot
        // heights, rasterize the line into per-column min/max instead
        // (exact for a piecewise linear trace) and fill columns below.
        if (poly.size() >= 2) {
            double travel = 0.0;
            for (int k = 1; k < poly.size(); ++k)
                travel += std::abs(poly[k].y() - poly[k - 1].y());
            if (travel > 20.0 * g.h) {
                const int cols = g.w + 1;
                QVector<double> lo(cols, 1e300), hi(cols, -1e300);
                for (int k = 1; k < poly.size(); ++k) {
                    QPointF a = poly[k - 1], b = poly[k];
                    if (a.x() > b.x())
                        std::swap(a, b);
                    const double xa = a.x() - g.x, xb = b.x() - g.x;
                    if (xb < 0.0 || xa > g.w)
                        continue;
                    const int c0 = qMax(0, int(std::floor(xa)));
                    const int c1 = qMin(g.w, int(std::floor(xb)));
                    const double dx = xb - xa;
                    for (int c = c0; c <= c1; ++c) {
                        double ya = a.y(), yb = b.y();
                        if (dx > 1e-9) {
                            const double l = qMax(xa, double(c));
                            const double r = qMin(xb, double(c + 1));
                            ya = a.y() + (b.y() - a.y()) * (l - xa) / dx;
                            yb = a.y() + (b.y() - a.y()) * (r - xa) / dx;
                        }
                        lo[c] = qMin(lo[c], qMin(ya, yb));
                        hi[c] = qMax(hi[c], qMax(ya, yb));
                    }
                }
                for (int c = 0; c < cols; ++c) {
                    if (hi[c] >= lo[c]) {
                        const double x = g.x + c + 0.5;
                        envelope.append(QLineF(x, lo[c], x, hi[c]));
                    }
                }
                poly.clear();
            }
        }
        if (poly.size() >= 2)
            drawTraceBands(p, poly, theme::channel(c), m_traceGlow);
        if (!envelope.isEmpty()) {
            // Columns: AA off. Square caps so a flat column (yMin == yMax)
            // still draws. The halo pass is optional; the core stays 2 px wide.
            // Filled rects, not pens: no stroker at all (drawLines with
            // 2-3 px pens still cost about 20-27 ms per frame, run 9).
            // One filled band per pass, not one fillRect per column: Qt
            // 6.12 on macOS hands every raster fillRect to a thread pool
            // and waits, so about 3000 small rects cost 88-108 ms per frame
            // (Mac port, 2026-11-20, `sample` profile). Each pixel column
            // of the band spans the union of the rects that covered it.
            p.setRenderHint(QPainter::Antialiasing, false);
            const int yLo = g.y - 2, yHi = g.y + g.h + 2;
            const int bx0 = g.x - 3, cols = g.w + 8;
            QVector<int> bt(cols), bb(cols);
            for (int pass = m_traceGlow ? 0 : 1; pass < 2; ++pass) {
                bt.fill(INT_MAX);
                bb.fill(INT_MIN);
                const bool halo = pass == 0;
                const int xFrom = halo ? -2 : 0, xTo = halo ? 3 : 1;
                const int padTop = halo ? 3 : 1, padBot = halo ? 3 : 1;
                for (const QLineF &l : std::as_const(envelope)) {
                    const int xi = int(std::floor(l.x1()));
                    int top = int(std::floor(qMin(l.y1(), l.y2())));
                    int bot = int(std::ceil(qMax(l.y1(), l.y2())));
                    top = qBound(yLo, top, yHi) - padTop;
                    bot = qBound(yLo, bot, yHi) + padBot; // exclusive
                    for (int dx = xFrom; dx <= xTo; ++dx) {
                        const int k = xi + dx - bx0;
                        if (k < 0 || k >= cols)
                            continue;
                        bt[k] = qMin(bt[k], top);
                        bb[k] = qMax(bb[k], bot);
                    }
                }
                // Runs of covered columns -> one polygon each: top edge
                // left to right, bottom edge back.
                QPainterPath band;
                int k = 0;
                while (k < cols) {
                    if (bb[k] <= bt[k]) {
                        ++k;
                        continue;
                    }
                    int e = k;
                    while (e < cols && bb[e] > bt[e])
                        ++e;
                    QPolygonF poly2;
                    poly2.reserve(4 * (e - k));
                    for (int i = k; i < e; ++i) {
                        poly2.append(QPointF(bx0 + i, bt[i]));
                        poly2.append(QPointF(bx0 + i + 1, bt[i]));
                    }
                    for (int i = e - 1; i >= k; --i) {
                        poly2.append(QPointF(bx0 + i + 1, bb[i]));
                        poly2.append(QPointF(bx0 + i, bb[i]));
                    }
                    band.addPolygon(poly2);
                    band.closeSubpath();
                    k = e;
                }
                p.fillPath(band, pass == 0 ? glowC : theme::channel(c));
            }
            p.setRenderHint(QPainter::Antialiasing, true);
        }
        // Real samples as dots once they are far enough apart to matter.
        if (cf.stride == 1 && pxPerSample >= 10.0) {
            p.setPen(Qt::NoPen);
            p.setBrush(theme::channel(c));
            for (int i = i0; i <= i1; ++i) {
                const double t = origin + double(i) * cf.xinc;
                const double x = g.x + g.w * (t - t0) / m_span;
                const double y = cy - ((cf.v[i] + off) / vdiv) * (g.h / 8.0);
                p.drawEllipse(QPointF(x, y), 1.6, 1.6);
            }
        }
    }
    p.restore();
}
