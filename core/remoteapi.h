#pragma once

#include <QElapsedTimer>
#include <QJsonObject>
#include <QObject>
#include <QPointer>
#include <QSet>
#include <QString>
#include <QVector>

#include "devicestate.h"
#include "measure.h"

class QWebSocket;
class RemoteHub;
struct WaveFrame;

// Phone API over one WebSocket: /api/v1/ws. Lives in the pump thread next to
// RemoteHub, so frame encoding and op execution are direct calls.
//
// The sockets stay in the main thread (the HTTP server's thread): text and
// disconnect signals are delivered here as queued calls, and every write goes
// back with a queued call on the socket. Nothing in this class waits on the
// other thread, so an acquisition or a frame burst can never block the UI.
//
// Protocol (JSON text frames, proto 1):
//   client -> server  hello {client}            server -> welcome {device, settings, streams}
//   client -> server  sub {streams, fps, columns}
//   client -> server  cmd {id, op, args}        server -> ack {id, ok, result|error}
//   server -> client  state {settings}          on a setting change
//                     meas {channel, values}    at most 4 Hz
//                     frame {seq, t0, dt, channels:[{ch, vdiv, offs, min, max}]}
//
// A client holds only its newest frame; a slow link drops frames, it never
// builds a backlog.
class RemoteApi : public QObject {
    Q_OBJECT
public:
    static constexpr int kDefaultFps = 10;
    static constexpr int kMaxFps = 40;
    static constexpr int kDefaultColumns = 400;
    static constexpr int kMaxColumns = 2000;
    static constexpr int kMaxClients = 4;

    explicit RemoteApi(RemoteHub *hub, QObject *parent = nullptr);

    int clientCount() const { return int(m_clients.size()); }
    QStringList clientNames() const;

    // Called in the socket thread before it returns to its event loop.
    void attachSocket(QWebSocket *socket);

public slots:
    // Closes every client, for shutdown before the socket owner goes away.
    void closeClients();

signals:
    void clientsChanged();
    void clientListChanged(const QStringList &names);

private:
    struct Client {
        QPointer<QWebSocket> socket;
        QString id;
        QString name;
        int proto = 0;
        bool subscribed = false;
        int fps = kDefaultFps;
        int columns = kDefaultColumns;
        QSet<QString> streams;
        qint64 nextFrameMs = -1; // deadline for the next frame send
        qint64 lastStateMs = -1;
        // One clock per channel: the pump asks for both channels in the same
        // cycle, so a single clock sent CH1 and dropped CH2 every time.
        qint64 lastMeasMs[2] = {-1, -1};
    };

    void adopt(QWebSocket *socket);
    Client *clientFor(QWebSocket *socket) const;
    void onText(Client *client, const QString &text);
    void onHello(Client *client, const QJsonObject &message);
    void onSubscribe(Client *client, const QJsonObject &message);
    void onCommand(Client *client, const QJsonObject &message);
    void send(Client *client, const QJsonObject &message);
    void broadcastState();
    void onFrame(const WaveFrame &frame);
    void onState(const DeviceState &state);
    void onMeas(int channel, const meas::Result &result);
    void onInstrument();
    void drop(Client *client);
    QJsonObject deviceInfo() const;
    static QJsonObject measValues(const meas::Result &result);

    RemoteHub *m_hub = nullptr;
    QVector<Client *> m_clients;
    QElapsedTimer m_clock;
    int m_nextId = 1;
};
