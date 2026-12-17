#include "core/decode.h"
#include "waveview.h"

#include "controldock.h" // fmt::seconds / fmt::volts
#include "theme.h"
#include "language.h"
#include "core/lanczos.h"

#include <QFontMetrics>
#include <QAction>
#include <QActionGroup>
#include <QColor>
#include <QDateTime>
#include <QFont>
#include <QHelpEvent>
#include <QMenu>
#include <QApplication>
#include <QMouseEvent>
#include <QPainter>
#include <QPainterPath>
#include <QPen>
#include <QPolygonF>
#include <QSettings>
#include <QResizeEvent>
#include <QToolTip>
#include <QWheelEvent>

#include <algorithm>
#include <climits>
#include <cmath>
#include <limits>

namespace {

constexpr int kTraceGapMs = 120;

// Plot margins: left CH1/CH2 markers, right trigger marker + voltage,
// top time scale + trigger T triangle.
constexpr int kLeft = 76, kRight = 63, kTop = 16, kBottom = 23;
constexpr int kTagWidth = 19;

QBrush scopeGlass(int height)
{
    const QColor base = theme::color(theme::kScopePlotBackground);
    QLinearGradient glass(0, 0, 0, qMax(1, height));
    glass.setColorAt(0, base.darker(110));
    glass.setColorAt(0.10, base);
    glass.setColorAt(1, base.darker(base.lightness() > 128 ? 103 : 145));
    return QBrush(glass);
}

// Anchor the point to the exact voltage, regardless of which side it is on.
void drawVoltageTag(QPainter &p, double x, double y, const QColor &accent,
                    const QString &label, bool left)
{
    const QRectF box(left ? x - kTagWidth : x + 5, y - 7, kTagWidth - 5, 14);
    p.save();
    p.translate(x, y);
    p.scale(left ? -1 : 1, 1);
    QPainterPath tag;
    tag.moveTo(0, 0);
    tag.lineTo(5, -6);
    tag.quadTo(6, -7, 8, -7);
    tag.lineTo(kTagWidth - 3, -7);
    tag.quadTo(kTagWidth, -7, kTagWidth, -4);
    tag.lineTo(kTagWidth, 4);
    tag.quadTo(kTagWidth, 7, kTagWidth - 3, 7);
    tag.lineTo(8, 7);
    tag.quadTo(6, 7, 5, 6);
    tag.closeSubpath();
    p.fillPath(tag, accent);
    p.restore();
    p.setPen(qGray(accent.rgb()) >= 128 ? QColor(4, 12, 19) : QColor(Qt::white));
    p.drawText(box, Qt::AlignCenter, label);
}

class TimeAxisLabels {
public:
    explicit TimeAxisLabels(double division)
    {
        if (division >= 1.0 - 1e-9) {
            m_unit = QStringLiteral("s");
            m_factor = 1.0;
        } else if (division >= 1e-3 * (1.0 - 1e-6)) {
            m_unit = QStringLiteral("ms");
            m_factor = 1e-3;
        } else if (division >= 1e-6 * (1.0 - 1e-6)) {
            m_unit = QStringLiteral("\u00B5s");
            m_factor = 1e-6;
        }
        // Keep enough digits for fractional divisions. Ignore insignificant
        // pan offsets and floating-point noise in the printed tick positions.
        double step = division / m_factor;
        const int limit = qBound(0, int(std::ceil(2.0 - std::log10(step))), 6);
        while (m_decimals < limit && std::abs(step - std::round(step)) > 1e-6) {
            ++m_decimals;
            step *= 10.0;
            m_rounding *= 10.0;
        }
    }

    QString format(double seconds) const
    {
        const double rounded = std::round(seconds / m_factor * m_rounding);
        return QStringLiteral("%1 %2").arg(QString::number(rounded == 0 ? 0.0 : rounded / m_rounding,
                                                            'f', m_decimals), m_unit);
    }

private:
    QString m_unit = QStringLiteral("ns");
    double m_factor = 1e-9;
    double m_rounding = 1.0;
    int m_decimals = 0;
};

// Phosphor time constant: the layer retains this fraction per 16.67 ms of
// WALL time (a 60 f/s CRT), independent of the frame rate the scope
// delivers.
constexpr double kRetainPerTick = 0.80;
constexpr double kTickMs = 1000.0 / 60.0;

// Linear voltage of a channel at a display time; NaN outside its window.
double channelValueAt(const ChannelFrame &channel, double time)
{
    if (!channel.valid || channel.xinc <= 0.0 || channel.v.size() < 2)
        return qQNaN();
    const int count = int(channel.v.size());
    const double point = (time - channel.xorig) / channel.xinc;
    if (point < 0.0 || point > count - 1)
        return qQNaN();
    const int low = int(point);
    const int high = qMin(low + 1, count - 1);
    const double weight = point - low;
    const auto voltage = [&channel](int index) {
        return channel.isPeak() ? 0.5 * (channel.v[index] + channel.vHi[index])
                                : double(channel.v[index]);
    };
    return (1.0 - weight) * voltage(low) + weight * voltage(high);
}

} // namespace

WaveView::WaveView(QWidget *parent)
    : QWidget(parent)
    , m_render(this)
{
    setMouseTracking(true);
    setCursor(Qt::CrossCursor);

    // Trace rendering: sin(x)/x reconstruction by default (what the scope
    // itself shows), plain polyline as an option; phosphor-style intensity
    // fade on by default. All persisted.
    QSettings s;
    const int corners = s.value(QStringLiteral("trace/readoutCorners"), 4).toInt();
    if ((corners & 3) != ((corners >> 2) & 3)) {
        m_corner[0] = corners & 3;
        m_corner[1] = (corners >> 2) & 3;
    }
    m_renderSinc = s.value(QStringLiteral("trace/sinc"), true).toBool();
    m_persist = s.value(QStringLiteral("trace/persist"), true).toBool();
    m_infinite = m_persist && s.value(QStringLiteral("trace/infinite"), false).toBool();
    m_afterglow = qBound(1, s.value(QStringLiteral("trace/afterglow"), 22).toInt(), 100);
    m_avgN = qBound(1, s.value(QStringLiteral("trace/average"), 1).toInt(), 64);
    m_xy = s.value(QStringLiteral("trace/xy"), false).toBool();
    setContextMenuPolicy(Qt::CustomContextMenu);
    connect(this, &QWidget::customContextMenuRequested, this,
            [this](const QPoint &pos) {
        QMenu m(this);
        QAction *sinc = m.addAction(tr("Sinc-interpolatie (sin x/x)"));
        QAction *line = m.addAction(tr("Lijn"));
        m.addSeparator();
        QAction *fade = m.addAction(tr("Vervagende nabeelden"));
        QAction *inf = m.addAction(tr("Nabeelden vasthouden"));
        QAction *clr = m.addAction(tr("Nabeelden wissen"));
        m.addSeparator();
        QMenu *avg = m.addMenu(tr("Opnamen middelen (pc)"));
        QList<QAction *> avgActs;
        auto *agrp = new QActionGroup(&m);
        for (int n : {1, 2, 4, 8, 16, 32, 64}) {
            QAction *a = avg->addAction(n == 1 ? tr("Uit") : tr("%1 opnamen").arg(n));
            a->setCheckable(true);
            a->setChecked(n == m_avgN);
            a->setData(n);
            agrp->addAction(a);
            avgActs << a;
        }
        QAction *xy = m.addAction(tr("XY (CH1 = X, CH2 = Y)"));
        m.addSeparator();
        QAction *copyPlot = m.addAction(tr("Golfvorm kopiëren (PNG)"));
        m.addSeparator();
        QAction *clean = m.addAction(tr("Alleen grafiek (F11)"));
        sinc->setCheckable(true);
        line->setCheckable(true);
        fade->setCheckable(true);
        inf->setCheckable(true);
        xy->setCheckable(true);
        sinc->setChecked(m_renderSinc);
        line->setChecked(!m_renderSinc);
        fade->setChecked(m_persist);
        inf->setChecked(m_infinite);
        xy->setChecked(m_xy);
        auto *grp = new QActionGroup(&m);
        grp->addAction(sinc);
        grp->addAction(line);
        QAction *picked = m.exec(mapToGlobal(pos));
        if (!picked)
            return;
        QSettings s3;
        if (picked == copyPlot) {
            emit copyImageRequested();
            return;
        } else if (picked == clean) {
            emit cleanViewToggled();
            return;
        } else if (picked == clr) {
            if (!m_phosphor.isNull())
                m_phosphor.fill(Qt::transparent);
        } else if (picked == inf) {
            m_infinite = inf->isChecked();
            if (m_infinite && !m_persist) {
                m_persist = true;
                emit afterglowChanged(afterglow());
            }
            s3.setValue(QStringLiteral("trace/infinite"), m_infinite);
            s3.setValue(QStringLiteral("trace/persist"), m_persist);
        } else if (picked == xy) {
            m_xy = xy->isChecked();
            cancelCursorPlacement();
            s3.setValue(QStringLiteral("trace/xy"), m_xy);
            if (!m_phosphor.isNull())
                m_phosphor.fill(Qt::transparent);
        } else if (avgActs.contains(picked)) {
            m_avgN = picked->data().toInt();
            for (auto &a : m_avgAcc)
                a.clear();
            s3.setValue(QStringLiteral("trace/average"), m_avgN);
        } else if (picked == fade) {
            setAfterglow(fade->isChecked() ? m_afterglow : 0);
        } else {
            m_renderSinc = picked == sinc;
            QSettings s2;
            s2.setValue(QStringLiteral("trace/sinc"), m_renderSinc);
            emit renderSincChanged(m_renderSinc);
        }
        m_liveDirty = true;
        update();
    });

    // The render tick drives everything visible: phosphor decay, new-frame
    // draws and repaints, all at ~60 Hz wall clock.
    m_render.setInterval(16);
    connect(&m_render, &QTimer::timeout, this, &WaveView::onRenderTick);
    m_render.start();
    m_decayClock.start();
    m_statClock.start();
    m_emitClock.start();
}

void WaveView::refreshTheme()
{
    // Keep the backing store. renderLive clears the foreground and
    // ensurePhosphor reallocates both layers if the size or DPI changed.
    if (!m_phosphor.isNull())
        m_phosphor.fill(Qt::transparent);
    renderLive(false);
    update();
}

void WaveView::setBrightness(int grid, int ch1, int ch2)
{
    const bool tracesChanged = ch1 != m_traceBrightness[0] || ch2 != m_traceBrightness[1];
    m_gridBrightness = grid;
    m_traceBrightness[0] = ch1;
    m_traceBrightness[1] = ch2;
    if (tracesChanged) {
        if (!m_phosphor.isNull())
            m_phosphor.fill(Qt::transparent);
        if (!m_live.isNull())
            m_live.fill(Qt::transparent);
        m_liveDirty = true;
    }
    update();
}

void WaveView::resetAveraging(int channel)
{
    m_avgAcc[channel].clear();
    m_stableClock.invalidate();
}

void WaveView::acquisitionChanged()
{
    for (auto &samples : m_avgAcc)
        samples.clear();
    m_stableClock.invalidate();
    m_gapClock.invalidate();
    if (m_haveRec) {
        m_rec = {};
        m_haveRec = false;
        emit recordChanged();
    }
}

bool WaveView::canExportRecord() const
{
    return m_have && m_haveRec && m_rec.full && m_rec.running == m_frame.running
           && (m_frame.running || m_deep);
}

bool WaveView::recordMatchesFrame() const
{
    return canExportRecord() && (m_deep || (m_rec.seq >= 0 && m_rec.seq == m_frame.seq));
}

void WaveView::resetCapture()
{
    m_decode.reset();
    followAutoScale();
    m_followAutoScale = false;
    m_have = m_haveRec = m_deep = false;
    m_frame = {};
    m_rec = {};
    m_hist = {};
    m_pendingGap = {};
    for (auto &readouts : m_scopeReadouts)
        for (auto &text : readouts)
            text.clear();
    m_holdClock.invalidate();
    m_lastFresh.invalidate();
    for (auto &channel : m_stable)
        channel = {};
    m_rollPrevSnap = 0;
    m_rollShift = 0.0;
    m_span = m_center = 0.0;
    m_newFrame = m_liveDirty = false;
    m_live = {};
    m_phosphor = {};
    emit recordChanged();
    update();
}

void WaveView::setRecord(const WaveFrame &rec)
{
    m_rec = rec;
    m_haveRec = true;
    if (!rec.running) {
        for (auto &samples : m_avgAcc)
            samples.clear();
        m_gapClock.invalidate();
        m_stableClock.invalidate();
        // Deep record: the stopped view shows it from now on. The view
        // window stays where it was (clamped into the record).
        m_frame = rec;
        m_deep = true;
        m_devLock = false;
        if (m_followAutoScale) {
            m_followAutoScale = false;
            m_have = true;
            applyDeviceWindow();
        } else if (!m_have) {
            m_have = true;
            viewToRecord();
        } else {
            clampView();
        }
        m_newFrame = true;
        initializeCursors();
    }
    emit recordChanged();
}

void WaveView::setAfterglow(int strength)
{
    strength = qBound(0, strength, 100);
    if (strength == afterglow())
        return;
    m_persist = strength > 0;
    if (m_persist) {
        m_afterglow = strength;
    } else {
        m_infinite = false;
        m_phosphor = {};
    }
    QSettings settings;
    settings.setValue(QStringLiteral("trace/persist"), m_persist);
    settings.setValue(QStringLiteral("trace/infinite"), m_infinite);
    settings.setValue(QStringLiteral("trace/afterglow"), m_afterglow);
    emit afterglowChanged(afterglow());
    update();
}

void WaveView::setTraceGlow(bool on)
{
    if (m_traceGlow == on)
        return;
    m_traceGlow = on;
    refreshTheme(); // Repaint the current capture, including when acquisition is stopped.
}

void WaveView::setSmooth(bool on)
{
    m_smooth = on;
    if (!m_phosphor.isNull())
        m_phosphor.fill(Qt::transparent);
    if (!m_live.isNull())
        m_live.fill(Qt::transparent);
    m_liveDirty = true;
}

void WaveView::setStabilized(bool on)
{
    m_stabilized = on;
    m_stableClock.invalidate();
    if (!m_phosphor.isNull())
        m_phosphor.fill(Qt::transparent);
    if (!m_live.isNull())
        m_live.fill(Qt::transparent);
    m_liveDirty = true;
}

void WaveView::setStableTrigger(bool on)
{
    m_useStableTrigger = on;
    m_stableClock.invalidate();
    if (!on && m_gapClock.isValid())
        setFrame(m_pendingGap);
    m_liveDirty = true;
}

void WaveView::setMathMode(int mode)
{
    m_mathMode = qBound(0, mode, 2);
    update();
}

std::optional<double> WaveView::mathValue(double time) const
{
    if (m_mathMode == 0)
        return std::nullopt;
    const ChannelFrame *channels = m_stableClock.isValid() ? m_stable : m_frame.ch;
    if (!channels[0].valid || !channels[1].valid)
        return std::nullopt;
    const double shift = rollActive() ? m_rollShift : 0.0;
    const double trigger = m_useStableTrigger && !m_stableClock.isValid()
                               ? m_frame.viewTriggerShift : 0.0;
    const double first = channelValueAt(channels[0], time + shift - trigger);
    const double second = channelValueAt(channels[1], time + shift - trigger);
    if (!std::isfinite(first) || !std::isfinite(second))
        return std::nullopt;
    return first + (m_mathMode == 1 ? 1.0 : -1.0) * second;
}

