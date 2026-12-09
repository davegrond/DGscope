#include "mcpserver.h"

#include "remotehub.h"
#include "screenshotcache.h"
#include "version.h"

#include <QJsonDocument>
#include <QJsonValue>
#include <cmath>

namespace {

constexpr int kDefaultPoints = 600;
constexpr int kMaxPoints = 2000;

// JSON-RPC 2.0 error codes.
enum RpcCode {
    ParseError = -32700,
    InvalidRequest = -32600,
    MethodNotFound = -32601,
    InvalidParams = -32602
};

QJsonObject schema(const QJsonObject &properties, const QJsonArray &required = {})
{
    QJsonObject s;
    s.insert(QStringLiteral("type"), QStringLiteral("object"));
    s.insert(QStringLiteral("properties"), properties);
    if (!required.isEmpty())
        s.insert(QStringLiteral("required"), required);
    s.insert(QStringLiteral("additionalProperties"), false);
    return s;
}

QJsonObject prop(const QString &type, const QString &description)
{
    QJsonObject p;
    p.insert(QStringLiteral("type"), type);
    if (!description.isEmpty())
        p.insert(QStringLiteral("description"), description);
    return p;
}

QJsonObject intProp(int low, int high, const QString &description)
{
    QJsonObject p = prop(QStringLiteral("integer"), description);
    p.insert(QStringLiteral("minimum"), low);
    p.insert(QStringLiteral("maximum"), high);
    return p;
}

QJsonObject enumProp(const QJsonArray &values, const QString &description)
{
    QJsonObject p = prop(QStringLiteral("string"), description);
    p.insert(QStringLiteral("enum"), values);
    return p;
}

QJsonObject tool(const QString &name, const QString &description, const QJsonObject &inputSchema)
{
    QJsonObject t;
    t.insert(QStringLiteral("name"), name);
    t.insert(QStringLiteral("description"), description);
    t.insert(QStringLiteral("inputSchema"), inputSchema);
    return t;
}

bool wholeNumber(const QJsonValue &value, int *out)
{
    if (!value.isDouble())
        return false;
    const double d = value.toDouble();
    if (!std::isfinite(d) || d != std::floor(d))
        return false;
    *out = int(d);
    return true;
}

// Integer argument with a default and a clamped range. False when the value
// is present but not an integer.
bool intArg(const QJsonObject &args, const QString &key, int defaultValue, int low, int high,
            int *out)
{
    if (!args.contains(key)) {
        *out = defaultValue;
        return true;
    }
    if (!wholeNumber(args.value(key), out))
        return false;
    *out = qBound(low, *out, high);
    return true;
}

QString compact(const QJsonObject &object)
{
    return QString::fromUtf8(QJsonDocument(object).toJson(QJsonDocument::Compact));
}

QJsonObject contentText(const QString &text)
{
    QJsonObject item;
    item.insert(QStringLiteral("type"), QStringLiteral("text"));
    item.insert(QStringLiteral("text"), text);
    return item;
}

} // namespace

McpServer::McpServer(RemoteHub *hub, QObject *parent)
    : QObject(parent)
    , m_hub(hub)
{
}

QStringList McpServer::toolNames()
{
    return {QStringLiteral("device_status"),    QStringLiteral("get_settings"),
            QStringLiteral("capture_waveform"), QStringLiteral("get_measurements"),
            QStringLiteral("screenshot"),       QStringLiteral("set_channel"),
            QStringLiteral("set_timebase"),     QStringLiteral("set_trigger"),
            QStringLiteral("run_control")};
}

