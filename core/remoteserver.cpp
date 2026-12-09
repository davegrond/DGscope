#include "remoteserver.h"

#include "mcpserver.h"
#include "remoteapi.h"
#include "remoteauth.h"
#include "screenshotcache.h"

#include <QFile>
#include <QHttpHeaders>
#include <QHttpServerRequest>
#include <QJsonDocument>
#include <QThread>
#include <QUrlQuery>
#include <QtWebSockets/QWebSocket>

#include <memory>

namespace {
constexpr const char *kPageResource = ":/displays/phone.html";
}

RemoteServer::RemoteServer(QObject *parent)
    : QObject(parent)
{
    m_http.route("/mcp", QHttpServerRequest::Method::Post,
                 [this](const QHttpServerRequest &request) { return handleMcp(request); });
    m_http.route("/", QHttpServerRequest::Method::Get,
                 [this](const QHttpServerRequest &request) { return handlePage(request); });
    m_http.route("/api/v1/info", QHttpServerRequest::Method::Get,
                 [this](const QHttpServerRequest &request) { return handleInfo(request); });
    m_http.route("/api/v1/pair", QHttpServerRequest::Method::Post,
                 [this](const QHttpServerRequest &request) { return handlePair(request); });
    m_http.route("/api/v1/screenshot.png", QHttpServerRequest::Method::Get,
                 [this](const QHttpServerRequest &request) { return handleScreenshot(request); });
    m_http.addWebSocketUpgradeVerifier(this, [this](const QHttpServerRequest &request) {
        return verifyUpgrade(request);
    });
    connect(&m_http, &QAbstractHttpServer::newWebSocketConnection, this,
            &RemoteServer::takeWebSockets);
}

RemoteServer::~RemoteServer()
{
    close();
}

bool RemoteServer::listen(const QHostAddress &address, quint16 port)
{
    close();
    m_address = address;
    if (!m_tcp.listen(address, port))
        return false;
    if (!m_http.bind(&m_tcp)) {
        m_tcp.close();
        return false;
    }
    return true;
}

void RemoteServer::close()
{
    if (m_tcp.isListening())
        m_tcp.close();
}

quint16 RemoteServer::port() const
{
    const QList<quint16> ports = m_http.serverPorts();
    return ports.isEmpty() ? 0 : ports.first();
}

QString RemoteServer::url() const
{
    const QString host = m_address == QHostAddress(QHostAddress::LocalHost)
                             ? QStringLiteral("127.0.0.1")
                             : m_address.toString();
    return QStringLiteral("http://%1:%2/mcp").arg(host).arg(port());
}

QString RemoteServer::pageUrl() const
{
    QString page = url();
    page.chop(4); // "/mcp"
    return page + QLatin1Char('/');
}

QHttpServerResponse RemoteServer::jsonError(QHttpServerResponse::StatusCode status,
                                            const QString &message)
{
    QJsonObject error;
    error.insert(QStringLiteral("error"), message);
    return jsonReply(error, status);
}

QHttpServerResponse RemoteServer::jsonReply(const QJsonObject &object,
                                            QHttpServerResponse::StatusCode status)
{
    return QHttpServerResponse(QByteArrayLiteral("application/json"),
                               QJsonDocument(object).toJson(QJsonDocument::Compact), status);
}

bool RemoteServer::hostAllowed(const QHttpServerRequest &request) const
{
    // Loopback-only bind: a request whose Host names another address came
    // from a page that resolved a name to us (DNS rebinding), so refuse it.
    // A LAN bind accepts any Host, because the phone uses the IP.
    if (!m_address.isLoopback())
        return true;
    const QByteArray host = request.value("Host").trimmed().toLower();
    if (host.isEmpty())
        return true; // HTTP/1.0 or a bare test client
    QByteArray name = host;
    if (name.startsWith('[')) { // [::1]:8731
        const int end = name.indexOf(']');
        name = end > 0 ? name.left(end + 1) : name;
    } else if (name.count(':') == 1) {
        name = name.left(name.indexOf(':'));
    }
    return name == "127.0.0.1" || name == "localhost" || name == "[::1]";
}