bool WaveView::mathMap(double &vdiv, double &offs) const
{
    if (m_mathMode == 0 || m_span <= 0.0)
        return false;
    const ChannelFrame *channels = m_stableClock.isValid() ? m_stable : m_frame.ch;
    if (!channels[0].valid || !channels[1].valid)
        return false;

    // Fit over the visible window through the same mathValue() the path
    // draws with, so roll and stable-trigger shifts are included.
    constexpr int kFitSamples = 1024;
    double lo = std::numeric_limits<double>::infinity();
    double hi = -lo;
    for (int i = 0; i < kFitSamples; ++i) {
        const double time = m_center + (double(i) / (kFitSamples - 1) - 0.5) * m_span;
        const std::optional<double> value = mathValue(time);
        if (!value)
            continue;
        lo = qMin(lo, *value);
        hi = qMax(hi, *value);
    }
    if (!std::isfinite(lo) || !std::isfinite(hi))
        return false;

    double scale = 0.0;
    const double extent = hi - lo;
    if (extent > 0.0) {
        // Smallest 1-2-5 step that fits the extent in eight divisions with
        // 15% headroom, so a peak between two fit points still stays inside.
        const double target = extent * 1.15 / 8.0;
        const double decade = std::pow(10.0, std::floor(std::log10(target)));
        const double norm = target / decade;
        scale = decade * (norm <= 1.0 ? 1.0 : norm <= 2.0 ? 2.0 : norm <= 5.0 ? 5.0 : 10.0);
    } else {
        // Flat trace: keep a visible scale close to the channels' own.
        scale = qMax(chanVdiv(0), chanVdiv(1));
        if (!(scale > 0.0))
            scale = 1.0;
    }
    // Center the trace on the grid, snapped to half a division so small
    // signal changes do not make it bob every frame.
    const double center = (lo + hi) / 2.0;
    const double snapped = std::round(center / (scale / 2.0)) * (scale / 2.0);
    vdiv = scale;
    offs = -snapped;
    return true;
}

std::optional<double> WaveView::referenceValue(double time) const
{
    if (m_referenceChannel < 0)
        return std::nullopt;
    const double value = channelValueAt(m_reference, time);
    return std::isfinite(value) ? std::optional<double>(value) : std::nullopt;
}

bool WaveView::captureReference(int channel)
{
    const ChannelFrame &source = m_stableClock.isValid() ? m_stable[channel] : m_frame.ch[channel];
    if (!source.valid || source.v.size() < 2)
        return false;
    m_reference = source;
    if (m_useStableTrigger && !m_stableClock.isValid())
        m_reference.xorig += m_frame.viewTriggerShift;
    if (rollActive())
        m_reference.xorig -= m_rollShift;
    m_referenceChannel = channel;
    m_maskReferenceScal = m_frame.scal;
    m_maskReferenceVdiv = chanVdiv(channel);
    m_maskReferenceOffs = chanOffs(channel);
    rebuildMask();
    evaluateMask();
    update();
    return true;
}

bool WaveView::setReferenceFrame(const ChannelFrame &frame, int channel)
{
    if (!frame.valid || frame.v.size() < 2 || channel < 0 || channel > 1)
        return false;
    m_reference = frame;
    m_referenceChannel = channel;
    m_maskReferenceScal = m_frame.scal;
    m_maskReferenceVdiv = frame.vdiv > 0 ? frame.vdiv : chanVdiv(channel);
    m_maskReferenceOffs = frame.offs;
    rebuildMask();
    evaluateMask();
    update();
    return true;
}

void WaveView::rebuildMask()
{
    m_maskBand = m_referenceChannel >= 0 ? mask::build(m_reference, 512, m_maskTolerance)
                                         : mask::Envelope{};
    m_maskFail = -1.0;
    m_maskMismatch = false;
}

void WaveView::setMaskEnabled(bool on)
{
    m_maskOn = on;
    if (on && !m_maskBand.valid() && m_referenceChannel >= 0)
        rebuildMask();
    evaluateMask();
    update();
}

void WaveView::setMaskTolerance(double volts)
{
    m_maskTolerance = std::max(0.0, volts);
    rebuildMask();
    evaluateMask();
    update();
}

void WaveView::evaluateMask()
{
    m_maskFail = -1.0;
    if (!m_maskOn || !m_maskBand.valid() || m_referenceChannel < 0)
        return;
    const ChannelFrame &live = m_frame.ch[m_referenceChannel];
    const double vdiv = chanVdiv(m_referenceChannel);
    const bool scalOk = !(m_maskReferenceScal > 0)
        || (m_frame.scal > 0 && std::abs(m_frame.scal - m_maskReferenceScal) <= m_maskReferenceScal * 0.02);
    const bool vdivOk = !(m_maskReferenceVdiv > 0)
        || (vdiv > 0 && std::abs(vdiv - m_maskReferenceVdiv) <= m_maskReferenceVdiv * 0.05);
    m_maskMismatch = !(scalOk && vdivOk);
    if (m_maskMismatch)
        return;
    const auto result = mask::compare(live, m_maskBand);
    if (!result.valid())
        return;
    m_maskFail = result.ratio();
}

void WaveView::clearReference()
{
    m_reference = {};
    m_referenceChannel = -1;
    m_maskBand = {};
    m_maskFail = -1.0;
    m_maskMismatch = false;
    update();
}

void WaveView::setScopeReadoutMask(int ch, unsigned mask)
{
    if (m_readoutPress == ch && !(mask & (1u << m_pressedKind))) {
        m_readoutPress = -1;
        m_movingReadout = false;
        setCursor(Qt::CrossCursor);
    }
    m_scopeReadoutMask[ch] = mask;
    update();
}

void WaveView::setScopeReadout(int ch, meas::Kind kind, const QString &value)
{
    auto &shown = m_scopeReadouts[ch][kind];
    if (shown != value) {
        shown = value;
        if (m_scopeReadoutMask[ch] & (1u << kind))
            update();
    }
}

void WaveView::stabilizeFrame(const WaveFrame &frame)
{
    if (!m_stabilized || !frame.running || frame.roll || !frame.settled) {
        m_stableClock.invalidate();
        return;
    }
    const bool continuous = m_stableClock.isValid() && m_stableClock.elapsed() < 750
                            && frame.scal == m_frame.scal && frame.pos == m_frame.pos;
    m_stableClock.start();
    for (int c = 0; c < 2; ++c) {
        ChannelFrame current = frame.ch[c];
        if (m_useStableTrigger && !m_xy)
            current.xorig += frame.viewTriggerShift;
        auto &previous = m_stable[c];
        const int n = current.v.size();
        const bool peak = current.isPeak();
        if (!continuous || !current.valid || !previous.valid || current.xinc <= 0.0
            || current.xinc != previous.xinc || current.vdiv != previous.vdiv
            || current.offs != previous.offs || current.yinc != previous.yinc
            || peak != previous.isPeak() || n != previous.v.size() || n < 2) {
            previous = current;
            continue;
        }

        // Blend matching times even when trigger alignment nudges the origin.
        const double shift = (current.xorig - previous.xorig) / current.xinc;
        if (!std::isfinite(shift) || std::abs(shift) > 2.0) {
            previous = current;
            continue;
        }
        const auto sample = [n](const QVector<float> &v, double i) {
            i = qBound(0.0, i, double(n - 1));
            const int left = int(i);
            return v.at(left) + (i - left) * (v.at(qMin(left + 1, n - 1)) - v.at(left));
        };
        // Small variations get damped. Follow a larger signal change promptly.
        double error = 0.0;
        constexpr int probes = 24;
        for (int k = 0; k < probes; ++k) {
            const int i = k * (n - 1) / (probes - 1);
            const double diff = current.v.at(i) - sample(previous.v, i + shift);
            error += diff * diff;
        }
        const double weight = std::sqrt(error / probes) > 0.4 * current.vdiv ? 0.8 : 0.22;
        ChannelFrame filtered = current;
        const auto blend = [&](QVector<float> &values, const QVector<float> &old) {
            float *data = values.data();
            for (int i = 0; i < n; ++i) {
                const double at = i + shift;
                if (at >= 0.0 && at <= n - 1)
                    data[i] = float(weight * data[i] + (1.0 - weight) * sample(old, at));
            }
        };
        blend(filtered.v, previous.v);
        if (peak)
            blend(filtered.vHi, previous.vHi);
        previous = std::move(filtered);
    }
}

// : exponential running average, weight 1/n, like a scope's average
// mode. The accumulator restarts when the sampling changes (count, xinc,
// xorig, timebase), so a knob turn shows at once.
void WaveView::averageFrame(WaveFrame &f)
{
    for (int c = 0; c < 2; ++c) {
        ChannelFrame &ch = f.ch[c];
        QVector<float> &acc = m_avgAcc[c];
        if (!ch.valid || ch.v.isEmpty() || ch.isPeak()) {
            acc.clear();
            continue;
        }
        double *key = m_avgKey[c];
        const auto &previous = m_frame.ch[c];
        const bool same = m_have && m_frame.running && !m_frame.roll
                          && previous.vdiv == ch.vdiv && previous.offs == ch.offs
                          && previous.yinc == ch.yinc && previous.stride == ch.stride
                          && acc.size() == ch.v.size() && key[0] == ch.xinc
                          && std::abs(key[1] - ch.xorig) <= ch.xinc * 1.5 && key[2] == f.scal;
        if (!same) {
            acc = ch.v;
            key[0] = ch.xinc;
            key[1] = ch.xorig;
            key[2] = f.scal;
            continue;
        }
        const float k = 1.0f / float(m_avgN);
        float *a = acc.data();
        const float *v = ch.v.constData();
        for (int i = 0; i < acc.size(); ++i)
            a[i] += (v[i] - a[i]) * k;
        ch.v = acc;
    }
}

