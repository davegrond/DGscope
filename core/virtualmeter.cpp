#include "virtualmeter.h"
#include "composite.h"

#include "measure.h"

#include <QTimer>
#include <QVector>

#include <algorithm>
#include <cmath>
#include <limits>

namespace {

constexpr double kPi = 3.14159265358979323846;
// Codes per vertical division the pump uses (format.hpp: 256 codes = 8 divs).
constexpr double kCodesPerDiv = 80.0 / 3.0;
// Raw samples across the ten-division screen; the record is 16.384 screens.
constexpr int kScreenRaw = 4000;
constexpr double kFrameStep = 1.0 / 60.0; // virtual clock step per SNAP in roll
constexpr double videoRate = 12.5e6;
constexpr int kMaxDepth = 524288;

double wrap01(double v)
{
    v -= std::floor(v);
    return v < 0.0 ? v + 1.0 : v;
}

double waveformAt(VirtualSource::Waveform waveform, double cycles, double duty)
{
    const double p = wrap01(cycles);
    switch (waveform) {
    case VirtualSource::Square:
        return p < qBound(0.0, duty, 100.0) / 100.0 ? 1.0 : -1.0;
    case VirtualSource::Triangle:
        // Peaks at a quarter and three quarters; crosses zero at 0 and 0.5.
        return 1.0 - 4.0 * std::abs(wrap01(p + 0.25) - 0.5);
    case VirtualSource::Sawtooth:
        return 2.0 * p - 1.0;
    case VirtualSource::HalfSine:
        return std::max(0.0, std::sin(2.0 * kPi * p));
    case VirtualSource::PositiveSine:
        return std::sin(kPi * p);
    case VirtualSource::Ramp:
        return 2.0 * p - 1.0;
    case VirtualSource::VideoPal:
    case VirtualSource::VideoNtsc:
    case VirtualSource::Arbitrary:
        break;
    case VirtualSource::Sine:
        break;
    }
    return std::sin(2.0 * kPi * p);
}

int codeAt(const QByteArray &wave, int index)
{
    if (index < 0 || 2 * index + 1 >= wave.size())
        return 2048;
    return uchar(wave.at(2 * index)) | (int(uchar(wave.at(2 * index + 1))) << 8);
}

} // namespace

VirtualMeter::VirtualMeter(QObject *parent)
    : QObject(parent)
{
    m_ch[0].src.enabled = true;
    m_ch[0].src.waveform = VirtualSource::Sine;
    m_ch[0].src.amplitude = 1.0;
    m_ch[0].src.frequency = 1000.0;
    m_ch[0].src.dc = 0.0;

    m_ch[1].src.enabled = true;
    m_ch[1].src.waveform = VirtualSource::Square;
    m_ch[1].src.amplitude = 0.5;
    m_ch[1].src.frequency = 500.0;
    m_ch[1].src.dc = 1.0;

    reset();
}

void VirtualMeter::reset()
{
    for (Channel &ch : m_ch) {
        ch.disp = true;
        ch.vdiv = 0.5;
        ch.offs = 0.0;
        ch.prob = 1.0;
        ch.ac = ch.src.ac;
    }
    m_trigSrc = 1;
    m_rising = true;
    m_trigLevel = 0.0;
    m_nrej = false;
    m_sweep = 0;
    m_scal = 0.0005;
    m_pos = 50.0;
    m_roll = true;
    m_running = true;
    m_depth = 65536;
    m_start = 1;
    m_stop = 0;
    m_poin = 0;
    m_sour = 1;
    m_seq = 0;
    m_rollTime = 0.0;
    m_rollCount = 0;
    m_ese = 0;
    m_errors.clear();
    m_in.clear();
    m_out.clear();
    m_mode = QStringLiteral("SCOP");
    m_dmmFn = 0;
    m_dmmRange = 1;
    m_dmmAuto = true;
    m_dmmHold = false;
    m_dmmRel = false;
    m_dmmHeld = 0.0;
    m_dmmRelBase = 0.0;
    m_dmmFunc2 = 0;
    m_dmmTempUnit = QStringLiteral("C");
    m_dmmTempType = QStringLiteral("K");
    m_dmmSeq = 0;
    dmmResetStats();
    m_genFunc = QStringLiteral("SIN");
    m_genFreq = 1000.0;
    m_genDuty = 50.0;
    m_genProfile = QStringLiteral("DED");
    m_genLow = 0;
    m_genHigh = 4095;
    m_genDrive = QStringLiteral("FACT");
    m_genStart = QStringLiteral("OFF");
    m_genOut = false;
    m_genArbPoints = 0;
    m_genWave.clear();
    updateGeneratorSignal();
    lockTrigger();
}

void VirtualMeter::setSource(int channel, const VirtualSource &source)
{
    if (channel < 1 || channel > 2)
        return;
    Channel &ch = m_ch[channel - 1];
    if (source.video() && (ch.video.isEmpty() || source.waveform != ch.src.waveform)) {
        const bool pal = source.waveform == VirtualSource::VideoPal;
        const QImage card(QStringLiteral(":/displays/pm5544.png"));
        const auto signal = composite::simulate(pal ? composite::Pal : composite::Ntsc,
                                                composite::Custom, card, 0, 1, videoRate);
        // Keep exactly one frame. Drop the simulator's sync guard intervals.
        const double lineHz = pal ? 15625. : 15750./1.001;
        ch.video = signal.volts.mid(qRound(4*videoRate/lineHz),
                                    qRound((pal ? 625 : 525)*videoRate/lineHz));
        auto &m = ch.videoMetrics;
        m = {};
        if (!ch.video.isEmpty()) {
            m.live = true;
            m.frequency = lineHz;
            double sum = 0, squares = 0;
            int positive = 0;
            for (double v : ch.video) {
                sum += v;
                squares += v*v;
                m.min = qMin(m.min, v);
                m.max = qMax(m.max, v);
                positive += v > 0;
            }
            m.mean = sum/ch.video.size();
            m.rms = std::sqrt(squares/ch.video.size());
            m.acRms = std::sqrt(qMax(0., m.rms*m.rms-m.mean*m.mean));
            m.duty = 100.*positive/ch.video.size();
        }
    } else if (!source.video()) {
        ch.video.clear();
    }
    ch.src = source;
    lockTrigger();
}

VirtualSource VirtualMeter::source(int channel) const
{
    return channel >= 1 && channel <= 2 ? m_ch[channel - 1].src : VirtualSource{};
}