QJsonArray McpServer::toolList()
{
    QJsonArray list;
    list.append(tool(QStringLiteral("device_status"),
                     QStringLiteral("Read the scope: model, firmware, run state, timebase, "
                                    "sample rate, memory depth and who holds remote control."),
                     schema({})));
    list.append(tool(QStringLiteral("get_settings"),
                     QStringLiteral("Read the settings the app has from the meter: V/div, "
                                    "offset, coupling and probe per channel, plus trigger and "
                                    "timebase."),
                     schema({})));
    QJsonObject waveformArgs;
    waveformArgs.insert(QStringLiteral("channel"),
                        QJsonObject{{QStringLiteral("type"), QStringLiteral("integer")},
                                    {QStringLiteral("enum"), QJsonArray{1, 2}},
                                    {QStringLiteral("description"),
                                     QStringLiteral("Channel to read.")}});
    waveformArgs.insert(QStringLiteral("points"),
                        QJsonObject{{QStringLiteral("type"), QStringLiteral("integer")},
                                    {QStringLiteral("minimum"), 1},
                                    {QStringLiteral("maximum"), kMaxPoints},
                                    {QStringLiteral("description"),
                                     QStringLiteral("Columns to return (default %1, max %2).")
                                         .arg(kDefaultPoints)
                                         .arg(kMaxPoints)}});
    list.append(tool(QStringLiteral("capture_waveform"),
                     QStringLiteral("Read the newest frame as min/max columns: t0, dt, V/div, "
                                    "offset and the volts of each column. Reuses the frame the "
                                    "pump already fetched; it sends nothing to the meter."),
                     schema(waveformArgs)));
    QJsonObject measureArgs;
    measureArgs.insert(QStringLiteral("channel"),
                       QJsonObject{{QStringLiteral("type"), QStringLiteral("integer")},
                                   {QStringLiteral("enum"), QJsonArray{1, 2}},
                                   {QStringLiteral("description"),
                                    QStringLiteral("Channel to read; omit for both.")}});
    list.append(tool(QStringLiteral("get_measurements"),
                     QStringLiteral("Read the firmware measurements (Vpp, Vrms, mean, min, max, "
                                    "frequency, period, duty) for one channel or both."),
                     schema(measureArgs)));
    QJsonObject shotArgs;
    shotArgs.insert(QStringLiteral("full"),
                    prop(QStringLiteral("boolean"),
                         QStringLiteral("true: the whole window; false (default): the scope "
                                        "view.")));
    list.append(tool(QStringLiteral("screenshot"),
                     QStringLiteral("See the screen. Returns the newest PNG, at most a second "
                                    "old; it is a snapshot, not a live capture."),
                     schema(shotArgs)));

    QJsonObject channelArgs;
    channelArgs.insert(QStringLiteral("channel"), intProp(1, 2, QStringLiteral("Channel.")));
    channelArgs.insert(QStringLiteral("vdiv"), prop(QStringLiteral("number"),
                                                   QStringLiteral("Volts per division.")));
    channelArgs.insert(QStringLiteral("offset"), prop(QStringLiteral("number"),
                                                     QStringLiteral("Offset in volts.")));
    channelArgs.insert(QStringLiteral("coupling"),
                       enumProp(QJsonArray{QStringLiteral("AC"), QStringLiteral("DC")},
                                QStringLiteral("Input coupling.")));
    channelArgs.insert(QStringLiteral("display"),
                       prop(QStringLiteral("boolean"), QStringLiteral("Channel on or off.")));
    list.append(tool(QStringLiteral("set_channel"),
                     QStringLiteral("Change a channel. The newest writer holds control for "
                                    "3 s; read get_settings afterwards for the values the meter "
                                    "reports."),
                     schema(channelArgs, QJsonArray{QStringLiteral("channel")})));

    QJsonObject timebaseArgs;
    timebaseArgs.insert(QStringLiteral("s_div"),
                        prop(QStringLiteral("number"),
                             QStringLiteral("Seconds per division, on the 1-2-5 ladder from "
                                            "10 ns to 20 s.")));
    list.append(tool(QStringLiteral("set_timebase"),
                     QStringLiteral("Set the timebase. Values off the 1-2-5 ladder are "
                                    "refused."),
                     schema(timebaseArgs, QJsonArray{QStringLiteral("s_div")})));

    QJsonObject triggerArgs;
    triggerArgs.insert(QStringLiteral("source"), intProp(1, 2, QStringLiteral("Trigger channel.")));
    triggerArgs.insert(QStringLiteral("slope"),
                       enumProp(QJsonArray{QStringLiteral("rising"), QStringLiteral("falling")},
                                QStringLiteral("Edge slope.")));
    triggerArgs.insert(QStringLiteral("level"),
                       prop(QStringLiteral("number"), QStringLiteral("Level in volts.")));
    triggerArgs.insert(QStringLiteral("sweep"),
                       enumProp(QJsonArray{QStringLiteral("auto"), QStringLiteral("normal"),
                                           QStringLiteral("single")},
                                QStringLiteral("Sweep mode.")));
    triggerArgs.insert(QStringLiteral("noise_reject"),
                       prop(QStringLiteral("boolean"), QStringLiteral("Noise reject.")));
    list.append(tool(QStringLiteral("set_trigger"),
                     QStringLiteral("Change the edge trigger. Give at least one field."),
                     schema(triggerArgs)));

    QJsonObject runArgs;
    runArgs.insert(QStringLiteral("action"),
                   enumProp(QJsonArray{QStringLiteral("run"), QStringLiteral("stop"),
                                       QStringLiteral("single"), QStringLiteral("autoscale"),
                                       QStringLiteral("center")},
                            QStringLiteral("Run control.")));
    list.append(tool(QStringLiteral("run_control"),
                     QStringLiteral("Run, stop, a single capture, autoscale or center the "
                                    "trigger point."),
                     schema(runArgs, QJsonArray{QStringLiteral("action")})));
    return list;
}

