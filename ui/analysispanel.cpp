#include "analysispanel.h"
#include "eyeview.h"
#include "waterfallview.h"
#include "metercontrols.h"

#include "theme.h"
#include "core/desktopanalysis.h"

#include <QSlider>
#include <QSignalBlocker>
#include <QCheckBox>
#include <QComboBox>
#include <QDoubleSpinBox>
#include <QHBoxLayout>
#include <QLabel>
#include <QLocale>
#include <QMouseEvent>
#include <QPainter>
#include <QPainterPath>
#include <QStackedWidget>
#include <QSettings>
#include <QPushButton>
#include <QSpinBox>
#include <QTimer>
#include <QVBoxLayout>
#include <QWheelEvent>
#include <QtEndian>

#include <algorithm>
#include <cmath>
#include <cstring>
#include <limits>

namespace {

// Fit whole fields again on resize, even when acquisition is stopped.
class SpectrumLabel final : public QLabel {
public:
    using QLabel::QLabel;

protected:
    void paintEvent(QPaintEvent *) override
    {
        const auto fm = fontMetrics();
        const int space = contentsRect().width();
        QString line = text();
        while (fm.horizontalAdvance(line) > space) {
            const int split = line.lastIndexOf(QStringLiteral(" · "));
            if (split < 0) {
                line = fm.elidedText(line, Qt::ElideRight, space);
                break;
            }
            line = line.left(split) + QStringLiteral(" …");
        }
        QPainter painter(this);
        painter.setPen(palette().color(foregroundRole()));
        painter.drawText(contentsRect(), Qt::AlignLeft | Qt::AlignVCenter, line);
    }
};

const QColor kBg(0x0b, 0x11, 0x20), kGrid(0x1e, 0x29, 0x3b), kAxis(0x3b, 0x50, 0x6e),
    kText(0x94, 0xa3, 0xb8), kLabel(0xe2, 0xe8, 0xf0), kMarker(0xfb, 0x92, 0x3c);
const QColor kCh[2] = {QColor(0xfa, 0xcc, 0x15), QColor(0x38, 0xbd, 0xf8)};
const QColor kPhase(0xa7, 0x8b, 0xfa);

// Total harmonic distortion of the strongest component, H2 through H5, from
// the desktop spectrum. False when the fundamental or every harmonic falls
// outside the span. Leakage moves a harmonic by a bin on either side, so the
// strongest of the three bins around the multiple counts.
bool thdOf(const desktopAnalysis::Spectrum &s, double &percent, int &harmonics)
{
    if (s.peak <= 0 || s.hz.size() < 4 || !(s.binHz > 0.0))
        return false;
    const double f0 = s.hz.at(s.peak);
    const double fundamental = std::pow(10.0, s.dbv.at(s.peak) / 20.0);
    if (!(f0 > 0.0) || !(fundamental > 0.0) || !std::isfinite(fundamental))
        return false;
    double sum = 0.0;
    harmonics = 0;
    for (int n = 2; n <= 5; ++n) {
        const double target = f0 * n;
        if (target > s.hz.last() * (1.0 + 1e-9))
            break;
        const int centre = int(std::lround(target / s.binHz));
        double best = -std::numeric_limits<double>::infinity();
        for (int i = centre - 1; i <= centre + 1; ++i)
            if (i > 0 && i < s.hz.size())
                best = std::max(best, s.dbv.at(i));
        if (!std::isfinite(best))
            break;
        const double amplitude = std::pow(10.0, best / 20.0);
        sum += amplitude * amplitude;
        harmonics = n;
    }
    if (harmonics < 2)
        return false;
    percent = std::sqrt(sum) / fundamental * 100.0;
    return std::isfinite(percent);
}

// 1, 2, 5 steps: "12.5k", "3M".
QString siText(double v)
{
    const double a = std::abs(v);
    if (a >= 1e6)
        return QString::number(v / 1e6, 'g', 4) + QLatin1Char('M');
    if (a >= 1e3)
        return QString::number(v / 1e3, 'g', 4) + QLatin1Char('k');
    return QString::number(v, 'g', 4);
}

QString spectrumNumber(double value, char format, int precision)
{
    QLocale locale(QLocale::Dutch, QLocale::Netherlands);
    locale.setNumberOptions(QLocale::OmitGroupSeparator);
    return locale.toString(value, format, precision);
}

QString frequencyText(double hz)
{
    if (hz >= 1e6)
        return spectrumNumber(hz / 1e6, 'g', 6) + QStringLiteral(" MHz");
    if (hz >= 1e3)
        return spectrumNumber(hz / 1e3, 'g', 6) + QStringLiteral(" kHz");
    return spectrumNumber(hz, 'g', 6) + QStringLiteral(" Hz");
}

int nearestBin(const AnalysisPlot::Trace &trace, double hz)
{
    if (trace.x.isEmpty() || hz < trace.x.first() || hz > trace.x.last())
        return -1;
    const auto next = std::lower_bound(trace.x.cbegin(), trace.x.cend(), hz);
    const int index = int(next - trace.x.cbegin());
    if (index > 0 && hz - trace.x[index - 1] < trace.x[index] - hz)
        return index - 1;
    return index;
}

double niceStep(double span, int ticks)
{
    const double raw = span / std::max(1, ticks);
    const double mag = std::pow(10.0, std::floor(std::log10(raw)));
    for (double m : {1.0, 2.0, 5.0, 10.0})
        if (m * mag >= raw)
            return m * mag;
    return 10 * mag;
}

float leFloat(const char *p)
{
    quint32 u;
    std::memcpy(&u, p, 4);
    u = qFromLittleEndian(u);
    float f;
    std::memcpy(&f, &u, 4);
    return f;
}

// "#<d><len><payload>" is stripped by the client: raw is the payload.
// Header line, then the binary part.
bool splitTable(const QByteArray &raw, QStringList &head, QByteArray &body)
{
    const int lf = raw.indexOf('\n');
    if (lf < 0)
        return false;
    head = QString::fromLatin1(raw.left(lf)).split(QLatin1Char(','));
    body = raw.mid(lf + 1);
    return true;
}

} // namespace

AnalysisPlot::AnalysisPlot(QWidget *parent, bool spectrum)
    : QWidget(parent), m_spectrum(spectrum)
{
    setMouseTracking(true);
    setMinimumSize(320, 110);
    if (m_spectrum) {
        setAccessibleName(tr("Frequentiespectrum"));
        setToolTip(tr("Klik om een meetmarker vast te zetten. Rechtsklik om die te wissen. "
                      "Gebruik het scrollwiel om in of uit te zoomen."));
    }
}

void AnalysisPlot::setTraces(const QVector<Trace> &traces)
{
    m_traces = traces;
    m_dataMin = qInf();
    m_dataMax = -qInf();
    m_binWidth = qInf();
    for (const auto &t : m_traces) {
        if (m_spectrum && t.x.size() > 1)
            m_binWidth = std::min(m_binWidth, t.x[1] - t.x[0]);
        for (double x : t.x)
            if (std::isfinite(x) && (!m_logX || x > 0)) {
                m_dataMin = std::min(m_dataMin, x);
                m_dataMax = std::max(m_dataMax, x);
            }
    }
    if (m_spectrum && !m_logX)
        m_dataMin = 0;
    if (m_spectrum && m_logX && m_dataMin == m_dataMax && std::isfinite(m_dataMin))
        m_dataMax = m_dataMin * 2;
    if (!(m_dataMax > m_dataMin)) {
        m_dataMin = m_logX ? 1 : 0;
        m_dataMax = m_logX ? 10 : 1;
    } else if (m_spectrum && m_logX) {
        // Keep some axis space to the left of the first measured bin.
        m_dataMin /= 2;
    }
    fitRange();
    update();
}