double VirtualMeter::generatorNormalized(double phase) const
{
    const double p = wrap01(phase);
    const double duty = qBound(0.0, m_genDuty, 100.0) / 100.0;
    if (m_genFunc == QLatin1String("SQU"))
        return p < duty ? 1.0 : 0.0;
    if (m_genFunc == QLatin1String("TRI"))
        return 1.0 - std::abs(2.0 * p - 1.0);
    if (m_genFunc == QLatin1String("HALF"))
        return std::max(0.0, std::sin(2.0 * kPi * p));
    if (m_genFunc == QLatin1String("POS"))
        return std::sin(kPi * p);
    if (m_genFunc == QLatin1String("RAMP"))
        return p;
    if (m_genFunc == QLatin1String("ARB")) {
        if (m_genArbPoints <= 0 || m_genWave.size() < m_genArbPoints * 2)
            return 0.5;
        const double position = p * m_genArbPoints;
        const int left = int(position) % m_genArbPoints;
        const int right = (left + 1) % m_genArbPoints;
        const double t = position - std::floor(position);
        const double a = codeAt(m_genWave, left) / 4095.0;
        const double b = codeAt(m_genWave, right) / 4095.0;
        return a + (b - a) * t;
    }
    return 0.5 + 0.5 * std::sin(2.0 * kPi * p);
}

void VirtualMeter::updateGeneratorSignal()
{
    // Nominal output levels. LOW/HIGH are the two generator presets; CUST uses
    // the DAC codes on the 0..3.3 V output scale. DED is waveform-specific on
    // the instrument, so the simulator uses its 1 Vpp nominal level.
    double low = 0.0;
    double high = 1.0;
    if (m_genProfile == QLatin1String("HIGH")) {
        high = 2.5;
    } else if (m_genProfile == QLatin1String("CUST")) {
        const double a = qBound(0, m_genLow, 4095) * 3.3 / 4095.0;
        const double b = qBound(0, m_genHigh, 4095) * 3.3 / 4095.0;
        low = qMin(a, b);
        high = qMax(a, b);
    }

    constexpr int kSamples = 2048;
    double sum = 0.0;
    double sumSquares = 0.0;
    double min = std::numeric_limits<double>::infinity();
    double max = -std::numeric_limits<double>::infinity();
    for (int i = 0; i < kSamples; ++i) {
        const double value = low + generatorNormalized(double(i) / kSamples) * (high - low);
        sum += value;
        sumSquares += value * value;
        min = qMin(min, value);
        max = qMax(max, value);
    }
    const double mean = sum / kSamples;
    const double variance = qMax(0.0, sumSquares / kSamples - mean * mean);
    int above = 0;
    for (int i = 0; i < kSamples; ++i) {
        const double value = low + generatorNormalized(double(i) / kSamples) * (high - low);
        if (value >= mean)
            ++above;
    }
    m_genSignal.low = low;
    m_genSignal.high = high;
    m_genSignal.mean = mean;
    m_genSignal.acRms = std::sqrt(variance);
    m_genSignal.rms = std::sqrt(sumSquares / kSamples);
    m_genSignal.min = min;
    m_genSignal.max = max;
    m_genSignal.duty = 100.0 * double(above) / kSamples;
}

double VirtualMeter::generatorSample(bool ac, double time) const
{
    if (!m_genOut || m_genFreq <= 0.0)
        return 0.0;
    const double normalized = generatorNormalized(m_genFreq * (time + m_phase));
    double volts = m_genSignal.low + normalized * (m_genSignal.high - m_genSignal.low);
    if (ac)
        volts -= m_genSignal.mean;
    return volts;
}

void VirtualMeter::receive(const QByteArray &bytes)
{
    m_in += bytes;
    for (;;) {
        const int nl = m_in.indexOf('\n');
        const int hash = m_in.indexOf('#');
        // A block starts after " #": parse its length before looking for a
        // line end, because the binary payload may itself contain LF or CR.
        if (hash > 0 && (m_in.at(hash - 1) == ' ' || m_in.at(hash - 1) == ',')
            && (nl < 0 || hash < nl) && hash + 1 < m_in.size()) {
            const int digits = m_in.at(hash + 1) - '0';
            if (digits >= 1 && digits <= 9 && hash + 2 + digits <= m_in.size()) {
                bool ok = false;
                const int length = m_in.mid(hash + 2, digits).toInt(&ok);
                const int start = hash + 2 + digits;
                if (ok && length >= 0) {
                    if (m_in.size() < start + length)
                        return; // payload still arriving
                    const QString header = QString::fromUtf8(m_in.left(hash)).trimmed();
                    const QByteArray payload = m_in.mid(start, length);
                    int consumed = start + length;
                    if (consumed < m_in.size() && m_in.at(consumed) == '\r')
                        ++consumed;
                    if (consumed < m_in.size() && m_in.at(consumed) == '\n')
                        ++consumed;
                    m_in.remove(0, consumed);
                    if (!header.isEmpty())
                        handleBlock(header, payload);
                    continue;
                }
            }
        }
        if (nl < 0)
            break;
        QByteArray line = m_in.left(nl);
        m_in.remove(0, nl + 1);
        if (line.endsWith('\r'))
            line.chop(1);
        const QString command = QString::fromUtf8(line).trimmed();
        if (!command.isEmpty())
            handleLine(command);
    }
    if (!m_out.isEmpty() && !m_flushQueued) {
        m_flushQueued = true;
        QTimer::singleShot(0, this, &VirtualMeter::flush);
    }
}

void VirtualMeter::flush()
{
    m_flushQueued = false;
    if (m_out.isEmpty())
        return;
    QByteArray out;
    out.swap(m_out);
    emit reply(out);
}

void VirtualMeter::text(const QString &answer)
{
    m_out += answer.toUtf8();
    m_out += '\n';
}

void VirtualMeter::error(int code, const QString &message)
{
    m_errors.append(QStringLiteral("%1,\"%2\"").arg(code).arg(message));
}

QByteArray VirtualMeter::block(const QByteArray &payload)
{
    const QByteArray length = QByteArray::number(payload.size());
    QByteArray out;
    out.append('#');
    out.append(QByteArray::number(length.size()));
    out += length;
    out += payload;
    out.append('\n');
    return out;
}

QString VirtualMeter::number(double value)
{
    if (!std::isfinite(value))
        return QStringLiteral("NAN");
    return QString::number(value, 'g', 12);
}