QJsonArray McpServer::resourceList()
{
    const auto resource = [](const QString &uri, const QString &name, const QString &mime) {
        QJsonObject r;
        r.insert(QStringLiteral("uri"), uri);
        r.insert(QStringLiteral("name"), name);
        r.insert(QStringLiteral("mimeType"), mime);
        return r;
    };
    QJsonArray list;
    list.append(resource(QStringLiteral("dgscope://status"), QStringLiteral("Status"),
                         QStringLiteral("application/json")));
    list.append(resource(QStringLiteral("dgscope://settings"), QStringLiteral("Settings"),
                         QStringLiteral("application/json")));
    list.append(resource(QStringLiteral("dgscope://waveform/1"), QStringLiteral("Waveform CH1"),
                         QStringLiteral("application/json")));
    list.append(resource(QStringLiteral("dgscope://waveform/2"), QStringLiteral("Waveform CH2"),
                         QStringLiteral("application/json")));
    list.append(resource(QStringLiteral("dgscope://screenshot.png"), QStringLiteral("Screenshot"),
                         QStringLiteral("image/png")));
    return list;
}

QJsonObject McpServer::rpcError(const QJsonValue &id, int code, const QString &message)
{
    QJsonObject error;
    error.insert(QStringLiteral("code"), code);
    error.insert(QStringLiteral("message"), message);
    QJsonObject reply;
    reply.insert(QStringLiteral("jsonrpc"), QStringLiteral("2.0"));
    reply.insert(QStringLiteral("id"), id);
    reply.insert(QStringLiteral("error"), error);
    return reply;
}

QJsonObject McpServer::rpcResult(const QJsonValue &id, const QJsonObject &result)
{
    QJsonObject reply;
    reply.insert(QStringLiteral("jsonrpc"), QStringLiteral("2.0"));
    reply.insert(QStringLiteral("id"), id);
    reply.insert(QStringLiteral("result"), result);
    return reply;
}

QJsonObject McpServer::initialize(const QJsonObject &params)
{
    // The client asks for a revision; answer with one we know, else ours.
    static const QStringList known = {QStringLiteral("2026-07-28"),
                                      QStringLiteral("2025-06-18"),
                                      QStringLiteral("2025-03-26")};
    const QString requested = params.value(QStringLiteral("protocolVersion")).toString();
    const QString version = known.contains(requested) ? requested : protocolVersion();

    QJsonObject tools;
    tools.insert(QStringLiteral("listChanged"), false);
    QJsonObject resources;
    resources.insert(QStringLiteral("subscribe"), false);
    resources.insert(QStringLiteral("listChanged"), false);
    QJsonObject capabilities;
    capabilities.insert(QStringLiteral("tools"), tools);
    capabilities.insert(QStringLiteral("resources"), resources);

    QJsonObject serverInfo;
    serverInfo.insert(QStringLiteral("name"), QLatin1String(DGSCOPE_APP_NAME));
    serverInfo.insert(QStringLiteral("title"), QStringLiteral("DGscope oscilloscope"));
    serverInfo.insert(QStringLiteral("version"), QLatin1String(DGSCOPE_VERSION));

    QJsonObject result;
    result.insert(QStringLiteral("protocolVersion"), version);
    result.insert(QStringLiteral("capabilities"), capabilities);
    result.insert(QStringLiteral("serverInfo"), serverInfo);
    result.insert(QStringLiteral("instructions"),
                  QStringLiteral("DGscope drives a ZOYI ZT703S/ZT706S over USB on this PC. "
                                 "Read device_status, get_settings and capture_waveform to see "
                                 "the meter. The scope keeps acquiring between calls; a frame "
                                 "is at most one refresh old. set_channel, set_timebase, "
                                 "set_trigger and run_control change the meter; the newest "
                                 "writer holds control for three seconds. Read the settings "
                                 "back after a write."));
    return result;
}

