#include "remoteapi.h"

#include "framepump.h"
#include "remotehub.h"

#include <QJsonArray>
#include <QJsonDocument>
#include <QThread>
#include <QtWebSockets/QWebSocket>

#include <cmath>

namespace {

bool intIn(const QJsonObject &object, const QString &key, int low, int high, int *out)
{
    if (!object.contains(key)) {
        *out = qBound(low, *out, high);
        return true;
    }
    const QJsonValue value = object.value(key);
    if (!value.isDouble())
        return false;
    const double d = value.toDouble();
    if (d != std::floor(d))
        return false;
    *out = qBound(low, int(d), high);
    return true;
}

QStringList stringList(const QJsonValue &value)
{
    QStringList out;
    for (const QJsonValue &item : value.toArray()) {
        if (item.isString())
            out.append(item.toString());
    }
    return out;
}

} // namespace

RemoteApi::RemoteApi(RemoteHub *hub, QObject *parent)
    : QObject(parent)
    , m_hub(hub)
{
    m_clock.start();
    if (!m_hub)
        return;
    connect(m_hub, &RemoteHub::frameArrived, this, &RemoteApi::onFrame);
    connect(m_hub, &RemoteHub::stateChanged, this, &RemoteApi::onState);
    connect(m_hub, &RemoteHub::measReady, this, &RemoteApi::onMeas);
    connect(m_hub, &RemoteHub::instrumentChanged, this, &RemoteApi::onInstrument);
}

QStringList RemoteApi::clientNames() const
{
    QStringList names;
    for (const Client *client : m_clients)
        names.append(client->name.isEmpty() ? client->id : client->name);
    return names;
}

RemoteApi::Client *RemoteApi::clientFor(QWebSocket *socket) const
{
    for (auto *client : m_clients)
        if (socket && client->socket == socket)
            return client;
    return nullptr;
}

void RemoteApi::attachSocket(QWebSocket *socket)
{
    // Queue registration first, then wire both signals before the server
    // can read the first packet. All three events enter the same API queue.
    const QPointer<QWebSocket> guard(socket);
    QMetaObject::invokeMethod(this, [this, guard] { adopt(guard.data()); }, Qt::QueuedConnection);
    connect(socket, &QWebSocket::textMessageReceived, this, [this, guard](const QString &text) {
        if (auto *client = clientFor(guard.data()))
            onText(client, text);
    }, Qt::QueuedConnection);
    connect(socket, &QWebSocket::disconnected, this, [this, guard] {
        drop(clientFor(guard.data()));
    }, Qt::QueuedConnection);
}

void RemoteApi::adopt(QWebSocket *socket)
{
    if (!socket)
        return;
    if (m_clients.size() >= kMaxClients) {
        const QPointer<QWebSocket> guard(socket);
        QMetaObject::invokeMethod(socket, [guard] {
            if (!guard)
                return;
            guard->close(QWebSocketProtocol::CloseCodeGoingAway,
                         QStringLiteral("server is full"));
            guard->deleteLater();
        }, Qt::QueuedConnection);
        return;
    }
    auto *client = new Client;
    client->socket = socket;
    client->id = QStringLiteral("ws-%1").arg(m_nextId++);
    m_clients.append(client);
    emit clientsChanged();
    emit clientListChanged(clientNames());
}

void RemoteApi::closeClients()
{
    const QVector<Client *> clients = m_clients;
    for (Client *client : clients)
        drop(client);
}

void RemoteApi::drop(Client *client)
{
    if (!client || !m_clients.removeOne(client))
        return;
    const QPointer<QWebSocket> socket = client->socket;
    delete client;
    if (socket) {
        // Runs in the socket's own thread, after any write already queued.
        QMetaObject::invokeMethod(socket.data(), [socket] {
            if (socket)
                socket->deleteLater();
        }, Qt::QueuedConnection);
    }
    emit clientsChanged();
    emit clientListChanged(clientNames());
}