// : XY. CH1 drives X, CH2 drives Y, both in their own screen
// divisions ((v + offs) / vdiv), 8 divisions square in the grid center.
void WaveView::drawXY(QPainter &p, const Grid &g)
{
    const ChannelFrame &x = m_frame.ch[0], &y = m_frame.ch[1];
    if (!x.valid || !y.valid || x.v.isEmpty() || y.v.isEmpty() || x.vdiv <= 0.0
        || y.vdiv <= 0.0) {
        p.setPen(theme::color(0x94, 0xa3, 0xb8));
        p.drawText(QRect(g.x, g.y, g.w, g.h), Qt::AlignCenter, tr("Schakel CH1 en CH2 in voor XY-weergave"));
        return;
    }
    const double div = g.h / 8.0;
    const double cx = g.x + g.w / 2.0, cy = g.y + g.h / 2.0;
    const int n = qMin(x.v.size(), y.v.size());
    // A stopped deep record holds 64K points, and an antialiased stroke over
    // that many segments stalls the view. XY has no monotone x to bucket on,
    // so stride-decimate to a few points per screen pixel: the shape of a
    // Lissajous survives that, and a dense blob stays a blob.
    const int maxPoints = qMax(1000, 4 * (g.w + g.h));
    const int stride = qMax(1, (n + maxPoints - 1) / maxPoints);
    const float *xs = x.v.constData(), *ys = y.v.constData();
    QPainterPath path;
    for (int i = 0; i < n; i += stride) {
        const double px = cx + (xs[i] + x.offs) / x.vdiv * div;
        const double py = cy - (ys[i] + y.offs) / y.vdiv * div;
        if (i == 0)
            path.moveTo(px, py);
        else
            path.lineTo(px, py);
    }
    p.setClipRect(QRect(g.x, g.y, g.w, g.h));
    QColor c = theme::color(0x4a, 0xde, 0x80, qRound(255 * traceOpacity(0)));
    if (m_traceGlow) {
        QColor halo = c;
        halo.setAlphaF(c.alphaF() * 0.18);
        p.strokePath(path, QPen(halo, 4.5, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
    }
    p.setPen(QPen(c, 1.2));
    p.setBrush(Qt::NoBrush);
    p.drawPath(path);
    p.setClipping(false);
}

void WaveView::setFrame(const WaveFrame &f)
{
    if (f.running)
        m_decode.reset();
    // Stopped with the deep record: stopped frames still in flight carry a
    // window slice only, the deep record is better.
    if (m_deep && !f.running && !m_followAutoScale)
        return;
    if (m_have && (m_frame.running != f.running || m_frame.roll != f.roll))
        acquisitionChanged();
    if (f.running && (m_deep || (m_have && !m_frame.running)))
        m_runShift = 0.0; // RUN starts on the device screen (pump does the same)
    if (f.running)
        m_deep = false;
    // Hold the last good frame while the pump settles a wheel step (a
    // short wait beats a blank or half trace). Guard: after
    // 2 s of unsettled frames take them anyway.
    if (!f.settled && m_have) {
        if (!m_holdClock.isValid())
            m_holdClock.start();
        if (m_holdClock.elapsed() < 2000)
            return;
    }
    m_holdClock.invalidate();
    const auto drawable = [](const ChannelFrame &ch) {
        return ch.valid && !ch.v.isEmpty() && ch.xinc > 0.0 && ch.yinc > 0.0;
    };
    // Bridge a brief missing capture at the same settings. Fresh data always
    // wins, and the separate measurement bar still receives every capture.
    if (m_useStableTrigger && !m_xy && f.running && !f.roll && f.settled && m_have
        && m_frame.running && !m_frame.roll && f.scal == m_frame.scal && f.pos == m_frame.pos
        && (drawable(m_frame.ch[0]) || drawable(m_frame.ch[1]))
        && !drawable(f.ch[0]) && !drawable(f.ch[1])) {
        if (!m_gapClock.isValid())
            m_gapClock.start();
        if (m_gapClock.elapsed() < kTraceGapMs) {
            m_pendingGap = f;
            return;
        }
    }
    const bool resetWindow = m_followAutoScale && f.settled && (drawable(f.ch[0]) || drawable(f.ch[1]));
    if (m_followAutoScale && !resetWindow)
        return; // Keep the last trace until the new window actually contains samples.
    if (resetWindow) {
        m_deep = false;
        m_followAutoScale = false;
    }
    m_gapClock.invalidate();
    WaveFrame use = f; // : PC-side running average of running frames
    if (m_avgN > 1 && f.running && !f.roll)
        averageFrame(use);
    if (f.roll && f.running && f.snapMs > 0) {
        // Smooth roll: the display delay must cover the time from one
        // SNAP until the next frame arrives, or the right edge runs dry.
        const qint64 now = QDateTime::currentMSecsSinceEpoch();
        if (m_rollPrevSnap > 0) {
            const double need = double(now - m_rollPrevSnap) + 10.0;
            m_rollTarget = need > m_rollTarget ? need
                                               : m_rollTarget + 0.05 * (need - m_rollTarget);
            m_rollTarget = qBound(30.0, m_rollTarget, 380.0);
        } else {
            m_rollD = m_rollTarget;
        }
        m_rollPrevSnap = f.snapMs;
        histFeed(f);
    } else {
        m_rollPrevSnap = 0;
        m_rollShift = 0.0;
        m_hist = RollHist{};
    }
    stabilizeFrame(use);
    m_frame = use;
    evaluateMask();
    if (resetWindow) {
        m_have = true;
        applyDeviceWindow();
    } else if (!m_have) {
        m_have = true;
        if (f.running)
            applyDeviceWindow();
        else
            viewToRecord();
    } else if (f.running && !m_devLock) {
        applyDeviceWindow();
    }
    initializeCursors();
    m_newFrame = true; // the render tick draws it
}

WaveView::Grid WaveView::grid() const
{
    return {kLeft, kTop, width() - kLeft - kRight, height() - kTop - kBottom};
}

int WaveView::firstChannel() const
{
    for (int i = 0; i < 2; ++i)
        if (m_frame.ch[i].valid && m_frame.ch[i].count > 0)
            return i;
    return -1;
}

double WaveView::dataSpan() const
{
    const int c = firstChannel();
    if (c < 0)
        return 0.0;
    const int n = m_frame.ch[c].v.size();
    return n > 1 ? double(n - 1) * m_frame.ch[c].xinc : m_frame.ch[c].xinc;
}

double WaveView::dataStart() const
{
    const int c = firstChannel();
    if (c < 0)
        return 0.0;
    return m_frame.ch[c].xorig;
}

void WaveView::applyDeviceWindow()
{
    // The device screen window: 10*scal wide, trigger at POS% (screen
    // center time == TIM:OFFS, measured on the meter).
    if (m_frame.scal > 0.0) {
        m_span = 10.0 * m_frame.scal;
        m_center = devCenter() + m_runShift;
        clampView();
    }
}

double WaveView::devCenter() const
{
    return (0.5 - m_frame.pos / 100.0) * m_span;
}

void WaveView::emitShift(bool final)
{
    if (final || !m_emitClock.isValid() || m_emitClock.elapsed() >= 80) {
        emit viewShiftRequested(m_runShift);
        m_emitClock.restart();
    }
    // A skipped move is covered by the next one or by the final emit on
    // release.
}

void WaveView::viewToRecord()
{
    // Test pass 3 bug (5): an app started while the meter is stopped fitted
    // the whole 64K record into the plot (and drew it at 4-5 f/s). Show the
    // meter's own screen window instead, as a Space-stop from a running app
    // does. The whole record stays reachable by zooming out.
    if (m_frame.scal > 0.0) {
        m_runShift = 0.0;
        applyDeviceWindow();
        return;
    }
    if (m_frame.recT1 > m_frame.recT0) {
        m_span = m_frame.recT1 - m_frame.recT0;
        m_center = (m_frame.recT0 + m_frame.recT1) / 2.0;
    } else {
        m_span = dataSpan();
        m_center = dataStart() + m_span / 2.0;
    }
    clampView();
}

void WaveView::clampView()
{
    if (m_span <= 0.0)
        return;
    if (m_have && !m_frame.running && m_frame.recT1 > m_frame.recT0) {
        // Stopped: free view inside the stored record.
        const double t0 = m_frame.recT0, t1 = m_frame.recT1;
        if (m_span > t1 - t0)
            m_span = t1 - t0;
        const double lo = t0 + m_span / 2.0, hi = t1 - m_span / 2.0;
        m_center = lo > hi ? (t0 + t1) / 2.0 : qBound(lo, m_center, hi);
    } else if (m_have && m_frame.running && m_frame.recT1 > m_frame.recT0) {
        // Running: the view may sit anywhere inside the record (pan).
        const double t0 = m_frame.recT0, t1 = m_frame.recT1;
        const double lo = t0 + m_span / 2.0, hi = t1 - m_span / 2.0;
        m_center = lo > hi ? (t0 + t1) / 2.0 : qBound(lo, m_center, hi);
    } else {
        // Running, record not known yet: the window contains the trigger.
        m_center = qBound(-m_span / 2.0, m_center, m_span / 2.0);
    }
}

QList<double> WaveView::spanLadder() const
{
    // Absolute 1-2-5 spans matching TIM:SCAL's 10 ns .. 20 s range, that is
    // 100 ns .. 200 s. the loop ran on to 500 s (50 s/div).
    QList<double> out;
    for (int e = -7; e <= 2; ++e) {
        const double base = std::pow(10.0, e);
        out << base << 2.0 * base;
        if (e < 2)
            out << 5.0 * base;
    }
    return out;
}

bool WaveView::ensurePhosphor()
{
    const qreal dpr = devicePixelRatioF();
    if (width() <= 0 || height() <= 0)
        return false;
    const QSize phys(qRound(width() * dpr), qRound(height() * dpr));
    if (m_live.size() != phys || !qFuzzyCompare(double(m_phosDpr), double(dpr))) {
        m_phosphor = {};
        m_live = QPixmap(phys);
        m_live.setDevicePixelRatio(dpr);
        m_live.fill(Qt::transparent);
        m_phosDpr = dpr;
    }
    // A second full-resolution surface is only needed for persistence.
    if (m_persist && m_phosphor.isNull()) {
        m_phosphor = QPixmap(phys);
        m_phosphor.setDevicePixelRatio(dpr);
        m_phosphor.fill(Qt::transparent);
    }
    return true;
}

bool WaveView::phosKeyMatches() const
{
    if (m_span != m_phSpan || m_center != m_phCenter || m_renderSinc != m_phSinc)
        return false;
    if ((m_useStableTrigger ? m_frame.viewTriggerShift : 0.0) != m_phTriggerShift)
        return false;
    for (int c = 0; c < 2; ++c) {
        const ChannelFrame &cf = m_frame.ch[c];
        const bool v = cf.valid && !cf.v.isEmpty() && cf.xinc > 0.0 && cf.yinc > 0.0;
        if (v != m_phValid[c])
            return false;
        if (v && (chanVdiv(c) != m_phVdiv[c] || chanOffs(c) != m_phOffs[c]))
            return false;
        // Keyed on the meter's time base (xorig - tshift): the per-frame
        // sub-sample trigger shift must not clear the ghosts.
        if (v && (cf.xinc != m_phXinc[c] || cf.xorig - cf.tshift != m_phXorig[c]
                  || cf.yinc != m_phYinc[c] || cf.stride != m_phStride[c]))
            return false;
    }
    return true;
}

void WaveView::phosKeySave()
{
    m_phSpan = m_span;
    m_phCenter = m_center;
    m_phSinc = m_renderSinc;
    m_phTriggerShift = m_useStableTrigger ? m_frame.viewTriggerShift : 0.0;
    for (int c = 0; c < 2; ++c) {
        const ChannelFrame &cf = m_frame.ch[c];
        const bool v = cf.valid && !cf.v.isEmpty() && cf.xinc > 0.0 && cf.yinc > 0.0;
        m_phValid[c] = v;
        m_phXinc[c] = cf.xinc;
        m_phXorig[c] = cf.xorig - cf.tshift;
        m_phYinc[c] = cf.yinc;
        m_phStride[c] = cf.stride;
        m_phVdiv[c] = chanVdiv(c);
        m_phOffs[c] = chanOffs(c);
    }
}

double WaveView::chanVdiv(int c) const
{
    const ChannelFrame &cf = m_frame.ch[c];
    return cf.vdiv > 0.0 ? cf.vdiv : cf.yinc * kCodesPerDiv;
}

double WaveView::chanOffs(int c) const
{
    if (m_tagDrag == c || m_tagHeld[c])
        return m_tagOffs[c];
    return m_frame.ch[c].offs;
}

bool WaveView::channelMap(int c, double &vdiv, double &offs) const
{
    if (!m_have || c < 0 || c > 1 || !m_frame.ch[c].valid)
        return false;
    vdiv = chanVdiv(c);
    offs = chanOffs(c);
    return vdiv > 0.0;
}

double WaveView::channelZeroY(int c, const Grid &g) const
{
    const double vdiv = chanVdiv(c);
    const double cy = g.y + g.h / 2.0;
    return vdiv > 0.0 ? cy - (chanOffs(c) / vdiv) * (g.h / 8.0) : cy;
}

double WaveView::tagY(int c, const Grid &g) const
{
    return qBound(double(g.y), channelZeroY(c, g), double(g.y + g.h));
}

int WaveView::tagAt(const QPoint &pos) const
{
    const Grid g = grid();
    if (pos.x() < 0 || pos.x() > g.x + 2)
        return -1;
    // Coincident ground tags sit side by side so both remain draggable.
    if (m_frame.ch[0].valid && m_frame.ch[1].valid
        && std::abs(tagY(0, g) - tagY(1, g)) < 15.0 && pos.x() <= g.x - kTagWidth
        && std::abs(pos.y() - tagY(0, g)) <= 10.0)
        return 0;
    for (int c = 1; c >= 0; --c) {
        if (m_frame.ch[c].valid && std::abs(pos.y() - tagY(c, g)) <= 10.0)
            return c;
    }
    return -1;
}

void WaveView::setTrigger(int source, double level, bool known)
{
    m_trigSrc = qBound(1, source, 2);
    m_trigLevel = level;
    m_trigKnown = known && std::isfinite(level);
    update();
}

double WaveView::trigLevel() const
{
    return m_trigDrag || m_trigHeld ? m_trigPrev : m_trigLevel;
}

bool WaveView::trigY(const Grid &g, double &y) const
{
    const int c = m_trigSrc - 1;
    const double vdiv = chanVdiv(c);
    if (!m_trigKnown || !m_frame.ch[c].valid || vdiv <= 0.0)
        return false;
    // Screen divisions of a voltage = (v + offs) / vdiv (ChannelFrame).
    y = g.y + g.h / 2.0 - ((trigLevel() + chanOffs(c)) / vdiv) * (g.h / 8.0);
    return true;
}

bool WaveView::trigTagAt(const QPoint &pos) const
{
    const Grid g = grid();
    double y = 0.0;
    if (pos.x() < g.x + g.w - 2 || pos.x() > width() || !trigY(g, y))
        return false;
    const double ty = qBound(double(g.y), y, double(g.y + g.h));
    return pos.y() >= ty - 10.0 && pos.y() <= ty + 20.0;
}

void WaveView::onRenderTick()
{
    if (m_gapClock.isValid() && m_gapClock.elapsed() >= kTraceGapMs)
        setFrame(m_pendingGap);
    bool repaint = false; // Repaint only when something changed
    if (m_devLock && m_devLockSince.elapsed() > 1500) {
        m_devLock = false;
        if (m_have && m_frame.running && m_frame.settled) {
            applyDeviceWindow();
            repaint = m_liveDirty = true;
        }
    }
    if (m_trigHeld && (m_trigLock.elapsed() > 1500
                       || std::abs(m_trigLevel - m_trigPrev)
                              < chanVdiv(m_trigSrc - 1) / 40.0)) {
        m_trigHeld = false; // the meter's level caught up (or gave up)
        repaint = true;
    }
    for (int c = 0; c < 2; ++c) {
        // Ground tag preview ends once a frame shows the dragged offset.
        if (!m_tagHeld[c])
            continue;
        const double vdiv = chanVdiv(c);
        if (m_tagLock[c].elapsed() > 1500
            || (vdiv > 0.0 && std::abs(m_frame.ch[c].offs - m_tagOffs[c]) < vdiv / 40.0)) {
            m_tagHeld[c] = false;
            m_liveDirty = true;
        }
    }

    // Decay first (a fresh trace keeps its full brightness for one tick).
    if (m_have && m_persist && m_infinite) {
        m_decayClock.restart(); // : infinite persistence, no decay
    } else if (m_have && m_persist && m_lastFresh.isValid() && !m_phosphor.isNull()) {
        const qint64 dt = m_decayClock.restart();
        if (dt > 1000 || m_lastFresh.elapsed() > 600) {
            m_phosphor.fill(Qt::transparent);
            m_lastFresh.invalidate();
            repaint = true;
        } else if (dt > 0) {
            const double retain = std::pow(kRetainPerTick, double(dt) / kTickMs);
            const int alpha = qRound(255.0 * (1.0 - retain));
            if (alpha > 0) {
                QPainter pp(&m_phosphor);
                pp.setCompositionMode(QPainter::CompositionMode_DestinationOut);
                pp.fillRect(rect(), QColor(0, 0, 0, alpha));
            }
        }
    } else {
        m_decayClock.restart(); // keep the clock fresh while not decaying
    }

    if (rollActive()) {
        // Slew the delay (a step would jerk the trace), faster up than down.
        const double d = m_rollTarget - m_rollD;
        m_rollD += qBound(-0.5, d, 2.0);
        const qint64 now = QDateTime::currentMSecsSinceEpoch();
        m_rollShift = (double(now - m_frame.snapMs) - m_rollD) / 1000.0;
        m_liveDirty = true; // redraw every tick at the new shift
    }
    if (m_newFrame || m_liveDirty) {
        const bool fresh = m_newFrame;
        m_newFrame = false;
        m_liveDirty = false;
        renderLive(fresh);
        if (fresh)
            m_lastFresh.restart();
        repaint = true;
    }
    // Keep painting until the remaining phosphor is imperceptible.
    // A slow keepalive repaint
    // covers any overlay change that did not ask for a repaint itself.
    if (m_persist && m_lastFresh.isValid() && m_lastFresh.elapsed() < 600)
        repaint = true;
    if (!m_lastUpdate.isValid() || m_lastUpdate.elapsed() >= 250)
        repaint = true;
    if (repaint) {
        m_lastUpdate.restart();
        update();
    }
}

void WaveView::renderLive(bool fresh)
{
    if (!ensurePhosphor())
        return;
    // The live layer still shows the previous frame drawn with the saved
    // mapping. On a fresh frame with the same mapping it becomes a ghost.
    const bool same = phosKeyMatches();
    if (m_persist && (!same || rollActive())) {
        // Mapping changes invalidate the ghosts. In roll they would lag behind the trace.
        m_phosphor.fill(Qt::transparent);
    } else if (m_persist && fresh) {
        QPainter pp(&m_phosphor);
        pp.drawPixmap(0, 0, m_live);
    }
    phosKeySave();
    m_live.fill(Qt::transparent);
    if (firstChannel() < 0)
        return; // channels off: nothing live, ghosts already cleared above
    QElapsedTimer drawClock;
    drawClock.start();
    QPainter lp(&m_live);
    lp.setRenderHint(QPainter::Antialiasing, true);
    if (m_xy)
        drawXY(lp, grid());
    else
        drawTraces(lp, grid());
    lp.end();
    m_lastDrawMs = drawClock.nsecsElapsed() / 1e6;
}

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
        // A copy (the sample vector is shared, not copied) so the roll
        // shift can move xorig for this draw only.
        ChannelFrame cf = m_stableClock.isValid() ? m_stable[c] : m_frame.ch[c];
        if (!cf.valid || cf.v.isEmpty() || cf.xinc <= 0.0 || cf.yinc <= 0.0)
            continue;
        p.setOpacity(traceOpacity(c));
        cf.xorig -= rollShift;
        if (m_useStableTrigger && !m_stableClock.isValid())
            cf.xorig += m_frame.viewTriggerShift;
        const double vdiv = chanVdiv(c);
        const double off = chanOffs(c); // screen divs = (v + off) / vdiv
        const int n = cf.v.size();
        const double pxPerSample = (cf.xinc / m_span) * g.w;
        const int i0 = qMax(0, int(std::ceil((t0 - cf.xorig) / cf.xinc)));
        const int i1 = qMin(n - 1, int(std::floor((t1 - cf.xorig) / cf.xinc)));
        // The line path takes one sample past each screen edge, so the
        // segment into the edge is drawn (clipped), and a zoom between two
        // samples still shows the line. j0..j1 is that wider range.
        const int j0 = qMax(0, int(std::floor((t0 - cf.xorig) / cf.xinc)));
        const int j1 = qMin(n - 1, int(std::ceil((t1 - cf.xorig) / cf.xinc)));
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
            const double u0 = (t0 - cf.xorig) / cf.xinc;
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
                    const double x = g.x + g.w * (cf.xorig + double(i) * cf.xinc - t0)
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
                    const double xa = g.w * (cf.xorig + double(i) * cf.xinc - t0) / m_span;
                    const double xb = g.w * (cf.xorig + double(i + 1) * cf.xinc - t0) / m_span;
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
            const double u0 = (t0 - cf.xorig) / cf.xinc;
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
                const double x = g.x + g.w * (cf.xorig + double(i) * cf.xinc - t0)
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
                const double t = cf.xorig + double(i) * cf.xinc;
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
                const double t = cf.xorig + double(i) * cf.xinc;
                const double x = g.x + g.w * (t - t0) / m_span;
                const double y = cy - ((cf.v[i] + off) / vdiv) * (g.h / 8.0);
                p.drawEllipse(QPointF(x, y), 1.6, 1.6);
            }
        }
    }
    p.restore();
}

QRectF WaveView::timeRect() const
{
    if (!m_have || m_xy)
        return {};
    const Grid g = grid();
    return QRectF(g.x, g.y, g.w, g.h);
}

double WaveView::timeToX(double seconds) const
{
    const Grid g = grid();
    const double shift = m_useStableTrigger ? m_frame.viewTriggerShift : 0.0;
    return m_span > 0.0 ? g.x + g.w * ((seconds + shift - m_center) / m_span + 0.5) : g.x;
}

bool WaveView::event(QEvent *event)
{
    if (event->type() != QEvent::ToolTip)
        return QWidget::event(event);

    const auto *help = static_cast<QHelpEvent *>(event);
    for (const auto &tip : std::as_const(m_scopeReadoutTips)) {
        if (tip.first.contains(help->pos())) {
            QToolTip::showText(help->globalPos(), language::measurementMarkHelp(tip.second), this, tip.first);
            return true;
        }
    }
    const int hit = readoutAt(help->pos());
    if (hit >= 0) {
        QToolTip::showText(help->globalPos(), tr("Klik om de meting te kiezen. Sleep naar een hoek om het kanaalblok te verplaatsen."),
                           this, m_readoutHits[hit].rect);
        return true;
    }
    QToolTip::hideText();
    event->ignore();
    return true;
}

void WaveView::setSimulated(bool on)
{
    if (m_simulated == on)
        return;
    m_simulated = on;
    update();
}