QString RemoteServer::bearer(const QHttpServerRequest &request)
{
    const QByteArray header = request.value("Authorization").trimmed();
    if (header.toLower().startsWith("bearer "))
        return QString::fromLatin1(header.mid(7)).trimmed();
    const QUrlQuery query(request.url());
    if (query.hasQueryItem(QStringLiteral("token")))
        return query.queryItemValue(QStringLiteral("token"));
    return {};
}

bool RemoteServer::tokenOk(const QHttpServerRequest &request) const
{
    // A LAN bind needs the token; a loopback bind is the user's own machine.
    if (m_address.isLoopback() && !m_auth)
        return true;
    if (!m_auth)
        return true;
    if (m_address.isLoopback())
        return true;
    return m_auth->checkToken(bearer(request));
}

QByteArray RemoteServer::mcpReply(const QByteArray &body) const
{
    if (!m_mcp)
        return {};
    if (QThread::currentThread() == m_mcp->thread())
        return m_mcp->handleJson(body);
    QByteArray reply;
    QMetaObject::invokeMethod(m_mcp, [&reply, mcp = m_mcp, body] {
        reply = mcp->handleJson(body);
    }, Qt::BlockingQueuedConnection);
    return reply;
}

QHttpServerResponse RemoteServer::handleMcp(const QHttpServerRequest &request)
{
    if (!hostAllowed(request))
        return jsonError(QHttpServerResponse::StatusCode::Forbidden,
                         QStringLiteral("host not allowed"));
    if (request.body().size() > kMaxBodyBytes)
        return jsonError(QHttpServerResponse::StatusCode::PayloadTooLarge,
                         QStringLiteral("request body is larger than %1 bytes").arg(kMaxBodyBytes));
    // A LAN bind puts the tools within reach of the network, so the token
    // guards them there too; loopback stays open for the user's own clients.
    if (!tokenOk(request))
        return jsonError(QHttpServerResponse::StatusCode::Unauthorized,
                         QStringLiteral("pair first, then send the token"));
    if (!m_mcp)
        return jsonError(QHttpServerResponse::StatusCode::ServiceUnavailable,
                         QStringLiteral("the MCP server is not ready"));
    const QByteArray reply = mcpReply(request.body());
    if (reply.isEmpty())
        return QHttpServerResponse(QHttpServerResponse::StatusCode::Accepted);
    QHttpServerResponse response(QByteArrayLiteral("application/json"), reply,
                                 QHttpServerResponse::StatusCode::Ok);
    QHttpHeaders headers;
    headers.append(QByteArrayLiteral("MCP-Protocol-Version"),
                   McpServer::protocolVersion().toLatin1());
    response.setHeaders(std::move(headers));
    return response;
}

QHttpServerResponse RemoteServer::handlePage(const QHttpServerRequest &request)
{
    Q_UNUSED(request);
    static QByteArray page;
    if (page.isEmpty()) {
        QFile file(QString::fromLatin1(kPageResource));
        if (file.open(QIODevice::ReadOnly))
            page = file.readAll();
    }
    if (page.isEmpty())
        return jsonError(QHttpServerResponse::StatusCode::NotFound,
                         QStringLiteral("the phone page is missing"));
    return QHttpServerResponse(QByteArrayLiteral("text/html; charset=utf-8"), page,
                               QHttpServerResponse::StatusCode::Ok);
}

QHttpServerResponse RemoteServer::handleInfo(const QHttpServerRequest &request)
{
    if (!hostAllowed(request))
        return jsonError(QHttpServerResponse::StatusCode::Forbidden,
                         QStringLiteral("host not allowed"));
    QJsonObject device = m_info ? m_info() : QJsonObject();
    QJsonObject info;
    info.insert(QStringLiteral("name"), QStringLiteral("DGscope"));
    info.insert(QStringLiteral("proto"), 1);
    info.insert(QStringLiteral("device"), device);
    info.insert(QStringLiteral("lan"), !m_address.isLoopback());
    return jsonReply(info);
}