namespace {

struct DmmFnDef {
    const char *command;
    double fixed;
    QVector<double> ranges;
};

const QVector<DmmFnDef> &dmmDefs()
{
    static const QVector<DmmFnDef> defs = {
        {"CONF:VOLT:DC", 0.0, {0.5, 5.0, 50.0, 500.0}},
        {"CONF:VOLT:AC", 0.0, {0.5, 5.0, 50.0, 500.0}},
        {"CONF:RES", 1000.0, {500.0, 5e3, 50e3, 500e3, 5e6}},
        {"CONF:CONT", 10.0, {500.0}},
        {"CONF:DIOD", 0.6, {2.0}},
        {"CONF:CAP", 1e-6, {5e-9, 50e-9, 500e-9, 5e-6, 50e-6, 500e-6}},
        {"CONF:CURR:DC", 0.001, {0.005, 0.05, 0.5, 5.0}},
        {"CONF:CURR:AC", 0.0007, {0.005, 0.05, 0.5, 5.0}},
        {"CONF:MVOL:DC", 0.1, {0.5, 5.0, 50.0, 500.0}},
        {"CONF:MVOL:AC", 0.07, {0.5, 5.0, 50.0, 500.0}},
        {"CONF:MCUR:DC", 0.001, {0.005, 0.05, 0.5}},
        {"CONF:MCUR:AC", 0.0007, {0.005, 0.05, 0.5}},
        {"CONF:TEMP", 23.0, {1000.0}},
    };
    return defs;
}

int dmmFnForCommand(const QString &command)
{
    const auto &defs = dmmDefs();
    for (int i = 0; i < defs.size(); ++i)
        if (command == QLatin1String(defs.at(i).command))
            return i;
    return -1;
}

int dmmRangeFor(int fn, double value)
{
    const auto ranges = dmmDefs().at(qBound(0, fn, dmmDefs().size() - 1)).ranges;
    if (ranges.isEmpty())
        return 1;
    for (int i = 0; i < ranges.size(); ++i)
        if (std::abs(value) <= ranges.at(i))
            return i + 1;
    return ranges.size();
}

} // namespace

VirtualMeter::SourceMetrics VirtualMeter::sourceMetrics(int channel) const
{
    const Channel &ch = m_ch[qBound(1, channel, 2) - 1];
    const VirtualSource &src = ch.src;
    SourceMetrics metrics;
    if (src.video()) return ch.videoMetrics;
    if (src.generatorCoupled) {
        if (!m_genOut || m_genFreq <= 0.0)
            return metrics;
        metrics.live = true;
        metrics.frequency = m_genFreq;
        metrics.mean = m_genSignal.mean;
        metrics.acRms = m_genSignal.acRms;
        metrics.rms = m_genSignal.rms;
        metrics.min = m_genSignal.min;
        metrics.max = m_genSignal.max;
        metrics.duty = m_genSignal.duty;
        return metrics;
    }

    const double amp = src.enabled && src.frequency > 0.0 ? std::abs(src.amplitude) : 0.0;
    metrics.live = src.enabled && amp > 0.0 && src.frequency > 0.0;
    metrics.frequency = metrics.live ? std::abs(src.frequency) : 0.0;
    metrics.mean = src.dc;
    metrics.min = src.dc - amp;
    metrics.max = src.dc + amp;
    metrics.duty = src.waveform == VirtualSource::Square ? src.duty : 50.0;
    switch (src.waveform) {
    case VirtualSource::Square:
        metrics.acRms = amp;
        break;
    case VirtualSource::Triangle:
    case VirtualSource::Sawtooth:
    case VirtualSource::Ramp:
        metrics.acRms = amp / std::sqrt(3.0);
        break;
    case VirtualSource::HalfSine:
        metrics.acRms = amp * std::sqrt(0.25 - 1.0 / (kPi * kPi));
        break;
    case VirtualSource::PositiveSine:
        metrics.acRms = amp * std::sqrt(0.5 - 4.0 / (kPi * kPi));
        break;
    case VirtualSource::VideoPal:
    case VirtualSource::VideoNtsc:
    case VirtualSource::Arbitrary:
    case VirtualSource::Sine:
        metrics.acRms = amp / std::sqrt(2.0);
        break;
    }
    metrics.rms = std::sqrt(metrics.mean * metrics.mean + metrics.acRms * metrics.acRms);
    return metrics;
}

double VirtualMeter::dmmFrequency() const
{
    const SourceMetrics metrics = sourceMetrics(1);
    return metrics.live && metrics.frequency > 0.0 ? metrics.frequency
                                                   : std::numeric_limits<double>::quiet_NaN();
}

double VirtualMeter::dmmRawValue(bool *live) const
{
    const Channel &ch = m_ch[0];
    const SourceMetrics metrics = sourceMetrics(1);
    const double level = ch.ac ? 0.0 : metrics.mean;
    const double ac = metrics.acRms;
    *live = true;
    switch (m_dmmFn) {
    case 0: // V DC follows CH1
        *live = metrics.live;
        return level;
    case 1: // V AC follows CH1
        *live = metrics.live;
        return ac;
    default:
        break;
    }
    const double fixed = dmmDefs().at(qBound(0, m_dmmFn, dmmDefs().size() - 1)).fixed;
    if (m_dmmFn == 12)
        return m_dmmTempUnit == QLatin1String("F") ? fixed * 9.0 / 5.0 + 32.0 : fixed;
    return fixed;
}

void VirtualMeter::dmmResetStats()
{
    m_dmmCount = 0;
    m_dmmMin = 0.0;
    m_dmmMax = 0.0;
    m_dmmSum = 0.0;
}

void VirtualMeter::dmmRecord(double value)
{
    if (!std::isfinite(value))
        return;
    if (m_dmmCount == 0) {
        m_dmmMin = m_dmmMax = value;
    } else {
        m_dmmMin = qMin(m_dmmMin, value);
        m_dmmMax = qMax(m_dmmMax, value);
    }
    m_dmmSum += value;
    ++m_dmmCount;
}

QString VirtualMeter::dmmResultLine()
{
    bool live = false;
    double raw = dmmRawValue(&live);
    if (m_dmmHold)
        raw = m_dmmHeld;
    const double value = live ? (m_dmmRel ? raw - m_dmmRelBase : raw)
                              : std::numeric_limits<double>::quiet_NaN();
    if (live)
        dmmRecord(value);
    const int range = m_dmmAuto ? dmmRangeFor(m_dmmFn, value) : m_dmmRange;
    const double secondary = m_dmmFunc2 == 5 ? dmmFrequency() : 0.0;
    QStringList fields;
    fields << QString::number(m_dmmFn)
           << number(value)
           << (live ? QStringLiteral("0") : QStringLiteral("1"))
           << number(secondary)
           << QString::number(m_dmmFunc2)
           << QString::number(qBound(1, range, dmmDefs().at(m_dmmFn).ranges.size()))
           << (m_dmmAuto ? QStringLiteral("1") : QStringLiteral("0"))
           << (m_dmmHold ? QStringLiteral("1") : QStringLiteral("0"))
           << (m_dmmRel ? QStringLiteral("1") : QStringLiteral("0"))
           << QString::number(++m_dmmSeq)
           << QStringLiteral("0");
    return fields.join(QLatin1Char(','));
}

double VirtualMeter::baseInterval() const
{
    if (videoActive() && !rolling()) return 1./videoRate;
    return qMax(1e-12, 10.0 * m_scal / double(kScreenRaw));
}

