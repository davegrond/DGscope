#include "remotehub.h"

#include <QJsonArray>
#include <QTimer>
#include <cmath>

namespace {

QJsonObject ok(const QJsonObject &result)
{
    QJsonObject reply;
    reply.insert(QStringLiteral("ok"), true);
    reply.insert(QStringLiteral("result"), result);
    return reply;
}

// JSON has no use for more than a microvolt or a nanosecond of a value, and
// short numbers keep a 400-column frame small.
double clean(double value)
{
    if (!std::isfinite(value))
        return 0.0;
    return std::round(value * 1e6) / 1e6;
}

bool intArg(const QJsonObject &args, const QString &key, int *out)
{
    const QJsonValue value = args.value(key);
    if (!value.isDouble())
        return false;
    const double d = value.toDouble();
    if (!std::isfinite(d) || d != std::floor(d))
        return false;
    *out = int(d);
    return true;
}

bool numberArg(const QJsonObject &args, const QString &key, double *out)
{
    const QJsonValue value = args.value(key);
    if (!value.isDouble())
        return false;
    const double d = value.toDouble();
    if (!std::isfinite(d))
        return false;
    *out = d;
    return true;
}

bool boolArg(const QJsonObject &args, const QString &key, bool *out)
{
    const QJsonValue value = args.value(key);
    if (!value.isBool())
        return false;
    *out = value.toBool();
    return true;
}

// The firmware timebase is the 1-2-5 ladder from 10 ns to 20 s.
bool onLadder(double s)
{
    if (!(s >= 10e-9 && s <= 20.0))
        return false;
    const double magnitude = std::pow(10.0, std::floor(std::log10(s)));
    const double step = s / magnitude;
    return std::abs(step - 1.0) < 1e-6 || std::abs(step - 2.0) < 1e-6
           || std::abs(step - 5.0) < 1e-6;
}

const char *const kSweepNames[3] = {"auto", "normal", "single"};

// UI-lane tags for the instrument poll. Tags below 70 belong to the desktop
// panels, so a reply can be routed by tag alone.
constexpr int kModeTag = 70;
constexpr int kDmmTag = 71;
constexpr int kGenShapeTag = 72;
constexpr int kGenFreqTag = 73;
constexpr int kGenDutyTag = 74;
constexpr int kGenOutTag = 75;

} // namespace

RemoteHub::RemoteHub(QObject *parent)
    : QObject(parent)
{
    m_clock.start();
}

void RemoteHub::attachPump(FramePump *pump)
{
    if (!pump || m_pump)
        return;
    Q_ASSERT(pump->thread() == thread()); // direct calls below need one thread
    m_pump = pump;
    connect(pump, &FramePump::frame, this, &RemoteHub::onFrame);
    connect(pump, &FramePump::stateChanged, this, &RemoteHub::onState);
    connect(pump, &FramePump::measReady, this, &RemoteHub::measReady);
    connect(pump, &FramePump::reply, this, &RemoteHub::onPumpReply);
    m_state = pump->deviceState();

    // One poll clock for all three modes. In scope mode it costs one question
    // every two seconds; in DMM or generator mode the pump is stopped and the
    // lane is otherwise free.
    m_instrumentTimer = new QTimer(this);
    m_instrumentTimer->setInterval(250);
    connect(m_instrumentTimer, &QTimer::timeout, this, &RemoteHub::pollInstrument);
    m_instrumentTimer->start();
    // The first answer of the meter decides the first screen of the phone, so
    // ask once at once instead of waiting for the two-second mode tick.
    m_pump->requestLatest(kModeTag, QStringLiteral("SYST:MODE?"), false,
                          QStringLiteral("hub-mode"));
}