void WaveView::showAdjustment(const QString &text)
{
    if (text.isEmpty())
        return;
    m_adjustText = text;
    m_adjustClock.restart();
    update();
}

// A small centred box with the value the user just changed. It never
// enters the phosphor layers, so it does not smear with the trace.
void WaveView::drawAdjustment(QPainter &p, const Grid &g)
{
    if (m_adjustText.isEmpty() || !m_adjustClock.isValid() || m_adjustClock.elapsed() > 1400)
        return;
    QFont font = theme::monoFont();
    font.setPixelSize(13);
    p.setFont(font);
    const QFontMetrics metrics(font);
    const int width = metrics.horizontalAdvance(m_adjustText) + 22;
    const int height = metrics.height() + 10;
    const QRectF box(g.x + (g.w - width) / 2.0, g.y + 8, width, height);
    p.setRenderHint(QPainter::Antialiasing, true);
    p.setPen(QPen(theme::color("#487da2"), 1.0));
    QColor background = theme::color("#0d1726");
    background.setAlpha(232);
    p.setBrush(background);
    p.drawRoundedRect(box, 5, 5);
    p.setPen(theme::color("#eef8ff"));
    p.drawText(box, Qt::AlignCenter, m_adjustText);
}

void WaveView::drawSimulationTag(QPainter &p, const Grid &g)
{
    if (!m_simulated || g.w < 150 || g.h < 60)
        return;
    QFont font(theme::monoFamily());
    font.setPixelSize(11);
    font.setBold(true);
    p.save();
    p.setFont(font);
    const QFontMetrics metrics(font);
    const QString text = tr("SIMULATIE");
    const int textWidth = metrics.horizontalAdvance(text);
    const bool occupied = (m_corner[0] == 3 && m_scopeReadoutMask[0])
                       || (m_corner[1] == 3 && m_scopeReadoutMask[1]);
    const int x = occupied ? g.x + (g.w - textWidth) / 2 : g.x + g.w - textWidth - 10;
    const int baseline = g.y + g.h - 9;
    const QColor accent = theme::color("#f59e0b");
    p.setPen(Qt::NoPen);
    p.setBrush(accent);
    p.drawRect(QRect(x - 13, baseline - metrics.ascent() + 3, 6, 6));
    p.setPen(accent);
    p.drawText(x, baseline, text);
    p.restore();
}

void WaveView::paintEvent(QPaintEvent *event)
{
    Q_UNUSED(event);
    m_scopeReadoutTips.clear();
    m_readoutHits.clear();
    m_emptyVirtualButton = QRectF();
    QElapsedTimer paintClock;
    paintClock.start();
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing, true);
    p.fillRect(rect(), scopeGlass(height()));
    // Inset glass under the bezel. Draw only the perimeter, before traces
    // and labels, without changing the calibrated plot or hit coordinates.
    const bool lightGlass = theme::color(theme::kScopePlotBackground).lightness() > 128;
    const auto shadow = [&p, lightGlass](QRect strip, QPointF start, QPointF end, int opacity) {
        if (lightGlass)
            opacity = opacity * 2 / 3;
        QLinearGradient fade(start, end);
        fade.setColorAt(0, QColor(0, 0, 0, opacity));
        fade.setColorAt(0.4, QColor(0, 0, 0, opacity / 3));
        fade.setColorAt(1, Qt::transparent);
        p.fillRect(strip, fade);
    };
    const int w = width(), h = height();
    shadow({0, 0, w, 12}, {0, 0}, {0, 12}, 158);
    shadow({0, 0, 9, h}, {0, 0}, {9, 0}, 120);
    shadow({w - 8, 0, 8, h}, {qreal(w), 0}, {w - 8.0, 0}, 96);
    shadow({0, h - 6, w, 6}, {0, qreal(h)}, {0, h - 6.0}, 76);
    p.fillRect(0, 0, w, 1, QColor(0, 0, 0, lightGlass ? 80 : 155));
    if (!lightGlass) {
        p.fillRect(1, 1, w - 2, 1, QColor(206, 232, 255, 40));
        p.fillRect(1, 2, 1, h - 3, QColor(206, 232, 255, 25));
    }
    p.fillRect(1, h - 1, w - 2, 1, QColor(206, 232, 255, 70));
    p.fillRect(w - 1, 1, 1, h - 2, QColor(206, 232, 255, 38));

    const Grid g = grid();
    const int cx = g.x + g.w / 2;
    const int axisChannel = m_have ? firstChannel() : -1;
    const double voltsPerDivision = axisChannel >= 0 ? chanVdiv(axisChannel) : 0.0;
    const bool voltageAxis = !m_xy && voltsPerDivision > 0.0;
    const double zeroY = voltageAxis ? channelZeroY(axisChannel, g) : g.y + g.h / 2.0;
    const bool zeroVisible = zeroY >= g.y && zeroY <= g.y + g.h;

    const QPen divisions(theme::color(0x33, 0x46, 0x51, 125 * m_gridBrightness / 100), 0.8);
    const QPen centerAxes(theme::color(0x3b, 0x50, 0x6e, 235 * m_gridBrightness / 100), 1.0);
    p.save();
    p.setClipRect(QRect(g.x, g.y, g.w + 1, g.h + 1), Qt::IntersectClip);
    p.setPen(QPen(theme::color(0x72, 0xdc, 0xff, 29 * m_gridBrightness / 100), 3.5));
    p.drawLine(QPointF(cx, g.y), QPointF(cx, g.y + g.h));
    if (zeroVisible) {
        QColor glow = voltageAxis ? theme::channel(axisChannel) : centerAxes.color();
        glow.setAlpha(21 * m_gridBrightness / 100);
        p.setPen(QPen(glow, 3.5));
        p.drawLine(QPointF(g.x, zeroY), QPointF(g.x + g.w, zeroY));
    }
    p.restore();
    for (int i = 0; i <= 10; ++i) {
        const double x = g.x + g.w * i / 10.0;
        p.setPen(i == 5 ? centerAxes : divisions);
        p.drawLine(QPointF(x, g.y), QPointF(x, g.y + g.h));
    }
    for (int j = 0; j <= 8; ++j) {
        const double y = g.y + g.h * j / 8.0;
        p.setPen(divisions);
        p.drawLine(QPointF(g.x, y), QPointF(g.x + g.w, y));
    }
    if (zeroVisible) {
        QPen zeroPen = centerAxes;
        if (voltageAxis) {
            QColor zeroColor = theme::channel(axisChannel);
            zeroColor.setAlpha(145 * m_gridBrightness / 100);
            zeroPen.setColor(zeroColor);
        }
        p.setPen(zeroPen);
        p.drawLine(QPointF(g.x, zeroY), QPointF(g.x + g.w, zeroY));
    }
    constexpr int tickHalfLength = 5;
    const QPen smallTicks(theme::color(0x3b, 0x50, 0x6e, 125 * m_gridBrightness / 100), 1.0);
    p.setPen(smallTicks);
    if (zeroVisible) {
        for (int i = 0; i <= 50; ++i) {
            if (i % 5 == 0)
                continue;
            const double x = g.x + g.w * i / 50.0;
            p.drawLine(QPointF(x, qMax(double(g.y), zeroY - tickHalfLength)),
                       QPointF(x, qMin(double(g.y + g.h), zeroY + tickHalfLength)));
        }
    }
    for (int j = 0; j <= 40; ++j) {
        if (j % 5 == 0)
            continue;
        const double y = g.y + g.h * j / 40.0;
        p.drawLine(QPointF(cx - tickHalfLength, y), QPointF(cx + tickHalfLength, y));
    }

    const bool paired = m_have && m_frame.ch[0].valid && m_frame.ch[1].valid
                        && std::abs(tagY(0, g) - tagY(1, g)) < 15.0;
    const int tagSpace = (paired ? 2 : 1) * kTagWidth + 5;
    const QRect zeroLabel(2, qRound(zeroY) - 8, g.x - tagSpace - 2, 16);
    const QString zeroText = QStringLiteral("0 V");
    constexpr auto labelAlignment = Qt::AlignVCenter | Qt::AlignRight;
    if (axisChannel < 0) {
        QFont axisFont(theme::monoFamily());
        axisFont.setPixelSize(11);
        p.setFont(axisFont);
        p.setPen(theme::color("#94a3b8"));
        p.drawText(zeroLabel, labelAlignment, zeroText);
        p.setPen(theme::color(0x64, 0x74, 0x8b));
        QFont f = p.font();
        f.setPixelSize(14);
        p.setFont(f);
        p.drawText(QRect(g.x, qRound(zeroY) + 10, g.w, 24), Qt::AlignCenter,
                   tr("Wachten op opnamen..."));
        if (!m_simulated && g.h >= 130) {
            QFont hintFont(theme::monoFamily());
            hintFont.setPixelSize(11);
            p.setFont(hintFont);
            p.setPen(theme::color(0x94, 0xa3, 0xb8));
            const QRect hint(g.x, qRound(zeroY) + 38, g.w, 18);
            p.drawText(hint, Qt::AlignCenter, tr("Geen signaal? Start de virtuele meter."));
            if (g.h >= 190 && g.w >= 260) {
                QFont buttonFont(theme::monoFamily());
                buttonFont.setPixelSize(12);
                buttonFont.setBold(true);
                const QFontMetrics fm(buttonFont);
                const QString label = tr("Virtuele meter starten");
                const int buttonWidth = fm.horizontalAdvance(label) + 34;
                const QRectF button(g.x + (g.w - buttonWidth) / 2.0,
                                    hint.bottom() + 8, buttonWidth, 30);
                p.setPen(Qt::NoPen);
                p.setBrush(theme::color(m_emptyHover ? "#fbbf24" : "#f59e0b"));
                p.drawRoundedRect(button, 15, 15);
                p.setFont(buttonFont);
                p.setPen(theme::color("#0b1120"));
                p.drawText(button, Qt::AlignCenter, label);
                m_emptyVirtualButton = button;
            }
        }
        drawSimulationTag(p, g);
        m_lastPaintMs = double(paintClock.elapsed());
        return;
    }

    const double t0 = m_center - m_span / 2.0;

    // Traces come from the persistence layer (see class comment): crisp
    // antialiased curves with a 60-fps-wall-clock intensity ghost.
    // Everything else on screen is a non-accumulating overlay.
    if (m_persist && !m_phosphor.isNull()) {
        p.save();
        p.setOpacity(m_afterglow / 100.0);
        p.drawPixmap(0, 0, m_phosphor);
        p.restore();
    }
    if (!m_live.isNull())
        p.drawPixmap(0, 0, m_live);
    if (!m_xy && (m_mathMode || m_referenceChannel >= 0))
        drawComparison(p, g);

    QFont tagFont(theme::monoFamily());
    tagFont.setPixelSize(10);
    tagFont.setBold(true);

    if (voltageAxis) {
        QFont axisFont(theme::monoFamily());
        axisFont.setPixelSize(11);
        p.setFont(axisFont);
        p.setPen(theme::channel(axisChannel, axisChannel == 0 ? "#e6bc42" : "#56cceb"));
        for (int division = 0; division <= 8; ++division) {
            const int y = g.y + g.h * division / 8;
            if (zeroVisible && std::abs(y - zeroY) < 13.0)
                continue;
            const double volts = (4 - division) * voltsPerDivision - chanOffs(axisChannel);
            const bool nearTag = m_frame.ch[1].valid && std::abs(tagY(1, g) - y) < 15.0;
            const int right = g.x - (nearTag ? tagSpace : 8);
            p.drawText(QRect(1, y - 8, right - 1, 16), labelAlignment, fmt::volts(volts));
        }
        if (zeroVisible)
            p.drawText(zeroLabel, labelAlignment, zeroText);
    }

    // Ground tags at each channel's 0 V (CHAN:OFFS), on the LEFT edge.
    for (int c = 0; c < 2; ++c) {
        if (!m_frame.ch[c].valid)
            continue;
        const double ty = tagY(c, g);
        const int tip = g.x - (paired && c == 0 ? kTagWidth + 1 : 0);
        p.setFont(tagFont);
        drawVoltageTag(p, tip, ty, theme::channel(c), QString::number(c + 1), true);
    }

    // Trigger level: faint dotted line across the grid
    // while on screen, plus orange arrow + "T" on the RIGHT edge with the
    // trigger voltage below it. Draggable: sets trigger level.
    double ly = 0.0;
    if (trigY(g, ly)) {
        if (ly >= g.y && ly <= g.y + g.h) {
            QPen lp(theme::color(0xfb, 0x92, 0x3c, 102), 1.0);
            lp.setDashPattern({2.0, 5.0});
            p.setPen(lp);
            p.drawLine(QPointF(g.x, ly + 0.5), QPointF(g.x + g.w, ly + 0.5));
        }
        const double ty = qBound(double(g.y), ly, double(g.y + g.h));
        const QColor tc = theme::color(0xfb, 0x92, 0x3c);
        p.setFont(tagFont);
        drawVoltageTag(p, g.x + g.w, ty, tc, QStringLiteral("T"), false);
        QFont vFont(theme::monoFamily());
        vFont.setPixelSize(10);
        p.setFont(vFont);
        p.setPen(tc);
        const double vy = ty + 22 <= height() ? ty + 8 : ty - 22;
        p.drawText(QRectF(g.x + g.w + 3, vy, kRight - 5, 14),
                   Qt::AlignVCenter | Qt::AlignLeft, fmt::volts(trigLevel()));
    }

    // Bottom-axis time scale (Item D): Roll = -10*div .. 0 at right (fixed
    // while the trace slides); Normal = trigger-relative t, following zoom
    // and pan. Reduce the number of labels when the plot is narrow.
    if (m_span > 0.0 && g.w > 0) {
        const double div = m_span / 10.0;
        const bool roll = rollActive();
        const TimeAxisLabels formatter(div);
        QFont axFont(theme::monoFamily());
        axFont.setPixelSize(11);
        p.setFont(axFont);
        const QFontMetrics fm(axFont);
        QString labels[11];
        int maxW = 0;
        for (int i = 0; i <= 10; ++i) {
            const double ti = roll ? -double(10 - i) * div : t0 + double(i) * div;
            labels[i] = formatter.format(ti);
            maxW = qMax(maxW, fm.horizontalAdvance(labels[i]));
        }
        int step = 10;
        for (const int candidate : {1, 2, 5}) {
            if (maxW + 10.0 <= g.w * candidate / 10.0) {
                step = candidate;
                break;
            }
        }
        for (int i = 0; i <= 10; i += step) {
            const double x = g.x + g.w * i / 10.0;
            p.setPen(smallTicks);
            p.drawLine(QPointF(x, g.y + g.h), QPointF(x, g.y + g.h + 3));
            const int tw = fm.horizontalAdvance(labels[i]);
            if (tw + 4 > width())
                continue;
            const double lx = qBound(2.0, x - tw / 2.0, double(width() - tw - 2));
            p.setPen(theme::color(0x94, 0xa3, 0xb8));
            p.drawText(QRectF(lx, g.y + g.h + 4, tw + 2, 14), Qt::AlignLeft | Qt::AlignVCenter,
                       labels[i]);
        }
    }

    // Trigger point (t=0): dotted line + top marker (hidden in roll mode).
    if (!rollActive()) {
        const double tf = (0.0 - t0) / m_span;
        if (tf >= -0.02 && tf <= 1.02) {
            const double tx = g.x + g.w * tf;
            QPen tp(theme::color(0xfb, 0x92, 0x3c, 102), 1.0);
            tp.setDashPattern({2.0, 5.0});
            p.setPen(tp);
            p.drawLine(QPointF(tx, g.y), QPointF(tx, g.y + g.h));
            QPolygonF tri;
            tri.append(QPointF(tx, g.y - 2));
            tri.append(QPointF(tx - 6, g.y - 11));
            tri.append(QPointF(tx + 6, g.y - 11));
            p.setPen(Qt::NoPen);
            p.setBrush(theme::color(0xfb, 0x92, 0x3c));
            p.drawPolygon(tri);
        }
    }

    drawLogicBadges(p, g);
    drawRippleMarkers(p, g);
    drawDecode(p, g);
    drawCursors(p, g);
    drawScopeReadouts(p, g);

    // Crosshair with its t / V readout.
    if (m_mouseIn && !m_dragging && m_curDrag < 0 && m_readoutPress < 0
        && readoutAt(m_mouse) < 0 && m_mouse.x() >= g.x
        && m_mouse.x() <= g.x + g.w && m_mouse.y() >= g.y && m_mouse.y() <= g.y + g.h) {
        QPen cp(theme::color(0x3b, 0x50, 0x6e), 1.0);
        cp.setDashPattern({2.0, 4.0});
        p.setPen(cp);
        p.drawLine(QPointF(m_mouse.x(), g.y), QPointF(m_mouse.x(), g.y + g.h));
        p.drawLine(QPointF(g.x, m_mouse.y()), QPointF(g.x + g.w, m_mouse.y()));
        drawReadout(p, g);
    }

    drawSimulationTag(p, g);
    drawAdjustment(p, g);

    // Paint-time + f/s readout, emitted every 2 s.
    m_lastPaintMs = double(paintClock.elapsed());
    ++m_paints;
    if (m_statClock.elapsed() >= 2000) {
        emit renderStats(m_paints * 1000.0 / double(m_statClock.elapsed()),
                         m_lastPaintMs, m_lastDrawMs);
        m_paints = 0;
        m_statClock.restart();
    }
}

