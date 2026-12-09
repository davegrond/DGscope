#pragma once

#include <QByteArray>
#include <QJsonArray>
#include <QJsonObject>
#include <QObject>
#include <QString>
#include <QStringList>

class RemoteHub;
class ScreenshotCache;

// JSON-RPC 2.0 dispatch for the MCP endpoint (POST /mcp), revision
// 2026-07-28. Stateless by design: that revision dropped the GET stream and
// protocol-level sessions, so every POST is one message and one reply, and
// control is arbitrated by the hub's time-based lease.
//
// Lives next to RemoteHub in the pump thread; handle() must be called there.
// RemoteServer forwards the request body with a blocking invoke and returns
// the bytes it gets back.
class McpServer : public QObject {
    Q_OBJECT
public:
    static constexpr const char *kProtocolVersion = "2026-07-28";

    explicit McpServer(RemoteHub *hub, QObject *parent = nullptr);

    // Newest screenshot, refreshed by the UI thread. Without one the
    // screenshot tools answer with a clear error.
    void setScreenshotCache(const ScreenshotCache *cache) { m_shots = cache; }

    // One JSON-RPC message. An empty object means "no reply" (notification).
    QJsonObject handle(const QJsonObject &message);
    // Raw request body: invalid JSON becomes a -32700 error reply.
    QByteArray handleJson(const QByteArray &body);

    // tools/list payload and the names it serves. Static so the transport can
    // answer a list request before a pump is attached.
    static QJsonArray toolList();
    static QStringList toolNames();
    static QJsonArray resourceList();
    static QString protocolVersion() { return QLatin1String(kProtocolVersion); }

private:
    QJsonObject initialize(const QJsonObject &params);
    // Tool reply for tools/call. On a bad argument it sets *errorCode and
    // *errorMessage (-32602) and returns an empty object.
    QJsonObject callTool(const QString &name, const QJsonObject &args,
                         int *errorCode, QString *errorMessage);
    QJsonObject readResource(const QString &uri, int *errorCode, QString *errorMessage);
    QJsonObject toolResult(const QJsonObject &structured) const;
    QJsonObject toolFailure(const QString &message) const;
    QJsonObject leaseInfo() const;
    static QJsonObject rpcError(const QJsonValue &id, int code, const QString &message);
    static QJsonObject rpcResult(const QJsonValue &id, const QJsonObject &result);

    RemoteHub *m_hub = nullptr;
    const ScreenshotCache *m_shots = nullptr;
    QString m_clientId = QStringLiteral("mcp");
};