void RemoteHub::pollInstrument()
{
    if (!m_pump)
        return;
    ++m_pollTick;
    // A mode change on the meter is the slow signal; a reading or a generator
    // field is what the phone shows.
    if (m_pollTick % 8 == 0)
        m_pump->requestLatest(kModeTag, QStringLiteral("SYST:MODE?"), false,
                              QStringLiteral("hub-mode"));
    if (m_mode == QLatin1String("DMM")) {
        m_pump->requestLatest(kDmmTag, QStringLiteral("SYST:DMM:RES?"), false,
                              QStringLiteral("hub-dmm"));
    } else if (m_mode == QLatin1String("GEN")) {
        switch (m_pollTick % 4) {
        case 0:
            m_pump->requestLatest(kGenShapeTag, QStringLiteral("SOUR:FUNC?"), false,
                                  QStringLiteral("hub-shape"));
            break;
        case 1:
            m_pump->requestLatest(kGenFreqTag, QStringLiteral("SOUR:FREQ?"), false,
                                  QStringLiteral("hub-freq"));
            break;
        case 2:
            m_pump->requestLatest(kGenDutyTag, QStringLiteral("SOUR:PULS:DCYC?"), false,
                                  QStringLiteral("hub-duty"));
            break;
        default:
            m_pump->requestLatest(kGenOutTag, QStringLiteral("OUTP?"), false,
                                  QStringLiteral("hub-out"));
            break;
        }
    }
}

void RemoteHub::onPumpReply(int tag, const QString &text, const QByteArray &raw)
{
    Q_UNUSED(raw);
    const QString value = text.trimmed();
    switch (tag) {
    case kModeTag: {
        const QString mode = value.toUpper();
        if (mode != QLatin1String("SCOP") && mode != QLatin1String("DMM")
            && mode != QLatin1String("GEN"))
            return;
        if (mode == m_mode)
            return;
        m_mode = mode;
        m_dmm = DmmState();
        for (bool &known : m_genKnown)
            known = false;
        emit instrumentChanged();
        break;
    }
    case kDmmTag: {
        const QStringList p = value.split(QLatin1Char(','));
        if (p.size() < 10)
            return;
        bool fnOk = false;
        bool valueOk = false;
        bool healthOk = false;
        const int function = p.at(0).toInt(&fnOk);
        const double primary = p.at(1).toDouble(&valueOk);
        const int health = p.at(2).toInt(&healthOk);
        if (!fnOk || !healthOk)
            return;
        m_dmm.function = function;
        m_dmm.value = primary;
        m_dmm.valid = valueOk && std::isfinite(primary) && health == 0;
        m_dmm.health = health;
        m_dmm.secondary = p.at(3).toDouble();
        m_dmm.quantity = p.at(4).toInt();
        m_dmm.range = p.at(5).toInt();
        m_dmm.autoRange = p.at(6).toInt() != 0;
        m_dmm.hold = p.at(7).toInt() != 0;
        m_dmm.rel = p.at(8).toInt() != 0;
        m_dmm.seq = p.at(9).toLongLong();
        m_dmm.stampMs = m_clock.elapsed();
        emit instrumentChanged();
        break;
    }
    case kGenShapeTag:
        m_genShape = value.toUpper();
        m_genKnown[0] = true;
        emit instrumentChanged();
        break;
    case kGenFreqTag: {
        bool ok = false;
        const double hz = value.toDouble(&ok);
        if (!ok || !std::isfinite(hz) || hz <= 0.0)
            return;
        m_genFreq = hz;
        m_genKnown[1] = true;
        emit instrumentChanged();
        break;
    }
    case kGenDutyTag: {
        bool ok = false;
        const double duty = value.toDouble(&ok);
        if (!ok || !std::isfinite(duty))
            return;
        m_genDuty = duty;
        m_genKnown[2] = true;
        emit instrumentChanged();
        break;
    }
    case kGenOutTag:
        if (value != QLatin1String("0") && value != QLatin1String("1"))
            return;
        m_genOutput = value == QLatin1String("1");
        m_genKnown[3] = true;
        emit instrumentChanged();
        break;
    default:
        break;
    }
}

void RemoteHub::onFrame(const WaveFrame &f)
{
    m_frame = f;
    m_haveFrame = true;
    emit frameArrived(f);
}

void RemoteHub::onState(const DeviceState &s)
{
    m_state = s;
    emit stateChanged(s);
}