void AnalysisPlot::fitRange()
{
    m_x0 = m_dataMin;
    m_x1 = m_dataMax;
    if (std::isfinite(m_zoomMin)) {
        const double first = qBound(m_dataMin, m_zoomMin, m_dataMax);
        const double last = qBound(m_dataMin, m_zoomMax, m_dataMax);
        if (last > first) {
            m_x0 = first;
            m_x1 = last;
            return;
        }
    }
    if (!m_spectrum || !m_followPeak || m_traces.isEmpty()
        || !std::isfinite(m_markerX) || m_markerX <= 0
        || m_markerX < m_dataMin || m_markerX > m_dataMax)
        return;

    if (m_peakSpan > 0.0) {
        const double half = qMin(m_peakSpan, m_dataMax - m_dataMin) / 2.0;
        if (m_logX) {
            // Keep the geometric centre at the peak on a logarithmic axis.
            const double upper = half + std::hypot(half, m_markerX);
            m_x0 = qMax(m_dataMin, m_markerX * (m_markerX / upper));
            m_x1 = m_markerX * (m_markerX / m_x0);
        } else {
            const double centredHalf = qMin(half, m_markerX);
            m_x0 = m_markerX - centredHalf;
            m_x1 = m_markerX + centredHalf;
        }
        return;
    }

    // Keep the peak centred even at the last measured bin. Leave any
    // unmeasured side of the plot blank and never draw negative frequencies.
    if (m_logX) {
        const double low = std::log10(m_dataMin), high = std::log10(m_dataMax);
        const double centre = std::log10(m_markerX);
        const double minimum = std::min(0.15, (high - low) / 4.0);
        const double edge = std::min(centre - low, high - centre);
        const double half = qBound(minimum, edge, 0.5);
        m_x0 = std::pow(10.0, centre - half);
        m_x1 = std::pow(10.0, centre + half);
    } else {
        const double nominal = qMin(m_markerX, (m_dataMax - m_dataMin) / 4.0);
        const double minimum = std::isfinite(m_binWidth) && m_binWidth > 0
            ? qMin(nominal, 2 * m_binWidth) : nominal;
        const double half = qBound(minimum, m_dataMax - m_markerX, nominal);
        m_x0 = m_markerX - half;
        m_x1 = m_markerX + half;
    }
}

void AnalysisPlot::setLogX(bool on)
{
    m_logX = on;
    m_zoomMin = m_zoomMax = qQNaN();
    setTraces(m_traces);
}

void AnalysisPlot::setMarker(double x, const QString &text)
{
    m_markerX = x;
    m_markerText = text;
    fitRange();
    update();
}

void AnalysisPlot::setEmptyText(const QString &text)
{
    m_empty = text;
    update();
}

void AnalysisPlot::resetZoom()
{
    m_zoomMin = m_zoomMax = qQNaN();
    setFollowPeak(false);
}

void AnalysisPlot::setFollowPeak(bool on)
{
    if (on)
        m_zoomMin = m_zoomMax = qQNaN();
    if (m_followPeak != on) {
        m_followPeak = on;
        emit followPeakChanged(on);
    }
    fitRange();
    update();
}

void AnalysisPlot::setPeakSpan(double hz)
{
    m_peakSpan = hz;
    fitRange();
    update();
}

void AnalysisPlot::clearCursor()
{
    m_cursorHz = qQNaN();
    m_hoverX = -1;
    update();
}

QRectF AnalysisPlot::plotRect() const
{
    const bool right = std::any_of(m_traces.begin(), m_traces.end(), [](const Trace &t) { return t.rightAxis; });
    const int left = m_spectrum ? 68 : 56;
    const int top = m_spectrum ? 25 : 10;
    const int tail = right ? 52 : (m_spectrum ? 35 : 12);
    return QRectF(left, top, width() - left - tail, height() - top - 26);
}

double AnalysisPlot::toX(double v, const QRectF &r) const
{
    const double f = m_logX ? (std::log10(v) - std::log10(m_x0)) / (std::log10(m_x1) - std::log10(m_x0))
                            : (v - m_x0) / (m_x1 - m_x0);
    return r.left() + f * r.width();
}

double AnalysisPlot::fromX(double px, const QRectF &r) const
{
    const double f = (px - r.left()) / r.width();
    return m_logX ? std::pow(10.0, std::log10(m_x0) + f * (std::log10(m_x1) - std::log10(m_x0)))
                  : m_x0 + f * (m_x1 - m_x0);
}