QHttpServerResponse RemoteServer::handlePair(const QHttpServerRequest &request)
{
    if (!hostAllowed(request))
        return jsonError(QHttpServerResponse::StatusCode::Forbidden,
                         QStringLiteral("host not allowed"));
    if (!m_auth)
        return jsonError(QHttpServerResponse::StatusCode::ServiceUnavailable,
                         QStringLiteral("pairing is off"));
    const QJsonDocument body = QJsonDocument::fromJson(request.body());
    const QString code = body.object().value(QStringLiteral("code")).toString();
    // An open server hands the token out without a code, for a scope on the
    // user's own network. The token still guards the API, the socket and MCP.
    if (m_auth->pairingRequired() && !m_auth->pair(code)) {
        if (m_auth->pairingLocked())
            return jsonError(QHttpServerResponse::StatusCode::TooManyRequests,
                             QStringLiteral("too many pairing attempts"));
        return jsonError(QHttpServerResponse::StatusCode::Unauthorized,
                         QStringLiteral("wrong or expired code"));
    }
    QJsonObject reply;
    reply.insert(QStringLiteral("token"), m_auth->token());
    reply.insert(QStringLiteral("device"), m_info ? m_info() : QJsonObject());
    return jsonReply(reply);
}

QHttpServerResponse RemoteServer::handleScreenshot(const QHttpServerRequest &request)
{
    if (!hostAllowed(request))
        return jsonError(QHttpServerResponse::StatusCode::Forbidden,
                         QStringLiteral("host not allowed"));
    if (!tokenOk(request))
        return jsonError(QHttpServerResponse::StatusCode::Unauthorized,
                         QStringLiteral("token required"));
    const QByteArray png = m_shots ? m_shots->get(false) : QByteArray();
    if (png.isEmpty())
        return jsonError(QHttpServerResponse::StatusCode::ServiceUnavailable,
                         QStringLiteral("no screenshot yet"));
    return QHttpServerResponse(QByteArrayLiteral("image/png"), png,
                               QHttpServerResponse::StatusCode::Ok);
}

QHttpServerWebSocketUpgradeResponse
RemoteServer::verifyUpgrade(const QHttpServerRequest &request)
{
    if (request.url().path() != QLatin1String("/api/v1/ws"))
        return QHttpServerWebSocketUpgradeResponse::passToNext();
    if (!hostAllowed(request))
        return QHttpServerWebSocketUpgradeResponse::deny(403, "host not allowed");
    if (m_auth && !m_address.isLoopback() && !m_auth->checkToken(bearer(request)))
        return QHttpServerWebSocketUpgradeResponse::deny(401, "token required");
    if (!m_api)
        return QHttpServerWebSocketUpgradeResponse::deny(503, "the phone API is off");
    return QHttpServerWebSocketUpgradeResponse::accept();
}

void RemoteServer::takeWebSockets()
{
    while (m_http.hasPendingWebSocketConnections()) {
        std::unique_ptr<QWebSocket> socket = m_http.nextPendingWebSocketConnection();
        if (!socket)
            break;
        if (!m_api) {
            socket->close();
            continue;
        }
        QWebSocket *raw = socket.release();
        // The socket stays in this thread and RemoteServer owns it; RemoteApi
        // (in the pump thread) only receives queued calls and writes back the
        // same way. A hello already in the buffer is delivered once adopt has
        // connected the socket, because both run in this thread's queue.
        raw->setParent(this);
        QMetaObject::invokeMethod(m_api, [api = m_api, raw] { api->adopt(raw); },
                                  Qt::QueuedConnection);
    }
}
