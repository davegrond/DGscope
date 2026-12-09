#pragma once

#include <QHostAddress>
#include <QHttpServer>
#include <QHttpServerResponse>
#include <QHttpServerWebSocketUpgradeResponse>
#include <QJsonObject>
#include <QObject>
#include <QString>
#include <QTcpServer>

#include <functional>

class McpServer;
class RemoteApi;
class RemoteAuth;
class ScreenshotCache;

// The network front door: MCP over HTTP at /mcp, the phone API at /api/v1/*
// and one HTML page at /. It binds to 127.0.0.1 only unless LAN access is
// asked for, and the Host header is checked so a web page cannot reach a
// loopback server through DNS rebinding.
//
// McpServer and RemoteApi live in the pump thread next to RemoteHub, so each
// call is forwarded with a blocking invoke (MCP) or a queued call (a new
// WebSocket); the HTTP server stays in the main thread.
class RemoteServer : public QObject {
    Q_OBJECT
public:
    static constexpr quint16 kDefaultPort = 8731;
    static constexpr int kMaxBodyBytes = 1 << 20; // 1 MiB

    explicit RemoteServer(QObject *parent = nullptr);
    ~RemoteServer() override;

    void setMcp(McpServer *mcp) { m_mcp = mcp; }
    void setApi(RemoteApi *api) { m_api = api; }
    void setAuth(RemoteAuth *auth) { m_auth = auth; }
    void setScreenshots(const ScreenshotCache *shots) { m_shots = shots; }
    // Device model and firmware for /api/v1/info; called on this thread.
    void setInfoProvider(std::function<QJsonObject()> provider) { m_info = std::move(provider); }

    // port 0 picks a free port (tests). A second listen() replaces the first.
    bool listen(const QHostAddress &address = QHostAddress(QHostAddress::LocalHost),
                quint16 port = kDefaultPort);
    void close();
    bool isListening() const { return m_tcp.isListening(); }
    quint16 port() const;
    QHostAddress address() const { return m_address; }
    QString url() const;     // http://host:port/mcp
    QString pageUrl() const; // http://host:port/

    // POST /mcp body. Public so a test can drive it without a socket.
    QByteArray mcpReply(const QByteArray &body) const;

private:
    QHttpServerResponse handleMcp(const QHttpServerRequest &request);
    QHttpServerResponse handleInfo(const QHttpServerRequest &request);
    QHttpServerResponse handlePair(const QHttpServerRequest &request);
    QHttpServerResponse handleScreenshot(const QHttpServerRequest &request);
    QHttpServerResponse handlePage(const QHttpServerRequest &request);
    QHttpServerWebSocketUpgradeResponse verifyUpgrade(const QHttpServerRequest &request);
    void takeWebSockets();

    bool hostAllowed(const QHttpServerRequest &request) const;
    bool tokenOk(const QHttpServerRequest &request) const;
    static QString bearer(const QHttpServerRequest &request);
    static QHttpServerResponse jsonError(QHttpServerResponse::StatusCode status,
                                         const QString &message);
    static QHttpServerResponse jsonReply(const QJsonObject &object,
                                         QHttpServerResponse::StatusCode status
                                         = QHttpServerResponse::StatusCode::Ok);

    QHttpServer m_http;
    QTcpServer m_tcp;
    McpServer *m_mcp = nullptr;
    RemoteApi *m_api = nullptr;
    RemoteAuth *m_auth = nullptr;
    const ScreenshotCache *m_shots = nullptr;
    std::function<QJsonObject()> m_info;
    QHostAddress m_address = QHostAddress(QHostAddress::LocalHost);
};