void RemoteApi::send(Client *client, const QJsonObject &message)
{
    if (!client || !client->socket)
        return;
    const QPointer<QWebSocket> socket = client->socket;
    const QString text = QString::fromUtf8(
        QJsonDocument(message).toJson(QJsonDocument::Compact));
    // A queued call on the socket's thread: the UI thread never waits for a
    // socket write, and this thread never touches the socket directly.
    QMetaObject::invokeMethod(socket.data(), [socket, text] {
        if (socket && socket->state() == QAbstractSocket::ConnectedState)
            socket->sendTextMessage(text);
    }, Qt::QueuedConnection);
}

QJsonObject RemoteApi::deviceInfo() const
{
    QJsonObject device;
    const QJsonObject status = m_hub ? m_hub->status() : QJsonObject();
    device.insert(QStringLiteral("model"), status.value(QStringLiteral("model")));
    device.insert(QStringLiteral("firmware"), status.value(QStringLiteral("firmware")));
    device.insert(QStringLiteral("app"), QStringLiteral("DGscope"));
    return device;
}

void RemoteApi::onText(Client *client, const QString &text)
{
    QJsonParseError error{};
    const QJsonDocument document = QJsonDocument::fromJson(text.toUtf8(), &error);
    if (error.error != QJsonParseError::NoError || !document.isObject()) {
        QJsonObject reply;
        reply.insert(QStringLiteral("type"), QStringLiteral("error"));
        reply.insert(QStringLiteral("code"), QStringLiteral("bad_json"));
        send(client, reply);
        return;
    }
    const QJsonObject message = document.object();
    const QString type = message.value(QStringLiteral("type")).toString();
    if (type == QLatin1String("hello"))
        onHello(client, message);
    else if (type == QLatin1String("sub"))
        onSubscribe(client, message);
    else if (type == QLatin1String("cmd"))
        onCommand(client, message);
    else if (type == QLatin1String("ping")) {
        QJsonObject pong;
        pong.insert(QStringLiteral("type"), QStringLiteral("pong"));
        send(client, pong);
    } else {
        QJsonObject reply;
        reply.insert(QStringLiteral("type"), QStringLiteral("error"));
        reply.insert(QStringLiteral("code"), QStringLiteral("unknown_type"));
        send(client, reply);
    }
}

void RemoteApi::onHello(Client *client, const QJsonObject &message)
{
    client->name = message.value(QStringLiteral("client")).toString().left(40);
    client->proto = int(message.value(QStringLiteral("proto")).toDouble(1));
    QJsonObject welcome;
    welcome.insert(QStringLiteral("type"), QStringLiteral("welcome"));
    welcome.insert(QStringLiteral("proto"), 1);
    welcome.insert(QStringLiteral("device"), deviceInfo());
    welcome.insert(QStringLiteral("settings"), m_hub ? m_hub->settings() : QJsonObject());
    welcome.insert(QStringLiteral("instrument"), m_hub ? m_hub->instrument() : QJsonObject());
    welcome.insert(QStringLiteral("streams"),
                   QJsonArray{QStringLiteral("frame"), QStringLiteral("state"),
                              QStringLiteral("meas")});
    welcome.insert(QStringLiteral("client"), client->id);
    send(client, welcome);
    emit clientsChanged();
    emit clientListChanged(clientNames());
}

