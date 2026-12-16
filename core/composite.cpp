#include "composite.h"
#include <algorithm>
#include <cmath>
#include <complex>

namespace composite {
namespace {
using C = std::complex<double>;
constexpr double tau = 6.283185307179586;
constexpr int width = 720;
bool shortLine(Standard s) { return s == Ntsc || s == Pal60 || s == P240; }
bool progressive(Standard s) { return s == P240 || s == P288; }
double carrier(Standard s) { return s == Ntsc || s == P240 ? 3579545.454545 : 4433618.75; }
double lineTime(bool ntsc) { return ntsc ? 63.5555555556e-6 : 64e-6; }
int active(bool ntsc) { return ntsc ? 240 : 288; }
int first(bool ntsc) { return ntsc ? 19 : 22; } // relative to the first broad sync pulse
double period(bool ntsc, bool prog) { return (ntsc ? 262 : 312) + (prog ? 0 : 0.5); }
QRgb patternPixel(Pattern pattern, int x, int y, int h, const QImage &custom)
{
    static const QRgb bars[] = {0xffffff,0xffff00,0x00ffff,0x00ff00,0xff00ff,0xff0000,0x0000ff,0};
    if (pattern == Custom)
        return custom.pixel(x * custom.width() / width, y * custom.height() / h);
    if (pattern == Bars || (pattern == Card && y < h / 3))
        return bars[x / 90];
    if (pattern == Grey || (pattern == Card && y < h * 2 / 3)) {
        const int v = x * 16 / width * 17;
        return qRgb(v, v, v);
    }
    return ((x / 45 + y * 12 / h) & 1) ? 0xeeeeee : 0x111111;
}
struct Line { int start; int row; C burst; double black; };
}

Signal simulate(Standard s, Pattern pattern, const QImage &custom, int noise, unsigned seed, double rate, Fault fault, int strength)
{
    if (pattern == Custom && custom.isNull())
        return {};
    if (s == Auto) s = Pal;
    const bool n = shortLine(s), prog = progressive(s);
    const int h = active(n) * (prog ? 1 : 2);
    const double length = lineTime(n) * rate, field = period(n, prog);
    const double step = tau * carrier(s) / rate;
    const int broad = n ? 6 : 5;
    const double start = n ? 9.5 : 10.4;
    const double amount = qBound(0, strength, 100)*.01;
    const double chromaGain = fault == ColourLoss ? 1.-amount : 1.;
    Signal out;
    out.rate = rate;
    // Include pre-equalisation and a second field. No image metadata travels
    // with the samples: the receiver must find every line and its parity.
    out.volts.resize(int((2 * field + 5) * length));
    for (int i = 0; i < out.volts.size(); ++i) {
        const double t = i / length - 4;
        const int f = int(std::floor(t / field));
        const double local = t - f * field;
        const int l = int(std::floor(t));
        const double us = (t - l) * lineTime(n) * 1e6;
        const int half = int(local * 2);
        double v = 0;
        if (half < broad * 2 || local >= field - broad * 0.5) {
            const double a = (local - half * 0.5) * lineTime(n) * 1e6;
            if (a < (half < broad ? lineTime(n) * 5e5 - 4.7 : 2.35))
                v = -0.3;
        } else if (us < 4.7) {
            v = -0.3;
        } else {
            const double phase = i * step;
            const int sign = (l & 1) ? -1 : 1;
            const bool pal = s != Ntsc && s != P240;
            if (us >= 5.55 && us < 7.95) {
                v = chromaGain * 0.15 * std::sin(phase + tau * (pal ? sign * 0.375 : 0.5));
            } else if (us >= start && us < start + 52) {
                const int line = l - int(std::ceil(f * field)) - first(n);
                if (line >= 0 && line < active(n)) {
                    const int y = prog ? line : 2 * line + (f & 1);
                    const QRgb pix = patternPixel(pattern, int((us - start) * width / 52), y, h, custom);
                    const double r = qRed(pix)/255., g = qGreen(pix)/255., b = qBlue(pix)/255.;
                    const double lum = .299*r + .587*g + .114*b;
                    v = .7 * (lum + chromaGain*(.492*(b-lum)*std::sin(phase)
                             + .877*(r-lum)*std::cos(phase)*(pal ? sign : 1)));
                }
            }
        }
        // Reduce groups of horizontal sync pulses without moving active video.
        if (fault == WeakSync && l >= 0 && half >= broad*2 && local < field-broad*.5 &&
            us < 4.7 && (l%36) < qRound(12*amount))
            v *= .15;
        if (fault == Hum)
            v += .105*amount*std::sin(tau*(n ? 60 : 50)*i/rate);
        seed = 1664525u * seed + 1013904223u;
        out.volts[i] = float(v + noise * 0.001 * ((seed >> 16) / 32768. - 1));
    }
    if (fault == Echo) {
        const int delay = qMax(1, qRound(rate*1.6e-6));
        for (int i = int(out.volts.size())-1; i >= delay; --i)
            out.volts[i] += float(.45*amount*out.volts[i-delay]);
    }
    return out;
}

Picture decode(const Signal &in, Standard forced)
{
    Picture out;
    const auto &v = in.volts;
    const double rate = in.rate, us = rate * 1e-6;
    if (!(rate >= 5e6 && rate <= 250e6) || v.size() < rate * .001)
        return {};
    // Estimate sync tip and blanking level from the distribution of low
    // samples. Colour excursions can go below black, but are very short.
    QVector<float> sample;
    for (int i = 0; i < v.size(); i += qMax(1, int(v.size()/16000))) {
        if (!std::isfinite(v[i])) return {};
        sample.append(v[i]);
    }
    std::sort(sample.begin(), sample.end());
    const double tip = sample[sample.size()/50];
    const double blank = sample[sample.size()*14/100];
    if (blank - tip < 0.001) return {};
    const double threshold = tip + .48*(blank-tip);
    QVector<int> edges, sync;
    QVector<double> periods;
    for (int i = 0; i < v.size();) {
        if (!(v[i] < threshold)) { ++i; continue; }
        const int begin = i;
        while (i < v.size() && v[i] < threshold) ++i;
        const double duration = (i - begin)/us;
        if (begin == 0) continue;
        if (duration > 24 && duration < 30) {
            if (sync.isEmpty() || begin - sync.last() > 200*us)
                sync.append(begin);
        } else if (duration > 3.6 && duration < 5.8) {
            if (!edges.isEmpty()) {
                const double dt = begin - edges.last();
                if (dt > 62*us && dt < 65*us) periods.append(dt);
            }
            edges.append(begin);
        }
    }
    if (periods.size() < 12 || sync.isEmpty()) return {};
    double mean = 0;
    for (double p : periods) mean += p;
    mean /= periods.size();
    const bool n = forced == Auto ? mean < 63.78*us : shortLine(forced);
    if (std::abs(mean - lineTime(n)*rate) > 0.32*us && !progressive(forced)) return {};
    bool prog = progressive(forced);
    if (forced == Auto && sync.size() >= 2) {
        const double span = (sync[1]-sync[0])/mean;
        prog = std::abs(span - std::round(span)) < .20;
    }
    Standard s = forced != Auto ? forced : prog ? (n ? P240 : P288) : (n ? Ntsc : Pal);
    const int count = int(std::floor(mean));
    // Align vertical sync with the horizontal pulse train. A half-line
    // displacement identifies the second field of a 2:1 interlaced frame.
    QVector<Line> lines;
    for (int edge : edges) {
        if (edge + count > v.size()) break;
        const int anchor = *std::min_element(sync.begin(), sync.end(), [edge](int a, int b) {
            return std::abs(a-edge) < std::abs(b-edge);
        });
        double offset = (edge-anchor)/mean;
        int parity = prog ? 0 : int(std::abs(offset-std::round(offset)) > .25);
        if (offset < 0) {
            offset += period(n, prog);
            if (!prog) parity ^= 1;
        }
        const int line = qRound(offset - .5*parity) - first(n);
        if (line < 0 || line >= active(n)) continue;
        double black = 0;
        const int a = qRound(8.35*us), b = qRound(9.25*us);
        for (int i = a; i < b; ++i) black += v[edge+i];
        black /= b-a;
        lines.append(Line{edge, prog ? line : 2*line + parity, {}, black});
    }
    if (lines.isEmpty()) return {};
    const auto burst = [&](const Line &l, Standard format) {
        const int a = qRound(5.85*us), b = qRound(7.65*us);
        C z{};
        for (int i = a; i < b; ++i)
            z += (v[l.start+i]-l.black) * std::polar(1., -tau*carrier(format)*i/rate);
        return C(0, 2./(b-a))*z;
    };
    if (forced == Auto && n && !prog) {
        double score = 0;
        for (const auto &l : lines) score += std::abs(burst(l, Pal60)) - std::abs(burst(l, Ntsc));
        if (score > .10*(blank-tip)*lines.size()) s = Pal60;
    }
    const double omega = tau * carrier(s) / rate;
    const bool pal = s != Ntsc && s != P240;
    for (auto &l : lines) l.burst = burst(l, s);
    out.lineUs = mean * 1e6 / rate;
    out.standard = s;
    out.rate = rate;
    out.image = QImage(width, active(n)*(prog ? 1 : 2), QImage::Format_RGB32);
    out.image.fill(Qt::black);
    out.lines.resize(out.image.height());
    QVector<C> osc(count);
    for (int i = 0; i < count; ++i) osc[i] = std::polar(1., omega*i);
    QVector<double> sum(count+1);
    QVector<C> demod(count+1);
    // Fit DC, cosine and sine together. The sampling clock seldom provides
    // an integer number of samples per carrier cycle. A plain boxcar then
    // leaks chroma into luminance even on a solid colour bar.
    const int window = qMax(3, qRound(2*rate/carrier(s)));
    C average{}, harmonic{};
    for (int i = 0; i < window; ++i) {
        average += osc[i];
        harmonic += osc[i]*osc[i];
    }
    average /= window;
    harmonic -= double(window)*average*average;
    const double energy = window*(1-std::norm(average));
    const double determinant = energy*energy-std::norm(harmonic);
    for (int j = 0; j < lines.size(); ++j) {
        const auto &l = lines[j];
        if (!out.lines[l.row].isEmpty()) continue;
        const double scale = (l.black-tip)*7./3.;
        if (!(scale > .001)) continue;
        int sign = 1;
        if (pal && lines.size() > 1) {
            const auto &next = lines[j+1 < lines.size() ? j+1 : j-1];
            // Adjacent PAL bursts differ by +/-90 degrees after removing
            // the free-running carrier phase.
            const C diff = next.burst * std::conj(l.burst) *
                           std::polar(1., -omega*(next.start-l.start));
            sign = diff.imag() > 0 ? 1 : -1;
        }
        const bool colour = rate >= 2.5*carrier(s) && std::abs(l.burst) > .08*scale;
        const C ref = std::polar(1., std::arg(l.burst) - tau*(pal ? .375*sign : .5));
        if (colour) ++out.colourLines;
        ++out.validLines;
        out.burstPeakMv += (1000. * std::abs(l.burst) - out.burstPeakMv) / out.validLines;
        out.lines[l.row] = v.mid(l.start, count);
        for (int i = 0; i < count; ++i) {
            const double sample = (v[l.start+i]-l.black)/scale;
            sum[i+1] = sum[i] + sample;
            demod[i+1] = demod[i] + sample*osc[i];
        }
        auto *pixels = reinterpret_cast<QRgb *>(out.image.scanLine(l.row));
        for (int x = 0; x < width; ++x) {
            const int i = qRound(us*((n ? 9.5 : 10.4) + (x+.5)*52/width));
            const int a = qBound(0, i-window/2, count-window);
            const int b = a + window;
            const double total = sum[b]-sum[a];
            double lum = total/window;
            C chroma{};
            if (colour && determinant > 1e-8) {
                const C z = (demod[b]-demod[a])*std::conj(osc[a])-total*average;
                const C fit = 2.*(energy*z-harmonic*std::conj(z))/determinant;
                lum -= (fit*std::conj(average)).real();
                chroma = fit*osc[a]*ref;
            }
            const double red = lum + sign*chroma.real()/.877;
            const double blue = lum + chroma.imag()/.492;
            const auto byte = [](double z) { return qRound(255*qBound(0., z, 1.)); };
            pixels[x] = qRgb(byte(red), byte((lum-.299*red-.114*blue)/.587), byte(blue));
        }
    }
    return out;
}

bool Stack::add(const Picture &frame, int target)
{
    if (!frame.validLines || target < 1) return false;
    if (counts.isEmpty()) {
        result = frame;
        result.validLines = 0;
        counts.fill(0, frame.image.height());
        sums.fill(0, width*frame.image.height()*3);
    }
    if (frame.standard != result.standard || result.rate != frame.rate ||
        frame.image.size() != result.image.size()) return false;
    for (int y = 0; y < counts.size(); ++y) {
        if (frame.lines[y].isEmpty() || counts[y] >= target) continue;
        if (!counts[y]) ++result.validLines;
        result.lines[y] = frame.lines[y]; // keep the actual latest raw line for inspection
        auto *dst = reinterpret_cast<QRgb *>(result.image.scanLine(y));
        const auto *src = reinterpret_cast<const QRgb *>(frame.image.constScanLine(y));
        const int n = counts[y]++;
        for (int x = 0; x < width; ++x) {
            auto *acc = sums.data() + 3*(y*width+x);
            const auto avg = [n](int &sum, int value) {
                sum += value;
                return (sum+(n+1)/2)/(n+1);
            };
            dst[x] = qRgb(avg(acc[0], qRed(src[x])), avg(acc[1], qGreen(src[x])),
                          avg(acc[2], qBlue(src[x])));
        }
    }
    result.colourLines = qMax(result.colourLines, frame.colourLines);
    return true;
}

int Stack::progress(int target) const
{
    if (counts.isEmpty() || target <= 0) return 0;
    int total = 0;
    for (int n : counts) total += n;
    return int(100LL*total/(target*counts.size()));
}
}