void AnalysisPlot::paintEvent(QPaintEvent *)
{
    QPainter p(this);
    if (m_spectrum) {
        p.fillRect(rect(), theme::color(theme::kScopePlotBackground));
        p.setPen(QPen(theme::color(theme::kInstrumentPlotFrame), 1));
        p.drawRect(rect().adjusted(0, 0, -1, -1));
    } else
        p.fillRect(rect(), theme::color(kBg));
    p.setRenderHint(QPainter::Antialiasing, !m_spectrum);
    bool any = false;
    for (const auto &t : m_traces)
        any = any || !t.x.isEmpty();
    if (!any) {
        p.setPen(theme::color(kText));
        p.drawText(rect(), Qt::AlignCenter | Qt::TextWordWrap, m_empty);
        return;
    }
    const bool right = std::any_of(m_traces.begin(), m_traces.end(), [](const Trace &t) { return t.rightAxis; });
    const QRectF r = plotRect();
    // Y ranges per axis, from the finite values.
    double y0[2] = {qInf(), qInf()}, y1[2] = {-qInf(), -qInf()};
    for (const auto &t : m_traces)
        for (int i = 0; i < t.y.size() && i < t.x.size(); ++i) {
            const double y = t.y[i];
            if (std::isfinite(y) && (!m_spectrum || (t.x[i] >= m_x0 && t.x[i] <= m_x1))) {
                y0[t.rightAxis] = std::min(y0[t.rightAxis], y);
                y1[t.rightAxis] = std::max(y1[t.rightAxis], y);
            }
        }
    for (int a = 0; a < 2; ++a) {
        if (!std::isfinite(y0[a])) {
            y0[a] = -1;
            y1[a] = 1;
        }
        if (y1[a] - y0[a] < 1) {
            y0[a] -= .5;
            y1[a] += .5;
        }
        const double step = niceStep(y1[a] - y0[a], 6);
        y0[a] = std::floor(y0[a] / step) * step;
        y1[a] = std::ceil(y1[a] / step) * step;
    }
    const auto toY = [&](double v, int a) { return r.bottom() - (v - y0[a]) / (y1[a] - y0[a]) * r.height(); };
    // Grid and labels.
    QFont axisFont = font();
    if (m_spectrum)
        axisFont.setPointSizeF(std::max(10.0, axisFont.pointSizeF()));
    p.setFont(axisFont);
    const QFontMetrics metrics(axisFont);
    const int lh = metrics.height();
    const QColor grid = m_spectrum ? theme::color(theme::kInstrumentPlotGrid) : theme::color(kGrid);
    const int labelGap = m_spectrum ? theme::kPlotLabelGap : 4;
    if (m_spectrum) {
        p.setPen(theme::color(kLabel));
        p.drawText(QRectF(0, 0, r.left() - 6, lh), Qt::AlignRight,
                   m_traces.first().unit);
    }
    for (int a = 0; a < (right ? 2 : 1); ++a) {
        const double step = niceStep(y1[a] - y0[a], m_spectrum ? std::max(2, int(r.height() / (lh + 3))) : 6);
        for (double v = std::ceil(y0[a] / step - 1e-9) * step; v <= y1[a] + step * 1e-6; v += step) {
            const double y = toY(v, a);
            if (a == 0) {
                p.setPen(QPen(grid, 1));
                p.drawLine(QPointF(r.left(), y), QPointF(r.right(), y));
            }
            p.setPen(m_spectrum ? theme::color(kLabel) : theme::color(kText));
            const QRectF lr = a == 0 ? QRectF(0, y - lh / 2.0, r.left() - labelGap, lh)
                                     : QRectF(r.right() + labelGap, y - lh / 2.0, 48, lh);
            p.drawText(lr, (a == 0 ? Qt::AlignRight : Qt::AlignLeft) | Qt::AlignVCenter, QString::number(v, 'g', 4));
        }
    }
    QVector<double> ticks;
    if (m_logX) {
        for (double d = std::pow(10.0, std::floor(std::log10(m_x0))); d <= m_x1 * 1.0001; d *= 10)
            for (double m : {1.0, 2.0, 5.0})
                if (d * m >= m_x0 * 0.9999 && d * m <= m_x1 * 1.0001)
                    ticks << d * m;
    } else {
        const double step = niceStep(m_x1 - m_x0, 8);
        for (double v = std::ceil(m_x0 / step) * step; v <= m_x1 + step / 1000; v += step)
            ticks << v;
    }
    double previousLabel = -1;
    for (double v : ticks) {
        const double x = toX(v, r);
        p.setPen(QPen(grid, 1));
        p.drawLine(QPointF(x, r.top()), QPointF(x, r.bottom()));
        const QString label = m_spectrum ? frequencyText(v) : siText(v);
        const int labelWidth = metrics.horizontalAdvance(label) + 4;
        const double labelLeft = qBound(0.0, x - labelWidth / 2.0, double(width() - labelWidth));
        if (m_spectrum && labelLeft <= previousLabel + 6)
            continue;
        p.setPen(m_spectrum ? theme::color(kLabel) : theme::color(kText));
        p.drawText(QRectF(labelLeft, r.bottom() + labelGap, labelWidth, lh), Qt::AlignHCenter | Qt::AlignTop, label);
        previousLabel = labelLeft + labelWidth;
    }
    p.setPen(QPen(m_spectrum ? theme::color(theme::kInstrumentPlotFrame) : theme::color(kAxis), 1));
    p.drawRect(r);
    // Traces, clipped; NaN breaks the line.
    p.save();
    p.setRenderHint(QPainter::Antialiasing, true);
    p.setClipRect(r);
    for (const auto &t : m_traces) {
        QPainterPath path;
        bool pen = false;
        int first = 0;
        int last = int(std::min(t.x.size(), t.y.size()));
        if (m_spectrum) {
            first = qMax(0, int(std::lower_bound(t.x.cbegin(), t.x.cend(), m_x0) - t.x.cbegin()) - 1);
            last = qMin(last, int(std::upper_bound(t.x.cbegin(), t.x.cend(), m_x1) - t.x.cbegin()) + 1);
        }
        for (int i = first; i < last; ++i) {
            if (!std::isfinite(t.y[i]) || (m_logX && t.x[i] <= 0)) {
                pen = false;
                continue;
            }
            const QPointF pt(toX(t.x[i], r), toY(t.y[i], t.rightAxis));
            if (pen)
                path.lineTo(pt);
            else
                path.moveTo(pt);
            pen = true;
        }
        const QColor traceColor = t.channel >= 0 ? theme::channel(t.channel, t.color) : theme::color(t.color);
        if (m_spectrum && m_traceGlow) {
            QColor halo = traceColor;
            halo.setAlpha(40);
            p.strokePath(path, QPen(halo, 4.0, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
        }
        p.setPen(QPen(traceColor, m_spectrum ? 1.65 : 1.3));
        p.setBrush(Qt::NoBrush);
        p.drawPath(path);
    }
    if (std::isfinite(m_markerX) && m_markerX >= m_x0 && m_markerX <= m_x1) {
        const double x = toX(m_markerX, r);
        p.setPen(QPen(theme::color(kMarker), 1, Qt::DashLine));
        p.drawLine(QPointF(x, r.top()), QPointF(x, r.bottom()));
        p.setPen(theme::color(kMarker));
        const int textWidth = metrics.horizontalAdvance(m_markerText) + 4;
        const double left = qBound(r.left(), x + 5, std::max(r.left(), r.right() - textWidth));
        p.drawText(QRectF(left, r.top() + 2, textWidth, lh), Qt::AlignLeft, m_markerText);
    }
    p.restore();
    if (m_spectrum) {
        drawSpectrumCursor(p, r);
        return;
    }
    // Hover: nearest point of each trace.
    if (m_hoverX >= r.left() && m_hoverX <= r.right()) {
        const double xv = fromX(m_hoverX, r);
        p.setPen(QPen(theme::color(kAxis), 1));
        p.drawLine(QPointF(m_hoverX, r.top()), QPointF(m_hoverX, r.bottom()));
        QStringList lines;
        lines << siText(xv) + QStringLiteral("Hz");
        for (const auto &t : m_traces) {
            int best = -1;
            double bd = qInf();
            for (int i = 0; i < t.x.size(); ++i) {
                const double d = m_logX ? std::abs(std::log(std::max(t.x[i], 1e-30) / xv)) : std::abs(t.x[i] - xv);
                if (d < bd) {
                    bd = d;
                    best = i;
                }
            }
            if (best >= 0)
                lines << (std::isfinite(t.y[best]) ? QString::number(t.y[best], 'f', 2) : QStringLiteral("--"))
                             + QLatin1Char(' ') + t.unit;
        }
        const QString text = lines.join(QStringLiteral("   "));
        const int w = fontMetrics().horizontalAdvance(text) + 12;
        const QRectF box(std::min<double>(m_hoverX + 8, r.right() - w), r.top() + 4 + lh + 4, w, lh + 6);
        p.setPen(theme::color(0x24, 0x34, 0x49));
        p.setBrush(theme::color(0x0d, 0x17, 0x26, 230));
        p.drawRoundedRect(box, 4, 4);
        p.setPen(theme::color(kLabel));
        p.drawText(box, Qt::AlignCenter, text);
    }
}

void AnalysisPlot::drawSpectrumCursor(QPainter &p, const QRectF &r)
{
    const bool locked = std::isfinite(m_cursorHz);
    if (!locked && (m_hoverX < r.left() || m_hoverX > r.right()))
        return;
    const double hz = locked ? m_cursorHz : fromX(m_hoverX, r);
    if (hz < m_x0 || hz > m_x1)
        return;

    QStringList values;
    double cursor = qQNaN();
    for (const auto &trace : m_traces) {
        const int bin = nearestBin(trace, hz);
        if (bin < 0 || !std::isfinite(trace.y[bin]))
            continue;
        if (!std::isfinite(cursor))
            cursor = trace.x[bin];
        const QString frequency = trace.x[bin] != cursor ? frequencyText(trace.x[bin]) + QStringLiteral(" / ") : QString();
        values << tr("CH%1 %2%3 %4").arg(trace.channel + 1)
                    .arg(frequency, spectrumNumber(trace.y[bin], 'f', 1), trace.unit);
    }

    const double x = toX(std::isfinite(cursor) ? cursor : hz, r);
    if (x >= r.left() && x <= r.right()) {
        p.setPen(QPen(locked ? theme::color(kLabel) : theme::color(kText), 1, locked ? Qt::DashLine : Qt::DotLine));
        p.drawLine(QPointF(x, r.top()), QPointF(x, r.bottom()));
    }
    if (!std::isfinite(cursor))
        return;
    const QString title = locked ? tr("Marker · %1").arg(frequencyText(cursor)) : frequencyText(cursor);
    const QString readout = title + QStringLiteral("   |   ") + values.join(QStringLiteral("   |   "));
    p.setPen(theme::color(kLabel));
    p.drawText(QRectF(r.left() + 6, 0, r.width() - 6, r.top()), Qt::AlignVCenter,
               p.fontMetrics().elidedText(readout, Qt::ElideRight, int(r.width()) - 6));
}

void AnalysisPlot::mousePressEvent(QMouseEvent *e)
{
    const QRectF r = plotRect();
    if (m_spectrum && !m_traces.isEmpty() && r.contains(e->pos())) {
        if (e->button() == Qt::LeftButton) {
            const double hz = fromX(e->pos().x(), r);
            for (const auto &trace : m_traces) {
                const int bin = nearestBin(trace, hz);
                if (bin >= 0) {
                    m_cursorHz = trace.x[bin];
                    update();
                    break;
                }
            }
            return;
        }
        if (e->button() == Qt::RightButton) {
            clearCursor();
            return;
        }
    }
    QWidget::mousePressEvent(e);
}

void AnalysisPlot::wheelEvent(QWheelEvent *e)
{
    const QRectF r = plotRect();
    const int delta = e->angleDelta().y();
    if (!m_spectrum || m_traces.isEmpty() || !r.contains(e->position()) || delta == 0) {
        QWidget::wheelEvent(e);
        return;
    }
    const auto scale = [this](double hz) { return m_logX ? std::log10(hz) : hz; };
    const auto unscale = [this](double v) { return m_logX ? std::pow(10.0, v) : v; };
    const double lo = scale(m_dataMin), hi = scale(m_dataMax);
    const double hz = fromX(e->position().x(), r);
    const double anchor = scale(hz);
    const double pos = qBound(0.0, (e->position().x() - r.left()) / r.width(), 1.0);
    const double width = (scale(m_x1) - scale(m_x0)) * std::pow(0.70, delta / 120.0);
    double minSpan = (hi - lo) / 80.0;
    for (const auto &trace : m_traces) {
        const int bin = nearestBin(trace, hz);
        if (bin >= 0) {
            const int last = int(trace.x.size()) - 1;
            minSpan = std::max(minSpan, scale(trace.x[qMin(last, bin + 2)]) - scale(trace.x[qMax(0, bin - 2)]));
        }
    }
    const double span = qBound(qMin(minSpan, hi - lo), width, hi - lo);
    if (span >= (hi - lo) * 0.999) {
        resetZoom();
    } else {
        const double first = qBound(lo, anchor - span * pos, hi - span);
        m_zoomMin = unscale(first);
        m_zoomMax = unscale(first + span);
        setFollowPeak(false);
    }
    e->accept();
}

void AnalysisPlot::mouseMoveEvent(QMouseEvent *e)
{
    m_hoverX = !m_spectrum || plotRect().contains(e->pos()) ? e->pos().x() : -1;
    update();
}

void AnalysisPlot::leaveEvent(QEvent *)
{
    m_hoverX = -1;
    update();
}

AnalysisPanel::AnalysisPanel(QWidget *parent)
    : QWidget(parent)
{
    setObjectName(QStringLiteral("analysisPanel"));
    setAttribute(Qt::WA_StyledBackground, true);
    setProperty("scopeBottomPanel", true);
    auto *lay = new QVBoxLayout(this);
    lay->setContentsMargins(theme::kBottomPanelSideMargin, theme::kBottomPanelVerticalMargin,
                            theme::kBottomPanelSideMargin, theme::kBottomPanelVerticalMargin);
    m_pages = new QStackedWidget(this);
    lay->addWidget(m_pages);

    auto *fftPage = new QWidget(m_pages);
    auto *fl = new QVBoxLayout(fftPage);
    fl->setContentsMargins(0, 0, 0, 0);
    auto *frow = new QHBoxLayout;
    fl->setSpacing(theme::kBottomPanelSpacing);
    frow->setSpacing(theme::kBottomPanelSpacing);
    const auto title = [](const QString &text, QWidget *page) {
        auto *label = new QLabel(text, page);
        label->setProperty("cls", QStringLiteral("cardTitle"));
        return label;
    };
    frow->addWidget(title(tr("Spectrum"), fftPage));
    m_fftInfo = new SpectrumLabel(fftPage);
    m_fftInfo->setTextFormat(Qt::PlainText);
    m_fftInfo->setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Preferred);
    frow->addWidget(m_fftInfo, 1);
    auto *followPeak = new QPushButton(tr("Piek volgen"), fftPage);
    followPeak->setCheckable(true);
    followPeak->setChecked(true);
    followPeak->setFixedHeight(theme::kBottomPanelControlHeight);
    followPeak->setToolTip(tr("Houd de sterkste piek in het midden van de frequentieas"));
    frow->addWidget(followPeak);
    auto *peakSpan = new QSlider(Qt::Horizontal, fftPage);
    peakSpan->setObjectName(QStringLiteral("spectrumPeakSpan"));
    peakSpan->setAccessibleName(tr("Frequentiebereik rond de piek"));
    peakSpan->setToolTip(tr("Stel de breedte rond de gevolgde piek in van 1 tot 25 MHz."));
    peakSpan->setRange(1, 25);
    peakSpan->setPageStep(5);
    peakSpan->setFixedWidth(108);
    auto *peakSpanValue = new QPushButton(tr("Auto"), fftPage);
    peakSpanValue->setObjectName(QStringLiteral("spectrumPeakSpanValue"));
    peakSpanValue->setFixedSize(62, theme::kBottomPanelControlHeight);
    peakSpanValue->setToolTip(tr("Herstel de automatische breedte rond de piek."));
    frow->addWidget(peakSpan);
    frow->addWidget(peakSpanValue);
    auto *fullSpectrum = new QPushButton(tr("Volledig bereik"), fftPage);
    fullSpectrum->setFixedHeight(theme::kBottomPanelControlHeight);
    fullSpectrum->setToolTip(tr("Herstel het volledige frequentiebereik"));
    fullSpectrum->setProperty("mainAction", true);
    m_fftLog = new QCheckBox(tr("Log-schaal"), fftPage);
    m_fftLog->setFixedHeight(theme::kBottomPanelControlHeight);
    m_fftLog->setToolTip(tr("Logaritmische frequentieas"));
    frow->addWidget(m_fftLog);
    m_fftAverage = new QComboBox(fftPage);
    m_fftAverage->setObjectName(QStringLiteral("fftAverage"));
    m_fftAverage->setAccessibleName(tr("FFT-middeling op de meter"));
    m_fftAverage->setToolTip(tr("FFT-middeling op de meter"));
    m_fftAverage->addItems({tr("Middelen uit"), QStringLiteral("FFT ×4"),
                            QStringLiteral("FFT ×16"), QStringLiteral("FFT ×64")});
    m_fftAverage->setPlaceholderText(tr("FFT-middeling"));
    m_fftAverage->setCurrentIndex(-1);
    m_fftAverage->setFixedHeight(theme::kBottomPanelControlHeight);
    frow->addWidget(m_fftAverage);
    connect(m_fftAverage, QOverload<int>::of(&QComboBox::activated), this, [this](int index) {
        if (!m_active || !m_meterMenus)
            return;
        emit wantSet(QStringLiteral("DISP:CONT FFTAVERAGE,%1").arg(index));
        syncFftAverage();
    });
    m_waterfallOn = new QCheckBox(tr("Waterval"), fftPage);
    m_waterfallOn->setFixedHeight(theme::kBottomPanelControlHeight);
    m_waterfallOn->setToolTip(tr("Toon de laatste seconden van het spectrum als waterval."));
    m_waterfallOn->setChecked(QSettings().value(QStringLiteral("analysis/waterfall"), true).toBool());
    frow->addWidget(m_waterfallOn);
    frow->addWidget(fullSpectrum);
    fl->addLayout(frow);
    m_fft = new AnalysisPlot(fftPage, true);
    m_fft->setEmptyText(tr("Wachten op samples voor het spectrum…"));
    fl->addWidget(m_fft, 1);
    m_waterfall = new WaterfallView(fftPage);
    m_waterfall->setVisible(m_waterfallOn->isChecked());
    fl->addWidget(m_waterfall);
    connect(m_waterfallOn, &QCheckBox::toggled, this, [this](bool on) {
        QSettings().setValue(QStringLiteral("analysis/waterfall"), on);
        m_waterfall->setVisible(on);
    });
    connect(followPeak, &QPushButton::clicked, m_fft, &AnalysisPlot::setFollowPeak);
    connect(m_fft, &AnalysisPlot::followPeakChanged, followPeak, &QPushButton::setChecked);
    connect(m_fft, &AnalysisPlot::followPeakChanged, peakSpan, &QSlider::setEnabled);
    connect(m_fft, &AnalysisPlot::followPeakChanged, peakSpanValue, &QPushButton::setEnabled);
    const auto applyPeakSpan = [this, peakSpanValue](int value) {
        m_fft->setPeakSpan(value * 1e6);
        peakSpanValue->setText(QStringLiteral("%1 MHz").arg(value));
    };
    const int savedPeakSpan = QSettings().value(QStringLiteral("analysis/peakSpanMHz")).toInt();
    peakSpan->setValue(savedPeakSpan > 0 ? savedPeakSpan : peakSpan->maximum());
    if (savedPeakSpan > 0)
        applyPeakSpan(peakSpan->value());
    const auto selectPeakSpan = [applyPeakSpan](int value) {
        applyPeakSpan(value);
        QSettings().setValue(QStringLiteral("analysis/peakSpanMHz"), value);
    };
    connect(peakSpan, &QSlider::valueChanged, fftPage, selectPeakSpan);
    connect(peakSpan, &QSlider::sliderReleased, fftPage, [peakSpan, selectPeakSpan] {
        selectPeakSpan(peakSpan->value());
    });
    connect(peakSpanValue, &QPushButton::clicked, fftPage, [this, peakSpan, peakSpanValue] {
        const QSignalBlocker block(peakSpan);
        peakSpan->setValue(peakSpan->maximum());
        m_fft->setPeakSpan(0.0);
        peakSpanValue->setText(tr("Auto"));
        QSettings().remove(QStringLiteral("analysis/peakSpanMHz"));
    });
    connect(fullSpectrum, &QPushButton::clicked, m_fft, &AnalysisPlot::resetZoom);
    connect(m_fftLog, &QCheckBox::toggled, m_fft, &AnalysisPlot::setLogX);
    m_fftLog->setChecked(QSettings().value(QStringLiteral("analysis/fftLog"), false).toBool());
    connect(m_fftLog, &QCheckBox::toggled, this, [](bool on) {
        QSettings().setValue(QStringLiteral("analysis/fftLog"), on);
    });
    m_pages->addWidget(fftPage);

    auto *bodePage = new QWidget(m_pages);
    auto *bl = new QVBoxLayout(bodePage);
    bl->setContentsMargins(0, 0, 0, 0);
    auto *bodeRow = new QHBoxLayout;
    bl->setSpacing(theme::kBottomPanelSpacing);
    bodeRow->setSpacing(theme::kBottomPanelSpacing);
    bodeRow->addWidget(title(tr("Bode"), bodePage));
    const auto setting = [this, bodePage, bodeRow](const QString &label, const char *key, int min, int max,
                                             int initial, const QString &suffix) {
        auto *fieldLabel = new QLabel(label, bodePage);
        auto *spin = new QSpinBox(bodePage);
        spin->setAlignment(Qt::AlignCenter);
        spin->setFixedHeight(theme::kBottomPanelControlHeight);
        spin->setRange(min, max);
        spin->setSuffix(suffix);
        spin->setKeyboardTracking(false);
        spin->setValue(QSettings().value(QLatin1String(key), initial).toInt());
        spin->setAccessibleName(label);
        fieldLabel->setBuddy(spin);
        connect(spin, QOverload<int>::of(&QSpinBox::valueChanged), bodePage, [key](int value) {
            QSettings().setValue(QLatin1String(key), value);
        });
        bodeRow->addWidget(fieldLabel);
        bodeRow->addWidget(spin);
        m_desktopSweepFields << fieldLabel << spin;
        return spin;
    };
    m_firstHz = setting(tr("Van"), "analysis/bodeFirstHz", 10, 200000, 100, QStringLiteral(" Hz"));
    m_lastHz = setting(tr("Tot"), "analysis/bodeLastHz", 10, 200000, 20000, QStringLiteral(" Hz"));
    m_points = setting(tr("Punten"), "analysis/bodePoints", 3, 101, 31, QString());
    m_sweep = new QPushButton(tr("Start sweep"), bodePage);
    m_sweep->setFixedHeight(theme::kBottomPanelControlHeight);
    m_sweep->setObjectName(QStringLiteral("bodeSweep"));
    m_sweep->setToolTip(tr("Meet met CH1 aan de ingang en CH2 aan de uitgang. De app stuurt de generator aan."));
    m_sweep->setProperty("mainAction", true);
    m_bodeInfo = new QLabel(bodePage);
    m_bodeInfo->setTextFormat(Qt::RichText);
    m_bodeInfo->setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Preferred);
    bodeRow->addWidget(m_bodeInfo, 1);
    m_meterSweep = new QPushButton(tr("Op de meter"), bodePage);
    m_meterSweep->setObjectName(QStringLiteral("bodeMeter"));
    m_meterSweep->setCheckable(true);
    m_meterSweep->setFixedHeight(theme::kBottomPanelControlHeight);
    m_meterSweep->setToolTip(tr("Gebruik de Bode-sweep van OpenOSC"));
    bodeRow->addWidget(m_meterSweep);
    bodeRow->addWidget(m_sweep);
    bl->addLayout(bodeRow);
    m_bodeSetup = new MeterControls(240, 255,
        [this](int tag, const QString &cmd) { emit wantRequest(tag, cmd, false, QStringLiteral("meterBodeSetup")); },
        [this](const QString &cmd) { emit wantSet(cmd); }, bodePage);
    m_bodeSetup->setObjectName(QStringLiteral("bodeMeterSetup"));
    m_bodeSetup->addGroup(tr("Bode"), "BODE:CONT",
        {{"Van", "START"}, {"Tot", "STOP"}, {"Punten per decade", "DENSITY"}, {"Wachttijd", "SETTLE"},
         {"Middelen", "AVERAGES"}, {"Uitgangsniveau", "DRIVE"}, {"Lage DAC-code", "LOWCODE"}, {"Hoge DAC-code", "HIGHCODE"}});
    bl->addWidget(m_bodeSetup);
    connect(m_meterSweep, &QPushButton::clicked, this, [this](bool on) {
        if (on)
            m_localSweep = false;
        emit wantSet(on ? QStringLiteral("BODE:ACT OPEN") : QStringLiteral("BODE:ACT EXIT"));
        refreshMeterAnalysisControls();
    });
    m_gain = new AnalysisPlot(bodePage);
    m_gain->setLogX(true);
    m_gain->setEmptyText(tr("Generator naar de schakelingang en CH1. Schakelinguitgang naar CH2.\n"
                            "Kies het bereik en klik op Start sweep."));
    bl->addWidget(m_gain, 1);
    m_pages->addWidget(bodePage);

    auto *eyePage = new QWidget(m_pages);
    auto *el = new QVBoxLayout(eyePage);
    el->setContentsMargins(0, 0, 0, 0);
    el->setSpacing(theme::kBottomPanelSpacing);
    auto *erow = new QHBoxLayout;
    erow->setSpacing(theme::kBottomPanelSpacing);
    erow->addWidget(title(tr("Eye"), eyePage));
    m_eyeChannel = new QComboBox(eyePage);
    m_eyeChannel->setObjectName(QStringLiteral("eyeChannel"));
    m_eyeChannel->addItems({QStringLiteral("CH1"), QStringLiteral("CH2")});
    m_eyeChannel->setFixedHeight(theme::kBottomPanelControlHeight);
    m_eyeChannel->setToolTip(tr("Kanaal voor het eye-diagram"));
    erow->addWidget(m_eyeChannel);
    m_eyeAuto = new QCheckBox(tr("Auto"), eyePage);
    m_eyeAuto->setObjectName(QStringLiteral("eyeAuto"));
    m_eyeAuto->setFixedHeight(theme::kBottomPanelControlHeight);
    m_eyeAuto->setToolTip(tr("Leid de bitperiode af uit de stijgende flanken"));
    erow->addWidget(m_eyeAuto);
    m_eyePeriod = new QDoubleSpinBox(eyePage);
    m_eyePeriod->setObjectName(QStringLiteral("eyePeriod"));
    m_eyePeriod->setDecimals(3);
    m_eyePeriod->setRange(0.1, 100000.0);
    m_eyePeriod->setSuffix(QStringLiteral(" µs"));
    m_eyePeriod->setFixedHeight(theme::kBottomPanelControlHeight);
    m_eyePeriod->setFixedWidth(154);
    m_eyePeriod->setKeyboardTracking(false);
    m_eyePeriod->setToolTip(tr("Bitperiode van één UI"));
    erow->addWidget(m_eyePeriod);
    auto *eyeClear = new QPushButton(tr("Wissen"), eyePage);
    eyeClear->setFixedHeight(theme::kBottomPanelControlHeight);
    erow->addWidget(eyeClear);
    m_eyeInfo = new QLabel(eyePage);
    m_eyeInfo->setTextFormat(Qt::RichText);
    m_eyeInfo->setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Preferred);
    erow->addWidget(m_eyeInfo, 1);
    el->addLayout(erow);
    m_eye = new EyeView(eyePage);
    el->addWidget(m_eye, 1);
    m_pages->addWidget(eyePage);

    m_eyeChannel->setCurrentIndex(QSettings().value(QStringLiteral("analysis/eyeChannel"), 0).toInt() == 1 ? 1 : 0);
    m_eyeAuto->setChecked(QSettings().value(QStringLiteral("analysis/eyeAuto"), true).toBool());
    m_eyePeriod->setValue(QSettings().value(QStringLiteral("analysis/eyePeriodUs"), 1000.0).toDouble());
    m_eyePeriod->setEnabled(!m_eyeAuto->isChecked());
    m_eye->setTraceColor(kCh[m_eyeChannel->currentIndex()]);
    m_eye->setMessage(tr("Kies een kanaal en een bitperiode; de app leidt de periode af uit de flanken."));
    connect(m_eyeChannel, QOverload<int>::of(&QComboBox::currentIndexChanged), this, [this](int index) {
        QSettings().setValue(QStringLiteral("analysis/eyeChannel"), index);
        m_eye->setTraceColor(kCh[index]);
        m_eye->clear();
        m_eyeInfo->clear();
    });
    connect(m_eyeAuto, &QCheckBox::toggled, this, [this](bool on) {
        QSettings().setValue(QStringLiteral("analysis/eyeAuto"), on);
        m_eyePeriod->setEnabled(!on);
        m_eye->clear();
        m_eyeInfo->clear();
    });
    connect(m_eyePeriod, QOverload<double>::of(&QDoubleSpinBox::valueChanged), this, [this](double value) {
        QSettings().setValue(QStringLiteral("analysis/eyePeriodUs"), value);
        if (!m_eyeAuto->isChecked()) {
            m_eye->clear();
            m_eyeInfo->clear();
        }
    });
    connect(eyeClear, &QPushButton::clicked, this, [this] {
        m_eye->clear();
        m_eyeInfo->clear();
    });

    m_measuredGain.color = kCh[1];
    m_measuredGain.unit = QStringLiteral("dB");
    m_measuredPhase.color = kPhase;
    m_measuredPhase.unit = QStringLiteral("°");
    m_measuredPhase.rightAxis = true;
    connect(m_sweep, &QPushButton::clicked, this, [this] {
        if (m_meterSweep->isChecked() && m_bodeControl) {
            if (m_meterBodeRunning) {
                emit wantSet(QStringLiteral("BODE:ACT STOP"));
            } else {
                emit wantSet(QStringLiteral("BODE:ACT OPEN"));
                emit wantSet(QStringLiteral("BODE:ACT RUN"));
            }
            send(KStat, QStringLiteral("BODE:STAT?"), false);
            return;
        }
        if (m_bodeControl && m_meterBodeRunning)
            return;
        if (m_sweepBusy) {
            emit cancelSweep();
            return;
        }
        if (m_firstHz->value() >= m_lastHz->value()) {
            m_bodeInfo->setText(tr("Kies een hogere eindfrequentie."));
            return;
        }
        m_localSweep = true;
        m_measuredGain.x.clear();
        m_measuredGain.y.clear();
        m_measuredPhase.x.clear();
        m_measuredPhase.y.clear();
        m_gain->setTraces({});
    m_waterfall->clear();
    m_eye->clear();
    m_eyeInfo->clear();
        setBodeStatus(true, tr("Sweep voorbereiden…"));
        emit startSweep(m_firstHz->value(), m_lastHz->value(), m_points->value());
    });

    m_timer = new QTimer(this);
    m_timer->setInterval(250);
    connect(m_timer, &QTimer::timeout, this, &AnalysisPanel::tick);
    setAvailable(false, false);
    m_known = false;
    m_fftInfo->setText(tr("Niet verbonden"));
    m_bodeInfo->setText(tr("Niet verbonden"));
}