QJsonObject McpServer::toolResult(const QJsonObject &structured) const
{
    QJsonArray content;
    content.append(contentText(compact(structured)));
    QJsonObject reply;
    reply.insert(QStringLiteral("content"), content);
    reply.insert(QStringLiteral("structuredContent"), structured);
    reply.insert(QStringLiteral("isError"), false);
    return reply;
}

QJsonObject McpServer::toolFailure(const QString &message) const
{
    QJsonArray content;
    content.append(contentText(message));
    QJsonObject reply;
    reply.insert(QStringLiteral("content"), content);
    reply.insert(QStringLiteral("isError"), true);
    return reply;
}

QJsonObject McpServer::leaseInfo() const
{
    if (!m_hub)
        return {};
    const QJsonObject control =
        m_hub->status().value(QStringLiteral("control")).toObject();
    return control;
}

QJsonObject McpServer::callTool(const QString &name, const QJsonObject &args, int *errorCode,
                                QString *errorMessage)
{
    *errorCode = 0;
    errorMessage->clear();
    if (!m_hub) {
        *errorCode = InvalidParams;
        *errorMessage = QStringLiteral("the server has no remote hub");
        return {};
    }
    const auto hubFailure = [](const QJsonObject &reply) {
        return reply.value(QStringLiteral("error"))
            .toObject()
            .value(QStringLiteral("message"))
            .toString();
    };

    if (name == QLatin1String("device_status") || name == QLatin1String("get_settings")) {
        const QString op = name == QLatin1String("device_status") ? QStringLiteral("status.get")
                                                                  : QStringLiteral("state.get");
        const QJsonObject reply = m_hub->execute(m_clientId, op);
        if (!reply.value(QStringLiteral("ok")).toBool())
            return toolFailure(hubFailure(reply));
        return toolResult(reply.value(QStringLiteral("result")).toObject());
    }

    if (name == QLatin1String("capture_waveform")) {
        int channel = 1;
        int points = kDefaultPoints;
        if (args.contains(QStringLiteral("channel"))
            && (!wholeNumber(args.value(QStringLiteral("channel")), &channel) || channel < 1
                || channel > 2)) {
            *errorCode = InvalidParams;
            *errorMessage = QStringLiteral("channel must be 1 or 2");
            return {};
        }
        if (!intArg(args, QStringLiteral("points"), kDefaultPoints, 1, kMaxPoints, &points)) {
            *errorCode = InvalidParams;
            *errorMessage = QStringLiteral("points must be a whole number from 1 to %1")
                                .arg(kMaxPoints);
            return {};
        }
        const QJsonObject frame = m_hub->frame(channel, points);
        if (!frame.value(QStringLiteral("available")).toBool())
            return toolFailure(QStringLiteral("No frame yet for channel %1. The meter may be "
                                              "stopped or not connected.")
                                   .arg(channel));
        return toolResult(frame);
    }

    if (name == QLatin1String("get_measurements")) {
        int channel = 0;
        const bool present = args.contains(QStringLiteral("channel"));
        if (present
            && (!wholeNumber(args.value(QStringLiteral("channel")), &channel) || channel < 1
                || channel > 2)) {
            *errorCode = InvalidParams;
            *errorMessage = QStringLiteral("channel must be 1 or 2");
            return {};
        }
        QJsonObject opArgs;
        if (present)
            opArgs.insert(QStringLiteral("channel"), channel);
        const QJsonObject reply =
            m_hub->execute(m_clientId, QStringLiteral("measure.get"), opArgs);
        if (!reply.value(QStringLiteral("ok")).toBool())
            return toolFailure(hubFailure(reply));
        return toolResult(reply.value(QStringLiteral("result")).toObject());
    }

    if (name == QLatin1String("screenshot")) {
        const bool full = args.value(QStringLiteral("full")).toBool(false);
        const QByteArray png = m_shots ? m_shots->get(full) : QByteArray();
        if (png.isEmpty())
            return toolFailure(QStringLiteral("No screenshot yet. The server page refreshes "
                                              "one every second while the server is on."));
        QJsonObject image;
        image.insert(QStringLiteral("type"), QStringLiteral("image"));
        image.insert(QStringLiteral("mimeType"), QStringLiteral("image/png"));
        image.insert(QStringLiteral("data"), QString::fromLatin1(png.toBase64()));
        QJsonArray content;
        content.append(image);
        content.append(contentText(QStringLiteral("DGscope: %1 screenshot, PNG %2 bytes.")
                                       .arg(full ? QStringLiteral("window")
                                                 : QStringLiteral("scope view"))
                                       .arg(png.size())));
        QJsonObject reply;
        reply.insert(QStringLiteral("content"), content);
        reply.insert(QStringLiteral("isError"), false);
        return reply;
    }

    if (name == QLatin1String("set_channel")) {
        if (!args.contains(QStringLiteral("channel"))) {
            *errorCode = InvalidParams;
            *errorMessage = QStringLiteral("channel must be 1 or 2");
            return {};
        }
        QJsonObject opArgs = args;
        const QJsonObject reply =
            m_hub->execute(m_clientId, QStringLiteral("channel.set"), opArgs);
        if (!reply.value(QStringLiteral("ok")).toBool())
            return toolFailure(hubFailure(reply));
        QJsonObject result = reply.value(QStringLiteral("result")).toObject();
        result.insert(QStringLiteral("control"), leaseInfo());
        return toolResult(result);
    }

    if (name == QLatin1String("set_timebase")) {
        const QJsonObject reply =
            m_hub->execute(m_clientId, QStringLiteral("timebase.set"), args);
        if (!reply.value(QStringLiteral("ok")).toBool())
            return toolFailure(hubFailure(reply));
        QJsonObject result = reply.value(QStringLiteral("result")).toObject();
        result.insert(QStringLiteral("control"), leaseInfo());
        return toolResult(result);
    }

    if (name == QLatin1String("set_trigger")) {
        const QJsonObject reply =
            m_hub->execute(m_clientId, QStringLiteral("trigger.set"), args);
        if (!reply.value(QStringLiteral("ok")).toBool())
            return toolFailure(hubFailure(reply));
        QJsonObject result = reply.value(QStringLiteral("result")).toObject();
        result.insert(QStringLiteral("control"), leaseInfo());
        return toolResult(result);
    }

    if (name == QLatin1String("run_control")) {
        const QString action = args.value(QStringLiteral("action")).toString();
        QString op;
        QJsonObject opArgs;
        if (action == QLatin1String("run")) {
            op = QStringLiteral("run.set");
            opArgs.insert(QStringLiteral("run"), true);
        } else if (action == QLatin1String("stop")) {
            op = QStringLiteral("stop");
        } else if (action == QLatin1String("single") || action == QLatin1String("autoscale")
                   || action == QLatin1String("center")) {
            op = action;
        } else {
            *errorCode = InvalidParams;
            *errorMessage =
                QStringLiteral("action is run, stop, single, autoscale or center");
            return {};
        }
        const QJsonObject reply = m_hub->execute(m_clientId, op, opArgs);
        if (!reply.value(QStringLiteral("ok")).toBool())
            return toolFailure(hubFailure(reply));
        QJsonObject result = reply.value(QStringLiteral("result")).toObject();
        result.insert(QStringLiteral("control"), leaseInfo());
        return toolResult(result);
    }

    *errorCode = InvalidParams;
    *errorMessage = QStringLiteral("unknown tool: %1").arg(name);
    return {};
}