int VirtualMeter::recordCount() const
{
    if (rolling())
        return m_rollCount > 0 ? m_rollCount : qMin(kScreenRaw, m_depth);
    return qMax(1, depth());
}

int VirtualMeter::screenPoints() const
{
    return kScreenRaw;
}

bool VirtualMeter::rolling() const
{
    return m_running && m_roll && m_sweep == 0 && m_scal >= 0.2 * (1.0 - 1e-9);
}

bool VirtualMeter::triggerEnabled() const
{
    const Channel &ch = m_ch[qBound(1, m_trigSrc, 2) - 1];
    const SourceMetrics metrics = sourceMetrics(m_trigSrc);
    return ch.disp && metrics.live && metrics.max > metrics.min;
}

double VirtualMeter::channelLevel(int channel) const
{
    // Volts the trigger comparator sees: the DC level is removed by AC coupling.
    return m_ch[channel - 1].ac ? 0.0 : sourceMetrics(channel).mean;
}

void VirtualMeter::lockTrigger()
{
    m_phase = 0.0;
    if (rolling() || !triggerEnabled())
        return;
    const Channel &ch = m_ch[qBound(1, m_trigSrc, 2) - 1];
    const VirtualSource &src = ch.src;
    const SourceMetrics metrics = sourceMetrics(m_trigSrc);
    const double level = ch.ac ? 0.0 : metrics.mean;
    if (src.video()) {
        // Look for a crossing inside the colour bars, away from vertical sync.
        const double target = m_trigLevel + (ch.ac ? metrics.mean : 0.);
        for (int i = ch.video.size()/5; i < ch.video.size(); ++i) {
            const double a = ch.video[i-1], b = ch.video[i];
            if (m_rising ? a <= target && b > target : a >= target && b < target) {
                m_phase = i/videoRate;
                break;
            }
        }
        return;
    }
    if (src.generatorCoupled) {
        const double span = metrics.max - metrics.min;
        if (span <= 0.0)
            return;
        const double target = ch.ac ? m_trigLevel + metrics.mean : m_trigLevel;
        const double u = qBound(0.0, (target - metrics.min) / span, 1.0);
        constexpr int kSteps = 4096;
        double previous = generatorNormalized(0.0) - u;
        for (int i = 1; i <= kSteps; ++i) {
            const double current = generatorNormalized(double(i) / kSteps) - u;
            const bool crossed = m_rising ? (previous <= 0.0 && current > 0.0)
                                          : (previous >= 0.0 && current < 0.0);
            if (crossed) {
                m_phase = (double(i) - 0.5) / kSteps / m_genFreq;
                return;
            }
            previous = current;
        }
        return;
    }
    const double u = qBound(-1.0, (m_trigLevel - level) / std::abs(src.amplitude), 1.0);
    double cycles = 0.0; // fraction of a period at the trigger crossing
    switch (src.waveform) {
    case VirtualSource::Square:
        cycles = m_rising ? 0.0 : qBound(0.0, src.duty, 100.0) / 100.0;
        break;
    case VirtualSource::Triangle:
        cycles = m_rising ? u / 4.0 : 0.5 - u / 4.0;
        break;
    case VirtualSource::Sawtooth:
    case VirtualSource::Ramp:
        cycles = m_rising ? (u + 1.0) / 2.0 : 0.0;
        break;
    case VirtualSource::HalfSine:
    case VirtualSource::PositiveSine:
    case VirtualSource::VideoPal:
    case VirtualSource::VideoNtsc:
    case VirtualSource::Arbitrary:
        cycles = 0.0;
        break;
    case VirtualSource::Sine:
        cycles = std::asin(u) / (2.0 * kPi);
        if (!m_rising)
            cycles = 0.5 - cycles;
        break;
    }
    m_phase = cycles / src.frequency - src.phase / (360.0 * src.frequency);
}

double VirtualMeter::sampleTime(int rawIndex) const
{
    const double interval = baseInterval();
    if (rolling())
        return (double(rawIndex) - double(recordCount() - 1)) * interval + m_rollTime;
    return (double(rawIndex) - m_pos / 100.0 * double(depth())) * interval;
}

double VirtualMeter::sample(int channel, double time) const
{
    const Channel &ch = m_ch[channel - 1];
    const VirtualSource &src = ch.src;
    if (src.generatorCoupled)
        return generatorSample(ch.ac, time);
    if (src.waveform == VirtualSource::VideoPal || src.waveform == VirtualSource::VideoNtsc) {
        if (ch.video.isEmpty()) return 0.;
        const int n = ch.video.size();
        int i = int(qRound64((time + m_phase)*videoRate) % n);
        if (i < 0) i += n;
        return ch.video[i] - (ch.ac ? ch.videoMetrics.mean : 0.);
    }
    double volts = src.dc;
    if (src.enabled && src.amplitude > 0.0 && src.frequency > 0.0) {
        const double cycles = src.frequency * (time + m_phase) + src.phase / 360.0;
        volts += src.amplitude * waveformAt(src.waveform, cycles, src.duty);
    }
    if (ch.ac)
        volts -= src.dc;
    return volts;
}

VirtualMeter::Window VirtualMeter::window(int channel) const
{
    Q_UNUSED(channel);
    Window win;
    const int count = recordCount();
    const int first = qBound(1, m_start, count);
    const int last = m_stop > 0 ? qBound(first, m_stop, count) : count;
    const int raw = last - first + 1;
    win.first = first - 1;
    if (m_poin > 0)
        win.stride = qMax(1, (raw + m_poin - 1) / m_poin);
    win.count = (raw + win.stride - 1) / win.stride;
    return win;
}

int VirtualMeter::encode(int channel, double volts) const
{
    const Channel &ch = m_ch[channel - 1];
    const double yinc = ch.vdiv / kCodesPerDiv;
    const int code = int(std::lround(volts / yinc)) + 128 + int(std::lround(ch.offs / yinc));
    return qBound(0, code, 255);
}

QString VirtualMeter::preLine(int channel, const Window &win) const
{
    const Channel &ch = m_ch[channel - 1];
    const double yinc = ch.vdiv / kCodesPerDiv;
    const double yorg = ch.offs / yinc;
    // POIN 0 describes the whole record; a decimated window describes itself.
    const bool whole = m_poin == 0;
    const double xinc = whole ? baseInterval() : baseInterval() * win.stride;
    const double xorig = rolling() ? 0.0 : sampleTime(whole ? 0 : win.first);
    const int count = whole ? recordCount() : win.count;
    // Fields the pump reads: 1 type(peak), 2 count, 4 xinc, 5 xorig,
    // 7 yinc, 8 yorg, 9 yref. 0-based; ten fields is the minimum it accepts.
    return QStringLiteral("0,0,%1,%2,%3,%4,0,%5,%6,128")
        .arg(count)
        .arg(count)
        .arg(number(xinc), number(xorig), number(yinc), number(yorg));
}

