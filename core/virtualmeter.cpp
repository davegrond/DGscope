#include "virtualmeter.h"

#include "measure.h"

#include <QTimer>

#include <algorithm>
#include <cmath>

namespace {

constexpr double kPi = 3.14159265358979323846;
// Codes per vertical division the pump uses (format.hpp: 256 codes = 8 divs).
constexpr double kCodesPerDiv = 80.0 / 3.0;
// Raw samples across the ten-division screen; the record is 16.384 screens.
constexpr int kScreenRaw = 4000;
constexpr double kFrameStep = 1.0 / 60.0; // virtual clock step per SNAP in roll
constexpr int kMaxDepth = 524288;

double wrap01(double v)
{
    v -= std::floor(v);
    return v < 0.0 ? v + 1.0 : v;
}

double waveformAt(VirtualSource::Waveform waveform, double cycles)
{
    const double p = wrap01(cycles);
    switch (waveform) {
    case VirtualSource::Square:
        return p < 0.5 ? 1.0 : -1.0;
    case VirtualSource::Triangle:
        // Peaks at a quarter and three quarters; crosses zero at 0 and 0.5.
        return 1.0 - 4.0 * std::abs(wrap01(p + 0.25) - 0.5);
    case VirtualSource::Sawtooth:
        return 2.0 * p - 1.0;
    case VirtualSource::Sine:
        break;
    }
    return std::sin(2.0 * kPi * p);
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
    lockTrigger();
}

void VirtualMeter::setSource(int channel, const VirtualSource &source)
{
    if (channel < 1 || channel > 2)
        return;
    Channel &ch = m_ch[channel - 1];
    ch.src = source;
    lockTrigger();
}

VirtualSource VirtualMeter::source(int channel) const
{
    return channel >= 1 && channel <= 2 ? m_ch[channel - 1].src : VirtualSource{};
}

void VirtualMeter::receive(const QByteArray &bytes)
{
    m_in += bytes;
    int nl = m_in.indexOf('\n');
    while (nl >= 0) {
        QByteArray line = m_in.left(nl);
        m_in.remove(0, nl + 1);
        if (line.endsWith('\r'))
            line.chop(1);
        const QString command = QString::fromUtf8(line).trimmed();
        if (!command.isEmpty())
            handleLine(command);
        nl = m_in.indexOf('\n');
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

double VirtualMeter::baseInterval() const
{
    return qMax(1e-12, 10.0 * m_scal / double(kScreenRaw));
}

int VirtualMeter::recordCount() const
{
    if (rolling())
        return m_rollCount > 0 ? m_rollCount : qMin(kScreenRaw, m_depth);
    return qMax(1, m_depth);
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
    return ch.disp && ch.src.enabled && ch.src.amplitude > 0.0 && ch.src.frequency > 0.0;
}

double VirtualMeter::channelLevel(int channel) const
{
    // Volts the trigger comparator sees: the DC level is removed by AC coupling.
    return m_ch[channel - 1].ac ? 0.0 : m_ch[channel - 1].src.dc;
}

void VirtualMeter::lockTrigger()
{
    m_phase = 0.0;
    if (rolling() || !triggerEnabled())
        return;
    const Channel &ch = m_ch[qBound(1, m_trigSrc, 2) - 1];
    const VirtualSource &src = ch.src;
    const double level = channelLevel(m_trigSrc);
    const double u = qBound(-1.0, (m_trigLevel - level) / src.amplitude, 1.0);
    double cycles = 0.0; // fraction of a period at the trigger crossing
    switch (src.waveform) {
    case VirtualSource::Square:
        cycles = m_rising ? 0.0 : 0.5;
        break;
    case VirtualSource::Triangle:
        cycles = m_rising ? u / 4.0 : 0.5 - u / 4.0;
        break;
    case VirtualSource::Sawtooth:
        cycles = m_rising ? (u + 1.0) / 2.0 : 0.0;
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
    return (double(rawIndex) - m_pos / 100.0 * double(m_depth)) * interval;
}

double VirtualMeter::sample(int channel, double time) const
{
    const Channel &ch = m_ch[channel - 1];
    const VirtualSource &src = ch.src;
    double volts = src.dc;
    if (src.enabled && src.amplitude > 0.0 && src.frequency > 0.0) {
        const double cycles = src.frequency * (time + m_phase) + src.phase / 360.0;
        volts += src.amplitude * waveformAt(src.waveform, cycles);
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
    const VirtualSource &src = ch.src;
    const bool live = src.enabled && src.amplitude > 0.0 && src.frequency > 0.0;
    const double amp = live ? std::abs(src.amplitude) : 0.0;
    const double hz = live ? std::abs(src.frequency) : 0.0;
    const double level = ch.ac ? 0.0 : src.dc;
    double acRms = amp / std::sqrt(2.0);
    if (src.waveform == VirtualSource::Square)
        acRms = amp;
    else if (src.waveform == VirtualSource::Triangle || src.waveform == VirtualSource::Sawtooth)
        acRms = amp / std::sqrt(3.0);
    const double rms = std::sqrt(level * level + acRms * acRms);
    QStringList fields;
    fields.reserve(meas::Count + 2);
    for (int i = 0; i < meas::Count; ++i) {
        switch (meas::Kind(i)) {
        case meas::Freq: fields << (hz > 0.0 ? number(hz) : QStringLiteral("NAN")); break;
        case meas::Vpp: fields << number(2.0 * amp); break;
        case meas::Rms: fields << number(rms); break;
        case meas::Period: fields << (hz > 0.0 ? number(1.0 / hz) : QStringLiteral("NAN")); break;
        case meas::Mean: fields << number(level); break;
        case meas::Min: fields << number(level - amp); break;
        case meas::Max: fields << number(level + amp); break;
        case meas::AcRms: fields << number(acRms); break;
        case meas::Duty: fields << number(50.0); break;
        case meas::Pulses: fields << QStringLiteral("NAN"); break;
        case meas::Off: fields << number(level); break;
        case meas::Fc: fields << (hz > 0.0 ? number(hz) : QStringLiteral("NAN")); break;
        case meas::Amp: fields << number(amp); break;
        case meas::Top: fields << number(level + amp); break;
        case meas::Bot: fields << number(level - amp); break;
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
            text(QStringLiteral("SCOP"));
        } else if (arg.toUpper() != QLatin1String("SCOP")) {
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
            text(QString::number(m_depth));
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
    if (cmd == QLatin1String("ACQ:SETT") || cmd == QLatin1String("ACQ:CONT")) {
        text(QStringLiteral("NAN"));
        return;
    }
    if (cmd == QLatin1String("MEAS:FCNT") || cmd == QLatin1String("MEAS:FCNT:QUAL")) {
        const VirtualSource &src = m_ch[m_trigSrc - 1].src;
        if (!src.enabled || src.frequency <= 0.0)
            text(QStringLiteral("NAN"));
        else if (cmd.endsWith(QLatin1String("QUAL")))
            text(QStringLiteral("CLEAN,0"));
        else
            text(number(src.frequency));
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