void RemoteApi::onSubscribe(Client *client, const QJsonObject &message)
{
    client->streams.clear();
    for (const QString &stream : stringList(message.value(QStringLiteral("streams")))) {
        if (stream == QLatin1String("frame") || stream == QLatin1String("state")
            || stream == QLatin1String("meas"))
            client->streams.insert(stream);
    }
    int fps = client->fps;
    int columns = client->columns;
    if (!intIn(message, QStringLiteral("fps"), 1, kMaxFps, &fps)
        || !intIn(message, QStringLiteral("columns"), 1, kMaxColumns, &columns)) {
        QJsonObject reply;
        reply.insert(QStringLiteral("type"), QStringLiteral("error"));
        reply.insert(QStringLiteral("code"), QStringLiteral("bad_argument"));
        send(client, reply);
        return;
    }
    client->fps = fps;
    client->columns = columns;
    client->subscribed = true;
    client->nextFrameMs = -1;
    client->lastStateMs = -1;
    client->lastMeasMs[0] = -1;
    client->lastMeasMs[1] = -1;
    QJsonObject ack;
    ack.insert(QStringLiteral("type"), QStringLiteral("subscribed"));
    ack.insert(QStringLiteral("fps"), fps);
    ack.insert(QStringLiteral("columns"), columns);
    send(client, ack);
    if (m_hub && client->streams.contains(QStringLiteral("state"))) {
        QJsonObject state;
        state.insert(QStringLiteral("type"), QStringLiteral("state"));
        state.insert(QStringLiteral("settings"), m_hub->settings());
        state.insert(QStringLiteral("instrument"), m_hub->instrument());
        send(client, state);
    }
}

void RemoteApi::onCommand(Client *client, const QJsonObject &message)
{
    const QJsonValue id = message.value(QStringLiteral("id"));
    const QString op = message.value(QStringLiteral("op")).toString();
    const QJsonObject args = message.value(QStringLiteral("arguments")).toObject();
    QJsonObject reply;
    reply.insert(QStringLiteral("type"), QStringLiteral("ack"));
    reply.insert(QStringLiteral("id"), id);
    if (!m_hub) {
        QJsonObject error;
        error.insert(QStringLiteral("code"), QStringLiteral("not_attached"));
        error.insert(QStringLiteral("message"), QStringLiteral("no meter"));
        reply.insert(QStringLiteral("ok"), false);
        reply.insert(QStringLiteral("error"), error);
        send(client, reply);
        return;
    }
    const QJsonObject result = m_hub->execute(client->id, op, args);
    reply.insert(QStringLiteral("ok"), result.value(QStringLiteral("ok")).toBool());
    if (result.value(QStringLiteral("ok")).toBool())
        reply.insert(QStringLiteral("result"), result.value(QStringLiteral("result")));
    else
        reply.insert(QStringLiteral("error"), result.value(QStringLiteral("error")));
    send(client, reply);
    // The pump reports a state change when it polls, and a stopped pump never
    // polls. Send the new settings at once, so the phone sees its own write.
    if (result.value(QStringLiteral("ok")).toBool()) {
        QJsonObject state;
        state.insert(QStringLiteral("type"), QStringLiteral("state"));
        state.insert(QStringLiteral("settings"), m_hub->settings());
        state.insert(QStringLiteral("instrument"), m_hub->instrument());
        send(client, state);
    }
}

void RemoteApi::onInstrument()
{
    if (!m_hub || m_clients.isEmpty())
        return;
    QJsonObject message;
    message.insert(QStringLiteral("type"), QStringLiteral("instrument"));
    message.insert(QStringLiteral("instrument"), m_hub->instrument());
    for (Client *client : m_clients) {
        if (client->subscribed && client->streams.contains(QStringLiteral("state")))
            send(client, message);
    }
}