// The meter's own readouts, computed from the generated signal instead of the
// screen. The pump asks for these whenever its window is decimated, exactly as
// it does with firmware values.
QString VirtualMeter::measureReply() const
{
    const Channel &ch = m_ch[m_sour - 1];
    const SourceMetrics metrics = sourceMetrics(m_sour);
    const bool live = metrics.live;
    const double hz = live ? metrics.frequency : 0.0;
    const double level = ch.ac ? 0.0 : metrics.mean;
    const double acRms = live ? metrics.acRms : 0.0;
    const double rms = live ? metrics.rms : std::abs(level);
    const double minimum = ch.ac ? metrics.min - metrics.mean : metrics.min;
    const double maximum = ch.ac ? metrics.max - metrics.mean : metrics.max;
    const double vpp = live ? metrics.max - metrics.min : 0.0;
    const double amp = vpp / 2.0;
    QStringList fields;
    fields.reserve(meas::Count + 2);
    for (int i = 0; i < meas::Count; ++i) {
        switch (meas::Kind(i)) {
        case meas::Freq: fields << (hz > 0.0 ? number(hz) : QStringLiteral("NAN")); break;
        case meas::Vpp: fields << number(vpp); break;
        case meas::Rms: fields << number(rms); break;
        case meas::Period: fields << (hz > 0.0 ? number(1.0 / hz) : QStringLiteral("NAN")); break;
        case meas::Mean: fields << number(level); break;
        case meas::Min: fields << number(minimum); break;
        case meas::Max: fields << number(maximum); break;
        case meas::AcRms: fields << number(acRms); break;
        case meas::Duty: fields << number(metrics.duty); break;
        case meas::Pulses: fields << QStringLiteral("NAN"); break;
        case meas::Off: fields << number(level); break;
        case meas::Fc: fields << (hz > 0.0 ? number(hz) : QStringLiteral("NAN")); break;
        case meas::Amp: fields << number(amp); break;
        case meas::Top: fields << number(maximum); break;
        case meas::Bot: fields << number(minimum); break;
        case meas::Count: break;
        }
    }
    fields << QStringLiteral("0") << QStringLiteral("NONE"); // no clipping, no spectrum
    return fields.join(QLatin1Char(','));
}

void VirtualMeter::dataBlock(int channel)
{
    const Window win = window(channel);
    QByteArray payload;
    payload.reserve(win.count);
    for (int i = 0; i < win.count; ++i) {
        const int raw = win.first + i * win.stride;
        payload.append(char(encode(channel, sample(channel, sampleTime(raw)))));
    }
    m_out += block(payload);
}

void VirtualMeter::handleBlock(const QString &header, const QByteArray &payload)
{
    QString command = header;
    const int split = command.indexOf(QLatin1Char(' '));
    if (split >= 0)
        command.truncate(split);
    command = command.trimmed().toUpper();
    if (command == QLatin1String("SOUR:ARB:DATA")) {
        if (payload.size() % 2 != 0 || payload.size() > 2048
            || payload.size() / 2 > 1024) {
            error(-222, QStringLiteral("Data out of range"));
            return;
        }
        m_genWave = payload;
        m_genArbPoints = payload.size() / 2;
        updateGeneratorSignal();
        lockTrigger();
        return;
    }
    error(-113, QStringLiteral("Undefined header"));
}