void AnalysisPanel::setAvailable(bool spec, bool bode, bool menus, bool bodeControl)
{
    const bool first = !m_known;
    m_known = true;
    m_spec = spec;
    m_bode = bode;
    const bool newMenus = menus && !m_meterMenus;
    m_meterMenus = menus;
    m_bodeControl = bodeControl;
    if (first) {
        m_fftInfo->setText(spec ? tr("Spectrum van de meter") : tr("Spectrum op de pc"));
        if (!m_localSweep)
            m_bodeInfo->clear();
    }
    updateFftCapture();
    refreshMeterAnalysisControls();
    if (newMenus)
        syncFftAverage();
}

void AnalysisPanel::syncFftAverage()
{
    if (!m_active || !m_meterMenus || m_pages->currentIndex() != Spectrum)
        return;
    m_fftAverageTag = m_nextFftAverageTag;
    m_nextFftAverageTag = m_nextFftAverageTag == 39 ? 30 : m_nextFftAverageTag + 1;
    emit wantRequest(m_fftAverageTag, QStringLiteral("DISP:CONT? FFTAVERAGE"), false, QStringLiteral("fftAverage"));
}

void AnalysisPanel::refreshMeterAnalysisControls()
{
    m_fftAverage->setVisible(m_meterMenus);
    m_meterSweep->setVisible(m_bodeControl);
    m_meterSweep->setEnabled(m_active && !m_sweepBusy
        && (!m_meterBodeRunning || !m_meterSweep->isChecked()));
    const bool nativeBode = m_bodeControl && m_meterSweep->isChecked();
    m_bodeSetup->setVisible(nativeBode);
    m_bodeSetup->setActive(nativeBode && m_active && !m_meterBodeRunning && m_pages->currentIndex() == Bode);
    for (auto *field : m_desktopSweepFields)
        field->setVisible(!nativeBode);
    if (!m_sweepBusy)
        m_sweep->setText(nativeBode && m_meterBodeRunning ? tr("Stop sweep") : tr("Start sweep"));
}

