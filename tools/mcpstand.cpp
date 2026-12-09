// Development stand for the MCP endpoint: the internal virtual meter, the
// frame pump, the remote hub, the JSON-RPC dispatcher and the HTTP server,
// without the GUI. An AI client (MCP Inspector, Claude Desktop) can connect
// while the server pane of the app is still to come.
//
//   make mcp-stand
//   build/win/mcpstand.exe [--port 8731]
//
// The app itself gets the switch in the server pane (phase 2 of
// docs/plan-mcp-android.md).

#include "core/framepump.h"
#include "core/mcpserver.h"
#include "core/remoteapi.h"
#include "core/remoteauth.h"
#include "core/remotehub.h"
#include "core/remoteserver.h"
#include "core/screenshotcache.h"
#include "core/scpiclient.h"

#include <QCommandLineParser>
#include <QCoreApplication>
#include <QHostAddress>
#include <QThread>
#include <cstdio>

int main(int argc, char **argv)
{
    QCoreApplication app(argc, argv);
    QCoreApplication::setApplicationName(QStringLiteral("mcpstand"));

    QCommandLineParser parser;
    parser.setApplicationDescription(
        QStringLiteral("Serve the DGscope MCP endpoint on 127.0.0.1 from the virtual meter."));
    parser.addHelpOption();
    const QCommandLineOption portOption({QStringLiteral("p"), QStringLiteral("port")},
                                        QStringLiteral("TCP port (default 8731)."),
                                        QStringLiteral("port"),
                                        QString::number(RemoteServer::kDefaultPort));
    parser.addOption(portOption);
    parser.process(app);

    bool ok = false;
    const quint16 port = quint16(parser.value(portOption).toUShort(&ok));
    if (!ok) {
        std::fprintf(stderr, "mcpstand: bad port\n");
        return 2;
    }

    QThread thread;
    auto *client = new ScpiClient;
    auto *pump = new FramePump;
    auto *hub = new RemoteHub;
    auto *mcp = new McpServer(hub);
    auto *api = new RemoteApi(hub);
    pump->setClient(client);
    client->moveToThread(&thread);
    pump->moveToThread(&thread);
    hub->moveToThread(&thread);
    mcp->moveToThread(&thread);
    api->moveToThread(&thread);
    thread.start();
    QObject::connect(&thread, &QThread::finished, mcp, &QObject::deleteLater);
    QObject::connect(&thread, &QThread::finished, hub, &QObject::deleteLater);
    QObject::connect(&thread, &QThread::finished, pump, &QObject::deleteLater);
    QObject::connect(&thread, &QThread::finished, client, &QObject::deleteLater);
    QMetaObject::invokeMethod(hub, [hub, pump] { hub->attachPump(pump); },
                             Qt::BlockingQueuedConnection);
    QMetaObject::invokeMethod(client, [client, pump] {
        QObject::connect(client, &ScpiClient::response, pump, &FramePump::onText);
        QObject::connect(client, &ScpiClient::rawResponse, pump, &FramePump::onRaw);
        QObject::connect(client, &ScpiClient::resynced, pump, &FramePump::onResynced);
        QObject::connect(client, &ScpiClient::opened, pump, &FramePump::start);
        client->openVirtual();
    }, Qt::BlockingQueuedConnection);

    RemoteAuth auth;
    ScreenshotCache shots;
    RemoteServer server;
    server.setMcp(mcp);
    server.setApi(api);
    server.setAuth(&auth);
    server.setScreenshots(&shots);
    server.setInfoProvider([] {
        QJsonObject device;
        device.insert(QStringLiteral("model"), QStringLiteral("ZT703S"));
        device.insert(QStringLiteral("firmware"), QStringLiteral("VIRTUAL 1.0"));
        return device;
    });
    if (!server.listen(QHostAddress(QHostAddress::LocalHost), port)) {
        std::fprintf(stderr, "mcpstand: cannot listen on 127.0.0.1:%u\n", unsigned(port));
        return 2;
    }
    std::printf("mcpstand: MCP on %s (virtual meter, Ctrl+C to stop)\n",
                qPrintable(server.url()));
    std::printf("mcpstand: phone page on %s, pairing code %s\n",
                qPrintable(server.pageUrl()), qPrintable(auth.startPairing()));
    std::fflush(stdout);

    const int result = app.exec();
    server.close();
    QMetaObject::invokeMethod(client, [client, pump] {
        pump->stop();
        client->closePort();
    }, Qt::BlockingQueuedConnection);
    QMetaObject::invokeMethod(hub, [api] {
        api->closeClients();
        delete api;
    }, Qt::BlockingQueuedConnection);
    thread.quit();
    thread.wait();
    return result;
}