void VirtualMeter::handleLine(const QString &line)
{
    int split = line.indexOf(QLatin1Char(' '));
    if (split < 0)
        split = line.indexOf(QLatin1Char(','));
    const QString rawCmd = (split < 0 ? line : line.left(split)).trimmed().toUpper();
    const QString arg = split < 0 ? QString() : line.mid(split + 1).trimmed();
    const bool query = rawCmd.endsWith(QLatin1Char('?'));
    QString cmd = rawCmd;
    if (cmd.endsWith(QLatin1Char('?')))
        cmd.chop(1);
    // CH1/CH2 aliases used by some panels.
    if (cmd.startsWith(QLatin1String("CH1")))
        cmd.replace(0, 3, QStringLiteral("CHAN1"));
    else if (cmd.startsWith(QLatin1String("CH2")))
        cmd.replace(0, 3, QStringLiteral("CHAN2"));

    const auto channelIndex = [](const QString &name) {
        if (name.startsWith(QLatin1String("CHAN1")))
            return 1;
        if (name.startsWith(QLatin1String("CHAN2")))
            return 2;
        return 0;
    };
    const int ch = channelIndex(cmd);

    // Identity and housekeeping.
    if (cmd == QLatin1String("*IDN")) {
        text(QStringLiteral("ZOYI,ZT703S,0000000001,VIRTUAL 1.0"));
        return;
    }
    if (cmd == QLatin1String("*ESE")) {
        if (query)
            text(QString::number(m_ese));
        else
            m_ese = arg.toInt();
        return;
    }
    if (cmd == QLatin1String("*OPC")) {
        text(QStringLiteral("1"));
        return;
    }
    if (cmd == QLatin1String("*CLS")) {
        m_errors.clear();
        return;
    }
    if (cmd == QLatin1String("SYST:ERR")) {
        text(m_errors.isEmpty() ? QStringLiteral("0,\"No error\"") : m_errors.takeFirst());
        return;
    }
    if (cmd == QLatin1String("SYST:MODE")) {
        if (query) {
            text(m_mode);
        } else {
            const QString mode = arg.toUpper();
            if (mode == QLatin1String("SCOP") || mode == QLatin1String("DMM")
                || mode == QLatin1String("GEN"))
                m_mode = mode;
            else
                error(-221, QStringLiteral("Settings conflict"));
        }
        return;
    }
    if (cmd == QLatin1String("SYST:CAP")) {
        text(QStringLiteral("MODEL=ZT703S,FW=VIRTUAL 1.0,DATA=WAVE"));
        return;
    }
    if (cmd == QLatin1String("SYST:REM")) {
        text(QStringLiteral("0"));
        return;
    }
    if (cmd == QLatin1String("SYST:PAR")) {
        text(QStringLiteral("0"));
        return;
    }
    if (cmd == QLatin1String("SYST:STAL") || cmd == QLatin1String("SYST:BOOT")
        || cmd == QLatin1String("SYST:MEM") || cmd == QLatin1String("SYST:VERS")
        || cmd == QLatin1String("SYST:CLOC:MODE")) {
        text(QStringLiteral("0"));
        return;
    }
    if (cmd == QLatin1String("SYST:PERF")) {
        text(QStringLiteral("200000000,200000000"));
        return;
    }

    // Multimeter page.
    if (cmd.startsWith(QLatin1String("CONF:"))) {
        const int fn = dmmFnForCommand(cmd);
        if (fn < 0) {
            error(-113, QStringLiteral("Undefined header"));
            return;
        }
        m_dmmFn = fn;
        m_dmmAuto = true;
        m_dmmRange = 1;
        m_dmmHold = false;
        m_dmmRel = false;
        m_dmmHeld = 0.0;
        m_dmmRelBase = 0.0;
        dmmResetStats();
        return;
    }
    if (cmd == QLatin1String("AUTO")) {
        if (query) {
            text(m_dmmAuto ? QStringLiteral("1") : QStringLiteral("0"));
        } else if (arg == QLatin1String("0") || arg == QLatin1String("1")) {
            m_dmmAuto = arg == QLatin1String("1");
            if (!m_dmmAuto) {
                bool live = false;
                m_dmmRange = dmmRangeFor(m_dmmFn, dmmRawValue(&live));
            }
        } else {
            error(-222, QStringLiteral("Data out of range"));
        }
        return;
    }
    if (cmd == QLatin1String("RANG")) {
        const auto ranges = dmmDefs().at(m_dmmFn).ranges;
        if (query) {
            text(QString::number(m_dmmRange));
        } else {
            bool ok = false;
            const int value = arg.toInt(&ok);
            if (ok && value >= 1 && value <= ranges.size()) {
                m_dmmRange = value;
                m_dmmAuto = false;
            } else {
                error(-222, QStringLiteral("Data out of range"));
            }
        }
        return;
    }
    if (cmd == QLatin1String("FUNC2") || cmd == QLatin1String("SYST:DMM:FUNC2")) {
        if (query) {
            text(m_dmmFunc2 == 5 ? QStringLiteral("FREQ") : QStringLiteral("NONE"));
        } else if (arg.compare(QLatin1String("FREQ"), Qt::CaseInsensitive) == 0) {
            m_dmmFunc2 = 5;
        } else if (arg.compare(QLatin1String("NONE"), Qt::CaseInsensitive) == 0) {
            m_dmmFunc2 = 0;
        } else {
            error(-222, QStringLiteral("Data out of range"));
        }
        return;
    }
    if (cmd == QLatin1String("SYST:DMM:HOLD") || cmd == QLatin1String("HOLD")) {
        if (query) {
            text(m_dmmHold ? QStringLiteral("1") : QStringLiteral("0"));
        } else if (arg == QLatin1String("0") || arg == QLatin1String("1")) {
            m_dmmHold = arg == QLatin1String("1");
            if (m_dmmHold) {
                bool live = false;
                m_dmmHeld = dmmRawValue(&live);
            }
        } else {
            error(-222, QStringLiteral("Data out of range"));
        }
        return;
    }
    if (cmd == QLatin1String("SYST:DMM:REL") || cmd == QLatin1String("REL")) {
        if (query) {
            text(m_dmmRel ? QStringLiteral("1") : QStringLiteral("0"));
        } else if (arg == QLatin1String("0") || arg == QLatin1String("1")) {
            const bool on = arg == QLatin1String("1");
            if (on && !m_dmmRel) {
                bool live = false;
                m_dmmRelBase = m_dmmHold ? m_dmmHeld : dmmRawValue(&live);
            }
            m_dmmRel = on;
        } else {
            error(-222, QStringLiteral("Data out of range"));
        }
        return;
    }
    if (cmd == QLatin1String("SYST:DMM:TEMP:UNIT")) {
        if (query) {
            text(m_dmmTempUnit);
        } else if (arg.compare(QLatin1String("C"), Qt::CaseInsensitive) == 0
                   || arg.compare(QLatin1String("F"), Qt::CaseInsensitive) == 0) {
            m_dmmTempUnit = arg.toUpper();
        } else {
            error(-222, QStringLiteral("Data out of range"));
        }
        return;
    }
    if (cmd == QLatin1String("SYST:DMM:TEMP:TYPE")) {
        static const QStringList types = {"B", "E", "J", "K", "N", "R", "S", "T"};
        if (query) {
            text(m_dmmTempType);
        } else if (types.contains(arg.toUpper())) {
            m_dmmTempType = arg.toUpper();
        } else {
            error(-222, QStringLiteral("Data out of range"));
        }
        return;
    }
    if (cmd == QLatin1String("SYST:DMM:STAT:RES")) {
        dmmResetStats();
        return;
    }
    if (cmd == QLatin1String("SYST:DMM:RES")) {
        if (query)
            text(dmmResultLine());
        return;
    }
    if (cmd == QLatin1String("SYST:DMM:STAT")) {
        if (query) {
            if (m_dmmCount == 0)
                text(QStringLiteral("0,NAN,NAN,NAN,0,0"));
            else
                text(QStringList{QString::number(m_dmmCount), number(m_dmmMin),
                                 number(m_dmmMax), number(m_dmmSum / m_dmmCount),
                                 QString::number(m_dmmFunc2), QString::number(m_dmmSeq)}
                         .join(QLatin1Char(',')));
        }
        return;
    }
    if (cmd == QLatin1String("SYST:DMM:RANG:LIST")) {
        if (query) {
            const auto ranges = dmmDefs().at(m_dmmFn).ranges;
            QStringList fields{QString::number(ranges.size())};
            for (double range : ranges)
                fields << number(range);
            text(fields.join(QLatin1Char(',')));
        }
        return;
    }

    // Generator page.
    if (cmd == QLatin1String("SOUR:FUNC")) {
        static const QStringList shapes = {"SIN", "SQU", "TRI", "HALF", "POS", "RAMP", "ARB"};
        if (query) {
            text(m_genFunc);
        } else if (shapes.contains(arg.toUpper())) {
            m_genFunc = arg.toUpper();
            updateGeneratorSignal();
            lockTrigger();
        } else {
            error(-222, QStringLiteral("Data out of range"));
        }
        return;
    }
    if (cmd == QLatin1String("SOUR:FREQ")) {
        if (query) {
            text(number(m_genFreq));
        } else {
            bool ok = false;
            const double value = arg.toDouble(&ok);
            if (ok && std::isfinite(value) && value > 0.0)
                m_genFreq = value;
            else
                error(-222, QStringLiteral("Data out of range"));
            updateGeneratorSignal();
            lockTrigger();
        }
        return;
    }
    if (cmd == QLatin1String("SOUR:PULS:DCYC")) {
        if (query) {
            text(number(m_genDuty));
        } else {
            bool ok = false;
            const double value = arg.toDouble(&ok);
            if (ok && std::isfinite(value) && value >= 0.0 && value <= 100.0)
                m_genDuty = value;
            else
                error(-222, QStringLiteral("Data out of range"));
            updateGeneratorSignal();
            lockTrigger();
        }
        return;
    }
    if (cmd == QLatin1String("SOUR:LEV:PROF")) {
        static const QStringList profiles = {"DED", "LOW", "HIGH", "CUST"};
        if (query) {
            text(m_genProfile);
        } else if (profiles.contains(arg.toUpper())) {
            m_genProfile = arg.toUpper();
            updateGeneratorSignal();
            lockTrigger();
        } else {
            error(-222, QStringLiteral("Data out of range"));
        }
        return;
    }
    if (cmd == QLatin1String("SOUR:LEV:LOW") || cmd == QLatin1String("SOUR:LEV:HIGH")) {
        const bool low = cmd.endsWith(QLatin1String("LOW"));
        int &target = low ? m_genLow : m_genHigh;
        if (query) {
            text(QString::number(target));
        } else {
            bool ok = false;
            const int value = arg.toInt(&ok);
            if (ok && value >= 0 && value <= 4095) {
                target = value;
                m_genProfile = QStringLiteral("CUST");
                updateGeneratorSignal();
                lockTrigger();
            } else {
                error(-222, QStringLiteral("Data out of range"));
            }
        }
        return;
    }
    if (cmd == QLatin1String("SOUR:SQU:DRIV")) {
        if (query) {
            text(m_genDrive);
        } else if (arg.compare(QLatin1String("FACT"), Qt::CaseInsensitive) == 0
                   || arg.compare(QLatin1String("PWM"), Qt::CaseInsensitive) == 0) {
            m_genDrive = arg.toUpper();
        } else {
            error(-222, QStringLiteral("Data out of range"));
        }
        return;
    }
    if (cmd == QLatin1String("SOUR:LEV:PATH")) {
        if (query)
            text(QStringLiteral("DAC"));
        return;
    }
    if (cmd == QLatin1String("OUTP")) {
        if (query) {
            text(m_genOut ? QStringLiteral("1") : QStringLiteral("0"));
        } else if (arg == QLatin1String("0") || arg == QLatin1String("1")) {
            m_genOut = arg == QLatin1String("1");
            lockTrigger();
        } else {
            error(-222, QStringLiteral("Data out of range"));
        }
        return;
    }
    if (cmd == QLatin1String("OUTP:STAR")) {
        if (query) {
            text(m_genStart);
        } else if (arg.compare(QLatin1String("OFF"), Qt::CaseInsensitive) == 0
                   || arg.compare(QLatin1String("REST"), Qt::CaseInsensitive) == 0) {
            m_genStart = arg.toUpper();
        } else {
            error(-222, QStringLiteral("Data out of range"));
        }
        return;
    }
    if (cmd == QLatin1String("SOUR:ARB:POIN")) {
        if (query) {
            text(QString::number(m_genArbPoints));
        } else {
            bool ok = false;
            const int points = arg.toInt(&ok);
            if (ok && points >= 0 && points <= 1024) {
                m_genArbPoints = points;
                if (m_genWave.size() != points * 2)
                    m_genWave = QByteArray(points * 2, '\0');
                updateGeneratorSignal();
                lockTrigger();
            } else {
                error(-222, QStringLiteral("Data out of range"));
            }
        }
        return;
    }
    if (cmd == QLatin1String("SOUR:ARB:DATA")) {
        if (query) {
            m_out += block(m_genWave);
        } else {
            error(-113, QStringLiteral("Undefined header"));
        }
        return;
    }

    // Channels.
    if (ch && cmd.startsWith(QLatin1String("CHAN"))) {
        const QString field = cmd.section(QLatin1Char(':'), 1, 1);
        Channel &c = m_ch[ch - 1];
        if (field == QLatin1String("DISP")) {
            if (query) {
                text(c.disp ? QStringLiteral("1") : QStringLiteral("0"));
            } else {
                c.disp = arg != QLatin1String("0") && arg.toUpper() != QLatin1String("OFF");
                lockTrigger();
            }
            return;
        }
        if (field == QLatin1String("SCAL")) {
            if (query) {
                text(number(c.vdiv));
            } else {
                const double v = arg.toDouble();
                if (v > 0.0)
                    c.vdiv = v;
            }
            return;
        }
        if (field == QLatin1String("OFFS")) {
            if (query)
                text(number(c.offs));
            else
                c.offs = arg.toDouble();
            return;
        }
        if (field == QLatin1String("COUP")) {
            if (query) {
                text(c.ac ? QStringLiteral("AC") : QStringLiteral("DC"));
            } else {
                c.ac = arg.startsWith(QLatin1String("AC"), Qt::CaseInsensitive);
                c.src.ac = c.ac;
                lockTrigger();
            }
            return;
        }
        if (field == QLatin1String("PROB")) {
            if (query)
                text(number(c.prob));
            else if (arg.toDouble() > 0.0)
                c.prob = arg.toDouble();
            return;
        }
        error(-113, QStringLiteral("Undefined header"));
        if (query)
            text(QStringLiteral("NAN"));
        return;
    }

    // Trigger.
    if (cmd == QLatin1String("TRIG:MODE")) {
        text(QStringLiteral("EDGE"));
        return;
    }
    if (cmd == QLatin1String("TRIG:STAT")) {
        text(m_running ? QStringLiteral("TD") : QStringLiteral("STOP"));
        return;
    }
    if (cmd == QLatin1String("TRIG:POS")) {
        if (query) {
            text(number(m_pos));
        } else {
            m_pos = qBound(0.0, arg.toDouble(), 100.0);
            lockTrigger();
        }
        return;
    }
    if (cmd == QLatin1String("TRIG:SWE")) {
        if (query) {
            static const char *const names[] = {"AUTO", "NORM", "SING"};
            text(QLatin1String(names[qBound(0, m_sweep, 2)]));
        } else {
            const QString v = arg.toUpper();
            m_sweep = v.startsWith(QLatin1String("NORM")) ? 1
                                                          : (v.startsWith(QLatin1String("SING")) ? 2 : 0);
        }
        return;
    }
    if (cmd.startsWith(QLatin1String("TRIG:EDGE:"))) {
        const QString field = cmd.mid(10);
        if (field == QLatin1String("SOUR")) {
            if (query) {
                text(QStringLiteral("CHAN%1").arg(m_trigSrc));
            } else {
                m_trigSrc = arg.contains(QLatin1Char('2')) ? 2 : 1;
                lockTrigger();
            }
            return;
        }
        if (field == QLatin1String("SLOP")) {
            if (query) {
                text(m_rising ? QStringLiteral("POS") : QStringLiteral("NEG"));
            } else {
                m_rising = !arg.startsWith(QLatin1String("NEG"), Qt::CaseInsensitive);
                lockTrigger();
            }
            return;
        }
        if (field == QLatin1String("LEV")) {
            if (query) {
                text(number(m_trigLevel));
            } else {
                m_trigLevel = arg.toDouble();
                lockTrigger();
            }
            return;
        }
        if (field == QLatin1String("NREJ")) {
            if (query) {
                text(m_nrej ? QStringLiteral("1") : QStringLiteral("0"));
            } else {
                m_nrej = arg != QLatin1String("0");
            }
            return;
        }
    }

    // Horizontal and acquisition.
    if (cmd == QLatin1String("TIM:SCAL")) {
        if (query) {
            text(number(m_scal));
        } else {
            const double v = arg.toDouble();
            if (v > 0.0)
                m_scal = v;
            lockTrigger();
        }
        return;
    }
    if (cmd == QLatin1String("TIM:OFFS")) {
        const double span = 10.0 * m_scal;
        if (span > 0.0) {
            m_pos = qBound(0.0, 50.0 - 100.0 * arg.toDouble() / span, 100.0);
            lockTrigger();
        }
        return;
    }
    if (cmd == QLatin1String("ACQ:MDEP")) {
        if (query) {
            text(QString::number(depth()));
        } else {
            m_depth = qBound(1024, arg.toInt(), kMaxDepth);
            m_stop = 0;
        }
        return;
    }
    if (cmd == QLatin1String("ACQ:SRAT")) {
        text(number(1.0 / baseInterval()));
        return;
    }
    if (cmd == QLatin1String("ACQ:ROLL")) {
        if (query)
            text(m_roll ? QStringLiteral("1") : QStringLiteral("0"));
        else
            m_roll = arg != QLatin1String("0");
        return;
    }
    if (cmd == QLatin1String("AUTOSCALE") && !query) {
        // Fit roughly four periods and five vertical divisions. Prefer a
        // connected generator over the independent demo signal.
        int source = 0;
        for (int i = 0; i < 2; ++i) {
            Channel &ch = m_ch[i];
            const SourceMetrics signal = sourceMetrics(i + 1);
            if (!ch.disp || !signal.live || signal.frequency <= 0 || signal.max <= signal.min)
                continue;
            ch.vdiv = qBound(0.001, (signal.max - signal.min) / 5.0, 100.0);
            ch.offs = (ch.ac ? signal.mean : 0.0) - (signal.min + signal.max) / 2;
            if (!source || (ch.src.generatorCoupled && !m_ch[source - 1].src.generatorCoupled))
                source = i + 1;
        }
        if (source) {
            m_trigSrc = source;
            m_trigLevel = -m_ch[source - 1].offs;
            m_scal = qBound(1e-8, 0.4 / sourceMetrics(source).frequency, 10.0);
            m_pos = 50;
            lockTrigger();
        }
        return;
    }
    if (cmd == QLatin1String("ACQ:SETT") && query) {
        QStringList fields{number(m_scal), QStringLiteral("EDGE"), QStringLiteral("CHAN%1").arg(m_trigSrc),
                           m_rising ? QStringLiteral("POS") : QStringLiteral("NEG"), number(m_trigLevel),
                           QString::number(int(m_nrej)), number(m_pos), {}, {}, {}};
        for (const Channel &ch : m_ch)
            fields << QString::number(int(ch.disp)) << (ch.ac ? QStringLiteral("AC") : QStringLiteral("DC"))
                   << number(ch.prob) << number(ch.vdiv) << number(ch.offs);
        fields << QStringLiteral("EDGE");
        text(fields.join(QLatin1Char('|')));
        return;
    }
    if (cmd == QLatin1String("ACQ:CONT")) {
        text(QStringLiteral("NAN"));
        return;
    }
    if (cmd == QLatin1String("MEAS:FCNT") || cmd == QLatin1String("MEAS:FCNT:QUAL")) {
        const SourceMetrics metrics = sourceMetrics(m_trigSrc);
        if (!metrics.live || metrics.frequency <= 0.0)
            text(QStringLiteral("NAN"));
        else if (cmd.endsWith(QLatin1String("QUAL")))
            text(QStringLiteral("CLEAN,0"));
        else
            text(number(metrics.frequency));
        return;
    }

    // Waveform transport.
    if (cmd == QLatin1String("WAV:MEAS")) {
        if (query)
            text(measureReply());
        return;
    }
    if (cmd == QLatin1String("WAV:SOUR")) {
        if (arg.contains(QLatin1Char('2')))
            m_sour = 2;
        else if (arg.contains(QLatin1Char('1')))
            m_sour = 1;
        return;
    }
    if (cmd == QLatin1String("WAV:MODE") || cmd == QLatin1String("WAV:FORM")
        || cmd == QLatin1String("WAV:POIN:MODE")) {
        if (query)
            text(cmd == QLatin1String("WAV:POIN:MODE") ? QStringLiteral("STR") : QStringLiteral("NAN"));
        return;
    }
    if (cmd == QLatin1String("WAV:POIN")) {
        if (query) {
            text(QString::number(m_poin));
        } else {
            m_poin = qMax(0, arg.toInt());
        }
        return;
    }
    if (cmd == QLatin1String("WAV:STAR")) {
        if (query) {
            text(QString::number(m_start));
        } else {
            m_start = qMax(1, arg.toInt());
        }
        return;
    }
    if (cmd == QLatin1String("WAV:STOP")) {
        m_stop = qMax(0, arg.toInt());
        return;
    }
    if (cmd == QLatin1String("WAV:SNAP")) {
        if (m_running) {
            ++m_seq;
            if (rolling()) {
                m_rollTime += kFrameStep;
                m_rollCount = qMin(m_depth, m_rollCount + kScreenRaw);
            }
            lockTrigger();
        }
        return;
    }
    if (cmd == QLatin1String("WAV:SEQ")) {
        text(QString::number(m_seq));
        return;
    }
    if (cmd == QLatin1String("WAV:PRE")) {
        text(preLine(m_sour, window(m_sour)));
        return;
    }
    if (cmd == QLatin1String("WAV:DATA")) {
        dataBlock(m_sour);
        return;
    }
    if (cmd == QLatin1String("WAV:FRAM") || cmd == QLatin1String("WAV:ENV")
        || cmd == QLatin1String("WAV:MEAS")) {
        text(QStringLiteral("NAN"));
        return;
    }

    // Run control.
    if (cmd == QLatin1String("RUN")) {
        m_running = true;
        return;
    }
    if (cmd == QLatin1String("STOP")) {
        m_running = false;
        return;
    }
    if (cmd == QLatin1String("SING") || cmd == QLatin1String("TFOR")) {
        m_running = false;
        return;
    }

    // Everything else is not served: a query answers NAN so the reply stream
    // stays aligned, a set queues the header error the firmware would raise.
    error(-113, QStringLiteral("Undefined header"));
    if (query)
        text(QStringLiteral("NAN"));
}