void WaveView::drawComparison(QPainter &p, const Grid &g) const
{
    if (g.w <= 0 || g.h <= 0 || m_span <= 0.0)
        return;
    p.save();
    p.setClipRect(QRect(g.x, g.y, g.w, g.h));
    QFont font(theme::monoFamily());
    font.setPixelSize(11);
    p.setFont(font);
    const QFontMetrics metrics(font);

    if (m_maskOn && m_maskBand.valid() && m_referenceChannel >= 0) {
        const bool active = m_frame.ch[m_referenceChannel].valid;
        const double scale = active ? chanVdiv(m_referenceChannel) : m_reference.vdiv;
        const double offset = active ? chanOffs(m_referenceChannel) : m_reference.offs;
        if (scale > 0.0) {
            QPainterPath band;
            bool started = false;
            const auto point = [&](double time, double volts) {
                return QPointF(g.x + g.w / 2.0 + (time - m_center) * g.w / m_span,
                               g.y + g.h / 2.0 - (volts + offset) * g.h / (8 * scale));
            };
            for (int column = 0; column < m_maskBand.columns; ++column) {
                const double time = m_maskBand.t0
                    + (m_maskBand.t1 - m_maskBand.t0) * column / (m_maskBand.columns - 1);
                const QPointF p1 = point(time, m_maskBand.hi[column]);
                if (!started) {
                    band.moveTo(p1);
                    started = true;
                } else {
                    band.lineTo(p1);
                }
            }
            for (int column = m_maskBand.columns - 1; column >= 0 && started; --column) {
                const double time = m_maskBand.t0
                    + (m_maskBand.t1 - m_maskBand.t0) * column / (m_maskBand.columns - 1);
                band.lineTo(point(time, m_maskBand.lo[column]));
            }
            if (started) {
                band.closeSubpath();
                const QColor colour = (m_maskMismatch || m_maskFail < 0) ? theme::color("#f59e0b")
                    : m_maskFail > 0.02 ? theme::color("#ef4444") : theme::color("#22c55e");
                QColor fill = colour;
                fill.setAlpha(48);
                p.fillPath(band, fill);
                p.setPen(QPen(colour, 1.2));
                p.drawPath(band);
                const QString text = m_maskMismatch
                    ? tr("MASKER: instellingen verschillen")
                    : m_maskFail < 0 ? tr("MASKER: geen geldige samples")
                    : m_maskFail > 0.02
                        ? tr("MASKER FAIL %1%").arg(m_maskFail * 100.0, 0, 'f', 1)
                        : tr("MASKER PASS");
                p.setPen(colour);
                p.drawText(g.x + (g.w - metrics.horizontalAdvance(text)) / 2, g.y + 18, text);
            }
        }
    }

    int labelY = g.y + g.h - 10;
    const auto draw = [&](auto voltage, double scale, double offset, const QColor &pen, const QString &label) {
        if (scale <= 0.0)
            return;
        QPainterPath path;
        bool valid = false;
        for (int x = 0; x <= g.w; ++x) {
            const double time = m_center + (double(x) / g.w - 0.5) * m_span;
            const double v = voltage(time);
            if (!std::isfinite(v)) {
                valid = false;
                continue;
            }
            const double y = g.y + g.h / 2.0 - (v + offset) * g.h / (8 * scale);
            const QPointF point(g.x + x, y);
            if (valid)
                path.lineTo(point);
            else
                path.moveTo(point);
            valid = true;
        }
        p.setPen(QPen(pen, 1.6, Qt::DashLine));
        p.setBrush(Qt::NoBrush);
        p.drawPath(path);
        p.setPen(pen);
        p.drawText(g.x + 10, labelY, label);
        labelY -= 15;
    };
    double mathScale = 0.0, mathOffset = 0.0;
    if (mathMap(mathScale, mathOffset)) {
        QString label = (m_mathMode == 1 ? tr("MATH 1+2") : tr("MATH 1−2"))
                      + QStringLiteral("  ") + fmt::volts(mathScale) + tr("/div");
        // The auto-fit centers the trace, so name the voltage at the middle
        // of the grid; without it the overlay would read as 0 V.
        if (std::abs(mathOffset) >= mathScale * 0.02)
            label += QStringLiteral("  @ ") + fmt::volts(-mathOffset);
        draw([this](double time) { return mathValue(time).value_or(qQNaN()); },
             mathScale, mathOffset, theme::color("#a78bfa"), label);
    }
    if (m_referenceChannel >= 0) {
        const bool active = m_frame.ch[m_referenceChannel].valid;
        const double scale = active ? chanVdiv(m_referenceChannel) : m_reference.vdiv;
        const double offset = active ? chanOffs(m_referenceChannel) : m_reference.offs;
        draw([this](double time) { return referenceValue(time).value_or(qQNaN()); },
             scale, offset, theme::color("#34d399"), tr("REF CH%1").arg(m_referenceChannel + 1));
    }
    p.restore();
}

void WaveView::drawScopeReadouts(QPainter &p, const Grid &g)
{
    constexpr int inset = 10;
    const int available = g.w / 2 - 2 * inset;
    if (available <= 0 || !(m_scopeReadoutMask[0] | m_scopeReadoutMask[1]))
        return;
    QFont font(theme::monoFamily());
    font.setPixelSize(theme::kScopeReadoutPixels);
    const QFontMetrics metrics(font, p.device());
    const QFontMetricsF precise(font, p.device());
    const auto widthOf = [&](const QString &text) {
        return int(std::ceil(precise.horizontalAdvance(text)));
    };
    const int rowHeight = metrics.height() + 5;
    int tagWidth = widthOf(QStringLiteral("FC2"));
    for (int c = 0; c < 2; ++c)
        for (auto k : m_readoutKinds[c])
            if (m_scopeReadoutMask[c] & (1u << k))
                tagWidth = qMax(tagWidth, widthOf(tr(meas::tag(k))));
    constexpr int gap = 7;

    const int maximumValueWidth = available - tagWidth - gap;
    const QString noValue = QStringLiteral("--");
    if (maximumValueWidth < metrics.horizontalAdvance(noValue))
        return;

    const auto valueFor = [&](int channel, meas::Kind kind) -> const QString & {
        const QString &value = m_scopeReadouts[channel][kind];
        return value.isEmpty() ? noValue : value;
    };

    p.save();
    p.setClipRect(QRect(g.x, g.y, g.w, g.h));
    p.setFont(font);
    const QBrush textBackground = scopeGlass(height());
    const auto drawLabel = [&](const QString &text, int x, int baseline) {
        const QRect ink = metrics.tightBoundingRect(text).translated(x, baseline);
        p.fillRect(ink.adjusted(-2, -1, 2, 1), textBackground);
        p.drawText(x, baseline, text);
    };
    for (int c = 0; c < 2; ++c) {
        const auto &kinds = m_readoutKinds[c];
        const unsigned mask = m_scopeReadoutMask[c];
        if (!mask)
            continue;
        // A shared unit column keeps Hz, kHz, V and mV aligned. Measure
        // only enabled rows so a hidden frequency counter takes no space.
        int digitsWidth = 0, unitWidth = 0, rows = 0;
        for (const auto kind : kinds) {
            if (!(mask & (1u << kind)))
                continue;
            const QString &value = valueFor(c, kind);
            const int split = value.lastIndexOf(QLatin1Char(' '));
            ++rows;
            digitsWidth = qMax(digitsWidth, widthOf(value.left(split)));
            if (split >= 0)
                unitWidth = qMax(unitWidth, widthOf(value.mid(split + 1)));
        }
        // Keep the separator outside the text. Rounding fractional glyph
        // advances down can otherwise elide an intact unit at scaled DPI.
        const int unitGap = unitWidth ? widthOf(QStringLiteral("0")) + 2 : 0;
        const int budget = maximumValueWidth - unitGap - unitWidth;
        if (budget < widthOf(noValue))
            continue;
        digitsWidth = qMin(digitsWidth, budget);
        const int valueWidth = digitsWidth + unitGap + unitWidth;
        const int blockWidth = tagWidth + gap + valueWidth;
        const int corner = m_corner[c];
        const int x = corner & 1 ? g.x + g.w - inset - blockWidth : g.x + inset;
        const int y = corner & 2 ? g.y + g.h - inset - rows * rowHeight : g.y + inset;
        int baseline = y + (rowHeight - metrics.height()) / 2 + metrics.ascent();
        const int stripe = corner & 1 ? x + blockWidth + 4 : x - 7;
        p.fillRect(QRect(stripe, y + 3, 3, rows * rowHeight - 6), theme::channel(c));
        if (m_movingReadout && c == m_readoutPress) {
            const int target = cornerAt(m_mouse);
            const int tx = target & 1 ? g.x + g.w - inset - blockWidth : g.x + inset;
            const int ty = target & 2 ? g.y + g.h - inset - rows * rowHeight : g.y + inset;
            p.setPen(QPen(theme::channel(c), 1, Qt::DashLine));
            p.setBrush(Qt::NoBrush);
            p.drawRoundedRect(QRect(tx, ty, blockWidth, rows * rowHeight).adjusted(-4, -2, 4, 2), 4, 4);
        }
        p.setPen(theme::channel(c));
        for (const auto kind : kinds) {
            if (!(mask & (1u << kind)))
                continue;
            const QString tag = kind == meas::Fc ? QStringLiteral("FC%1").arg(c + 1)
                                                 : tr(meas::tag(kind));
            const QString &value = valueFor(c, kind);
            const int split = value.lastIndexOf(QLatin1Char(' '));
            QString digits = value.left(split);
            if (widthOf(digits) > digitsWidth)
                digits = metrics.elidedText(digits, Qt::ElideRight, digitsWidth);
            const int digitsEnd = x + tagWidth + gap + digitsWidth;
            drawLabel(tag, x, baseline);
            drawLabel(digits, digitsEnd - widthOf(digits), baseline);
            if (split >= 0)
                drawLabel(value.mid(split + 1), digitsEnd + unitGap, baseline);
            m_readoutHits.append(ReadoutHit{QRect(x, baseline - metrics.ascent() - 2, blockWidth, rowHeight), c, kind});
            const QChar prefix = value.at(0);
            if (prefix == QLatin1Char('>') || prefix == QLatin1Char('<') || prefix == QLatin1Char('?')) {
                const QRect row(x, baseline - metrics.ascent(), blockWidth, metrics.height());
                m_scopeReadoutTips.append({row.intersected(QRect(g.x, g.y, g.w, g.h)), prefix});
            }
            baseline += rowHeight;
        }
    }
    p.restore();
}

void WaveView::wheelEvent(QWheelEvent *event)
{
    const Grid g = grid();
    const double frac = g.w > 0 ? qBound(0.0, (event->position().x() - g.x) / g.w, 1.0)
                                : 0.5;
    wheelZoom(event, frac);
}

void WaveView::wheelZoom(QWheelEvent *event, double frac)
{
    event->accept();
    // A mouse notch is 120 angle units, one step. A Mac trackpad sends a
    // stream of small pixel deltas plus momentum events, and one step per
    // event zoomed far too fast. So: drop the
    // momentum tail, sum the travel, one step per threshold, and at most
    // one step per 150 ms (each running step is a TIM:SCAL round trip).
    if (event->phase() == Qt::ScrollMomentum)
        return;
    if (event->phase() == Qt::ScrollBegin)
        m_wheelAcc = 0.0;
    const bool pixels = !event->pixelDelta().isNull();
    double delta = pixels ? event->pixelDelta().y() : event->angleDelta().y();
    // macOS natural scrolling reports the content direction, so a swipe up
    // arrived as "wheel down" and zoomed out. Flip it
    // back to the finger direction: swipe up = wheel up = zoom in, as a
    // mouse wheel on Windows.
    if (event->inverted())
        delta = -delta;
    const double threshold = pixels ? 40.0 : 120.0;
    if (delta == 0.0)
        return;
    if ((delta > 0) != (m_wheelAcc > 0) && m_wheelAcc != 0.0)
        m_wheelAcc = 0.0; // direction change starts over
    m_wheelAcc += delta;
    if (std::abs(m_wheelAcc) < threshold)
        return;
    if (m_wheelStep.isValid() && m_wheelStep.elapsed() < 150) {
        m_wheelAcc = std::copysign(threshold, m_wheelAcc); // hold, do not pile up
        return;
    }
    const int dir = m_wheelAcc > 0 ? -1 : +1; // up = zoom in
    m_wheelAcc = 0.0;
    m_wheelStep.restart();
    zoomAt(dir, frac);
}

void WaveView::zoomStep(int dir)
{
    zoomAt(dir, 0.5);
}

void WaveView::histFeed(const WaveFrame &f)
{
    const double span = 10.0 * f.scal * kHistScreens;
    if (span <= 0.0)
        return;
    const int N = kHistBuckets;
    if (m_hist.n == 0 || std::abs(m_hist.bucketS * N - span) > 1e-9 * span) {
        // First roll frame or a new timebase: start over.
        const float nan = std::numeric_limits<float>::quiet_NaN();
        m_hist = RollHist{};
        m_hist.n = N;
        m_hist.bucketS = span / N;
        for (int c = 0; c < 2; ++c) {
            m_hist.lo[c].fill(nan, N);
            m_hist.hi[c].fill(nan, N);
            m_hist.line[c].fill(nan, N);
        }
        m_histBase = f.snapMs;
    }
    const double bs = m_hist.bucketS;
    const double snapS = double(f.snapMs - m_histBase) / 1000.0;
    if (snapS > m_hist.headS) {
        // Scroll: drop the oldest buckets, open empty ones on the right.
        const double adv = std::ceil((snapS - m_hist.headS) / bs);
        const int k = adv >= N ? N : int(adv);
        const float nan = std::numeric_limits<float>::quiet_NaN();
        for (int c = 0; c < 2; ++c) {
            for (QVector<float> *vec : {&m_hist.lo[c], &m_hist.hi[c], &m_hist.line[c]}) {
                if (k < N)
                    std::move(vec->begin() + k, vec->end(), vec->begin());
                std::fill(vec->end() - k, vec->end(), nan);
            }
        }
        m_hist.headS += adv * bs;
    }
    // The frame replaces the buckets it covers (the newest data is the
    // authority there). Buckets older than its first sample keep their
    // values, so a record the meter restarted after a move leaves the old
    // trace in the strip. The newest sample (t = recT1) is at snapS.
    auto idxOf = [&](double a) {
        return N - 1 - int(std::floor((m_hist.headS - a) / bs));
    };
    for (int c = 0; c < 2; ++c) {
        const ChannelFrame &cf = f.ch[c];
        if (!cf.valid || cf.v.isEmpty() || cf.xinc <= 0.0)
            continue;
        const int n = cf.v.size();
        const double a0 = snapS - (f.recT1 - cf.xorig);
        const int j0 = qMax(0, idxOf(a0));
        const int j1 = qMin(N - 1, idxOf(a0 + double(n - 1) * cf.xinc));
        if (j1 < j0)
            continue;
        float *lo = m_hist.lo[c].data(), *hi = m_hist.hi[c].data();
        const bool peak = cf.isPeak();
        const auto sample = [&](int i) { return peak ? (cf.v[i] + cf.vHi[i]) / 2 : cf.v[i]; };
        for (int j = j0; j <= j1; ++j) {
            lo[j] = hi[j] = std::numeric_limits<float>::quiet_NaN();
            const double centre = m_hist.headS - (N - j - 0.5) * bs;
            const double position = qBound(0.0, (centre - a0) / cf.xinc, double(n - 1));
            const int a = int(position), b = qMin(a + 1, n - 1);
            const float first = sample(a);
            m_hist.line[c][j] = first + (sample(b) - first) * (position - a);
        }
        for (int i = 0; i < n; ++i) {
            const int j = idxOf(a0 + double(i) * cf.xinc);
            if (j < 0)
                continue;
            if (j >= N)
                break;
            const float vLo = cf.v[i];
            const float vHi = peak ? cf.vHi[i] : vLo;
            if (std::isnan(lo[j])) {
                lo[j] = vLo;
                hi[j] = vHi;
            } else {
                lo[j] = qMin(lo[j], vLo);
                hi[j] = qMax(hi[j], vHi);
            }
        }
    }
    ++m_hist.gen;
}