void AnalysisPanel::setPage(Page page)
{
    if (m_pages->currentIndex() == page)
        return;
    m_pages->setCurrentIndex(page);
    updateFftCapture();
    refreshMeterAnalysisControls();
    syncFftAverage();
    tick();
}

void AnalysisPanel::reset()
{
    setActive(false);
    for (auto &r : m_req)
        r.tag = -1;
    m_known = false;
    m_meterMenus = m_bodeControl = m_meterBodeRunning = false;
    m_meterSweep->setChecked(false);
    m_fftAverageTag = -1;
    m_fftAverage->setCurrentIndex(-1);
    refreshMeterAnalysisControls();
    m_bodeHave.clear();
    m_bodeGen.clear();
    m_bodeBad = 0;
    m_specEmpty = 0;
    m_fftDraw.invalidate();
    m_fftRecordDraw.invalidate();
    m_localSweep = false;
    setBodeStatus(false, tr("Niet verbonden"));
    m_fft->setTraces({});
    m_fft->setMarker(qQNaN(), QString());
    m_fft->clearCursor();
    m_fft->setLogX(m_fftLog->isChecked());
    m_fft->setFollowPeak(true);
    m_gain->setTraces({});
    m_fftInfo->setText(tr("Niet verbonden"));
    m_bodeInfo->setText(tr("Niet verbonden"));
}