QJsonObject McpServer::readResource(const QString &uri, int *errorCode, QString *errorMessage)
{
    *errorCode = 0;
    errorMessage->clear();
    if (!m_hub) {
        *errorCode = InvalidParams;
        *errorMessage = QStringLiteral("the server has no remote hub");
        return {};
    }
    QJsonObject content;
    content.insert(QStringLiteral("uri"), uri);
    if (uri == QLatin1String("dgscope://status"))
        content.insert(QStringLiteral("text"), compact(m_hub->status()));
    else if (uri == QLatin1String("dgscope://settings"))
        content.insert(QStringLiteral("text"), compact(m_hub->settings()));
    else if (uri == QLatin1String("dgscope://waveform/1")
             || uri == QLatin1String("dgscope://waveform/2")) {
        const int channel = uri.endsWith(QLatin1Char('2')) ? 2 : 1;
        content.insert(QStringLiteral("text"), compact(m_hub->frame(channel, kDefaultPoints)));
    } else if (uri == QLatin1String("dgscope://screenshot.png")) {
        const QByteArray png = m_shots ? m_shots->get(false) : QByteArray();
        if (png.isEmpty()) {
            *errorCode = InvalidParams;
            *errorMessage = QStringLiteral("no screenshot yet");
            return {};
        }
        content.insert(QStringLiteral("blob"), QString::fromLatin1(png.toBase64()));
    } else {
        *errorCode = InvalidParams;
        *errorMessage = QStringLiteral("unknown resource: %1").arg(uri);
        return {};
    }
    content.insert(QStringLiteral("mimeType"),
                   uri.endsWith(QLatin1String(".png")) ? QStringLiteral("image/png")
                                                       : QStringLiteral("application/json"));
    QJsonArray contents;
    contents.append(content);
    QJsonObject result;
    result.insert(QStringLiteral("contents"), contents);
    return result;
}