void RemoteApi::onFrame(const WaveFrame &frame)
{
    Q_UNUSED(frame);
    if (!m_hub || m_clients.isEmpty())
        return;
    const qint64 now = m_clock.elapsed();
    for (Client *client : m_clients) {
        if (!client->subscribed || !client->streams.contains(QStringLiteral("frame")))
            continue;
        // Anchored deadlines: over a second the client gets the rate it asked
        // for. A plain "now - last < gap" check skipped two frames when the
        // meter gave one every 47 ms, so 10 fps landed at 7.
        const qint64 period = qMax<qint64>(1, 1000 / qMax(1, client->fps));
        if (client->nextFrameMs < 0)
            client->nextFrameMs = now;
        if (now + 5 < client->nextFrameMs)
            continue;
        client->nextFrameMs += period;
        if (client->nextFrameMs < now)
            client->nextFrameMs = now + period; // stalled: restart the grid
        QJsonObject message;
        message.insert(QStringLiteral("type"), QStringLiteral("frame"));
        QJsonArray channels;
        double t0 = 0.0;
        double dt = 0.0;
        for (int ch = 1; ch <= 2; ++ch) {
            const QJsonObject encoded = m_hub->frame(ch, client->columns);
            if (ch == 1) {
                message.insert(QStringLiteral("seq"), encoded.value(QStringLiteral("seq")));
                message.insert(QStringLiteral("running"),
                               encoded.value(QStringLiteral("running")));
                t0 = encoded.value(QStringLiteral("t0")).toDouble();
                dt = encoded.value(QStringLiteral("dt")).toDouble();
            }
            QJsonObject channel;
            channel.insert(QStringLiteral("ch"), ch);
            channel.insert(QStringLiteral("available"),
                           encoded.value(QStringLiteral("available")));
            channel.insert(QStringLiteral("vdiv"), encoded.value(QStringLiteral("vdiv")));
            channel.insert(QStringLiteral("offset"), encoded.value(QStringLiteral("offset")));
            channel.insert(QStringLiteral("min"), encoded.value(QStringLiteral("min")));
            channel.insert(QStringLiteral("max"), encoded.value(QStringLiteral("max")));
            channel.insert(QStringLiteral("columns"), encoded.value(QStringLiteral("columns")));
            channels.append(channel);
        }
        message.insert(QStringLiteral("t0"), t0);
        message.insert(QStringLiteral("dt"), dt);
        message.insert(QStringLiteral("channels"), channels);
        send(client, message);
    }
}

void RemoteApi::onState(const DeviceState &state)
{
    Q_UNUSED(state);
    broadcastState();
}

void RemoteApi::broadcastState()
{
    if (!m_hub || m_clients.isEmpty())
        return;
    const qint64 now = m_clock.elapsed();
    QJsonObject message;
    message.insert(QStringLiteral("type"), QStringLiteral("state"));
    message.insert(QStringLiteral("settings"), m_hub->settings());
    message.insert(QStringLiteral("instrument"), m_hub->instrument());
    for (Client *client : m_clients) {
        if (!client->subscribed || !client->streams.contains(QStringLiteral("state")))
            continue;
        if (client->lastStateMs >= 0 && now - client->lastStateMs < 250)
            continue;
        client->lastStateMs = now;
        send(client, message);
    }
}

QJsonObject RemoteApi::measValues(const meas::Result &result)
{
    struct Field {
        meas::Kind kind;
        const char *name;
    };
    static const Field fields[] = {{meas::Vpp, "vpp"},       {meas::Rms, "vrms"},
                                   {meas::Mean, "mean"},     {meas::Min, "min"},
                                   {meas::Max, "max"},       {meas::Freq, "frequency"},
                                   {meas::Period, "period"}, {meas::Duty, "duty"}};
    QJsonObject values;
    for (const Field &field : fields) {
        if (result.has(field.kind))
            values.insert(QLatin1String(field.name), result.v[field.kind]);
    }
    return values;
}

void RemoteApi::onMeas(int channel, const meas::Result &result)
{
    if (!m_hub || m_clients.isEmpty())
        return;
    if (channel < 0 || channel > 1)
        return;
    const qint64 now = m_clock.elapsed();
    QJsonObject message;
    message.insert(QStringLiteral("type"), QStringLiteral("meas"));
    message.insert(QStringLiteral("channel"), channel + 1);
    message.insert(QStringLiteral("valid"), result.valid);
    message.insert(QStringLiteral("values"), measValues(result));
    for (Client *client : m_clients) {
        if (!client->subscribed || !client->streams.contains(QStringLiteral("meas")))
            continue;
        // Each channel holds its own 4 Hz clock. One shared clock dropped the
        // second channel of every pair, because the pump asks for both in the
        // same cycle and the throttled reply was simply skipped.
        if (client->lastMeasMs[channel] >= 0 && now - client->lastMeasMs[channel] < 250)
            continue;
        client->lastMeasMs[channel] = now;
        send(client, message);
    }
}
