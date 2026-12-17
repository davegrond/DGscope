#pragma once

#include <QString>
#include <QVector>

#include <optional>

namespace linkdiagnostics {

enum class Check { Port, Open, Identity, Firmware, Mode, Clock, Frames, Count };
enum class Status { Pending, Pass, Warn, Fail, Skip };

struct Result {
    Check check = Check::Port;
    Status status = Status::Pending;
    QString detail;
};

// Raw answers for one diagnosis. evaluate() is pure, so the table-driven tests
// can cover every check without a meter.
struct Snapshot {
    QString port;
    bool portPresent = false;
    bool opened = false;
    bool reused = false;
    bool complete = false;
    QString openError;
    QString linkError;
    QString idn;
    QString caps;
    QString mode;
    QString perf;
    QString clockMode;
    bool checkFrames = true;
    bool frameSeen = false;
};

QString checkName(Check check, bool english);
QString statusName(Status status, bool english);
QVector<Result> evaluate(const Snapshot &snapshot, bool english);

// The app's manual queries use small incrementing cookies and FramePump uses
// an 8-bit tag. Keep diagnostics in a separate 64-bit range.
constexpr qint64 kCookieBase = qint64(0x4C4E4B44) << 32; // "LNKD"
constexpr int kQueryCount = 5;

// The high word identifies diagnostics. The low word contains a session
// number and an 8-bit query index so delayed replies cannot satisfy a retry.
inline bool ownsCookie(qint64 cookie)
{
    return (quint64(cookie) >> 32) == (quint64(kCookieBase) >> 32)
        && (cookie & 0xff) < kQueryCount;
}

class Session {
public:
    struct Query {
        qint64 cookie = 0;
        QString command;
    };
    enum class Start { Open, Queries, Done };

    Session(QString port, bool checkFrames);

    // online=true reuses the open link; otherwise the caller opens the port
    // through the normal wantOpen flow.
    Start start(bool portPresent, bool online);
    std::optional<Query> nextQuery();
    void onOpened();
    void onOpenFailed(const QString &what);
    void onResponse(qint64 cookie, const QString &command, const QString &answer);
    void onLinkLost(const QString &what);
    void onFrameSeen();
    void onFrameTimeout();

    bool done() const { return m_done; }
    bool waitingForFrames() const { return m_waitingFrames; }
    QVector<Result> results(bool english) const;
    const Snapshot &snapshot() const { return m_snapshot; }

private:
    void finishQueries();

    qint64 m_cookieBase;
    Snapshot m_snapshot;
    bool m_checkFrames = false;
    bool m_done = false;
    bool m_waitingFrames = false;
    bool m_queriesSent = false;
    int m_nextQuery = 0;
    bool m_answered[kQueryCount] = {};
    QString m_answers[kQueryCount];
};

} // namespace linkdiagnostics