QJsonObject RemoteHub::error(Error code, const QString &message) const
{
    static const char *const kNames[] = {"",          "unknown_op", "bad_argument",
                                         "rate_limited", "no_frame", "not_attached",
                                         "command_failed"};
    QJsonObject e;
    e.insert(QStringLiteral("code"), QLatin1String(kNames[code]));
    e.insert(QStringLiteral("message"), message);
    QJsonObject reply;
    reply.insert(QStringLiteral("ok"), false);
    reply.insert(QStringLiteral("error"), e);
    return reply;
}

QStringList RemoteHub::opNames()
{
    return {QStringLiteral("status.get"),   QStringLiteral("state.get"),
            QStringLiteral("measure.get"),  QStringLiteral("lease.get"),
            QStringLiteral("lease.take"),   QStringLiteral("channel.set"),
            QStringLiteral("timebase.set"), QStringLiteral("trigger.set"),
            QStringLiteral("run.set"),      QStringLiteral("run"),
            QStringLiteral("stop"),         QStringLiteral("single"),
            QStringLiteral("autoscale"),    QStringLiteral("center"),
            QStringLiteral("mode.set"),     QStringLiteral("dmm.set"),
            QStringLiteral("generator.set")};
}

QJsonObject RemoteHub::instrument() const
{
    QJsonObject r;
    r.insert(QStringLiteral("mode"),
             m_mode == QLatin1String("DMM") ? QStringLiteral("dmm")
             : m_mode == QLatin1String("GEN") ? QStringLiteral("gen")
                                              : QStringLiteral("scope"));
    QJsonObject dmm;
    const bool fresh = m_dmm.stampMs >= 0 && m_clock.elapsed() - m_dmm.stampMs < 1500;
    dmm.insert(QStringLiteral("valid"), m_dmm.valid && fresh);
    dmm.insert(QStringLiteral("function"), m_dmm.function);
    dmm.insert(QStringLiteral("health"), m_dmm.health);
    dmm.insert(QStringLiteral("auto"), m_dmm.autoRange);
    dmm.insert(QStringLiteral("hold"), m_dmm.hold);
    dmm.insert(QStringLiteral("rel"), m_dmm.rel);
    dmm.insert(QStringLiteral("seq"), double(m_dmm.seq));
    if (m_dmm.valid && fresh) {
        dmm.insert(QStringLiteral("value"), clean(m_dmm.value));
        dmm.insert(QStringLiteral("secondary"), clean(m_dmm.secondary));
        dmm.insert(QStringLiteral("quantity"), m_dmm.quantity);
        dmm.insert(QStringLiteral("range"), m_dmm.range);
    }
    r.insert(QStringLiteral("dmm"), dmm);

    QJsonObject gen;
    if (m_genKnown[0])
        gen.insert(QStringLiteral("shape"), m_genShape);
    if (m_genKnown[1])
        gen.insert(QStringLiteral("frequency"), clean(m_genFreq));
    if (m_genKnown[2])
        gen.insert(QStringLiteral("duty"), clean(m_genDuty));
    if (m_genKnown[3])
        gen.insert(QStringLiteral("output"), m_genOutput);
    r.insert(QStringLiteral("gen"), gen);
    return r;
}

QString RemoteHub::leaseOwner() const
{
    return leaseRemainingMs() > 0 ? m_leaseOwner : QString();
}

int RemoteHub::leaseRemainingMs() const
{
    if (m_leaseOwner.isEmpty() || m_leaseTime < 0)
        return 0;
    const qint64 age = m_clock.elapsed() - m_leaseTime;
    if (age < 0 || age >= kLeaseMs)
        return 0;
    return int(kLeaseMs - age);
}

bool RemoteHub::takeWrite(const QString &clientId, QJsonObject *reply)
{
    const qint64 now = m_clock.elapsed();
    ClientWindow &window = m_clients[clientId];
    while (!window.writes.isEmpty() && window.writes.first() <= now - 1000)
        window.writes.removeFirst();
    if (window.writes.size() >= kMaxWritesPerSecond) {
        *reply = error(RateLimited, QStringLiteral("more than %1 writes per second")
                                        .arg(kMaxWritesPerSecond));
        return false;
    }
    window.writes.append(now);
    window.lastWriteMs = now;
    m_leaseOwner = clientId; // newest writer wins
    m_leaseTime = now;
    return true;
}