void AnalysisPanel::setActive(bool on)
{
    if (on == m_active)
        return;
    m_active = on;
    refreshMeterAnalysisControls();
    m_sweep->setEnabled(on || m_sweepBusy);
    updateFftCapture();
    if (on) {
        // Replies lost while inactive must not hold the first poll; late ones still fail the tag check.
        for (auto &r : m_req)
            r.tag = -1;
        m_specEmpty = 0;
        m_tick = 0;
        m_timer->start();
        tick();
        syncFftAverage();
    } else {
        m_timer->stop();
        if (m_sweepBusy)
            emit cancelSweep();
    }
}

void AnalysisPanel::send(Kind k, const QString &cmd, bool raw)
{
    auto &r = m_req[k];
    const int span = kRange[k][1] - kRange[k][0] + 1;
    r.tag = kRange[k][0] + r.next;
    r.next = (r.next + 1) % span;
    r.sent.start();
    static const char *const Keys[KindCount] = {"an:spec", "an:stat", "an:data"};
    emit wantRequest(r.tag, cmd, raw, QLatin1String(Keys[k]));
}

void AnalysisPanel::tick()
{
    if (!m_active)
        return;
    ++m_tick;
    if (m_pages->currentIndex() == Spectrum && m_spec && !outstanding(KSpec))
        send(KSpec, QStringLiteral("WAV:SPEC?"), true);
    else if (m_pages->currentIndex() == Bode && m_bode && !m_localSweep && !outstanding(KStat) && !outstanding(KData)
             && m_tick % 2 == 0)
        send(KStat, QStringLiteral("BODE:STAT?"), false);
}