bool WaveView::rollHistory(const RollHist *&h, double &dispRightS) const
{
    if (!rollActive() || m_hist.n == 0)
        return false;
    h = &m_hist;
    dispRightS = double(QDateTime::currentMSecsSinceEpoch() - m_histBase) / 1000.0
                 - m_rollD / 1000.0;
    return true;
}

bool WaveView::overviewBox(double &start, double &width, double &trig) const
{
    if (!m_have || m_span <= 0.0)
        return false;
    if (rollActive()) {
        // Roll: the strip holds kHistScreens screens, the plot is the
        // newest one, so the box sits snapped to the right.
        width = 1.0 / kHistScreens;
        start = 1.0 - width;
        trig = -1.0; // no trigger point in roll
        return true;
    }
    {
        // Running and stopped alike: the view in record time. The record
        // picture is fixed, only the box moves.
        const double recSpan = m_frame.recT1 - m_frame.recT0;
        if (recSpan <= 0.0)
            return false;
        width = qMin(1.0, m_span / recSpan);
        start = qBound(0.0, (m_center - m_span / 2.0 - m_frame.recT0) / recSpan, 1.0);
        trig = (0.0 - m_frame.recT0) / recSpan;
    }
    return true;
}

void WaveView::overviewMoveTo(double startFrac, bool final)
{
    if (!m_have || m_span <= 0.0 || rollActive())
        return; // roll: the box stays snapped to the right
    if (m_frame.running) {
        // Pan in the record; the trigger stays where it is.
        const double recSpan = m_frame.recT1 - m_frame.recT0;
        if (recSpan <= 0.0)
            return;
        m_center = m_frame.recT0 + startFrac * recSpan + m_span / 2.0;
        clampView();
        m_runShift = m_center - devCenter();
        emitShift(final);
    } else {
        const double recSpan = m_frame.recT1 - m_frame.recT0;
        if (recSpan <= 0.0)
            return;
        m_center = m_frame.recT0 + startFrac * recSpan + m_span / 2.0;
        clampView();
        if (!m_deep && (final || m_emitClock.elapsed() >= 80)) {
            emit viewWindowChanged(m_center, m_span);
            m_emitClock.restart();
        }
    }
    m_liveDirty = true;
    update();
}

void WaveView::centerTrigger()
{
    if (!m_have || m_span <= 0.0 || rollActive())
        return;
    m_center = 0.0;
    m_runShift = 0.0;
    clampView();
    m_liveDirty = true;
    if (m_frame.running) {
        m_devLock = true;
        m_devLockSince.restart();
        emit centerRequested();
    } else if (!m_deep) {
        emit viewWindowChanged(m_center, m_span);
    }
    update();
}

void WaveView::followAutoScale()
{
    m_followAutoScale = true;
    m_runShift = 0.0;
    m_devLock = false;
    m_gapClock.invalidate();
    m_stableClock.invalidate();
    for (auto &samples : m_avgAcc)
        samples.clear();
}

void WaveView::zoomAt(int dir, double frac)
{
    if (!m_have || m_span <= 0.0)
        return;
    const QList<double> ladder = spanLadder();
    if (ladder.size() < 2)
        return;
    // Nearest ladder step at/below the current span, then one step in/out.
    int idx = 0;
    for (int i = 0; i < ladder.size(); ++i) {
        if (ladder.at(i) <= m_span * (1.0 + 1e-9))
            idx = i;
    }
    idx = qBound(0, idx + dir, ladder.size() - 1);
    const double newSpan = ladder.at(idx);

    if (m_frame.running) {
        // Device timebase step: the meter keeps TRIG:POS (percent of
        // screen) across a SCAL change, not TIM:OFFS (test log
        // 2026-11-19), so the trigger stays at the same screen spot and
        // the center time scales with the span.
        m_span = newSpan;
        m_center = devCenter() + m_runShift; // the pan shift is kept
        clampView();
        m_devLock = true;
        m_devLockSince.restart();
        m_liveDirty = true; // view changed: ghosts clear in renderLive
        emit scaleChangeRequested(newSpan / 10.0);
        showAdjustment(fmt::seconds(newSpan / 10.0) + tr("/div"));
    } else {
        // Stopped: zoom inside the stored record anchored at the cursor.
        // With the deep record it is all local; without it the pump
        // re-fetches the window with real samples (path).
        const double tAt = m_center - m_span / 2.0 + frac * m_span;
        m_center = tAt + (m_center - tAt) * (newSpan / m_span);
        m_span = newSpan;
        clampView();
        m_liveDirty = true;
        if (!m_deep)
            emit viewWindowChanged(m_center, m_span);
    }
    update();
}

int WaveView::readoutAt(QPoint pos) const
{
    for (int i = 0; i < m_readoutHits.size(); ++i)
        if (m_readoutHits[i].rect.contains(pos))
            return i;
    return -1;
}

int WaveView::cornerAt(QPoint pos) const
{
    const Grid g = grid();
    return (pos.x() >= g.x + g.w / 2 ? 1 : 0) | (pos.y() >= g.y + g.h / 2 ? 2 : 0);
}

void WaveView::mousePressEvent(QMouseEvent *event)
{
    if (event->button() == Qt::LeftButton && !m_have
        && m_emptyVirtualButton.contains(event->pos())) {
        emit virtualMeterRequested();
        event->accept();
        return;
    }
    if (m_curPlace >= 0 && event->button() == Qt::LeftButton) {
        const Grid g = grid();
        if (QRect(g.x, g.y, g.w + 1, g.h + 1).contains(event->pos())) {
            const int marker = m_curPlace;
            if (!canPlaceCursor(marker)) {
                cancelCursorPlacement();
                emit cursorNotice(tr("Geen bruikbare opname voor deze cursor."));
            } else if (marker % 2 == 0) {
                m_previousCursorA = cursorA(marker);
                m_curPlace = marker + 1;
                moveCursor(marker, event->pos());
                emit cursorPlacementChanged(m_curPlace);
            } else {
                m_curPlace = -1;
                m_curMode |= marker < 2 ? 1 : 2;
                QSettings().setValue(QStringLiteral("cursors/mode"), m_curMode);
                moveCursor(marker, event->pos());
                saveCursorPositions();
                emit cursorPlacementChanged(-1);
            }
        }
        event->accept();
        return;
    }
    const int hit = readoutAt(event->pos());
    if (event->button() == Qt::LeftButton && hit >= 0) {
        m_readoutPress = m_readoutHits[hit].channel;
        m_pressedKind = m_readoutHits[hit].kind;
        m_readoutStart = event->pos();
        m_movingReadout = false;
        event->accept();
        return;
    }
    const int tag = event->button() == Qt::LeftButton && m_have ? tagAt(event->pos()) : -1;
    if (tag >= 0) {
        // Ground tag drag: vertical position of that channel.
        m_tagOffs[tag] = chanOffs(tag);
        m_tagDrag = tag;
        m_tagDirty = false;
        m_emitClock.restart();
        setCursor(Qt::SizeVerCursor);
        event->accept();
        return;
    }
    if (event->button() == Qt::LeftButton && m_have && trigTagAt(event->pos())) {
        // Trigger level drag; ground tags win where they overlap.
        m_trigPrev = trigLevel();
        m_trigDrag = true;
        m_trigDirty = false;
        m_emitClock.restart();
        setCursor(Qt::SizeVerCursor);
        event->accept();
        return;
    }
    if (event->button() == Qt::LeftButton) {
        const int cur = cursorAt(event->pos());
        if (cur >= 0) {
            m_curDrag = cur;
            setCursor(cur < 2 ? Qt::SizeHorCursor : Qt::SizeVerCursor);
            update();
            event->accept();
            return;
        }
    }
    if (event->button() == Qt::LeftButton && m_have && !rollActive()) {
        m_dragging = true;
        m_dragPos = event->pos();
        setCursor(Qt::ClosedHandCursor);
        event->accept();
    }
}

void WaveView::mouseMoveEvent(QMouseEvent *event)
{
    m_mouse = event->pos();
    m_mouseIn = true;
    if (m_readoutPress >= 0) {
        if ((m_mouse - m_readoutStart).manhattanLength() >= QApplication::startDragDistance()) {
            m_movingReadout = true;
            setCursor(Qt::ClosedHandCursor);
        }
        update();
        event->accept();
        return;
    }
    const bool overEmpty = !m_have && m_emptyVirtualButton.contains(event->pos());
    if (overEmpty != m_emptyHover) {
        m_emptyHover = overEmpty;
        update();
    }
    if (m_tagDrag >= 0) {
        const int c = m_tagDrag;
        const Grid g = grid();
        const double vdiv = chanVdiv(c);
        if (g.h > 0 && vdiv > 0.0) {
            const double cy = g.y + g.h / 2.0;
            double divs = (cy - event->pos().y()) / (g.h / 8.0);
            divs = qBound(-4.0, std::round(divs * 20.0) / 20.0, 4.0); // 1/20 div steps
            const double off = divs * vdiv;
            if (off != m_tagOffs[c]) {
                m_tagOffs[c] = off;
                m_tagDirty = true;
                m_liveDirty = true;
            }
            if (m_tagDirty && m_emitClock.elapsed() >= 80) {
                emit channelOffsetRequested(c + 1, m_tagOffs[c]);
                m_tagDirty = false;
                m_emitClock.restart();
            }
        }
        update();
        event->accept();
        return;
    }
    if (m_trigDrag) {
        const Grid g = grid();
        const int c = m_trigSrc - 1;
        const double vdiv = chanVdiv(c);
        if (g.h > 0 && vdiv > 0.0) {
            const double cy = g.y + g.h / 2.0;
            // Screen divisions, kept on the grid, in 1/25 div steps (the
            // dock's level arrows step vdiv/25).
            double divs = (cy - event->pos().y()) / (g.h / 8.0);
            divs = qBound(-4.0, std::round(divs * 25.0) / 25.0, 4.0);
            const double lev = divs * vdiv - chanOffs(c);
            if (lev != m_trigPrev) {
                m_trigPrev = lev;
                m_trigDirty = true;
            }
            if (m_trigDirty && m_emitClock.elapsed() >= 80) {
                emit triggerLevelRequested(m_trigPrev);
                m_trigDirty = false;
                m_emitClock.restart();
            }
        }
        update();
        event->accept();
        return;
    }
    if (m_curDrag >= 0) {
        moveCursor(m_curDrag, event->pos());
        event->accept();
        return;
    }
    if (m_curPlace >= 0) {
        update();
        return;
    }
    if (!m_dragging) {
        const int cur = cursorAt(event->pos());
        setCursor(overEmpty || readoutAt(event->pos()) >= 0 ? Qt::PointingHandCursor
                  : cur >= 0 ? (cur < 2 ? Qt::SizeHorCursor : Qt::SizeVerCursor)
                  : tagAt(event->pos()) >= 0 || trigTagAt(event->pos()) ? Qt::SizeVerCursor
                                                                        : Qt::CrossCursor);
    }
    if (m_dragging && !rollActive()) {
        const Grid g = grid();
        const int dx = event->pos().x() - m_dragPos.x();
        if (g.w > 0 && dx != 0) {
            const double dt = -double(dx) * m_span / g.w; // window shift, s
            m_center += dt;
            clampView();
            if (m_frame.running) {
                // Pan through the record: no TIM:OFFS.
                m_runShift = m_center - devCenter();
                emitShift(false);
            } else if (!m_deep && m_emitClock.elapsed() >= 80) {
                emit viewWindowChanged(m_center, m_span);
                m_emitClock.restart();
            }
        }
        m_dragPos = event->pos();
        m_liveDirty = true; // the live trace follows the drag every tick
    }
    update();
    event->accept();
}

void WaveView::mouseReleaseEvent(QMouseEvent *event)
{
    if (m_readoutPress >= 0 && event->button() == Qt::LeftButton) {
        const int c = m_readoutPress;
        m_readoutPress = -1;
        const bool dragged = m_movingReadout ||
            (event->pos() - m_readoutStart).manhattanLength() >= QApplication::startDragDistance();
        m_movingReadout = false;
        setCursor(Qt::CrossCursor);
        if (dragged) {
            const int target = cornerAt(event->pos());
            if (m_corner[1 - c] == target)
                m_corner[1 - c] = m_corner[c];
            m_corner[c] = target;
            QSettings().setValue(QStringLiteral("trace/readoutCorners"), m_corner[0] | (m_corner[1] << 2));
        } else {
            emit readoutClicked(c, m_pressedKind, mapToGlobal(event->pos()));
        }
        update();
        event->accept();
        return;
    }
    if (event->button() == Qt::LeftButton && m_curDrag >= 0) {
        saveCursorPositions();
        m_curDrag = -1;
        setCursor(Qt::CrossCursor);
        update();
        event->accept();
        return;
    }
    if (event->button() == Qt::LeftButton && m_tagDrag >= 0) {
        const int c = m_tagDrag;
        m_tagDrag = -1;
        // Always send the final position, then hold the preview until a
        // frame carries it (or 1.5 s pass), so the tag does not snap back.
        emit channelOffsetRequested(c + 1, m_tagOffs[c]);
        m_tagDirty = false;
        m_tagHeld[c] = true;
        m_tagLock[c].restart();
        setCursor(Qt::CrossCursor);
        event->accept();
        return;
    }
    if (event->button() == Qt::LeftButton && m_trigDrag) {
        m_trigDrag = false;
        emit triggerLevelRequested(m_trigPrev); // final position always
        m_trigDirty = false;
        m_trigHeld = true;
        m_trigLock.restart();
        setCursor(Qt::CrossCursor);
        event->accept();
        return;
    }
    if (event->button() == Qt::LeftButton && m_dragging) {
        m_dragging = false;
        setCursor(Qt::CrossCursor);
        // Flush any un-emitted remainder so the device lands where the
        // mouse did.
        if (m_have) {
            if (m_frame.running) {
                emitShift(true);
            } else if (!m_frame.running && !m_deep) {
                emit viewWindowChanged(m_center, m_span);
            }
        }
        event->accept();
    }
}

// --- Cursors + crosshair readout --------------------------------------

void WaveView::restoreCursors()
{
    const QSettings preferences;
    m_curMode = preferences.value(QStringLiteral("cursors/mode"), 0).toInt() & 3;
    m_curCh = qBound(0, preferences.value(QStringLiteral("cursors/channel"), 0).toInt(), 1);
    const QVariantList positions = preferences.value(QStringLiteral("cursors/positions")).toList();
    if (positions.size() == 4) {
        m_curT[0] = positions[0].toDouble();
        m_curT[1] = positions[1].toDouble();
        m_curV[0] = positions[2].toDouble();
        m_curV[1] = positions[3].toDouble();
    }
    m_initCursors = m_curMode != 0 && positions.size() != 4;
    emitCursors();
}

void WaveView::initializeCursors()
{
    if (!m_initCursors || !(m_span > 0.0))
        return;
    m_initCursors = false;
    const int mode = m_curMode;
    m_curMode = 0;
    setCursorMode(mode);
}