QJsonObject RemoteHub::status() const
{
    QJsonObject r;
    const DeviceCaps caps = m_pump ? m_pump->deviceCaps() : DeviceCaps();
    r.insert(QStringLiteral("model"), caps.model);
    r.insert(QStringLiteral("firmware"), caps.fw);
    r.insert(QStringLiteral("running"), m_pump ? m_pump->deviceRunning() : false);
    r.insert(QStringLiteral("autoscaling"), m_pump ? m_pump->autoScaling() : false);
    r.insert(QStringLiteral("timebase"), clean(m_pump ? m_pump->timeScale() : 0.0));
    r.insert(QStringLiteral("sample_rate"), clean(m_state.tele.srat));
    r.insert(QStringLiteral("memory_depth"), m_state.tele.mdep);
    r.insert(QStringLiteral("rolling"), m_state.tele.roll);
    r.insert(QStringLiteral("frame_available"), m_haveFrame && m_frame.ch[0].valid);
    r.insert(QStringLiteral("frame_seq"), m_frame.seq);
    QJsonObject control;
    control.insert(QStringLiteral("owner"), leaseOwner());
    control.insert(QStringLiteral("remaining_ms"), leaseRemainingMs());
    r.insert(QStringLiteral("control"), control);
    return r;
}

QJsonObject RemoteHub::settings() const
{
    QJsonObject r;
    QJsonArray channels;
    for (int i = 0; i < 2; ++i) {
        const ChannelState &cs = m_state.ch[i];
        QJsonObject ch;
        ch.insert(QStringLiteral("channel"), i + 1);
        ch.insert(QStringLiteral("display"), cs.disp);
        ch.insert(QStringLiteral("vdiv"), clean(cs.scal));
        ch.insert(QStringLiteral("offset"), clean(cs.offs));
        ch.insert(QStringLiteral("coupling"), cs.ac ? QStringLiteral("AC") : QStringLiteral("DC"));
        ch.insert(QStringLiteral("probe"), clean(cs.prob));
        channels.append(ch);
    }
    const TriggerState &t = m_state.trig;
    QJsonObject trig;
    trig.insert(QStringLiteral("source"), t.source);
    trig.insert(QStringLiteral("slope"), t.rising ? QStringLiteral("rising")
                                                  : QStringLiteral("falling"));
    trig.insert(QStringLiteral("level"), clean(t.level));
    trig.insert(QStringLiteral("sweep"), QLatin1String(kSweepNames[qBound(0, t.sweep, 2)]));
    trig.insert(QStringLiteral("noise_reject"), t.nrej);
    r.insert(QStringLiteral("channels"), channels);
    r.insert(QStringLiteral("trigger"), trig);
    r.insert(QStringLiteral("timebase"), clean(m_pump ? m_pump->timeScale() : 0.0));
    r.insert(QStringLiteral("running"), m_pump ? m_pump->deviceRunning() : false);
    r.insert(QStringLiteral("autoscaling"), m_pump ? m_pump->autoScaling() : false);
    return r;
}