void AnalysisPanel::onReply(int tag, const QString &text, const QByteArray &raw)
{
    if (tag >= 240 && tag <= 255) {
        m_bodeSetup->onReply(tag, text);
        return;
    }
    if (tag >= 30 && tag <= 39) {
        if (tag == m_fftAverageTag && m_active && m_meterMenus) {
            bool ok = false;
            const int value = text.section(QLatin1Char(','), 0, 0).toInt(&ok);
            m_fftAverage->setCurrentIndex(ok && value >= 0 && value <= 3 ? value : -1);
        }
        return;
    }
    int k = 0;
    while (k < KindCount && !(tag >= kRange[k][0] && tag <= kRange[k][1]))
        ++k;
    if (k == KindCount || tag != m_req[k].tag)
        return; // an earlier copy's late reply
    m_req[k].tag = -1;
    if (m_localSweep && k != KSpec)
        return;
    if (k == KSpec) {
        showSpectrum(raw);
    } else if (k == KStat) {
        // "STATE,points,measured,sweep"
        const QStringList f = text.split(QLatin1Char(','));
        if (f.size() < 4) {
            m_bodeInfo->setText(tr("BODE:STAT? gaf %1").arg(text.toHtmlEscaped()));
            return;
        }
        const QString key = f[3] + QLatin1Char(',') + f[2];
        m_meterBodeRunning = f[0] == QLatin1String("RUN");
        refreshMeterAnalysisControls();
        QString line = tr("<b>%1</b> &nbsp; %2 van %3 punten &nbsp; meting %4")
                           .arg(f[0].toHtmlEscaped(), f[2].toHtmlEscaped(), f[1].toHtmlEscaped(), f[3].toHtmlEscaped());
        if (m_bodeBad && f[3] == m_bodeGen)
            line += tr(" &nbsp; %1 van %2 getoonde punten ongeldig (gaten)").arg(m_bodeBad).arg(m_bodeShown);
        m_bodeInfo->setText(line);
        if (f[3] != QLatin1String("0") && key != m_bodeHave && m_active && !outstanding(KData))
            send(KData, QStringLiteral("BODE:DATA?"), true);
    } else {
        showBode(raw);
    }
}

void AnalysisPanel::updateFftCapture()
{
    const bool active = m_active && !m_spec && m_pages->currentIndex() == Spectrum;
    if (!active)
        m_fftRecordDraw.invalidate();
    emit fftCaptureChanged(active);
}

void AnalysisPanel::setFrame(const WaveFrame &frame)
{
    updateSpectrum(frame, false);
    if (m_active && m_pages->currentIndex() == Eye)
        updateEye(frame);
}

void AnalysisPanel::updateEye(const WaveFrame &frame)
{
    if (!m_active || !frame.settled || !m_eye)
        return;
    const int channel = m_eyeChannel->currentIndex();
    const ChannelFrame &ch = frame.ch[channel];
    if (!ch.valid || ch.v.size() < 8)
        return;
    double period = 0.0;
    if (m_eyeAuto->isChecked()) {
        m_eyeDetected = eye::estimatePeriod(ch);
        period = m_eyeDetected;
        if (period > 0) {
            const QSignalBlocker block(m_eyePeriod);
            m_eyePeriod->setValue(period * 1e6);
        }
    } else {
        period = m_eyePeriod->value() * 1e-6;
    }
    if (!(period > 0)) {
        m_eyeInfo->setText(tr("Geen stabiele periode gevonden"));
        return;
    }
    if (m_eyeClock.isValid() && m_eyeClock.elapsed() < 80)
        return;
    m_eyeClock.restart();
    if (!eye::add(m_eye->grid(), ch, period))
        return;
    m_eyeInfo->setText(tr("<b>%1</b> · %2 · %3 opnames")
        .arg(channel == 0 ? QStringLiteral("CH1") : QStringLiteral("CH2"),
             frequencyText(1.0 / period), QString::number(m_eye->grid().frames)));
}

void AnalysisPanel::setSpectrumRecord(const WaveFrame &frame)
{
    updateSpectrum(frame, true);
}