QJsonObject McpServer::handle(const QJsonObject &message)
{
    const bool notification = !message.contains(QStringLiteral("id"));
    const QJsonValue id = message.value(QStringLiteral("id"));
    if (message.value(QStringLiteral("jsonrpc")).toString() != QLatin1String("2.0")
        || !message.value(QStringLiteral("method")).isString()) {
        return notification ? QJsonObject()
                            : rpcError(id, InvalidRequest,
                                       QStringLiteral("expected a JSON-RPC 2.0 request"));
    }
    const QString method = message.value(QStringLiteral("method")).toString();
    const QJsonObject params = message.value(QStringLiteral("params")).toObject();

    // Notifications get no reply, whether or not we know them.
    if (notification || method.startsWith(QLatin1String("notifications/")))
        return {};

    if (method == QLatin1String("initialize"))
        return rpcResult(id, initialize(params));
    if (method == QLatin1String("ping"))
        return rpcResult(id, QJsonObject());
    if (method == QLatin1String("tools/list")) {
        QJsonObject result;
        result.insert(QStringLiteral("tools"), toolList());
        return rpcResult(id, result);
    }
    if (method == QLatin1String("tools/call")) {
        const QString name = params.value(QStringLiteral("name")).toString();
        if (!toolNames().contains(name))
            return rpcError(id, InvalidParams, QStringLiteral("unknown tool: %1").arg(name));
        int errorCode = 0;
        QString errorMessage;
        const QJsonObject args = params.value(QStringLiteral("arguments")).toObject();
        const QJsonObject result = callTool(name, args, &errorCode, &errorMessage);
        if (errorCode != 0)
            return rpcError(id, errorCode, errorMessage);
        return rpcResult(id, result);
    }
    if (method == QLatin1String("resources/list")) {
        QJsonObject result;
        result.insert(QStringLiteral("resources"), resourceList());
        return rpcResult(id, result);
    }
    if (method == QLatin1String("resources/templates/list")) {
        QJsonObject result;
        result.insert(QStringLiteral("resourceTemplates"), QJsonArray());
        return rpcResult(id, result);
    }
    if (method == QLatin1String("resources/read")) {
        int errorCode = 0;
        QString errorMessage;
        const QJsonObject result = readResource(params.value(QStringLiteral("uri")).toString(),
                                                &errorCode, &errorMessage);
        if (errorCode != 0)
            return rpcError(id, errorCode, errorMessage);
        return rpcResult(id, result);
    }
    return rpcError(id, MethodNotFound, QStringLiteral("method not found: %1").arg(method));
}

QByteArray McpServer::handleJson(const QByteArray &body)
{
    QJsonParseError error{};
    const QJsonDocument document = QJsonDocument::fromJson(body, &error);
    if (error.error != QJsonParseError::NoError || !document.isObject()) {
        // A batch (array) is not part of the revision we serve.
        const QJsonObject reply =
            rpcError(QJsonValue::Null, ParseError,
                     QStringLiteral("body must be one JSON-RPC 2.0 object: %1")
                         .arg(error.errorString()));
        return QJsonDocument(reply).toJson(QJsonDocument::Compact);
    }
    const QJsonObject reply = handle(document.object());
    if (reply.isEmpty())
        return {};
    return QJsonDocument(reply).toJson(QJsonDocument::Compact);
}