QJsonObject RemoteHub::frame(int channel, int columns) const
{
    channel = qBound(1, channel, 2);
    columns = qBound(1, columns, kMaxColumns);
    const ChannelFrame &cf = m_frame.ch[channel - 1];
    QJsonObject r;
    r.insert(QStringLiteral("channel"), channel);
    r.insert(QStringLiteral("seq"), m_frame.seq);
    r.insert(QStringLiteral("running"), m_frame.running);
    r.insert(QStringLiteral("t0"), clean(cf.xorig));
    r.insert(QStringLiteral("dt"), clean(cf.xinc));
    r.insert(QStringLiteral("vdiv"), clean(cf.vdiv));
    r.insert(QStringLiteral("offset"), clean(cf.offs));

    QJsonArray lows;
    QJsonArray highs;
    const int n = cf.v.size();
    const bool available = m_haveFrame && cf.valid && n > 0;
    if (!available) {
        r.insert(QStringLiteral("available"), false);
        r.insert(QStringLiteral("columns"), 0);
        r.insert(QStringLiteral("min"), lows);
        r.insert(QStringLiteral("max"), highs);
        return r;
    }
    const bool peak = cf.isPeak();
    for (int c = 0; c < columns; ++c) {
        int first = int(qint64(c) * n / columns);
        int last = int(qint64(c + 1) * n / columns);
        last = qBound(first + 1, last, n);
        float lo = cf.v.at(first);
        float hi = peak ? qMax(cf.v.at(first), cf.vHi.at(first)) : cf.v.at(first);
        for (int i = first; i < last; ++i) {
            lo = qMin(lo, cf.v.at(i));
            hi = qMax(hi, peak ? qMax(cf.v.at(i), cf.vHi.at(i)) : cf.v.at(i));
        }
        lows.append(clean(lo));
        highs.append(clean(hi));
    }
    r.insert(QStringLiteral("available"), true);
    r.insert(QStringLiteral("columns"), columns);
    r.insert(QStringLiteral("min"), lows);
    r.insert(QStringLiteral("max"), highs);
    return r;
}