void AnalysisPanel::updateSpectrum(const WaveFrame &frame, bool record)
{
    if (!m_active || m_spec || m_pages->currentIndex() != Spectrum || !frame.settled
        || (!record && ((m_fftDraw.isValid() && m_fftDraw.elapsed() < 200)
            || (frame.running && m_fftRecordDraw.isValid() && m_fftRecordDraw.elapsed() < 1500))))
        return;

    QVector<AnalysisPlot::Trace> traces;
    QStringList peaks;
    double markerHz = qQNaN(), highest = -1e9;
    double binHz = 0.0;
    for (int c = 0; c < 2; ++c) {
        const auto result = desktopAnalysis::spectrum(frame.ch[c]);
        if (result.hz.isEmpty())
            continue;
        binHz = std::max(binHz, result.binHz);
        traces.append({result.hz, result.dbv, kCh[c], QStringLiteral("dBV"), false, c});
        if (result.peak >= 0) {
            const double frequency = result.hz.at(result.peak);
            const double level = result.dbv.at(result.peak);
            peaks.append(tr("CH%1 piek %2 (%3 dBV)").arg(c + 1)
                         .arg(frequencyText(frequency), spectrumNumber(level, 'f', 1)));
            double thd = 0.0;
            int harmonic = 0;
            if (thdOf(result, thd, harmonic))
                peaks.append(tr("CH%1 THD %2 % (H2-H%3)").arg(c + 1)
                             .arg(spectrumNumber(thd, 'f', thd < 10.0 ? 2 : 1))
                             .arg(harmonic));
            if (level > highest) {
                highest = level;
                markerHz = frequency;
            }
        }
    }
    if (traces.isEmpty())
        return;
    if (m_waterfallOn->isChecked()
        && (!m_waterfallClock.isValid() || m_waterfallClock.elapsed() >= 100)) {
        m_waterfallClock.restart();
        const auto &trace = traces.first();
        if (!trace.y.isEmpty())
            m_waterfall->push(trace.y, trace.x.isEmpty() ? 0.0 : trace.x.last());
    }
    m_fftDraw.restart();
    if (record)
        m_fftRecordDraw.restart();
    m_fft->setTraces(traces);
    m_fft->setMarker(markerHz, std::isfinite(markerHz) ? tr("Piek %1").arg(frequencyText(markerHz)) : QString());
    peaks.prepend(tr("FFT-bin %1").arg(frequencyText(binHz)));
    const QString details = peaks.join(QStringLiteral(" · "));
    m_fftInfo->setText(details);
    m_fftInfo->setToolTip(details + QLatin1Char('\n') + tr("Spectrum berekend op de pc met een Hann-venster. Gebruikte meettijd: %1 ms.")
                         .arg(spectrumNumber(1000 / binHz, 'g', 4)));
}

void AnalysisPanel::setBodeStatus(bool busy, const QString &message)
{
    m_sweepBusy = busy;
    m_sweep->setText(busy ? tr("Stop sweep") : tr("Start sweep"));
    m_sweep->setEnabled(m_active || busy);
    for (auto *field : {m_firstHz, m_lastHz, m_points})
        field->setEnabled(!busy);
    refreshMeterAnalysisControls();
    m_bodeInfo->setText(message.toHtmlEscaped());
    m_bodeInfo->setToolTip(message);
}

void AnalysisPanel::addBodePoint(double hz, double gain, double phase)
{
    if (!m_localSweep)
        return;
    m_measuredGain.x.append(hz);
    m_measuredGain.y.append(gain);
    m_measuredPhase.x.append(hz);
    m_measuredPhase.y.append(phase);
    m_gain->setTraces({m_measuredGain, m_measuredPhase});
}

void AnalysisPanel::showSpectrum(const QByteArray &raw)
{
    QStringList h;
    QByteArray body;
    // rev,CHANn,bins,binHz,peakHz,voltsPerCode,window,averaged
    if (raw.isEmpty() || !splitTable(raw, h, body) || h.size() < 8) {
        // NAN also while the meter's VIEW/MEAS workspace is busy (-200): clear only when it lasts.
        if (++m_specEmpty >= 3) {
            m_fft->setTraces({});
            m_fft->setMarker(qQNaN(), QString());
            m_fftInfo->setText(tr("Geen spectrum: open de FFT-weergave op de meter"));
        }
        return;
    }
    m_specEmpty = 0;
    const int bins = h[2].toInt();
    const double binHz = h[3].toDouble(), vpc = h[5].toDouble();
    if (bins < 2 || bins > body.size() / 4 || !(binHz > 0) || !std::isfinite(binHz * bins)) {
        m_fftInfo->setText(tr("Spectrumgegevens onvolledig"));
        return;
    }
    const int ch = h[1].endsWith(QLatin1Char('2')) ? 1 : 0;
    AnalysisPlot::Trace t;
    t.color = kCh[ch];
    t.channel = ch;
    t.unit = vpc > 0 ? QStringLiteral("dBV") : QStringLiteral("dB (ADC)");
    t.x.reserve(bins);
    t.y.reserve(bins);
    // Bins are sine peaks: rms = peak / sqrt 2. Bin 0 (the offset) is left out.
    for (int k = 1; k < bins; ++k) {
        const double a = leFloat(body.constData() + 4 * k) * (vpc > 0 ? vpc / std::sqrt(2.0) : 1.0);
        t.x << k * binHz;
        t.y << (a > 0 ? 20 * std::log10(a) : qQNaN());
    }
    m_fft->setTraces({t});
    if (m_waterfallOn->isChecked()
        && (!m_waterfallClock.isValid() || m_waterfallClock.elapsed() >= 100)) {
        m_waterfallClock.restart();
        m_waterfall->push(t.y, t.x.isEmpty() ? 0.0 : t.x.last());
    }
    bool peak = false;
    const double peakHz = h[4].toDouble(&peak);
    peak = peak && peakHz > 0 && std::isfinite(peakHz);
    const int bin = peak ? nearestBin(t, peakHz) : -1;
    m_fft->setMarker(peak ? peakHz : qQNaN(), peak ? tr("Piek %1").arg(frequencyText(peakHz)) : QString());
    const QString peakLevel = bin >= 0 && std::isfinite(t.y[bin])
        ? tr(" (%1 %2)").arg(spectrumNumber(t.y[bin], 'f', 1), t.unit) : QString();
    const QString readout = peak ? tr("CH%1 piek %2%3").arg(ch + 1).arg(frequencyText(peakHz), peakLevel)
                                 : tr("CH%1 · Geen piek gevonden").arg(ch + 1);
    m_fftInfo->setText(tr("FFT-bin %1 · %2").arg(frequencyText(binHz), readout));
    m_fftInfo->setToolTip(tr("Metervenster %1 · %2 frequentievakken van %3 · Gemiddelde %4")
                          .arg(h[6], QString::number(bins), frequencyText(binHz), h[7]));
}

void AnalysisPanel::showBode(const QByteArray &raw)
{
    QStringList h;
    QByteArray body;
    if (raw.isEmpty() || !splitTable(raw, h, body) || h.size() < 4) {
        m_bodeHave.clear(); // ask again on the next state change
        m_bodeGen.clear();
        m_bodeBad = 0;
        return;
    }
    // 16 bytes a point: f Hz, gain dB, phase deg (float32), flags (uint32).
    constexpr quint32 Invalid = 0x3f7, WeakCh2 = 8;
    AnalysisPlot::Trace gain, phase;
    gain.color = kCh[1];
    gain.unit = QStringLiteral("dB");
    phase.color = kPhase;
    phase.unit = QStringLiteral("deg");
    phase.rightAxis = true;
    const int n = body.size() / 16;
    int bad = 0;
    // A sweep restarted mid-block pads it with zero rows: no frequency, left out.
    for (int i = 0; i < n; ++i) {
        const char *p = body.constData() + 16 * i;
        quint32 flags;
        std::memcpy(&flags, p + 12, 4);
        flags = qFromLittleEndian(flags);
        const double f = leFloat(p);
        if (!(f > 0))
            continue;
        const bool valid = !(flags & Invalid);
        bad += !valid;
        gain.x << f;
        gain.y << (valid ? double(leFloat(p + 4)) : qQNaN());
        phase.x << f;
        phase.y << (valid && !(flags & WeakCh2) ? double(leFloat(p + 8)) : qQNaN());
    }
    m_bodeHave = h[3] + QLatin1Char(',') + h[2];
    m_bodeGen = h[3];
    m_bodeBad = bad;
    m_bodeShown = int(gain.x.size());
    m_gain->setTraces({gain, phase});
}