void WaveView::setCursorMode(int mode)
{
    const int added = mode & ~m_curMode;
    m_curMode = mode & 3;
    if (m_curPlace >= 0 && !(m_curMode & (m_curPlace < 2 ? 1 : 2)))
        cancelCursorPlacement();
    if (added && !(m_span > 0.0))
        m_initCursors = true;
    const double t0 = m_center - m_span / 2.0;
    if ((added & 1) && m_span > 0.0) {
        m_curT[0] = t0 + 0.3 * m_span;
        m_curT[1] = t0 + 0.7 * m_span;
    }
    if (added & 2) {
        const double vdiv = chanVdiv(m_curCh), offs = chanOffs(m_curCh);
        m_curV[0] = 2.0 * vdiv - offs;
        m_curV[1] = -2.0 * vdiv - offs;
    }
    m_curDrag = -1;
    if (m_span > 0.0 && added)
        saveCursorPositions();
    emitCursors();
    update();
}

void WaveView::saveCursorPositions() const
{
    QSettings().setValue(QStringLiteral("cursors/positions"),
                         QVariantList{m_curT[0], m_curT[1], m_curV[0], m_curV[1]});
}

void WaveView::setCursorChannel(int ch)
{
    cancelCursorPlacement();
    m_curCh = qBound(0, ch, 1);
    const int mode = m_curMode;
    m_curMode &= ~2;
    setCursorMode(mode); // re-places the level cursors on the new scale
}

bool WaveView::canPlaceCursor(int marker) const
{
    return m_have && !m_xy && m_span > 0.0 && firstChannel() >= 0
        && (marker < 2 || (m_frame.ch[m_curCh].valid && chanVdiv(m_curCh) > 0.0));
}

void WaveView::toggleCursorPairPlacement(int firstMarker)
{
    if (firstMarker != 0 && firstMarker != 2)
        return;
    if (m_curPlace >= 0 && m_curPlace / 2 == firstMarker / 2) {
        cancelCursorPlacement();
        return;
    }
    cancelCursorPlacement();
    if (!canPlaceCursor(firstMarker)) {
        emit cursorPlacementChanged(-1);
        emit cursorNotice(tr("Geen bruikbare opname voor deze cursor."));
        return;
    }
    m_curPlace = firstMarker;
    setCursor(Qt::CrossCursor);
    emit cursorPlacementChanged(m_curPlace);
    update();
}

void WaveView::cancelCursorPlacement()
{
    if (m_curPlace < 0)
        return;
    if (m_curPlace % 2 == 1)
        cursorA(m_curPlace) = m_previousCursorA;
    m_curPlace = -1;
    setCursor(Qt::CrossCursor);
    emit cursorPlacementChanged(-1);
    emitCursors();
    update();
}

void WaveView::clearCursors()
{
    cancelCursorPlacement();
    setCursorMode(0);
    QSettings().setValue(QStringLiteral("cursors/mode"), 0);
}

void WaveView::moveCursor(int marker, const QPoint &pos)
{
    const Grid g = grid();
    if (marker < 2 && g.w > 0 && m_span > 0.0) {
        const double x = qBound(double(g.x), double(pos.x()), double(g.x + g.w));
        m_curT[marker] = m_center - m_span / 2.0 + m_span * (x - g.x) / g.w;
    } else if (marker >= 2 && g.h > 0 && chanVdiv(m_curCh) > 0.0) {
        const double y = qBound(double(g.y), double(pos.y()), double(g.y + g.h));
        const double divs = (g.y + g.h / 2.0 - y) / (g.h / 8.0);
        m_curV[marker - 2] = divs * chanVdiv(m_curCh) - chanOffs(m_curCh);
    }
    emitCursors();
    update();
}

void WaveView::autoPlaceCursors()
{
    cancelCursorPlacement();
    if (!canPlaceCursor(0)) {
        emit cursorNotice(tr("Geen bruikbare opname voor deze cursor."));
        return;
    }
    const int channel = m_frame.ch[m_curCh].valid ? m_curCh : firstChannel();
    const bool stabilized = m_stableClock.isValid();
    const auto &trace = stabilized ? m_stable[channel] : m_frame.ch[channel];
    const int count = trace.v.size();
    if (count < 5 || !(trace.xinc > 0.0) || !std::isfinite(trace.xinc) || !std::isfinite(trace.xorig)) {
        emit cursorNotice(tr("Geen volledige periode gevonden in het zichtbare signaal."));
        return;
    }

    const double correction = m_useStableTrigger && !stabilized ? m_frame.viewTriggerShift : 0.0;
    const double origin = trace.xorig + correction - (rollActive() ? m_rollShift : 0.0);
    const double first = (m_center - m_span / 2.0 - origin) / trace.xinc;
    const double last = (m_center + m_span / 2.0 - origin) / trace.xinc;
    const int begin = int(qBound(0.0, std::ceil(first), double(count - 1)));
    const int end = int(qBound(0.0, std::floor(last), double(count - 1)));
    const auto cycle = meas::findCycle(trace.v.constData() + begin,
                                      trace.isPeak() ? trace.vHi.constData() + begin : nullptr,
                                      end - begin + 1, trace.yinc, (first + last) / 2.0 - begin);
    if (!cycle.valid()) {
        emit cursorNotice(tr("Geen volledige periode gevonden in het zichtbare signaal."));
        return;
    }

    m_curCh = channel;
    m_curMode = 3;
    m_initCursors = false;
    m_curT[0] = origin + (begin + cycle.start) * trace.xinc;
    m_curT[1] = origin + (begin + cycle.end) * trace.xinc;
    m_curV[0] = cycle.high;
    m_curV[1] = cycle.low;
    QSettings settings;
    settings.setValue(QStringLiteral("cursors/mode"), m_curMode);
    settings.setValue(QStringLiteral("cursors/channel"), m_curCh);
    saveCursorPositions();
    emitCursors();
    update();
    emit cursorNotice(tr("Markers geplaatst op één periode van CH%1.").arg(channel + 1));
}

void WaveView::emitCursors()
{
    emit cursorsChanged(m_curMode, m_curT[0], m_curT[1], m_curV[0], m_curV[1], m_curCh);
}

int WaveView::cursorAt(const QPoint &pos) const
{
    if (!m_curMode)
        return -1;
    const Grid g = grid();
    if (g.w <= 0 || g.h <= 0)
        return -1;
    if ((m_curMode & 1) && m_span > 0.0) {
        const double t0 = m_center - m_span / 2.0;
        for (int i = 0; i < 2; ++i)
            if (std::abs(g.x + g.w * (m_curT[i] - t0) / m_span - pos.x()) <= 5.0)
                return i;
    }
    const double vdiv = chanVdiv(m_curCh);
    if ((m_curMode & 2) && vdiv > 0.0) {
        const double cy = g.y + g.h / 2.0;
        for (int i = 0; i < 2; ++i) {
            const double y = cy - (m_curV[i] + chanOffs(m_curCh)) / vdiv * (g.h / 8.0);
            if (std::abs(y - pos.y()) <= 5.0)
                return 2 + i;
        }
    }
    return -1;
}

void WaveView::setLogicBadges(const LogicBadges &badges)
{
    if (m_logic.active == badges.active && m_logic.marks == badges.marks)
        return;
    m_logic = badges;
    update();
}

void WaveView::clearLogicBadges()
{
    if (!m_logic.active)
        return;
    m_logic = LogicBadges{};
    update();
}

void WaveView::setRippleOverlay(const RippleOverlay &overlay)
{
    bool changed = m_ripple.active != overlay.active;
    for (int c = 0; c < 2; ++c)
        changed = changed || m_ripple.ch[c].shown != overlay.ch[c].shown
                  || m_ripple.ch[c].valid != overlay.ch[c].valid
                  || m_ripple.ch[c].top != overlay.ch[c].top
                  || m_ripple.ch[c].bottom != overlay.ch[c].bottom
                  || m_ripple.ch[c].text != overlay.ch[c].text;
    if (!changed)
        return;
    m_ripple = overlay;
    update();
}

void WaveView::clearRippleOverlay()
{
    if (!m_ripple.active)
        return;
    m_ripple = RippleOverlay{};
    update();
}

void WaveView::drawRippleMarkers(QPainter &p, const Grid &g)
{
    if (!m_ripple.active || g.w <= 0 || g.h <= 0)
        return;

    QFont f = p.font();
    f.setPixelSize(10);
    f.setBold(true);
    p.save();
    p.setFont(f);
    const QFontMetrics fm(f);
    p.setClipRect(QRectF(g.x, g.y, g.w, g.h));

    for (int c = 0; c < 2; ++c) {
        const RippleMarker &marker = m_ripple.ch[c];
        if (!marker.shown)
            continue;

        const QColor color = theme::channel(c);
        if (marker.valid) {
            const double vdiv = chanVdiv(c);
            if (!(vdiv > 0.0))
                continue;
            const double centre = g.y + g.h / 2.0;
            double topY = centre - (marker.top + chanOffs(c)) / vdiv * (g.h / 8.0);
            double bottomY = centre - (marker.bottom + chanOffs(c)) / vdiv * (g.h / 8.0);
            if (topY > bottomY)
                std::swap(topY, bottomY);

            QColor band = color;
            band.setAlpha(24);
            p.fillRect(QRectF(g.x, topY, g.w, bottomY - topY), band);

            QPen pen(color, 1.25);
            pen.setDashPattern({5.0, 3.0});
            p.setPen(pen);
            p.drawLine(QPointF(g.x, topY), QPointF(g.x + g.w, topY));
            p.drawLine(QPointF(g.x, bottomY), QPointF(g.x + g.w, bottomY));

            const auto lineLabel = [&](const QString &text, double y, bool above) {
                const int width = fm.horizontalAdvance(text) + 10;
                const double boxY = qBound(g.y + 1.0, above ? y - 19.0 : y + 1.0,
                                           g.y + g.h - 19.0);
                const QRectF box(g.x + g.w - width - 4.0, boxY, width, 18.0);
                QColor fill = theme::color(theme::kScopePlotBackground);
                fill.setAlpha(220);
                p.fillRect(box, fill);
                p.setPen(color);
                p.drawText(box, Qt::AlignCenter, text);
            };
            lineLabel(fmt::volts(marker.top), topY, true);
            lineLabel(fmt::volts(marker.bottom), bottomY, false);
        }

        QString text = marker.text;
        if (text.isEmpty())
            text = QStringLiteral("?");
        const int width = qMin(g.w - 16, fm.horizontalAdvance(text) + 18);
        const QString shown = fm.elidedText(text, Qt::ElideRight, qMax(10, width - 18));
        const QRectF box(g.x + g.w - width - 8.0, g.y + g.h - 28.0 - c * 24.0, width, 20.0);
        QColor fill = theme::color(theme::kScopePlotBackground);
        fill.setAlpha(240);
        p.setPen(QPen(color, 1.4));
        p.setBrush(fill);
        p.drawRoundedRect(box, 5, 5);
        p.setPen(color);
        p.drawText(box, Qt::AlignCenter, shown);
    }
    p.restore();
}

void WaveView::drawLogicBadges(QPainter &p, const Grid &g)
{
    if (!m_logic.active || m_logic.marks.isEmpty() || g.w <= 0 || g.h <= 0 || m_span <= 0.0)
        return;

    QFont badgeFont(theme::monoFamily());
    badgeFont.setPixelSize(13);
    badgeFont.setBold(true);
    const QFontMetrics fm(badgeFont);
    constexpr int badgeHeight = 19;
    constexpr int pad = 4;
    constexpr int gap = 3;
    // Air between two neighbouring per-plateau badges. A square wave that
    // packs its pulses closer than a badge plus this gap would turn the
    // overlay into an unreadable strip, so those labels stay off until the
    // timebase or a wider window makes room for them.
    constexpr double kPlateauAir = 10.0;
    const double t0 = m_center - m_span / 2.0;
    const double pxPerSec = g.w / m_span;
    const double cy = g.y + g.h / 2.0;
    const double badgeWidth = fm.horizontalAdvance(QStringLiteral("0")) + 2 * pad;
    const double minPlateauStep = badgeWidth + kPlateauAir;

    // Measure the closest pair of same-side plateau labels per channel. The
    // marks arrive in time order, so one running position per side is enough.
    double minStep[2] = {minPlateauStep, minPlateauStep};
    double lastT[2][2] = {{0.0, 0.0}, {0.0, 0.0}};
    bool seen[2][2] = {{false, false}, {false, false}};
    for (const LogicMark &mark : m_logic.marks) {
        if (!mark.plateau || mark.text.isEmpty())
            continue;
        const int c = qBound(0, mark.channel, 1);
        const int side = mark.place == LogicMark::Place::Above ? 0
                       : mark.place == LogicMark::Place::Below ? 1 : -1;
        if (side < 0)
            continue;
        if (seen[c][side])
            minStep[c] = qMin(minStep[c], (mark.t - lastT[c][side]) * pxPerSec);
        lastT[c][side] = mark.t;
        seen[c][side] = true;
    }

    p.save();
    p.setFont(badgeFont);
    p.setClipRect(QRect(g.x, g.y, g.w + 1, g.h + 1));
    QVector<QRectF> placed;
    // Keep logic badges out of the two measurement columns. The normal
    // placement pass can still put a badge on the other side of a plateau.
    QFont readoutFont(theme::monoFamily());
    readoutFont.setPixelSize(theme::kScopeReadoutPixels);
    const QFontMetrics readoutMetrics(readoutFont);
    for (int c = 0; c < 2; ++c) {
        int rows = 0;
        for (auto kind : m_readoutKinds[c])
            rows += (m_scopeReadoutMask[c] >> kind) & 1u;
        if (rows > 0) {
            const int w = qMin(g.w / 2, readoutMetrics.horizontalAdvance(QStringLiteral("FC1 999.999999  MHz")) + 15);
            const int h = 10 + rows * (readoutMetrics.height() + 5);
            placed.append(QRectF(m_corner[c] & 1 ? g.x + g.w - w : g.x,
                                 m_corner[c] & 2 ? g.y + g.h - h : g.y, w, h));
        }
    }
    for (const LogicMark &mark : m_logic.marks) {
        if (mark.text.isEmpty())
            continue;
        const int c = qBound(0, mark.channel, 1);
        if (mark.plateau && minStep[c] < minPlateauStep)
            continue;
        const double vdiv = chanVdiv(c);
        if (!(vdiv > 0.0))
            continue;
        const double width = fm.horizontalAdvance(mark.text) + 2 * pad;
        const double x = g.x + (mark.t - t0) * pxPerSec;
        if (x < g.x - width || x > g.x + g.w + width)
            continue;
        const double levelY = cy - (mark.volts + chanOffs(c)) / vdiv * (g.h / 8.0);
        const auto rectAt = [&](double top) {
            const double left = qBound(double(g.x) + width / 2.0, x,
                                       double(g.x + g.w) - width / 2.0);
            return QRectF(left - width / 2.0, top, width, badgeHeight);
        };
        const auto fits = [&](const QRectF &candidate) {
            if (candidate.top() < g.y + 1.0 || candidate.bottom() > g.y + g.h - 1.0)
                return false;
            for (const QRectF &other : placed)
                if (candidate.intersects(other.adjusted(-gap, -1.0, gap, 1.0)))
                    return false;
            return true;
        };

        QRectF rect;
        switch (mark.place) {
        case LogicMark::Place::Above: rect = rectAt(levelY - badgeHeight - gap); break;
        case LogicMark::Place::Below: rect = rectAt(levelY + gap); break;
        case LogicMark::Place::At: rect = rectAt(levelY - badgeHeight / 2.0); break;
        }
        if (!fits(rect)) {
            // Flip to the other side of the level before giving up: a high
            // pulse near the top edge and a low one near the bottom have more
            // room on the inside.
            switch (mark.place) {
            case LogicMark::Place::Above: rect = rectAt(levelY + gap); break;
            case LogicMark::Place::Below: rect = rectAt(levelY - badgeHeight - gap); break;
            case LogicMark::Place::At: rect = rectAt(levelY + gap); break;
            }
        }
        if (!fits(rect)) {
            rect.moveTop(qBound(double(g.y + 1), rect.top(),
                                double(g.y + g.h - 1 - badgeHeight)));
            if (!fits(rect))
                continue;
        }
        placed.append(rect);

        QColor fill = theme::color(theme::kScopePlotBackground);
        fill.setAlpha(215);
        const QColor color = theme::channel(c);
        p.setPen(QPen(color, 1.2));
        p.setBrush(fill);
        p.drawRoundedRect(rect, 4, 4);
        p.setPen(color);
        p.drawText(rect, Qt::AlignCenter, mark.text);
    }
    p.restore();
}