QJsonObject RemoteHub::execute(const QString &clientId, const QString &op,
                               const QJsonObject &args)
{
    if (!m_pump)
        return error(NotAttached, QStringLiteral("the hub has no frame pump"));
    const QString client = clientId.isEmpty() ? QStringLiteral("anonymous") : clientId;

    if (op == QLatin1String("status.get"))
        return ok(status());
    if (op == QLatin1String("state.get"))
        return ok(settings());
    if (op == QLatin1String("lease.get")) {
        QJsonObject r;
        r.insert(QStringLiteral("owner"), leaseOwner());
        r.insert(QStringLiteral("remaining_ms"), leaseRemainingMs());
        return ok(r);
    }
    if (op == QLatin1String("lease.take")) {
        m_leaseOwner = client;
        m_leaseTime = m_clock.elapsed();
        QJsonObject r;
        r.insert(QStringLiteral("owner"), client);
        r.insert(QStringLiteral("expires_ms"), kLeaseMs);
        return ok(r);
    }
    QJsonObject result;
    if (op == QLatin1String("mode.set")) {
        QString mode = args.value(QStringLiteral("mode")).toString().trimmed().toUpper();
        if (mode == QLatin1String("SCOPE"))
            mode = QStringLiteral("SCOP");
        if (mode != QLatin1String("SCOP") && mode != QLatin1String("DMM")
            && mode != QLatin1String("GEN"))
            return error(BadArgument, QStringLiteral("mode is scope, dmm or gen"));
        QJsonObject refusal;
        if (!takeWrite(client, &refusal))
            return refusal;
        m_pump->sendCommand(QStringLiteral("SYST:MODE %1").arg(mode));
        result.insert(QStringLiteral("accepted"), true);
        result.insert(QStringLiteral("mode"), mode.toLower());
        emit wrote(client, op);
        return ok(result);
    } else if (op == QLatin1String("dmm.set")) {
        QVector<QString> commands;
        if (args.contains(QStringLiteral("function"))) {
            static const char *const kFunctions[] = {
                "CONF:VOLT:DC", "CONF:VOLT:AC", "CONF:RES",    "CONF:CONT",
                "CONF:DIOD",    "CONF:CAP",     "CONF:CURR:DC", "CONF:CURR:AC",
                "CONF:MVOL:DC", "CONF:MVOL:AC", "CONF:MCUR:DC", "CONF:MCUR:AC",
                "CONF:TEMP"};
            int function = -1;
            if (!intArg(args, QStringLiteral("function"), &function) || function < 0
                || function >= 13)
                return error(BadArgument, QStringLiteral("function must be 0 to 12"));
            commands.append(QLatin1String(kFunctions[function]));
        }
        if (args.contains(QStringLiteral("auto"))) {
            bool on = false;
            if (!boolArg(args, QStringLiteral("auto"), &on))
                return error(BadArgument, QStringLiteral("auto must be true or false"));
            commands.append(QStringLiteral("AUTO %1").arg(on ? 1 : 0));
        }
        if (args.contains(QStringLiteral("hold"))) {
            bool on = false;
            if (!boolArg(args, QStringLiteral("hold"), &on))
                return error(BadArgument, QStringLiteral("hold must be true or false"));
            commands.append(QStringLiteral("SYST:DMM:HOLD %1").arg(on ? 1 : 0));
        }
        if (args.contains(QStringLiteral("rel"))) {
            bool on = false;
            if (!boolArg(args, QStringLiteral("rel"), &on))
                return error(BadArgument, QStringLiteral("rel must be true or false"));
            commands.append(QStringLiteral("SYST:DMM:REL %1").arg(on ? 1 : 0));
        }
        if (commands.isEmpty())
            return error(BadArgument,
                         QStringLiteral("give at least one of function, auto, hold, rel"));
        QJsonObject refusal;
        if (!takeWrite(client, &refusal))
            return refusal;
        for (const QString &command : commands)
            m_pump->sendCommand(command);
        result.insert(QStringLiteral("accepted"), true);
        emit wrote(client, op);
        return ok(result);
    } else if (op == QLatin1String("generator.set")) {
        QVector<QString> commands;
        if (args.contains(QStringLiteral("frequency"))) {
            double hz = 0.0;
            if (!numberArg(args, QStringLiteral("frequency"), &hz) || hz <= 0.0)
                return error(BadArgument, QStringLiteral("frequency must be positive"));
            commands.append(QStringLiteral("SOUR:FREQ %1").arg(hz, 0, 'f', 3));
        }
        if (args.contains(QStringLiteral("shape"))) {
            const QString shape = args.value(QStringLiteral("shape")).toString().trimmed().toUpper();
            if (!QStringList{QStringLiteral("SIN"), QStringLiteral("SQU"), QStringLiteral("TRI"),
                             QStringLiteral("HALF"), QStringLiteral("POS"),
                             QStringLiteral("RAMP")}
                     .contains(shape))
                return error(BadArgument,
                             QStringLiteral("shape is SIN, SQU, TRI, HALF, POS or RAMP"));
            commands.append(QStringLiteral("SOUR:FUNC %1").arg(shape));
        }
        if (args.contains(QStringLiteral("duty"))) {
            double duty = 0.0;
            if (!numberArg(args, QStringLiteral("duty"), &duty) || duty < 0.0 || duty > 100.0)
                return error(BadArgument, QStringLiteral("duty must be 0 to 100"));
            commands.append(QStringLiteral("SOUR:PULS:DCYC %1").arg(duty, 0, 'f', 1));
        }
        if (args.contains(QStringLiteral("output"))) {
            bool on = false;
            if (!boolArg(args, QStringLiteral("output"), &on))
                return error(BadArgument, QStringLiteral("output must be true or false"));
            commands.append(QStringLiteral("OUTP %1").arg(on ? 1 : 0));
        }
        if (commands.isEmpty())
            return error(BadArgument,
                         QStringLiteral("give at least one of frequency, shape, duty, output"));
        QJsonObject refusal;
        if (!takeWrite(client, &refusal))
            return refusal;
        for (const QString &command : commands)
            m_pump->sendCommand(command);
        result.insert(QStringLiteral("accepted"), true);
        emit wrote(client, op);
        return ok(result);
    } else if (op == QLatin1String("measure.get")) {
        int only = 0;
        if (args.contains(QStringLiteral("channel"))
            && (!intArg(args, QStringLiteral("channel"), &only) || only < 0 || only > 2))
            return error(BadArgument, QStringLiteral("channel must be 1 or 2"));
        struct Field {
            meas::Kind kind;
            const char *name;
        };
        static const Field kFields[] = {{meas::Vpp, "vpp"},       {meas::Rms, "vrms"},
                                        {meas::Mean, "mean"},     {meas::Min, "min"},
                                        {meas::Max, "max"},       {meas::Freq, "frequency"},
                                        {meas::Period, "period"}, {meas::Duty, "duty"}};
        QJsonArray list;
        for (int i = 0; i < 2; ++i) {
            if (only != 0 && i != only - 1)
                continue;
            const meas::Result &res = m_meas[i];
            QJsonObject m;
            m.insert(QStringLiteral("channel"), i + 1);
            m.insert(QStringLiteral("valid"), res.valid);
            for (const Field &f : kFields) {
                if (res.has(f.kind))
                    m.insert(QLatin1String(f.name), clean(res.v[f.kind]));
            }
            list.append(m);
        }
        QJsonObject r;
        r.insert(QStringLiteral("channels"), list);
        return ok(r);
    }

    if (!opNames().contains(op))
        return error(UnknownOp, QStringLiteral("unknown op: %1").arg(op));

    if (op == QLatin1String("channel.set")) {
        int ch = 0;
        if (!intArg(args, QStringLiteral("channel"), &ch) || ch < 1 || ch > 2)
            return error(BadArgument, QStringLiteral("channel must be 1 or 2"));
        struct Set {
            int field;
            double value;
        };
        QVector<Set> sets;
        if (args.contains(QStringLiteral("vdiv"))) {
            double v = 0.0;
            if (!numberArg(args, QStringLiteral("vdiv"), &v) || v <= 0.0)
                return error(BadArgument, QStringLiteral("vdiv must be positive"));
            sets.append({DeviceState::Scal, v});
        }
        if (args.contains(QStringLiteral("offset"))) {
            double v = 0.0;
            if (!numberArg(args, QStringLiteral("offset"), &v))
                return error(BadArgument, QStringLiteral("offset must be a number"));
            sets.append({DeviceState::Offs, v});
        }
        if (args.contains(QStringLiteral("coupling"))) {
            const QJsonValue value = args.value(QStringLiteral("coupling"));
            bool ac = false;
            if (value.isBool()) {
                ac = value.toBool();
            } else if (value.isString()) {
                const QString s = value.toString().trimmed().toUpper();
                if (s == QLatin1String("AC"))
                    ac = true;
                else if (s != QLatin1String("DC"))
                    return error(BadArgument, QStringLiteral("coupling is AC or DC"));
            } else {
                return error(BadArgument, QStringLiteral("coupling is AC or DC"));
            }
            sets.append({DeviceState::Coup, ac ? 1.0 : 0.0});
        }
        if (args.contains(QStringLiteral("display"))) {
            bool on = true;
            if (!boolArg(args, QStringLiteral("display"), &on))
                return error(BadArgument, QStringLiteral("display must be true or false"));
            sets.append({DeviceState::Disp, on ? 1.0 : 0.0});
        }
        if (sets.isEmpty())
            return error(BadArgument,
                         QStringLiteral("give at least one of vdiv, offset, coupling, display"));
        QJsonObject refusal;
        if (!takeWrite(client, &refusal))
            return refusal;
        for (const Set &s : sets)
            m_pump->setChannelValue(ch, s.field, s.value);
        result.insert(QStringLiteral("channel"), ch);
        result.insert(QStringLiteral("accepted"), true);
    } else if (op == QLatin1String("timebase.set")) {
        double s = 0.0;
        if (!numberArg(args, QStringLiteral("s_div"), &s))
            return error(BadArgument, QStringLiteral("s_div must be a number"));
        if (!onLadder(s))
            return error(BadArgument, QStringLiteral("s_div must be on the 1-2-5 ladder, "
                                                    "10 ns to 20 s"));
        QJsonObject refusal;
        if (!takeWrite(client, &refusal))
            return refusal;
        m_pump->stepTimeScale(s);
        result.insert(QStringLiteral("s_div"), clean(s));
        result.insert(QStringLiteral("accepted"), true);
    } else if (op == QLatin1String("trigger.set")) {
        struct Set {
            int field;
            double value;
        };
        QVector<Set> sets;
        if (args.contains(QStringLiteral("source"))) {
            int src = 0;
            if (!intArg(args, QStringLiteral("source"), &src) || src < 1 || src > 2)
                return error(BadArgument, QStringLiteral("source must be 1 or 2"));
            sets.append({DeviceState::TSour, double(src)});
        }
        if (args.contains(QStringLiteral("slope"))) {
            const QJsonValue value = args.value(QStringLiteral("slope"));
            bool rising = true;
            if (value.isBool()) {
                rising = value.toBool();
            } else if (value.isString()) {
                const QString s = value.toString().trimmed().toLower();
                if (s == QLatin1String("falling") || s == QLatin1String("neg"))
                    rising = false;
                else if (s != QLatin1String("rising") && s != QLatin1String("pos"))
                    return error(BadArgument,
                                 QStringLiteral("slope is rising or falling"));
            } else {
                return error(BadArgument, QStringLiteral("slope is rising or falling"));
            }
            sets.append({DeviceState::TSlop, rising ? 1.0 : 0.0});
        }
        if (args.contains(QStringLiteral("level"))) {
            double v = 0.0;
            if (!numberArg(args, QStringLiteral("level"), &v))
                return error(BadArgument, QStringLiteral("level must be a number"));
            sets.append({DeviceState::TLev, v});
        }
        if (args.contains(QStringLiteral("sweep"))) {
            const QJsonValue value = args.value(QStringLiteral("sweep"));
            int sweep = -1;
            if (value.isDouble()) {
                double d = value.toDouble();
                if (std::isfinite(d) && d == std::floor(d) && d >= 0.0 && d <= 2.0)
                    sweep = int(d);
            } else if (value.isString()) {
                sweep = QStringList({QStringLiteral("auto"), QStringLiteral("normal"),
                                     QStringLiteral("single")})
                            .indexOf(value.toString().trimmed().toLower());
            }
            if (sweep < 0)
                return error(BadArgument, QStringLiteral("sweep is auto, normal or single"));
            sets.append({DeviceState::TSwe, double(sweep)});
        }
        if (args.contains(QStringLiteral("noise_reject"))) {
            bool on = false;
            if (!boolArg(args, QStringLiteral("noise_reject"), &on))
                return error(BadArgument,
                             QStringLiteral("noise_reject must be true or false"));
            sets.append({DeviceState::TNrej, on ? 1.0 : 0.0});
        }
        if (sets.isEmpty())
            return error(BadArgument,
                         QStringLiteral("give at least one trigger field"));
        QJsonObject refusal;
        if (!takeWrite(client, &refusal))
            return refusal;
        for (const Set &s : sets)
            m_pump->setTriggerValue(s.field, s.value);
        result.insert(QStringLiteral("accepted"), true);
    } else if (op == QLatin1String("run.set") || op == QLatin1String("run")
               || op == QLatin1String("stop")) {
        bool run = true;
        if (op == QLatin1String("stop"))
            run = false;
        else if (op == QLatin1String("run.set")
                 && !boolArg(args, QStringLiteral("run"), &run))
            return error(BadArgument, QStringLiteral("run must be true or false"));
        QJsonObject refusal;
        if (!takeWrite(client, &refusal))
            return refusal;
        m_pump->runStop(run);
        result.insert(QStringLiteral("running"), run);
        result.insert(QStringLiteral("accepted"), true);
    } else if (op == QLatin1String("single") || op == QLatin1String("autoscale")
               || op == QLatin1String("center")) {
        QJsonObject refusal;
        if (!takeWrite(client, &refusal))
            return refusal;
        if (op == QLatin1String("single"))
            m_pump->arm();
        else if (op == QLatin1String("autoscale"))
            m_pump->autoScale();
        else
            m_pump->center();
        result.insert(QStringLiteral("op"), op);
        result.insert(QStringLiteral("accepted"), true);
    } else {
        return error(UnknownOp, QStringLiteral("unknown op: %1").arg(op));
    }
    emit wrote(client, op);
    return ok(result);
}
