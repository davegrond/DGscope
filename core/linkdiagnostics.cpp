#include "linkdiagnostics.h"

#include "devicestate.h"

#include <QStringList>
#include <QVersionNumber>

#include <atomic>
#include <cmath>
#include <iterator>

namespace linkdiagnostics {

namespace {

const char *const kCommands[kQueryCount] = {
    "*IDN?", "SYST:CAP?", "SYST:MODE?", "SYST:PERF?", "SYST:CLOC:MODE?"
};

QString clean(const QString &value)
{
    const QString text = value.trimmed();
    return text.compare(QLatin1String("NAN"), Qt::CaseInsensitive) == 0 ? QString() : text;
}

struct Idn {
    QString vendor;
    QString model;
    QString firmware;
    bool valid = false;
};

Idn parseIdn(const QString &answer)
{
    const QString text = clean(answer);
    if (text.isEmpty() || text.size() > 160)
        return {};
    for (const QChar ch : text) {
        if (ch.unicode() < 0x20 || ch.unicode() > 0x7e)
            return {};
    }
    const QStringList parts = text.split(QLatin1Char(','));
    if (parts.size() != 4)
        return {};

    Idn idn;
    idn.vendor = parts.at(0).trimmed();
    idn.model = parts.at(1).trimmed();
    idn.firmware = parts.at(3).trimmed();
    idn.valid = !idn.vendor.isEmpty() && !idn.model.isEmpty() && !idn.firmware.isEmpty();
    return idn;
}

QString firmwareNumber(const QString &firmware)
{
    const QString number = firmware.section(QLatin1Char(' '), -1).trimmed();
    return number.isEmpty() ? firmware : number;
}

} // namespace

QString checkName(Check check, bool english)
{
    switch (check) {
    case Check::Port:
        return english ? QStringLiteral("Port") : QStringLiteral("Poort");
    case Check::Open:
        return english ? QStringLiteral("Open") : QStringLiteral("Openen");
    case Check::Identity:
        return QStringLiteral("IDN");
    case Check::Firmware:
        return QStringLiteral("Firmware");
    case Check::Mode:
        return english ? QStringLiteral("Mode") : QStringLiteral("Modus");
    case Check::Clock:
        return english ? QStringLiteral("Clock") : QStringLiteral("Klok");
    case Check::Frames:
        return QStringLiteral("Frames");
    case Check::Count:
        break;
    }
    return {};
}

QString statusName(Status status, bool english)
{
    switch (status) {
    case Status::Pending:
        return english ? QStringLiteral("Checking…") : QStringLiteral("Bezig…");
    case Status::Pass:
        return QStringLiteral("OK");
    case Status::Warn:
        return english ? QStringLiteral("Warning") : QStringLiteral("Let op");
    case Status::Fail:
        return english ? QStringLiteral("Failed") : QStringLiteral("Fout");
    case Status::Skip:
        return english ? QStringLiteral("Skipped") : QStringLiteral("Overgeslagen");
    }
    return {};
}

QVector<Result> evaluate(const Snapshot &snapshot, bool english)
{
    const auto text = [english](const char *dutch, const char *translation) {
        return QString::fromUtf8(english ? translation : dutch);
    };

    QVector<Result> results;
    results.reserve(int(Check::Count));
    const auto add = [&results](Check check, Status status, const QString &detail) {
        results.append(Result{check, status, detail});
    };
    const auto skipRest = [&add, &text](int from, Status status) {
        static const Check rest[] = {Check::Open, Check::Identity, Check::Firmware,
                                     Check::Mode, Check::Clock, Check::Frames};
        for (int i = from; i < int(std::size(rest)); ++i)
            add(rest[i], status,
                status == Status::Pending ? text("Nog niet uitgevoerd.", "Not run yet.")
                                          : text("Overgeslagen.", "Skipped."));
    };

    const QString port = snapshot.port.trimmed();
    const bool portPresent = snapshot.portPresent && !port.isEmpty();
    if (port.isEmpty())
        add(Check::Port, Status::Fail, text("Geen poort geselecteerd.", "No port selected."));
    else if (!portPresent)
        add(Check::Port, Status::Fail,
            text("%1 is niet gevonden.", "%1 was not found.").arg(port));
    else
        add(Check::Port, Status::Pass,
            snapshot.reused ? text("%1 (bestaande verbinding)", "%1 (existing connection)").arg(port)
                            : port);

    if (!portPresent) {
        skipRest(0, Status::Skip);
        return results;
    }

    if (!snapshot.openError.isEmpty()) {
        add(Check::Open, Status::Fail, snapshot.openError);
        skipRest(1, Status::Skip);
        return results;
    }

    if (!snapshot.opened) {
        const bool pending = !snapshot.complete;
        add(Check::Open, pending ? Status::Pending : Status::Fail,
            pending ? text("Nog niet geopend.", "Not opened yet.")
                    : text("Niet geopend.", "Not opened."));
        skipRest(1, pending ? Status::Pending : Status::Skip);
        return results;
    }

    add(Check::Open, Status::Pass,
        snapshot.reused ? text("Bestaande verbinding.", "Existing connection.")
                        : text("Poort geopend.", "Port opened."));

    const Idn idn = parseIdn(snapshot.idn);
    if (idn.valid)
        add(Check::Identity, Status::Pass, idn.vendor + QLatin1Char(' ') + idn.model);
    else if (!snapshot.complete)
        add(Check::Identity, Status::Pending, text("Nog niet uitgevoerd.", "Not run yet."));
    else if (!snapshot.linkError.isEmpty())
        add(Check::Identity, Status::Fail, snapshot.linkError);
    else
        add(Check::Identity, Status::Fail,
            text("Geen geldig antwoord op *IDN?.", "No valid answer to *IDN?."));

    DeviceCaps caps;
    caps.parseCap(clean(snapshot.caps));
    const QString model = !caps.model.isEmpty() ? caps.model : idn.model;
    const QString firmware = !caps.fw.isEmpty() ? caps.fw : idn.firmware;
    if (model.isEmpty() && firmware.isEmpty()) {
        if (!snapshot.complete)
            add(Check::Firmware, Status::Pending, text("Nog niet uitgevoerd.", "Not run yet."));
        else if (!snapshot.linkError.isEmpty())
            add(Check::Firmware, Status::Fail, snapshot.linkError);
        else
            add(Check::Firmware, Status::Fail,
                text("Firmware niet bevestigd.", "Firmware not confirmed."));
    } else if (idn.valid && idn.vendor.compare(QLatin1String("OpenOSC"), Qt::CaseInsensitive) != 0) {
        add(Check::Firmware, Status::Fail,
            text("%1 is geen OpenOSC-firmware.", "%1 is not OpenOSC firmware.").arg(idn.vendor));
    } else if (firmware.isEmpty()) {
        add(Check::Firmware, Status::Warn,
            text("%1 · firmware onbekend", "%1 · firmware unknown").arg(model));
    } else {
        const QString label = firmware.startsWith(QLatin1String("OpenOSC"), Qt::CaseInsensitive)
            ? firmware
            : QStringLiteral("OpenOSC %1").arg(firmware);
        const QString detail = model.isEmpty() ? label : model + QStringLiteral(" · ") + label;
        const QVersionNumber version = QVersionNumber::fromString(firmwareNumber(firmware));
        if (!caps.cap && idn.valid) {
            add(Check::Firmware, Status::Warn,
                detail + text(" (geen SYST:CAP?)", " (no SYST:CAP?)"));
        } else if (version < QVersionNumber(0, 23, 0)) {
            add(Check::Firmware, Status::Warn,
                detail + text(" (ouder dan 0.23)", " (older than 0.23)"));
        } else {
            add(Check::Firmware, Status::Pass, detail);
        }
    }

    const QString mode = clean(snapshot.mode).toUpper();
    if (mode.isEmpty()) {
        if (!snapshot.complete)
            add(Check::Mode, Status::Pending, text("Nog niet uitgevoerd.", "Not run yet."));
        else if (!snapshot.linkError.isEmpty())
            add(Check::Mode, Status::Fail, snapshot.linkError);
        else
            add(Check::Mode, Status::Warn,
                text("Geen antwoord op SYST:MODE?; scope aangenomen.",
                     "No answer to SYST:MODE?; assuming scope."));
    } else if (mode == QLatin1String("SCOP") || mode == QLatin1String("DMM")
               || mode == QLatin1String("GEN")) {
        add(Check::Mode, Status::Pass, mode);
    } else {
        add(Check::Mode, Status::Fail,
            text("Onbekende modus: %1", "Unknown mode: %1").arg(mode));
    }

    const QString perf = clean(snapshot.perf);
    if (perf.isEmpty()) {
        if (!snapshot.complete)
            add(Check::Clock, Status::Pending, text("Nog niet uitgevoerd.", "Not run yet."));
        else if (!snapshot.linkError.isEmpty())
            add(Check::Clock, Status::Fail, snapshot.linkError);
        else
            add(Check::Clock, Status::Warn,
                text("Geen antwoord op SYST:PERF?.", "No answer to SYST:PERF?."));
    } else {
        const QStringList fields = perf.split(QLatin1Char(','));
        bool ok = false;
        const double hertz = fields.size() >= 2 ? fields.at(1).toDouble(&ok) : 0.0;
        if (!ok) {
            add(Check::Clock, Status::Fail,
                text("Onverwacht antwoord op SYST:PERF?.", "Unexpected answer to SYST:PERF?."));
        } else {
            QString detail = QString::number(hertz / 1e6, 'f', 3) + QStringLiteral(" MHz");
            const QString profile = clean(snapshot.clockMode);
            if (!profile.isEmpty())
                detail += text(" · profiel %1", " · profile %1").arg(profile);
            if (std::abs(hertz - 200e6) <= 0.5) {
                add(Check::Clock, Status::Pass, detail);
            } else {
                add(Check::Clock, Status::Warn,
                    detail + text("; USB-data vereist 200 MHz.",
                                  "; USB data requires 200 MHz."));
            }
        }
    }

    if (!snapshot.checkFrames) {
        add(Check::Frames, Status::Skip, text("Niet gecontroleerd.", "Not checked."));
    } else if (mode != QLatin1String("SCOP")) {
        add(Check::Frames, Status::Skip,
            text("Niet van toepassing in %1.", "Not applicable in %1.")
                .arg(mode.isEmpty() ? text("deze modus", "this mode") : mode));
    } else if (!snapshot.linkError.isEmpty() && !snapshot.frameSeen) {
        add(Check::Frames, Status::Fail, snapshot.linkError);
    } else if (snapshot.frameSeen) {
        add(Check::Frames, Status::Pass, text("Frames ontvangen.", "Frames received."));
    } else if (snapshot.complete) {
        add(Check::Frames, Status::Warn,
            text("Geen frames binnen de tijdslimiet.", "No frames within the time limit."));
    } else {
        add(Check::Frames, Status::Pending, text("Wachten op frames…", "Waiting for frames…"));
    }

    return results;
}

Session::Session(QString port, bool checkFrames)
    : m_checkFrames(checkFrames)
{
    static std::atomic<quint32> nextSession{0};
    const quint32 generation = nextSession.fetch_add(1, std::memory_order_relaxed);
    m_cookieBase = kCookieBase | (qint64(generation & 0xffffff) << 8);
    m_snapshot.port = port;
    m_snapshot.checkFrames = checkFrames;
}

Session::Start Session::start(bool portPresent, bool online)
{
    m_snapshot.portPresent = portPresent;
    if (m_snapshot.port.trimmed().isEmpty() || !portPresent) {
        m_done = true;
        return Start::Done;
    }
    if (online) {
        m_snapshot.opened = true;
        m_snapshot.reused = true;
        return Start::Queries;
    }
    return Start::Open;
}

std::optional<Session::Query> Session::nextQuery()
{
    if (!m_snapshot.opened || m_done || m_nextQuery >= kQueryCount)
        return std::nullopt;
    const int index = m_nextQuery++;
    return Query{m_cookieBase + index, QString::fromLatin1(kCommands[index])};
}

void Session::onOpened()
{
    if (m_done)
        return;
    m_snapshot.opened = true;
    m_snapshot.reused = false;
}

void Session::onOpenFailed(const QString &what)
{
    if (m_done)
        return;
    m_snapshot.openError = what;
    m_done = true;
}

void Session::onResponse(qint64 cookie, const QString &command, const QString &answer)
{
    if (!m_snapshot.opened || m_done || !ownsCookie(cookie))
        return;
    if (cookie < m_cookieBase || cookie >= m_cookieBase + m_nextQuery)
        return;
    const int index = int(cookie - m_cookieBase);
    if (m_answered[index] || command != QLatin1String(kCommands[index]))
        return;
    m_answers[index] = answer;
    m_answered[index] = true;
    for (bool answered : m_answered) {
        if (!answered)
            return;
    }
    finishQueries();
}

void Session::finishQueries()
{
    if (m_queriesSent)
        return;
    m_queriesSent = true;
    m_snapshot.idn = m_answers[0];
    m_snapshot.caps = m_answers[1];
    m_snapshot.mode = m_answers[2];
    m_snapshot.perf = m_answers[3];
    m_snapshot.clockMode = m_answers[4];
    const QString mode = clean(m_snapshot.mode).toUpper();
    if (m_checkFrames && mode == QLatin1String("SCOP")) {
        m_waitingFrames = true;
    } else {
        m_done = true;
    }
}

void Session::onLinkLost(const QString &what)
{
    if (m_done)
        return;
    m_snapshot.linkError = what;
    m_waitingFrames = false;
    m_done = true;
}

void Session::onFrameSeen()
{
    if (!m_waitingFrames)
        return;
    m_snapshot.frameSeen = true;
    m_waitingFrames = false;
    m_done = true;
}

void Session::onFrameTimeout()
{
    if (!m_waitingFrames)
        return;
    m_snapshot.frameSeen = false;
    m_waitingFrames = false;
    m_done = true;
}

QVector<Result> Session::results(bool english) const
{
    Snapshot snapshot = m_snapshot;
    snapshot.complete = m_done;
    return evaluate(snapshot, english);
}

} // namespace linkdiagnostics