void WaveView::drawCursors(QPainter &p, const Grid &g)
{
    if ((!m_curMode && m_curPlace < 0) || m_xy || g.w <= 0 || g.h <= 0)
        return;
    p.save();
    p.setClipRect(QRect(g.x, g.y, g.w + 1, g.h + 1), Qt::IntersectClip);
    QFont f = p.font();
    f.setPixelSize(11);
    f.setBold(true);
    p.setFont(f);
    const QFontMetrics metrics(f);
    const int labelHeight = metrics.height() + 4;
    const auto drawLabel = [&](const QColor &color, const QString &label, double x, double y) {
        const int width = metrics.horizontalAdvance(label) + 8;
        const QRect box(qBound(g.x, qRound(x), qMax(g.x, g.x + g.w - width)),
                        qBound(g.y, qRound(y), qMax(g.y, g.y + g.h - labelHeight)),
                        width, labelHeight);
        p.fillRect(box, theme::color(0x0b, 0x11, 0x20));
        p.setPen(color);
        p.drawText(box.adjusted(4, 0, -4, 0), Qt::AlignVCenter | Qt::AlignLeft, label);
    };
    const bool placingTime = m_curPlace >= 0 && m_curPlace < 2;
    const bool placingLevel = m_curPlace >= 2;
    if (m_span > 0.0 && (placingTime || (m_curMode & 1))) {
        const QColor c = theme::color(0xa7, 0x8b, 0xfa);
        const double t0 = m_center - m_span / 2.0;
        const int count = placingTime ? m_curPlace : 2;
        for (int i = 0; i < count; ++i) {
            const double x = g.x + g.w * (m_curT[i] - t0) / m_span;
            if (x < g.x - 1 || x > g.x + g.w + 1)
                continue;
            QPen pen(c, i == m_curDrag ? 1.6 : 1.0);
            pen.setDashPattern({6.0, 3.0});
            p.setPen(pen);
            p.drawLine(QPointF(x, g.y), QPointF(x, g.y + g.h));

            const QString label = QStringLiteral("%1  %2").arg(i ? QLatin1String("B") : QLatin1String("A"),
                                                               fmt::seconds(m_curT[i]));
            const double row = g.y + g.h - 4 - (i ? 2 : 1) * labelHeight;
            drawLabel(c, label, x + 3, row);
            if (i == 1) {
                const double dt = std::abs(m_curT[1] - m_curT[0]);
                QString delta = QStringLiteral("Δt %1").arg(fmt::seconds(dt));
                if (dt > 0.0) {
                    const double hz = 1.0 / dt;
                    const double unit = hz >= 1e6 ? 1e6 : hz >= 1e3 ? 1e3 : 1.0;
                    delta += QStringLiteral(" · %1 %2").arg(hz / unit, 0, 'g', 4)
                        .arg(unit == 1e6 ? QStringLiteral("MHz")
                                         : unit == 1e3 ? QStringLiteral("kHz") : QStringLiteral("Hz"));
                }
                drawLabel(c, delta, x + 3, row - labelHeight);
            }
        }
    }
    const double vdiv = chanVdiv(m_curCh);
    if (vdiv > 0.0 && m_frame.ch[m_curCh].valid && (placingLevel || (m_curMode & 2))) {
        const QColor c = theme::color(0x34, 0xd3, 0x99);
        const double cy = g.y + g.h / 2.0;
        const int count = placingLevel ? m_curPlace - 2 : 2;
        for (int i = 0; i < count; ++i) {
            const double y = cy - (m_curV[i] + chanOffs(m_curCh)) / vdiv * (g.h / 8.0);
            if (y < g.y - 1 || y > g.y + g.h + 1)
                continue;
            QPen pen(c, i == m_curDrag - 2 ? 1.6 : 1.0);
            pen.setDashPattern({6.0, 3.0});
            p.setPen(pen);
            p.drawLine(QPointF(g.x, y), QPointF(g.x + g.w, y));
            QString label = QStringLiteral("%1  %2").arg(i ? QLatin1String("B") : QLatin1String("A"),
                                                         fmt::volts(m_curV[i]));
            if (i == 1)
                label += QStringLiteral(" · ΔV %1").arg(fmt::volts(std::abs(m_curV[1] - m_curV[0])));
            const bool above = i == 0 ? y >= g.y + labelHeight + 3 : y > g.y + g.h - labelHeight - 3;
            drawLabel(c, label, g.x + g.w - metrics.horizontalAdvance(label) - 13,
                      above ? y - labelHeight - 3 : y + 3);
        }
    }
    p.restore();
}

void WaveView::drawReadout(QPainter &p, const Grid &g)
{
    if (m_span <= 0.0 || g.w <= 0 || g.h <= 0)
        return;
    const double t = m_center - m_span / 2.0 + m_span * (m_mouse.x() - g.x) / g.w;
    QStringList lines;
    lines << QStringLiteral("t %1").arg(fmt::seconds(t));
    const double cy = g.y + g.h / 2.0;
    const double divs = (cy - m_mouse.y()) / (g.h / 8.0);
    for (int c = 0; c < 2; ++c) {
        if (!m_have || !m_frame.ch[c].valid)
            continue;
        const double vdiv = chanVdiv(c);
        if (vdiv > 0.0)
            lines << QStringLiteral("CH%1 %2").arg(c + 1).arg(fmt::volts(divs * vdiv - chanOffs(c)));
    }
    QFont f = p.font();
    f.setPixelSize(11);
    f.setBold(false);
    p.setFont(f);
    const QFontMetrics fm(f);
    int w = 0;
    for (const QString &l : lines)
        w = qMax(w, fm.horizontalAdvance(l));
    const int lh = fm.height();
    QRectF box(m_mouse.x() + 12, m_mouse.y() + 12, w + 12, lh * lines.size() + 8);
    if (box.right() > g.x + g.w)
        box.moveRight(m_mouse.x() - 12);
    if (box.bottom() > g.y + g.h)
        box.moveBottom(m_mouse.y() - 12);
    p.setPen(theme::color(0x24, 0x34, 0x49));
    p.setBrush(theme::color(0x0d, 0x17, 0x26, 230));
    p.drawRoundedRect(box, 4, 4);
    for (int i = 0; i < lines.size(); ++i) {
        p.setPen(i == 0 ? theme::color(0xe2, 0xe8, 0xf0)
                 : theme::channel(lines.at(i).startsWith(QLatin1String("CH1")) ? 0 : 1));
        p.drawText(QPointF(box.x() + 6, box.y() + 4 + fm.ascent() + i * lh), lines.at(i));
    }
}

void WaveView::resizeEvent(QResizeEvent *event)
{
    m_liveDirty = true;
    QWidget::resizeEvent(event);
}

void WaveView::leaveEvent(QEvent *event)
{
    m_mouseIn = false;
    if (m_emptyHover) {
        m_emptyHover = false;
        update();
    }
    QWidget::leaveEvent(event);
}

namespace {
QString reportTime(double seconds)
{
    if (!(seconds > 0.0))
        return QStringLiteral("--");
    if (seconds < 1e-3)
        return QStringLiteral("%1 us").arg(seconds * 1e6, 0, 'f', 2);
    if (seconds < 1.0)
        return QStringLiteral("%1 ms").arg(seconds * 1e3, 0, 'f', 3);
    return QStringLiteral("%1 s").arg(seconds, 0, 'f', 3);
}
} // namespace

QStringList WaveView::reportSettings() const
{
    QStringList lines;
    lines << tr("Tijd/div: %1").arg(reportTime(m_frame.scal));
    lines << tr("Venster: %1").arg(reportTime(m_span));
    for (int c = 0; c < 2; ++c) {
        const ChannelFrame &channel = m_frame.ch[c];
        if (!channel.valid || channel.count <= 0)
            continue;
        lines << tr("CH%1: %2 V/div, offset %3 V, %4 punten")
                     .arg(c + 1)
                     .arg(chanVdiv(c), 0, 'f', 3)
                     .arg(chanOffs(c), 0, 'f', 3)
                     .arg(channel.count);
    }
    const double level = trigLevel();
    if (std::isfinite(level))
        lines << tr("Triggerniveau: %1 V").arg(level, 0, 'f', 3);
    return lines;
}

QStringList WaveView::reportMeasurements() const
{
    QStringList lines;
    for (int c = 0; c < 2; ++c) {
        for (int k = 0; k < meas::Count; ++k) {
            if (!(m_scopeReadoutMask[c] & (1u << k)))
                continue;
            const QString value = m_scopeReadouts[c][k];
            if (value.isEmpty() || value == QLatin1String("--"))
                continue;
            lines << QStringLiteral("CH%1 %2  %3")
                         .arg(c + 1)
                         .arg(QLatin1String(meas::tag(meas::Kind(k))), value);
        }
    }
    return lines;
}

void WaveView::setDecode(std::shared_ptr<const dec::Result> result, int channel)
{
    // A result is of the stopped record on screen: none while the scope runs.
    if (result && (!m_have || m_frame.running))
        result.reset();
    m_decode = std::move(result);
    m_decodeCh = qBound(0, channel, 1);
    m_decodeMaxLen = 0.0;
    m_decodeTypLen = 0.0;
    m_decodeMark0 = 0.0;
    m_decodeMark1 = -1.0;
    if (m_decode && !m_decode->events.empty()) {
        // The longest event, and the usual length of one with a value (the
        // median): a byte or a frame, not the one-sample marks around them
        // (an I2C START). With no such event, the median of them all.
        std::vector<int64_t> len, all;
        len.reserve(m_decode->events.size());
        for (const dec::Event &e : m_decode->events) {
            const int64_t n = e.end - e.start;
            m_decodeMaxLen = qMax(m_decodeMaxLen, double(n) * m_decode->dt);
            (e.bits > 0 ? len : all).push_back(n);
        }
        std::vector<int64_t> &use = len.empty() ? all : len;
        const auto mid = use.begin() + std::ptrdiff_t(use.size() / 2);
        std::nth_element(use.begin(), mid, use.end());
        m_decodeTypLen = double(*mid) * m_decode->dt;
    }
    update();
}

void WaveView::showSpan(double t0, double t1)
{
    if (!m_have || m_frame.running || t1 < t0)
        return;
    m_decodeMark0 = t0;
    m_decodeMark1 = t1;
    const double len = qMax(t1 - t0, 1e-12);
    // Keep the zoom when the event fits with room to spare, else zoom out to
    // it. Zoom in on an event far smaller than the view, but to no less than
    // a usual event would get: a one-sample mark (an I2C START) is shown
    // among the bytes around it, not as 40 samples of a flat line.
    if (m_span <= 0.0 || len > m_span * 0.8) {
        m_span = len * 4.0;
    } else if (len * 200.0 < m_span) {
        const double want = qMax(qMax(len, m_decodeTypLen) * 20.0, m_frame.baseInt * 40.0);
        if (want < m_span)
            m_span = want;
    }
    m_center = (t0 + t1) / 2.0;
    clampView();
    if (!m_deep)
        emit viewWindowChanged(m_center, m_span);
    m_liveDirty = true;
    update();
}

void WaveView::drawDecode(QPainter &p, const Grid &g)
{
    if (!m_decode || m_decode->events.empty() || m_span <= 0.0 || g.w <= 0)
        return;
    if (!m_have || m_frame.running)
        return; // events of a stopped record: not over live traces
    const dec::Result &r = *m_decode;
    const double t0 = m_center - m_span / 2.0, t1 = t0 + m_span;
    const double pxPerS = double(g.w) / m_span;
    const int laneH = 18;
    const double laneY = g.y + g.h - laneH - 2, y = laneY;
    // Events are in start order: from the first that can still be in view.
    const auto &ev = r.events;
    const double from = t0 - m_decodeMaxLen;
    size_t i = size_t(std::lower_bound(ev.begin(), ev.end(), from, [&](const dec::Event &e, double t) {
                          return r.timeOf(e.start) < t;
                      }) - ev.begin());
    p.save();
    QFont f(theme::monoFont());
    f.setPixelSize(10);
    p.setFont(f);
    const QFontMetrics fm(f);
    const QColor base = theme::channel(m_decodeCh);
    int drawn = 0;
    // An event that spans the ones after it (a DMX packet over its slots) goes in a lane
    // of its own above the flags, so neither hides the other.
    const double ySpan = y - laneH - 16;
    double lastRightOf[2] = {-1e9, -1e9};
    // Marks: events with no value that are too short to box at any useful
    // zoom (an I2C START or STOP is one sample). Once the usual event is wide
    // enough to carry its label, a mark gets a small flag above the lane.
    const bool showFlags = m_decodeTypLen * pxPerS >= 14.0;
    const int flagH = 12;
    double lastFlagRight = -1e9;
    p.setClipRect(QRect(g.x, g.y, g.w, g.h));
    for (; i < ev.size(); ++i) {
        const dec::Event &e = ev[i];
        const double es = r.timeOf(e.start), ee = r.timeOf(e.end);
        if (es > t1)
            break;
        if (ee < t0)
            continue;
        const double x0 = g.x + (es - t0) * pxPerS, x1 = g.x + (ee - t0) * pxPerS;
        const QColor col = (e.flags & dec::ErrorFlags) ? theme::color("#f87171")
                           : (e.flags & (dec::Partial | dec::Ambiguous)) ? theme::color("#facc15")
                                                                        : base;
        const double w = qMax(1.0, x1 - x0);
        const bool spans = i + 1 < ev.size() && ev[i + 1].start >= e.start && ev[i + 1].start < e.end
                           && ev[i + 1].end <= e.end && ev[i + 1].end - ev[i + 1].start < e.end - e.start;
        double &lastRight = lastRightOf[spans];
        const double y = spans ? ySpan : laneY;
        if (w < 3.0) {
            // Too many to box: a tick, and at most one per pixel.
            if (x0 - lastRight < 1.0)
                continue;
            p.setPen(col);
            const QString mark = showFlags && e.bits == 0 ? QString::fromStdString(r.textOf(e).label) : QString();
            const double fw = fm.horizontalAdvance(mark) + 6.0;
            const double fx = x0 - fw / 2.0;
            if (!mark.isEmpty() && fx >= lastFlagRight + 1.0) {
                QColor fill = col;
                fill.setAlpha(46);
                p.setBrush(fill);
                const QRectF flag(fx, y - flagH - 1, fw, flagH);
                p.drawRoundedRect(flag, 2, 2);
                p.drawText(flag, Qt::AlignCenter, mark);
                p.drawLine(QPointF(x0, y - 1), QPointF(x0, y + laneH));
                lastFlagRight = fx + fw;
            } else {
                p.drawLine(QPointF(x0, y + 3), QPointF(x0, y + laneH - 3));
            }
            lastRight = x0;
            continue;
        }
        QColor fill = col;
        fill.setAlpha(46);
        p.setPen(QPen(col, 1.0));
        p.setBrush(fill);
        const QRectF box(x0, y, w, laneH);
        p.drawRoundedRect(box, 3, 3);
        const QString label = QString::fromStdString(r.textOf(e).label);
        if (w > 12 && !label.isEmpty()) {
            const QString shown = fm.elidedText(label, Qt::ElideRight, int(w) - 4);
            if (!shown.isEmpty() && shown != QStringLiteral("\u2026"))
                p.drawText(box.adjusted(2, 0, -2, 0), Qt::AlignCenter, shown);
        }
        lastRight = x1;
        if (++drawn > 4000)
            break; // the rest are hidden behind these at this zoom
    }
    // The event picked in the table.
    if (m_decodeMark1 >= m_decodeMark0 && m_decodeMark1 >= t0 && m_decodeMark0 <= t1) {
        const double x0 = g.x + (m_decodeMark0 - t0) * pxPerS, x1 = g.x + (m_decodeMark1 - t0) * pxPerS;
        QColor hl = base;
        hl.setAlpha(36);
        p.fillRect(QRectF(x0, g.y, qMax(2.0, x1 - x0), g.h - 2 * laneH - flagH - 8), hl);
    }
    p.restore();
}
