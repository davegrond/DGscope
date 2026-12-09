#pragma once

#include <QElapsedTimer>
#include <QHash>
#include <QJsonObject>
#include <QObject>
#include <QString>
#include <QStringList>
#include <QVector>

#include "devicestate.h"
#include "framepump.h"
#include "measure.h"

// Shared control and data layer behind both remote front doors: the MCP
// server and the phone API. No UI, no socket, no serial port. It drives the
// FramePump, keeps the newest frame and device state, encodes frames for
// remote clients and decides who may write.
//
// Lives in the pump's worker thread (attachPump only accepts a pump in the
// same thread). A network layer in another thread must call execute()
// through a queued invokeMethod and pass the reply back with a signal.
//
// Control lease: the last writer owns control for kLeaseMs after its last
// write. A write from another client takes the lease over at once (newest
// writer wins); other clients stay read-only while it holds. A client that
// floods writes hits the per-second rate limit.
class RemoteHub : public QObject {
    Q_OBJECT
public:
    enum Error {
        NoError = 0,
        UnknownOp,
        BadArgument,
        RateLimited,
        NoFrame,
        NotAttached,
        CommandFailed
    };

    static constexpr int kLeaseMs = 3000;
    static constexpr int kMaxWritesPerSecond = 20;
    static constexpr int kDefaultColumns = 400;
    static constexpr int kMaxColumns = 2000;

    explicit RemoteHub(QObject *parent = nullptr);

    void attachPump(FramePump *pump); // same thread as the pump
    FramePump *pump() const { return m_pump; }

    // One remote operation. clientId identifies the writer for the lease and
    // its write-rate window. Reply: {"ok": true, "result": {...}} or
    // {"ok": false, "error": {"code": "...", "message": "..."}}.
    // Writes return as soon as the pump has queued them; the read-back
    // arrives later through stateChanged().
    QJsonObject execute(const QString &clientId, const QString &op,
                        const QJsonObject &args = QJsonObject());

    QJsonObject status() const;   // model, firmware, running state, telemetry
    QJsonObject settings() const; // channels, trigger, timebase
    // Min/max columns of the last frame for channel 1 or 2. The column count
    // is clamped to [1, kMaxColumns] and is exact for a valid channel.
    QJsonObject frame(int channel, int columns = kDefaultColumns) const;

    bool hasFrame() const { return m_haveFrame; }
    const WaveFrame &lastFrame() const { return m_frame; }
    QString leaseOwner() const;
    int leaseRemainingMs() const;
    // Every op execute() accepts; also the source for tools/list later.
    static QStringList opNames();

signals:
    void frameArrived(const WaveFrame &f);
    void stateChanged(const DeviceState &s);
    void measReady(int ch, const meas::Result &res);
    void wrote(const QString &clientId, const QString &op); // remote console line

private slots:
    void onFrame(const WaveFrame &f);
    void onState(const DeviceState &s);

private:
    struct ClientWindow {
        qint64 lastWriteMs = -1;
        QVector<qint64> writes; // timestamps inside the current second
    };

    QJsonObject error(Error code, const QString &message) const;
    // Takes a write slot for the client and moves the lease to it. False when
    // the client is over rate; *reply then holds the refusal.
    bool takeWrite(const QString &clientId, QJsonObject *reply);

    FramePump *m_pump = nullptr;
    WaveFrame m_frame;
    bool m_haveFrame = false;
    DeviceState m_state;
    meas::Result m_meas[2];
    QElapsedTimer m_clock;
    QHash<QString, ClientWindow> m_clients;
    QString m_leaseOwner;
    qint64 m_leaseTime = -1;
};
