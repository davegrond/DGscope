#include "ui/icbrowser.h"
#include <QTabBar>
#include <tuple>
#include "ui/icboards.h"
#include "core/iccheck.h"
#include "core/replaywave.h"
#include <QPlainTextEdit>
#include <QDialogButtonBox>
#include "core/autobaud.h"
#include "core/componentcheck.h"
#include "core/icprofile.h"
#include "core/logicstream.h"
#include <QListWidget>
#include "ui/pcdecoderpanel.h"
#include "core/logiccsv.h"
#include "core/scopeports.h"
#include <QThreadPool>
#ifdef Q_OS_WIN
#include <qt_windows.h>
#include <psapi.h>
#endif
#include "ui/toolset.h"
#include "ui/dmmpanel.h"
#include "core/thresholdcheck.h"
#include "core/decode_i2c.h"
#include <QTableWidget>
#include <QScrollArea>
#include <QAbstractSpinBox>
#include "tests/uartcapture.h"
#include <QTableView>
#include <QTabWidget>
#include <QTextBrowser>
#include "core/version.h"
#include "core/diagnosticreport.h"
#include "core/linkdiagnostics.h"
#include "core/logiclevel.h"
#include "core/measlog.h"
#include "core/measstats.h"
#include "core/measure.h"
#include "core/mcpserver.h"
#include "core/metertheme.h"
#include "core/remoteapi.h"
#include "core/benchreport.h"
#include "core/scopecsv.h"
#include "core/lissajous.h"
#include "core/livemark.h"
#include "core/qrimage.h"
#include "core/remotehub.h"
#include "core/remoteserver.h"
#include "core/screenshotcache.h"
#include "core/ripple.h"
#include "core/scpiclient.h"
#include "core/firmwarerelease.h"
#include "core/updatecheck.h"
#include "core/waterfall.h"
#include "ui/xydialog.h"
#include "core/mask.h"
#include "core/eyediagram.h"
#include "core/audiotracer.h"
#include "ui/connectioncheckdialog.h"
#include "ui/controldock.h"
#include "ui/scopedial.h"
#include "core/composite.h"
#include "ui/videopanel.h"
#include "core/firmwaredrive.h"
#include "core/openoscimage.h"
#include "ui/feedbackdialog.h"
#include "ui/language.h"
#include "ui/mainwindow.h"
#include "ui/usbtools.h"
#include "ui/startupsplash.h"
#include "ui/paneldetail.h"
#include "ui/scopeicons.h"
#include <QSignalBlocker>
#include "ui/measbar.h"
#include "ui/overview.h"
#include "ui/serverdialog.h"
#include "ui/settle.h"
#include "ui/measurementoverlays.h"
#include "ui/theme.h"
#include "ui/toolschematics.h"
#include "ui/virtualdialog.h"
#include "ui/waveview.h"

#include <QAction>
#include <QMenu>
#include <QStandardPaths>
#include <QStatusBar>
#include <QApplication>
#include <QCheckBox>
#include <QClipboard>
#include <QComboBox>
#include <QDoubleSpinBox>
#include <QPointer>
#include <QDir>
#include <QElapsedTimer>
#include <QEventLoop>
#include <QFile>
#include <QFileInfo>
#include <QFontMetrics>
#include <QHelpEvent>
#include <QJsonArray>
#include <QJsonDocument>
#include <QLabel>
#include <QLineEdit>
#include <QPlainTextEdit>
#include <QStackedWidget>
#include <QMouseEvent>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QPushButton>
#include <QRegularExpression>
#include <QSettings>
#include <QSlider>
#include <QSet>
#include <QSplitter>
#include <QTemporaryDir>
#include <QThread>
#include <QSemaphore>
#include <QTimer>
#include <QToolTip>
#include <QUrl>
#include <QtPlugin>
#include <QtWebSockets/QWebSocket>

#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <functional>

Q_IMPORT_PLUGIN(QWindowsIntegrationPlugin)

namespace {

template<class Predicate>
bool waitUntil(Predicate ready)
{
    QElapsedTimer timer;
    timer.start();
    while (!ready() && timer.elapsed() < 5000) {
        QApplication::processEvents();
        QThread::msleep(1);
    }
    return ready();
}

void require(bool condition, const char *description)
{
    if (!condition) {
        std::fprintf(stderr, "FAIL: %s\n", description);
        std::exit(EXIT_FAILURE);
    }
}

void checkSharedThemes()
{
    QFile file(QStringLiteral(":/displays/palettes.json"));
    require(file.open(QIODevice::ReadOnly), "shared palettes are bundled");
    const auto palettes = QJsonDocument::fromJson(file.readAll()).array();
    QSet<int> seen;
    const auto previous = theme::selected();
    for (const auto &item : palettes) {
        const auto entry = item.toObject();
        const auto mode = theme::fromId(entry.value("id").toString(), theme::Mode::Count);
        require(mode != theme::Mode::Count && !seen.contains(int(mode)), "unique desktop theme ID");
        seen.insert(int(mode));
        theme::apply(mode);
        require(theme::channel(0) == QColor(entry.value("channel1").toString())
                && theme::channel(1) == QColor(entry.value("channel2").toString())
                && theme::color("#060d1b") == QColor(entry.value("screen").toString()),
                "Android and desktop share screen and channel colours");
    }
    theme::apply(previous);
    require(seen.size() == int(theme::Mode::Count), "every theme is available on both platforms");
    std::puts("PASS: shared Android and desktop palettes");
}

void checkPanelDetails()
{
    panel::Key key(QStringLiteral("DC"));
    key.setProperty("accentChannel", 0);
    key.setCheckable(true);
    key.resize(34, 28);
    const auto lamp = [&key] {
        return key.grab(QRect(4, 4, 4, 4)).toImage();
    };
    const auto off = lamp();
    const QSignalBlocker block(&key);
    key.setChecked(true);
    const auto ch1 = lamp();
    key.setProperty("accentChannel", 1);
    const auto ch2 = lamp();
    require(ch1 != off && ch2 != off && ch1 != ch2, "channel lamps follow silent changes");
    key.setEnabled(false);
    require(lamp() == off, "disabled channel keys do not glow");

    const QImage glyph = scopeIcon({{{3, 5}, {13, 5}}}).pixmap(16, 16).toImage();
    require(glyph.pixelColor(8, 7).alpha() > 0 && glyph.pixelColor(8, 8).alpha() > 0
            && glyph.pixelColor(8, 5).alpha() == 0, "single-stroke icons center on their ink");
    std::puts("PASS: panel lamps and centered scope icons");
}

void checkStartupSplash()
{
    const auto nl = StartupSplash::artwork(false, 2);
    const auto en = StartupSplash::artwork(true, 2);
    require(nl.size() == QSize(1120, 500) && nl.devicePixelRatio() == 2,
            "splash keeps logical dimensions at high DPI");
    require(nl.toImage() != en.toImage(), "startup status follows the selected language");
    StartupSplash splash(false);
    splash.show();
    QApplication::processEvents();
    require(splash.isVisible() && !splash.testAttribute(Qt::WA_QuitOnClose), "early startup feedback");
    QWidget window;
    window.show();
    splash.finish(&window);
    require(window.isVisible() && !splash.isVisible(), "splash hands over to the first window");
    std::puts("PASS: localized startup splash and window handoff");
}

void checkVersionIdentity()
{
    const QString version = QStringLiteral(DGSCOPE_VERSION);
    const QString build = QString::number(DGSCOPE_BUILD);
    require(version.contains(QLatin1Char('.')) && DGSCOPE_BUILD > 0, "version macros are set");
    require(QString::fromLatin1(ZOYI_GUI_VERSION).endsWith(QStringLiteral(".") + build),
            "the build string ends with the build number");

    MainWindow window(QString(), false, nullptr, false);
    require(window.windowTitle().contains(QStringLiteral("DGscope %1").arg(version)),
            "the window title shows the version");
    auto *brand = window.findChild<QLabel *>(QStringLiteral("scopeBrand"));
    auto *chip = window.findChild<QWidget *>(QStringLiteral("stateChip"));
    auto *audio = window.findChild<QWidget *>(QStringLiteral("audioButton"));
    require(brand && chip && audio && brand->text() == QStringLiteral("DGscope"),
            "toolbar contains the wordmark, trigger state and speaker");
    auto *toolbar = brand->parentWidget()->layout();
    require(toolbar && toolbar->count() > 0, "toolbar has a control group");
    auto *row = toolbar->itemAt(0)->layout();
    require(row && row->indexOf(brand) == 0 && row->indexOf(chip) == 1 && row->indexOf(audio) > 1,
            "branding precedes the trigger and audio controls");
    auto *next = row->itemAt(row->indexOf(audio) + 1);
    require(!next || !next->widget() || next->widget()->objectName() != QStringLiteral("toolbarSeparator"),
            "no trailing separator after the speaker");
    auto *status = window.findChild<QLabel *>(QStringLiteral("appVersionLabel"));
    require(status && status->text() == QStringLiteral("DGscope %1 (%2)").arg(version, build),
            "the status bar shows the version and build");
    auto *info = window.findChild<QLabel *>(QStringLiteral("appVersionInfo"));
    require(info && info->text().contains(QStringLiteral("DGscope %1").arg(version))
            && info->text().contains(QString::fromLatin1(ZOYI_GUI_VERSION)),
            "the information page shows the version and the build string");
    auto *feedback = window.findChild<QPushButton *>(QStringLiteral("feedbackButton"));
    require(feedback && feedback->text() == QStringLiteral("Probleem melden"),
            "the information page offers a feedback button");
    std::puts("PASS: one version and build identity across the UI");
}

void checkUpdateVersions()
{
    using updatecheck::isNewerVersion;
    using updatecheck::versionFromTag;
    require(versionFromTag(QStringLiteral("1.0-windows")) == QStringLiteral("1.0"),
            "a stable release tag parses to its version");
    require(versionFromTag(QStringLiteral("1.10-windows")) == QStringLiteral("1.10"),
            "a two-digit minor parses");
    require(versionFromTag(QStringLiteral("12.3-windows")) == QStringLiteral("12.3"),
            "a two-digit major parses");
    require(versionFromTag(QStringLiteral("beta-1.37-windows")).isEmpty(),
            "a beta tag is not offered as a stable release");
    require(versionFromTag(QStringLiteral("v1.27")).isEmpty(), "an unrelated tag does not parse");
    require(versionFromTag(QStringLiteral("1.0")).isEmpty(),
            "a tag without the platform suffix does not parse");
    require(isNewerVersion(QStringLiteral("1.1"), QStringLiteral("1.0")),
            "a later minor version is newer");
    require(isNewerVersion(QStringLiteral("1.10"), QStringLiteral("1.9")),
            "minor versions compare as numbers");
    require(isNewerVersion(QStringLiteral("2.0"), QStringLiteral("1.99")),
            "a later major version is newer");
    require(!isNewerVersion(QStringLiteral("1.0"), QStringLiteral("1.0")),
            "the same version is not newer");
    require(!isNewerVersion(QStringLiteral("1.0"), QStringLiteral("1.1")),
            "an earlier version is not newer");
    require(!isNewerVersion(QStringLiteral("1.0"), QStringLiteral("no version")),
            "a malformed version is not newer");
    std::puts("PASS: stable release tags and version ordering for the update notice");
}

void checkFirmwareRelease()
{
    using namespace firmwareRelease;
    require(isNewerVersion(QStringLiteral("0.24.0"), QStringLiteral("0.23.3")),
            "a later OpenOSC version is newer");
    require(isNewerVersion(QStringLiteral("v0.24.0"), QStringLiteral("OpenOSC 0.23.3")),
            "version prefixes are ignored");
    require(!isNewerVersion(QStringLiteral("0.24.0"), QStringLiteral("0.24.0")),
            "the same OpenOSC version is not newer");
    require(isNewerVersion(QStringLiteral("0.24.0"), QStringLiteral("0.24.0-rc1")),
            "a stable release is newer than its pre-release");
    require(!isNewerVersion(QStringLiteral("0.24.0-rc1"), QStringLiteral("0.24.0")),
            "a pre-release is older than the stable release");
    require(isNewerVersion(QStringLiteral("0.24.0-rc2"), QStringLiteral("0.24.0-rc1")),
            "pre-release numbers compare");
    require(!isNewerVersion(QStringLiteral("0.24.0+build"), QStringLiteral("0.24.0")),
            "build metadata does not make a version newer");
    require(!isNewerVersion(QStringLiteral("nonsense"), QStringLiteral("0.23.3")),
            "a malformed version is not newer");

    const QByteArray releases = R"([
        {"tag_name":"v0.23.3","draft":false,"prerelease":false,"published_at":"2026-01-01T00:00:00Z","assets":[
            {"name":"OpenOSC-Firmware-ZT703S-v0.23.3.OSC","browser_download_url":"https://github.com/bve/OpenOSC/releases/download/v0.23.3/OpenOSC-Firmware-ZT703S-v0.23.3.OSC","size":100}
        ]},
        {"tag_name":"v0.24.0","draft":false,"prerelease":false,"published_at":"2026-02-01T00:00:00Z","assets":[
            {"name":"OpenOSC-Firmware-ZT703S-v0.24.0.OSC","browser_download_url":"https://github.com/bve/OpenOSC/releases/download/v0.24.0/OpenOSC-Firmware-ZT703S-v0.24.0.OSC","size":100}
        ]},
        {"tag_name":"v0.24.0-rc1","draft":false,"prerelease":true,"published_at":"2026-03-01T00:00:00Z","assets":[
            {"name":"OpenOSC-Firmware-ZT703S-v0.24.0-rc1.OSC","browser_download_url":"https://github.com/bve/OpenOSC/releases/download/v0.24.0-rc1/OpenOSC-Firmware-ZT703S-v0.24.0-rc1.OSC","size":100}
        ]},
        {"tag_name":"v0.25.0","draft":false,"prerelease":false,"published_at":"2026-04-01T00:00:00Z","assets":[
            {"name":"OpenOSC-Firmware-ZT703S-v0.25.0.OSC","browser_download_url":"https://evil.example/OpenOSC-Firmware-ZT703S-v0.25.0.OSC","size":100}
        ]}
    ])";
    const auto stable = latestFirmware(releases, QStringLiteral("ZT703S"), true);
    require(stable.version == QStringLiteral("0.24.0")
                && stable.firmware.name == QStringLiteral("OpenOSC-Firmware-ZT703S-v0.24.0.OSC"),
            "the background check finds the newest stable firmware without a digest");
    const auto any = latestFirmware(releases, QStringLiteral("ZT703S"), false);
    require(any.version == QStringLiteral("0.24.0-rc1") && any.prerelease,
            "a pre-release is used when the installed version is a pre-release");
    require(latestFirmware(releases, QStringLiteral("ZT706S"), true).version.isEmpty(),
            "a release without a matching model asset is ignored");

    const QByteArray complete = R"([
        {"tag_name":"v0.24.0","draft":false,"prerelease":false,"published_at":"2026-02-01T00:00:00Z","assets":[
            {"name":"OpenOSC-Recovery-ZT703S-v0.24.0.ZTK","browser_download_url":"https://github.com/bve/OpenOSC/releases/download/v0.24.0/OpenOSC-Recovery-ZT703S-v0.24.0.ZTK","size":120,"digest":"sha256:aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa"},
            {"name":"OpenOSC-Firmware-ZT703S-v0.24.0.OSC","browser_download_url":"https://github.com/bve/OpenOSC/releases/download/v0.24.0/OpenOSC-Firmware-ZT703S-v0.24.0.OSC","size":100,"digest":"sha256:aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa"}
        ]}
    ])";
    const auto pair = latestPair(complete, QStringLiteral("ZT703S"));
    require(pair.version == QStringLiteral("0.24.0") && pair.recovery.size == 120
                && pair.firmware.size == 100 && pair.recovery.sha256.size() == 64,
            "the download parser still requires a complete verified pair");
    require(latestPair(releases, QStringLiteral("ZT703S")).version.isEmpty(),
            "a notification-only release is not offered for download");
    std::puts("PASS: OpenOSC versions and release notices");
}

void checkDiagnosticReport()
{
    DiagnosticReportInput input;
    input.generatedAt = QStringLiteral("2026-12-06T12:00:00");
    input.appVersion = QStringLiteral("DGscope Beta 1.22 (build 144) · 0.1.8+smooth.nl.144");
    input.os = QStringLiteral("Windows 11 · 10.0.22631 · x86_64");
    input.qt = QStringLiteral("6.8.0");
    input.connected = true;
    input.port = QStringLiteral("COM6");
    input.meterModel = QStringLiteral("ZT703S");
    input.firmware = QStringLiteral("OpenOSC 0.23.3");
    input.clock = QStringLiteral("200");
    input.scpiVersion = QStringLiteral("1.0");

    const QString dutch = diagnosticReport(input, false);
    require(dutch.startsWith(QStringLiteral("DGscope diagnostisch rapport")),
            "the Dutch report has a title");
    require(dutch.contains(QStringLiteral("Poort: COM6")), "the report shows the port");
    require(dutch.contains(QStringLiteral("ZT703S")) && dutch.contains(QStringLiteral("OpenOSC 0.23.3")),
            "the report shows the meter and firmware");
    require(dutch.contains(QStringLiteral("Klok (MHz): 200")), "the report shows the clock");
    require(dutch.contains(QStringLiteral("geen meetwaarden of SCPI-verkeer")),
            "the Dutch report states what it excludes");

    const QString english = diagnosticReport(input, true);
    require(english.startsWith(QStringLiteral("DGscope diagnostic report")),
            "the English report has a title");
    require(english.contains(QStringLiteral("Port: COM6")), "the English report shows the port");
    require(english.contains(QStringLiteral("no measurements or SCPI traffic")),
            "the English report states what it excludes");

    input.connected = false;
    input.port.clear();
    input.meterModel.clear();
    input.firmware.clear();
    input.clock.clear();
    input.scpiVersion.clear();
    const QString offline = diagnosticReport(input, false);
    require(offline.contains(QStringLiteral("Status: niet verbonden")), "the report shows an offline link");
    require(!offline.contains(QStringLiteral("Poort:")) && !offline.contains(QStringLiteral("Meter:")),
            "an offline report omits link details");

    FeedbackDialog dialog(dutch, nullptr);
    require(dialog.reportText() == dutch, "the feedback dialog shows the report");
    require(dialog.findChild<QPushButton *>(QStringLiteral("copyDiagnosticReport")),
            "the feedback dialog offers copying");
    require(dialog.findChild<QPushButton *>(QStringLiteral("openDiagnosticIssue")),
            "the feedback dialog offers opening GitHub");
    std::puts("PASS: diagnostic report in Dutch and English");
}

void checkLinkDiagnostics()
{
    using namespace linkdiagnostics;

    const auto statusOf = [](const QVector<Result> &results, Check check) {
        for (const Result &result : results) {
            if (result.check == check)
                return result.status;
        }
        return Status::Skip;
    };

    Snapshot healthy;
    healthy.port = QStringLiteral("COM6");
    healthy.portPresent = true;
    healthy.opened = true;
    healthy.complete = true;
    healthy.idn = QStringLiteral("OpenOSC,ZT703S,00000000,0.23.3");
    healthy.caps = QStringLiteral("MODEL=ZT703S,FW=0.23.3,DATA=WAVE;SPEC");
    healthy.mode = QStringLiteral("SCOP");
    healthy.perf = QStringLiteral("1000,200000000,1,0,0,0,0");
    healthy.clockMode = QStringLiteral("200");
    healthy.frameSeen = true;

    const auto changed = [&healthy](auto change) {
        Snapshot snapshot = healthy;
        change(snapshot);
        return snapshot;
    };
    struct Case {
        const char *name;
        Snapshot snapshot;
        Check check;
        Status expected;
    };
    const Case cases[] = {
        {"no port", changed([](Snapshot &s) { s.port.clear(); s.portPresent = false; }),
         Check::Port, Status::Fail},
        {"missing port", changed([](Snapshot &s) { s.portPresent = false; }),
         Check::Port, Status::Fail},
        {"bad idn", changed([](Snapshot &s) { s.idn = QStringLiteral("garbage"); }),
         Check::Identity, Status::Fail},
        {"old firmware", changed([](Snapshot &s) { s.caps = QStringLiteral("MODEL=ZT703S,FW=0.22.0"); }),
         Check::Firmware, Status::Warn},
        {"no caps", changed([](Snapshot &s) { s.caps = QStringLiteral("NAN"); }),
         Check::Firmware, Status::Warn},
        {"dmm frames skip", changed([](Snapshot &s) {
             s.mode = QStringLiteral("DMM");
             s.frameSeen = false;
         }), Check::Frames, Status::Skip},
        {"slow clock", changed([](Snapshot &s) { s.perf = QStringLiteral("1,100000000"); }),
         Check::Clock, Status::Warn},
        {"clock edge", changed([](Snapshot &s) { s.perf = QStringLiteral("1,200000000.5"); }),
         Check::Clock, Status::Pass},
        {"clock beyond edge", changed([](Snapshot &s) { s.perf = QStringLiteral("1,200000000.51"); }),
         Check::Clock, Status::Warn},
        {"frames missing", changed([](Snapshot &s) { s.frameSeen = false; }),
         Check::Frames, Status::Warn},
        {"open fail", changed([](Snapshot &s) {
             s.opened = false;
             s.openError = QStringLiteral("busy");
         }), Check::Open, Status::Fail},
        {"link lost", changed([](Snapshot &s) {
             s.idn.clear();
             s.linkError = QStringLiteral("kabel weg");
         }), Check::Identity, Status::Fail},
        {"not openosc", changed([](Snapshot &s) {
             s.idn = QStringLiteral("ZOYI,ZT703S,00000000,1.0");
         }), Check::Firmware, Status::Fail},
        {"no mode", changed([](Snapshot &s) { s.mode.clear(); }),
         Check::Mode, Status::Warn},
        {"frames disabled", changed([](Snapshot &s) {
             s.checkFrames = false;
             s.frameSeen = false;
         }), Check::Frames, Status::Skip},
    };
    for (const Case &item : cases) {
        const QVector<Result> results = evaluate(item.snapshot, false);
        require(statusOf(results, item.check) == item.expected, item.name);
    }

    const QVector<Result> healthyResults = evaluate(healthy, false);
    require(healthyResults.size() == int(Check::Count), "one result per diagnostic check");
    for (Check check : {Check::Port, Check::Open, Check::Identity, Check::Firmware,
                        Check::Mode, Check::Clock, Check::Frames})
        require(statusOf(healthyResults, check) == Status::Pass,
                "a healthy link passes every check");

    require(checkName(Check::Port, true) == QStringLiteral("Port"), "the English port label");
    require(statusName(Status::Warn, true) == QStringLiteral("Warning"),
            "the English warning label");
    require(statusOf(evaluate(healthy, true), Check::Clock) == Status::Pass,
            "the healthy clock passes in English");

    require(ownsCookie(kCookieBase), "the first diagnostic cookie is in the namespace");
    require(ownsCookie(kCookieBase + kQueryCount - 1),
            "the last diagnostic cookie is in the namespace");
    require(!ownsCookie(0) && !ownsCookie(kCookieBase - 1)
                && !ownsCookie(kCookieBase + kQueryCount),
            "diagnostic cookies stay out of other namespaces");

    Session session(QStringLiteral("COM6"), true);
    require(session.start(true, false) == Session::Start::Open,
            "an offline session asks for an open");
    session.onOpened();
    QVector<Session::Query> queries;
    while (std::optional<Session::Query> query = session.nextQuery())
        queries.append(*query);
    require(queries.size() == kQueryCount, "the session sends one query per check");
    QSet<qint64> cookies;
    for (const Session::Query &query : queries) {
        require(ownsCookie(query.cookie), "the session uses the diagnostic cookie namespace");
        require(!cookies.contains(query.cookie), "each diagnostic query has its own cookie");
        cookies.insert(query.cookie);
    }
    for (const Session::Query &query : queries) {
        QString answer;
        if (query.command == QStringLiteral("*IDN?"))
            answer = QStringLiteral("OpenOSC,ZT703S,00000000,0.23.3");
        else if (query.command == QStringLiteral("SYST:CAP?"))
            answer = QStringLiteral("MODEL=ZT703S,FW=0.23.3,DATA=WAVE;SPEC");
        else if (query.command == QStringLiteral("SYST:MODE?"))
            answer = QStringLiteral("SCOP");
        else if (query.command == QStringLiteral("SYST:PERF?"))
            answer = QStringLiteral("1,200000000,1,0,0,0,0");
        else
            answer = QStringLiteral("200");
        session.onResponse(query.cookie, query.command, answer);
    }
    require(session.waitingForFrames(), "a scope session waits for a frame");
    require(statusOf(session.results(false), Check::Frames) == Status::Pending,
            "frames stay pending while waiting");
    session.onFrameSeen();
    require(session.done(), "a received frame finishes the session");
    const QVector<Result> completed = session.results(false);
    for (Check check : {Check::Port, Check::Open, Check::Identity, Check::Firmware,
                        Check::Mode, Check::Clock, Check::Frames})
        require(statusOf(completed, check) == Status::Pass,
                "a completed healthy session passes");

    Session reused(QStringLiteral("COM7"), true);
    require(reused.start(true, true) == Session::Start::Queries,
            "an online session reuses the link");
    QVector<Session::Query> retry;
    while (auto query = reused.nextQuery())
        retry.append(*query);
    require(retry.size() == queries.size(), "retry sends a complete query set");
    for (const auto &old : queries)
        reused.onResponse(old.cookie, old.command, "old");
    require(!reused.done() && !reused.waitingForFrames(), "old replies cannot finish a retry");
    for (const auto &current : retry)
        reused.onResponse(current.cookie, current.command, "SCOP");
    require(reused.waitingForFrames(), "current replies start the frame wait");
    reused.onLinkLost("USB disconnected");
    reused.onFrameSeen();
    reused.onFrameTimeout();
    reused.onLinkLost("late timeout");
    require(reused.done() && !reused.waitingForFrames() && !reused.snapshot().frameSeen
            && reused.snapshot().linkError == "USB disconnected" && !reused.nextQuery(),
            "a disconnect ends diagnosis even with late frames or timeouts");

    Session noPort(QString(), true);
    require(noPort.start(false, false) == Session::Start::Done,
            "an empty port stops the session");
    require(statusOf(noPort.results(false), Check::Port) == Status::Fail,
            "the empty port fails");

    std::puts("PASS: link diagnostics checks and cookie session");
}

void checkConnectionCheckDialog()
{
    using namespace linkdiagnostics;

    ConnectionCheckDialog dialog(nullptr);
    dialog.setPort(QStringLiteral("COM6"), true);
    auto *port = dialog.findChild<QLabel *>(QStringLiteral("connectionCheckPort"));
    auto *retry = dialog.findChild<QPushButton *>(QStringLiteral("retryConnectionCheck"));
    auto *copy = dialog.findChild<QPushButton *>(QStringLiteral("copyConnectionCheck"));
    require(port && port->text().contains(QStringLiteral("COM6")),
            "the dialog shows the selected port");
    require(retry && !retry->isEnabled(), "retry is disabled while checking");
    require(copy && !copy->isEnabled(), "copy is disabled before there are results");

    const QVector<Result> results = {
        {Check::Port, Status::Pass, QStringLiteral("COM6")},
        {Check::Open, Status::Pass, QStringLiteral("Poort geopend.")},
        {Check::Identity, Status::Warn, QStringLiteral("OpenOSC ZT703S")},
        {Check::Firmware, Status::Pass, QStringLiteral("OpenOSC 0.23.3")},
        {Check::Mode, Status::Pass, QStringLiteral("SCOP")},
        {Check::Clock, Status::Pass, QStringLiteral("200.000 MHz")},
        {Check::Frames, Status::Pass, QStringLiteral("Frames ontvangen.")},
    };
    dialog.setResults(results);
    dialog.setBusy(false);
    dialog.setSummary(QStringLiteral("Alle controles zijn geslaagd."));

    auto *portStatus = dialog.findChild<QLabel *>(QStringLiteral("diagnosticStatus0"));
    auto *identityStatus = dialog.findChild<QLabel *>(QStringLiteral("diagnosticStatus2"));
    auto *framesDetail = dialog.findChild<QLabel *>(QStringLiteral("diagnosticDetail6"));
    auto *summary = dialog.findChild<QLabel *>(QStringLiteral("connectionCheckSummary"));
    require(portStatus && portStatus->text() == QStringLiteral("OK"),
            "a passing check shows OK");
    require(identityStatus && identityStatus->text() == QStringLiteral("Let op"),
            "a warning check shows Let op");
    require(framesDetail && framesDetail->text() == QStringLiteral("Frames ontvangen."),
            "the dialog shows the check detail");
    require(summary && summary->text() == QStringLiteral("Alle controles zijn geslaagd."),
            "the dialog shows the summary");
    require(retry->isEnabled(), "retry is enabled after the check");
    require(copy->isEnabled(), "copy is enabled once results exist");

    copy->click();
    require(QGuiApplication::clipboard()->text() == dialog.reportText(),
            "copy puts the complete result on the clipboard");
    require(dialog.reportText().contains(QStringLiteral("Verbinding controleren"))
                && dialog.reportText().contains(QStringLiteral("Poort: COM6"))
                && dialog.reportText().contains(QStringLiteral("Frames ontvangen.")),
            "the result report includes the port and details");

    std::puts("PASS: connection check dialog and report");
}

void checkConnectionEntry()
{
    MainWindow window(QString(), false, nullptr, false);
    auto *button = window.findChild<QPushButton *>(QStringLiteral("checkConnectionButton"));
    require(button && button->text() == QStringLiteral("Verbinding controleren"),
            "the system page offers the connection check");
    require(button->property("mainAction").toBool(),
            "the connection check is the main system action");
    std::puts("PASS: connection check entry on the system page");
}

void checkConnectionCheckEmptyPort()
{
    MainWindow window(QString(), false, nullptr, false);
    auto *ports = window.findChild<QComboBox *>(QStringLiteral("portCombo"));
    auto *button = window.findChild<QPushButton *>(QStringLiteral("checkConnectionButton"));
    require(ports && button, "the system page has a port picker and a check button");
    ports->clear();
    button->click();
    QApplication::processEvents();

    auto *opened = dynamic_cast<ConnectionCheckDialog *>(
        window.findChild<QWidget *>(QStringLiteral("connectionCheckDialog")));
    QPointer<ConnectionCheckDialog> dialog = opened;
    require(dialog && dialog->isVisible(), "the check button opens the dialog");
    auto *summary = dialog->findChild<QLabel *>(QStringLiteral("connectionCheckSummary"));
    auto *portStatus = dialog->findChild<QLabel *>(QStringLiteral("diagnosticStatus0"));
    require(summary && summary->text().contains(QStringLiteral("fout")),
            "an empty port reports a failure");
    require(portStatus && portStatus->text() == QStringLiteral("Fout"),
            "the port row reports the failure");
    dialog->reject();
    QApplication::processEvents();
    require(dialog.isNull() || !dialog->isVisible(), "closing the dialog clears the check");
    std::puts("PASS: connection check handles an empty port");
}

void checkConnectionCheckOnline()
{
    MainWindow window(QString(), false, nullptr, false);
    QObject::disconnect(&window, nullptr, nullptr, nullptr);
    require(QMetaObject::invokeMethod(&window, "onOpened",
                                      Q_ARG(QString, QStringLiteral("COM6"))),
            "simulate an open meter connection");
    QApplication::processEvents();

    auto *button = window.findChild<QPushButton *>(QStringLiteral("checkConnectionButton"));
    require(button, "the system page has a check button");
    QVector<qint64> sent;
    QObject::connect(&window, &MainWindow::wantQuery, &window, [&](const QString &, qint64 cookie) {
        if (linkdiagnostics::ownsCookie(cookie))
            sent.append(cookie);
    });
    button->click();
    QApplication::processEvents();
    auto *opened = dynamic_cast<ConnectionCheckDialog *>(
        window.findChild<QWidget *>(QStringLiteral("connectionCheckDialog")));
    QPointer<ConnectionCheckDialog> dialog = opened;
    require(dialog && dialog->isVisible(), "the online check opens the dialog");

    struct Answer {
        const char *command;
        const char *text;
    };
    const Answer answers[] = {
        {"*IDN?", "OpenOSC,ZT703S,00000000,0.23.3"},
        {"SYST:CAP?", "MODEL=ZT703S,FW=0.23.3,DATA=WAVE;SPEC"},
        {"SYST:MODE?", "SCOP"},
        {"SYST:PERF?", "1,200000000,1,0,0,0,0"},
        {"SYST:CLOC:MODE?", "200"},
    };
    require(sent.size() == int(std::size(answers)), "all diagnostic queries were issued");
    for (int i = 0; i < int(std::size(answers)); ++i) {
        require(QMetaObject::invokeMethod(
                    &window, "onResponse",
                    Q_ARG(qint64, sent.at(i)),
                    Q_ARG(QString, QString::fromLatin1(answers[i].command)),
                    Q_ARG(QString, QString::fromLatin1(answers[i].text))),
                "answer a diagnostic query");
    }
    QApplication::processEvents();

    auto *identity = dialog->findChild<QLabel *>(QStringLiteral("diagnosticStatus2"));
    auto *summary = dialog->findChild<QLabel *>(QStringLiteral("connectionCheckSummary"));
    auto *frames = dialog->findChild<QLabel *>(QStringLiteral("diagnosticStatus6"));
    require(identity && identity->text() == QStringLiteral("OK"),
            "an online check reuses the link and passes IDN");
    require(frames && frames->text() == QStringLiteral("Bezig…"),
            "the scope check waits for a frame");
    require(summary && summary->text().contains(QStringLiteral("frames")),
            "the dialog reports the frame wait");
    dialog->reject();
    QApplication::processEvents();
    require(dialog.isNull() || !dialog->isVisible(), "closing the online check stops it");
    std::puts("PASS: connection check reuses an online link");
}

void checkConnectionCheckEnglish()
{
    QSettings().setValue(QStringLiteral("appearance/language"), QStringLiteral("en"));
    ConnectionCheckDialog dialog(nullptr);
    dialog.setPort(QStringLiteral("COM6"), true);
    const QVector<linkdiagnostics::Result> results = {
        {linkdiagnostics::Check::Port, linkdiagnostics::Status::Pass, QStringLiteral("COM6")},
        {linkdiagnostics::Check::Open, linkdiagnostics::Status::Warn, QStringLiteral("Warning detail")},
    };
    dialog.setResults(results);
    dialog.setBusy(false);
    auto *portStatus = dialog.findChild<QLabel *>(QStringLiteral("diagnosticStatus0"));
    auto *openStatus = dialog.findChild<QLabel *>(QStringLiteral("diagnosticStatus1"));
    auto *retry = dialog.findChild<QPushButton *>(QStringLiteral("retryConnectionCheck"));
    require(portStatus && portStatus->text() == QStringLiteral("OK"),
            "English keeps the OK status");
    require(openStatus && openStatus->text() == QStringLiteral("Warning"),
            "English translates the warning status");
    require(retry && retry->text() == QStringLiteral("Check again"),
            "English translates the retry button");
    require(dialog.reportText().startsWith(QStringLiteral("Check connection"))
                && dialog.reportText().contains(QStringLiteral("Port: COM6")),
            "English translates the result report");
    QSettings().remove(QStringLiteral("appearance/language"));
    std::puts("PASS: connection check in English");
}

WaveFrame sineCapture(bool running, int sequence)
{
    WaveFrame frame;
    frame.running = running;
    frame.full = !running;
    frame.scal = 0.0005;
    frame.recT0 = -0.010;
    frame.recT1 = 0.010;
    frame.seq = sequence;
    frame.stampMs = sequence;
    auto &channel = frame.ch[0];
    channel.valid = true;
    channel.count = 4000;
    channel.xorig = frame.recT0;
    channel.xinc = (frame.recT1 - frame.recT0) / (channel.count - 1);
    channel.yinc = 0.00375;
    channel.vdiv = 0.1;
    frame.recN = channel.count;
    frame.baseInt = channel.xinc;
    for (int i = 0; i < channel.count; ++i)
        channel.v.append(float(0.125 * std::sin(i * 0.0314)));
    return frame;
}

void checkIdleScope()
{
    class CountedScope : public WaveView {
    public:
        int paints = 0;
        void paintEvent(QPaintEvent *event) override
        {
            ++paints;
            WaveView::paintEvent(event);
        }
    } scope;
    scope.resize(800, 420);
    scope.setAttribute(Qt::WA_DontShowOnScreen);
    scope.setAfterglow(0);
    scope.setRecord(sineCapture(false, 7));
    scope.show();
    const auto wait = [](int ms) {
        QEventLoop loop;
        QTimer::singleShot(ms, &loop, &QEventLoop::quit);
        loop.exec();
    };
    wait(150);
    const auto plain = scope.grab().toImage();
    scope.paints = 0;
    wait(650);
    require(scope.paints <= 1, "stationary scope avoids repeated keepalive paints");
    scope.showAdjustment("CH1 100 mV/div");
    require(scope.grab().toImage() != plain, "temporary adjustment visible on a stopped scope");
    wait(1700);
    require(scope.grab().toImage() == plain, "temporary adjustment cleared without a new frame");
    std::puts("PASS: stopped scope sleeps between overlay changes");
}

// Time the same held record on each run. Report timing rather than imposing
// machine-dependent wall-clock thresholds on shared CI runners.
void benchmarkScopeRendering(int iterations)
{
    WaveView scope;
    scope.resize(1200, 760);
    auto record = sineCapture(false, 8);
    for (int channels : {1, 2}) {
        if (channels == 2) {
            record.ch[1] = record.ch[0];
            for (float &sample : record.ch[1].v)
                sample = sample > 0 ? 0.06f : -0.06f;
        }
        scope.setRecord(record);
        for (bool glow : {false, true}) {
            scope.setTraceGlow(glow);
            scope.refreshTheme();
            QVector<double> times;
            QElapsedTimer clock;
            for (int i = 0; i < iterations; ++i) {
                clock.start();
                scope.refreshTheme();
                times.append(clock.nsecsElapsed() / 1e6);
            }
            std::sort(times.begin(), times.end());
            std::printf("BENCH: 1200x760 channels=%d glow=%d n=%d median=%.3f ms p95=%.3f ms\n",
                        channels, int(glow), iterations, times[iterations / 2], times[(iterations * 95 - 1) / 100]);
            require(scope.frame().seq == record.seq && scope.frame().ch[0].v == record.ch[0].v,
                    "repainting preserves the held samples");
        }
    }
}

void checkCaptureIsolation()
{
    const auto key = QStringLiteral("trace/average");
    QSettings().setValue(key, 4);
    WaveView scope;
    QSettings().remove(key);
    auto live = sineCapture(true, 1);
    live.ch[0].v.fill(1.0f);
    scope.setFrame(live);
    live.ch[0].v.fill(0.0f);
    scope.setFrame(live);
    require(scope.frame().ch[0].v.first() == 0.75f, "a continuous run averages four frames");
    auto held = sineCapture(false, 2);
    scope.setRecord(held);
    require(scope.recordMatchesFrame(), "a held full capture belongs to the displayed frame");
    live.seq = 3;
    scope.setFrame(live);
    require(scope.frame().ch[0].v.first() == 0.0f && !scope.hasRecord(),
            "RUN discards the held buffer and the previous average");
    live.ch[0].v.fill(1.0f);
    live.ch[0].vdiv *= 2;
    scope.setFrame(live);
    require(scope.frame().ch[0].v.first() == 1.0f, "changing V/div starts a new average");
    live.ch[0].v.fill(0.0f);
    scope.resetAveraging(0);
    scope.setFrame(live);
    require(scope.frame().ch[0].v.first() == 0.0f, "changing coupling starts a new average");
    live.full = true;
    scope.setRecord(live);
    require(scope.recordMatchesFrame(), "the running overview matches the current sequence");
    ++live.seq;
    scope.setFrame(live);
    require(scope.canExportRecord() && !scope.recordMatchesFrame(),
            "an older overview requires explicit confirmation");
    live.running = false;
    scope.setFrame(live);
    require(!scope.canExportRecord(), "STOP invalidates the previous running overview");
    scope.setRecord(held);
    scope.resetCapture();
    require(!scope.hasFrame() && !scope.hasRecord() && !scope.canExportRecord(),
            "a new session cannot export the previous buffer");
    std::puts("PASS: averaging and full records stay within the current acquisition");
}

void checkScopeCsv()
{
    QTemporaryDir dir;
    require(dir.isValid(), "create a CSV test directory");
    const auto path = dir.filePath("capture.csv");
    const auto now = QDateTime::currentDateTime();
    auto frame = sineCapture(false, 7);
    frame.ch[0].v = {0.25f, 0.5f};
    frame.ch[1] = frame.ch[0];
    frame.ch[1].vHi = {0.75f, 1.0f};
    require(writeScopeCsv(path, frame, true, true, now) == 2, "commit both CSV rows");
    const auto read = [&] {
        QFile file(path);
        require(file.open(QIODevice::ReadOnly), "read the exported capture");
        return file.readAll();
    };
    const auto original = read();
    require(original.startsWith("# SIMULATION whole record") && original.contains("seq 7")
            && original.contains("time_s,ch1_V,ch2_min_V,ch2_max_V")
            && original.contains(",0.25,0.25,0.75"), "CSV preserves simulation, sequence and peaks");
    frame.full = false;
    require(!writeScopeCsv(path, frame, true, true, now) && read() == original,
            "a partial buffer never overwrites a full capture");
    require(!writeScopeCsv(dir.filePath("missing/data.csv"), frame, false, false, now),
            "an unavailable destination reports failure");
    frame.ch[1].xinc *= 2;
    require(writeScopeCsv(path, frame, false, false, now) == 2
            && read().startsWith("# ZOYI shown frame")
            && read().contains("time1_s,ch1_V,time2_s,ch2_min_V,ch2_max_V"),
            "replacing a capture keeps distinct time columns");
    std::puts("PASS: scope CSV source, peak values, time columns and safe replacement");
}

void checkAutoscale()
{
    WaveView scope;
    scope.resize(800, 420);
    const auto held = sineCapture(false, 20);
    scope.setRecord(held);
    scope.overviewMoveTo(0.7, true);
    scope.followAutoScale();

    auto scaled = held;
    scaled.seq = 21;
    scaled.scal = held.scal / 2;
    scaled.settled = false;
    scope.setFrame(scaled);
    require(scope.frame().seq == held.seq, "AUTO preserves the last trace while the scope settles");

    scaled.settled = true;
    scope.setFrame(scaled);
    require(scope.frame().seq == scaled.seq
            && std::abs(scope.timeToX(0) - scope.timeRect().center().x()) < 1.0,
            "AUTO shows the new trace at the trigger without touching the overview");
    std::puts("PASS: AUTO recovers the visible trace");
}

void checkTriggerDropout()
{
    WaveView scope;
    scope.setStableTrigger(true);
    const auto capture = sineCapture(true, 1);
    scope.setFrame(capture);

    auto gap = capture;
    gap.seq = 2;
    gap.ch[0] = ChannelFrame{};
    scope.setFrame(gap);
    require(scope.frame().seq == capture.seq && scope.frame().ch[0].valid,
            "a single missing frame does not blank the running trace");

    const auto recovered = sineCapture(true, 3);
    scope.setFrame(recovered);
    require(scope.frame().seq == recovered.seq, "the trace updates immediately when the signal returns");

    scope.setFrame(gap);
    QEventLoop timeout;
    QTimer::singleShot(350, &timeout, &QEventLoop::quit);
    timeout.exec();
    require(scope.frame().seq == gap.seq && !scope.frame().ch[0].valid,
            "a sustained dropout clears the old trace");
    std::puts("PASS: trigger dropout preserves the last good trace briefly");
}

void checkTraceGlow()
{
    WaveView scope;
    scope.resize(800, 420);
    scope.setAttribute(Qt::WA_DontShowOnScreen);
    scope.show();

    auto square = sineCapture(false, 1);
    auto &samples = square.ch[0].v;
    for (int i = 0; i < samples.size(); ++i)
        samples[i] = i % 200 < 100 ? 0.125f : -0.125f;
    scope.setRecord(square);
    scope.setTraceGlow(false);
    const QImage sharp = scope.grab().toImage();
    scope.setTraceGlow(true);
    const QImage glowing = scope.grab().toImage();
    int opaque = 0;
    int changed = 0;
    // The thin phosphor core contrasts with the glass even with glow off.
    const QColor traceColor = theme::color(theme::kScopePlotBackground).lightness() > 128
        ? theme::channel(0).darker(120) : theme::channel(0).lighter(138);
    for (int x = 70; x < sharp.width() - 70; ++x) {
        for (int y = 30; y < sharp.height() - 30; ++y) {
            const QColor off = sharp.pixelColor(x, y);
            const QColor on = glowing.pixelColor(x, y);
            if (off.rgb() == traceColor.rgb()) {
                ++opaque;
                require(on == off, "glow preserves the opaque square-wave core");
            }
            changed += on != off;
        }
    }
    require(opaque > 100, "the fine core contains opaque pixels at the expected color");
    require(changed > 100, "glow adds visible pixels around a sharp trace");
    scope.setTraceGlow(false);
    require(scope.grab().toImage() == sharp && scope.frame().seq == square.seq,
            "turning off glow restores the same stopped capture pixel for pixel");

    const auto key = QStringLiteral("trace/glow");
    QSettings().remove(key);
    {
        MainWindow window(QString(), false, nullptr, false);
        auto *toggle = window.findChild<QPushButton *>(QStringLiteral("traceGlowButton"));
        auto *view = window.findChild<WaveView *>();
        require(toggle && view && toggle->isChecked() && view->traceGlow(), "the toolbar starts with glow enabled");
        auto *trail = window.findChild<QSlider *>(QStringLiteral("scopeAfterglow"));
        require(trail && trail->value() == view->afterglow(), "the graph page reflects the afterglow setting");
        trail->setValue(0);
        require(view->afterglow() == 0 && view->traceGlow(), "persistence can be disabled independently of glow");
        trail->setValue(37);
        toggle->click();
        require(!view->traceGlow() && !QSettings().value(key, true).toBool(), "the toolbar stores the disabled setting");
    }
    {
        MainWindow window(QString(), false, nullptr, false);
        auto *toggle = window.findChild<QPushButton *>(QStringLiteral("traceGlowButton"));
        auto *view = window.findChild<WaveView *>();
        require(toggle && view && !toggle->isChecked() && !view->traceGlow(), "the disabled setting survives reopening");
        require(view->afterglow() == 37, "afterglow intensity survives reopening independently of glow");
        view->setAfterglow(22);
    }
    QSettings().remove(key);
    std::puts("PASS: optional glow preserves the stopped square wave and is remembered");
}

void sendMouse(QWidget &target, QEvent::Type type, QPoint position, Qt::MouseButton button,
               Qt::MouseButtons buttons)
{
    QMouseEvent event(type, QPointF(position), QPointF(target.mapToGlobal(position)),
                      button, buttons, Qt::NoModifier);
    QApplication::sendEvent(&target, &event);
}

void checkLogicLevels()
{
    const auto square = [](double lo, double hi, double duty = 0.5) {
        QVector<float> v;
        v.reserve(4000);
        for (int i = 0; i < 4000; ++i)
            v.append(float((i % 100) < int(100 * duty) ? hi : lo));
        return v;
    };

    const auto ttl = logiclevel::classify(square(0.05, 4.95), 1e-6);
    require(ttl.state == logiclevel::State::Square, "a 5 V square is a TTL logic square");
    require(logiclevel::badge(ttl.state) == "1", "a square carries the 1 badge");
    require(ttl.low < 0.2 && ttl.high > 4.8, "the classifier finds both plateaus");
    require(ttl.runs.size() == 80, "the TTL square yields one run per plateau");
    require(ttl.runs.first().high && !ttl.runs.at(1).high,
            "the runs alternate between high and low");
    require(std::abs(ttl.runs.first().mid - 24.5e-6) < 1e-9,
            "a run is centred in its plateau");
    require(logiclevel::runBadge(ttl.state, true) == "1"
            && logiclevel::runBadge(ttl.state, false) == "0",
            "a TTL square labels its plateaus 1 and 0");

    require(logiclevel::classify(square(0.0, 3.3), 1e-6).state == logiclevel::State::Square,
            "a 3.3 V square is TTL compatible");

    const auto lv18 = logiclevel::classify(square(0.0, 1.8), 1e-6);
    require(lv18.state == logiclevel::State::Square,
            "a 1.8 V square is a digital square with its own levels");
    require(lv18.runs.size() == 80, "the 1.8 V square labels every plateau too");
    require(logiclevel::runBadge(lv18.state, true) == "1"
            && logiclevel::runBadge(lv18.state, false) == "0",
            "a 1.8 V logic high gets 1 and its low gets 0");

    require(logiclevel::classify(square(-5.0, 5.0), 1e-6).state == logiclevel::State::Square,
            "each channel decides from its own levels, not a fixed TTL family");

    QVector<float> sine(4000);
    for (int i = 0; i < sine.size(); ++i)
        sine[i] = float(2.5 * std::sin(2.0 * 3.141592653589793 * i / 100.0));
    const auto analog = logiclevel::classify(sine, 1e-6);
    require(analog.state == logiclevel::State::Floating, "a sine is not a digital line");
    require(logiclevel::badge(analog.state) == "?", "a sine shows ?");
    require(analog.runs.isEmpty(), "a floating sine has no plateaus to label");
    require(std::abs(analog.mean) < 0.05, "the floating level is the signal mean");

    require(logiclevel::classify(QVector<float>(4000, 3.3f), 1e-6).state == logiclevel::State::High,
            "a steady 3.3 V line is a static high");
    require(logiclevel::classify(QVector<float>(4000, 0.1f), 1e-6).state == logiclevel::State::Low,
            "a steady 0.1 V line is a static low");

    QVector<float> pickup(4000);
    for (int i = 0; i < pickup.size(); ++i)
        pickup[i] = float(1.6 + 0.8 * std::sin(2.0 * 3.141592653589793 * 50.0 * i * 1e-6));
    const auto pickupResult = logiclevel::classify(pickup, 1e-6);
    require(pickupResult.state == logiclevel::State::Floating,
            "50 Hz pickup is not a digital line");
    require(pickupResult.mean > 1.0 && pickupResult.mean < 2.6,
            "the floating ? follows the actual signal voltage");

    require(logiclevel::classify(QVector<float>(), 1e-6).state == logiclevel::State::Unknown,
            "an empty capture is unknown");

    // Every plateau gets its own badge at its own level; a floating ? sits at
    // the voltage it was measured at instead of at the top of the plot.
    WaveView scope;
    scope.resize(800, 420);
    scope.setAttribute(Qt::WA_DontShowOnScreen);
    scope.show();
    auto frame = sineCapture(false, 1);
    for (int i = 0; i < frame.ch[0].v.size(); ++i)
        frame.ch[0].v[i] = 0.0f;
    scope.setRecord(frame);
    const QImage plain = scope.grab().toImage();

    WaveView::LogicBadges badges;
    badges.active = true;
    const double span = frame.ch[0].xinc * (frame.ch[0].v.size() - 1);
    for (int k = 0; k < 4; ++k) {
        for (int high = 0; high < 2; ++high) {
            WaveView::LogicMark mark;
            mark.t = frame.ch[0].xorig + (0.12 + 0.25 * k) * span;
            mark.volts = high ? 0.3 : -0.3;
            mark.channel = 0;
            mark.text = high ? QStringLiteral("1") : QStringLiteral("0");
            mark.place = high ? WaveView::LogicMark::Place::Above
                              : WaveView::LogicMark::Place::Below;
            badges.marks.append(mark);
        }
    }
    scope.setLogicBadges(badges);
    const QImage marked = scope.grab().toImage();
    const QColor channel = theme::channel(0);
    const auto accentIn = [&](const QImage &shot, int x, int y) {
        const QColor c = shot.pixelColor(x, y);
        return qAbs(c.red() - channel.red()) + qAbs(c.green() - channel.green())
               + qAbs(c.blue() - channel.blue()) < 40;
    };
    const auto accent = [&](int x, int y) { return accentIn(marked, x, y); };
    const auto clusters = [&](int y0, int y1) {
        int count = 0;
        bool inside = false;
        for (int x = 0; x < marked.width(); ++x) {
            bool hit = false;
            for (int y = y0; y < y1 && !hit; ++y)
                hit = accent(x, y);
            if (hit && !inside)
                ++count;
            inside = hit;
        }
        return count;
    };
    require(clusters(0, marked.height() / 5) >= 3,
            "the logic overlay paints a 1 above every high plateau");
    require(clusters(marked.height() * 4 / 5, marked.height()) >= 3,
            "the logic overlay paints a 0 below every low plateau");

    // A fast square must not turn the overlay into a strip of 1s and 0s: the
    // per-plateau labels need a readable pitch and stay off below it, while a
    // slower square keeps labelling every pulse.
    const auto plateauBadges = [&](int periods) {
        WaveView::LogicBadges wave;
        wave.active = true;
        // Spread the pulses over the visible plot, not the whole record: the
        // gate is about the pixels the labels land on.
        const QRectF area = scope.timeRect();
        const double pxPerSec = (scope.timeToX(0.001) - scope.timeToX(0.0)) / 0.001;
        const double pitch = area.width() / periods / pxPerSec;
        const double tLeft = (area.left() - scope.timeToX(0.0)) / pxPerSec;
        for (int k = 0; k < 2 * periods; ++k) {
            const bool high = (k % 2) == 0;
            WaveView::LogicMark mark;
            mark.t = tLeft + (k + 0.5) * pitch / 2.0;
            mark.volts = high ? 0.3 : -0.3;
            mark.channel = 0;
            mark.text = high ? QStringLiteral("1") : QStringLiteral("0");
            mark.place = high ? WaveView::LogicMark::Place::Above
                              : WaveView::LogicMark::Place::Below;
            mark.plateau = true;
            wave.marks.append(mark);
        }
        return wave;
    };
    const auto topAccent = [&](const QImage &shot) {
        int count = 0;
        for (int y = 0; y < shot.height() / 5; ++y)
            for (int x = 0; x < shot.width(); ++x)
                count += accentIn(shot, x, y) ? 1 : 0;
        return count;
    };
    scope.setLogicBadges(plateauBadges(80));
    require(topAccent(scope.grab().toImage()) == 0,
            "a packed square drops the per-pulse labels instead of crowding them");
    scope.setLogicBadges(plateauBadges(20));
    require(topAccent(scope.grab().toImage()) > 20,
            "a square with room still labels every pulse");

    scope.clearLogicBadges();
    require(scope.grab().toImage() == plain, "clearing the logic badges restores the plot");

    badges.marks.clear();
    WaveView::LogicMark floating;
    floating.t = frame.ch[0].xorig + 0.5 * span;
    floating.volts = 0.2;
    floating.channel = 0;
    floating.text = QStringLiteral("?");
    floating.place = WaveView::LogicMark::Place::At;
    badges.marks.append(floating);
    scope.setLogicBadges(badges);
    const QImage floatingShot = scope.grab().toImage();
    int floatingAccent = 0;
    for (int y = floatingShot.height() * 20 / 100; y < floatingShot.height() * 30 / 100; ++y) {
        for (int x = floatingShot.width() / 2 - 40; x <= floatingShot.width() / 2 + 40; ++x) {
            const QColor c = floatingShot.pixelColor(x, y);
            if (qAbs(c.red() - channel.red()) + qAbs(c.green() - channel.green())
                    + qAbs(c.blue() - channel.blue()) < 40)
                ++floatingAccent;
        }
    }
    require(floatingAccent > 5, "the floating ? sits at the measured voltage");
    scope.clearLogicBadges();

    MeasurementOverlays overlays(scope);
    overlays.updateLogicLevels(frame);
    require(scope.grab().toImage() != plain, "a low signal gets a live logic badge");
    overlays.updateLogicLevels(WaveFrame{});
    require(scope.grab().toImage() == plain, "missing samples clear the previous logic verdict");
    overlays.updateLogicLevels(frame);
    overlays.clearLogicLevels();
    require(scope.grab().toImage() == plain, "disabling DIGITAL removes the overlay");

    const auto key = QStringLiteral("analysis/logicLevels");
    QSettings().remove(key);
    {
        MainWindow window(QString(), false, nullptr, false);
        auto *button = window.findChild<QPushButton *>(QStringLiteral("logicLevelsButton"));
        require(button && button->isCheckable() && !button->isChecked(),
                "the logic-level button starts off");
        button->click();
        require(QSettings().value(key).toBool(), "the logic-level button is remembered");
        auto *bottomRow = window.findChild<QWidget *>(QStringLiteral("bottomRow"));
        require(bottomRow && bottomRow->isAncestorOf(button),
                "the logic-level button sits in the measurement row");
        button->click();
        require(!QSettings().value(key).toBool(), "the logic-level button clears again");
    }
    std::puts("PASS: logic-level badges per plateau and the floating question mark");
}

void checkRipple()
{
    constexpr double pi = 3.14159265358979323846;
    constexpr double sampleRate = 10.0e6;
    const auto make = [&](int count, auto value) {
        QVector<float> samples(count);
        for (int i = 0; i < count; ++i)
            samples[i] = float(value(double(i) / sampleRate));
        return samples;
    };

    const ripple::Limits limits{true, 0.0, 6.0, 0.005};
    const auto sine = make(5000, [&](double t) {
        return 5.0 + 0.05 * std::sin(2.0 * pi * 100.0e3 * t);
    });
    const auto measured = ripple::analyze(sine, {}, 1.0 / sampleRate, limits);
    require(measured.valid(), "a periodic 100 kHz ripple is measured");
    require(std::abs(measured.vpp - 0.1) < 0.006, "the ripple Vpp is peak to peak");
    require(measured.top > 5.04 && measured.top < 5.06, "the top marker is robust");
    require(measured.bottom > 4.94 && measured.bottom < 4.96, "the bottom marker is robust");
    require(std::abs(measured.frequency - 100.0e3) < 1000.0, "the ripple frequency is measured");
    require(measured.cycles >= 10, "several cycles feed the top and bottom medians");

    const auto triangle = make(6000, [&](double t) {
        double phase = 100.0e3 * t;
        phase -= std::floor(phase);
        return 5.0 + 0.04 * (1.0 - 4.0 * std::abs(phase - 0.5));
    });
    const auto tri = ripple::analyze(triangle, {}, 1.0 / sampleRate, limits);
    require(tri.valid() && std::abs(tri.vpp - 0.08) < 0.006, "a triangular ripple is measured");

    const auto square = make(6000, [&](double t) {
        double phase = 100.0e3 * t;
        phase -= std::floor(phase);
        return 5.0 + (phase < 0.5 ? 0.06 : -0.06);
    });
    const auto sq = ripple::analyze(square, {}, 1.0 / sampleRate, limits);
    require(sq.valid() && std::abs(sq.vpp - 0.12) < 0.006, "a square ripple is measured");

    QVector<float> noise(6000);
    quint32 seed = 0x12345678u;
    for (int i = 0; i < noise.size(); ++i) {
        seed = seed * 1664525u + 1013904223u;
        noise[i] = float(5.0 + 0.1 * (double(seed >> 8) / 16777216.0 - 0.5));
    }
    require(!ripple::analyze(noise, {}, 1.0 / sampleRate, limits).valid(),
            "noise is not reported as a ripple");

    auto spiked = sine;
    spiked[1234] += 0.3f;
    const auto robust = ripple::analyze(spiked, {}, 1.0 / sampleRate, limits);
    require(robust.valid() && robust.vpp < 0.15, "one spike does not become the ripple Vpp");

    const auto tiny = make(6000, [&](double t) {
        return 5.0 + 0.0015 * std::sin(2.0 * pi * 100.0e3 * t);
    });
    const auto low = ripple::analyze(tiny, {}, 1.0 / sampleRate, {true, 0.0, 6.0, 0.001});
    require(low.status == ripple::Status::LowResolution, "a ripple below the ADC resolution is marked");

    const auto clipped = make(5000, [&](double t) {
        return 5.0 + 2.0 * std::sin(2.0 * pi * 100.0e3 * t);
    });
    require(ripple::analyze(clipped, {}, 1.0 / sampleRate, limits).status == ripple::Status::Clipped,
            "a clipped signal is marked");

    const auto few = make(300, [&](double t) {
        return 5.0 + 0.05 * std::sin(2.0 * pi * 100.0e3 * t);
    });
    require(ripple::analyze(few, {}, 1.0 / sampleRate, limits).status == ripple::Status::TooFewCycles,
            "too few cycles are marked");

    require(ripple::analyze(QVector<float>(4000, 5.0f), {}, 1.0 / sampleRate, limits).status
                == ripple::Status::NoRipple,
            "a flat rail has no ripple");
    require(ripple::analyze(QVector<float>(), {}, 1.0 / sampleRate, limits).status
                == ripple::Status::Unknown,
            "an empty capture is unknown");

    WaveView scope;
    scope.resize(800, 420);
    scope.setAttribute(Qt::WA_DontShowOnScreen);
    scope.show();
    scope.setRecord(sineCapture(false, 1));
    const QImage plain = scope.grab().toImage();
    WaveView::RippleOverlay overlay;
    overlay.active = true;
    overlay.ch[0].shown = true;
    overlay.ch[0].valid = true;
    overlay.ch[0].top = 0.12;
    overlay.ch[0].bottom = -0.12;
    overlay.ch[0].text = QStringLiteral("Rimpel 240 mVpp · 1 kHz");
    scope.setRippleOverlay(overlay);
    const QImage marked = scope.grab().toImage();
    const QColor channel = theme::channel(0);
    int accent = 0;
    for (int x = 0; x < marked.width(); ++x) {
        for (int y = 0; y < marked.height(); ++y) {
            const QColor c = marked.pixelColor(x, y);
            if (c == plain.pixelColor(x, y))
                continue;
            if (qAbs(c.red() - channel.red()) + qAbs(c.green() - channel.green())
                    + qAbs(c.blue() - channel.blue()) < 40)
                ++accent;
        }
    }
    require(accent > 100, "the ripple markers and badge paint across the plot");
    WaveView::RippleOverlay unknown = overlay;
    unknown.ch[0].valid = false;
    unknown.ch[0].text = QStringLiteral("?");
    scope.setRippleOverlay(unknown);
    require(scope.grab().toImage() != plain, "the ? badge paints when the ripple is unreliable");
    scope.clearRippleOverlay();
    require(scope.grab().toImage() == plain, "clearing the ripple overlay restores the plot");

    MeasurementOverlays overlays(scope);
    overlays.updateRipple(scope.record());
    const QImage live = scope.grab().toImage();
    require(live != plain, "ripple analysis reaches the waveform");
    overlays.clearRipple();
    require(scope.grab().toImage() == plain, "disabling ripple clears markers and text");
    overlays.updateRipple(scope.record());
    require(scope.grab().toImage() == live, "re-enabling ripple draws immediately after reset");

    const auto key = QStringLiteral("analysis/ripple");
    QSettings().remove(key);
    {
        MainWindow window(QString(), false, nullptr, false);
        auto *button = window.findChild<QPushButton *>(QStringLiteral("rippleButton"));
        require(button && button->isCheckable() && !button->isChecked(),
                "the ripple button starts off");
        button->click();
        require(QSettings().value(key).toBool(), "the ripple button is remembered");
        auto *bottomRow = window.findChild<QWidget *>(QStringLiteral("bottomRow"));
        require(bottomRow && bottomRow->isAncestorOf(button),
                "the ripple button sits in the measurement row");
        button->click();
        require(!QSettings().value(key).toBool(), "the ripple button clears again");
    }
    std::puts("PASS: robust ripple Vpp, markers and button state");
}

void checkOverviewDrag()
{
    WaveView scope;
    scope.resize(800, 420);
    OverviewStrip overview(&scope);
    overview.resize(800, 60);
    overview.setAttribute(Qt::WA_DontShowOnScreen);
    overview.show();

    const auto capture = sineCapture(true, 1);
    scope.setFrame(capture);
    scope.setRecord(capture);
    scope.overviewMoveTo(0.55, true);
    double start = 0, width = 0, trigger = 0;
    require(scope.overviewBox(start, width, trigger), "the overview has a selection");

    // Match the overview's 40 px left gutter and 80 px space for the mode button.
    const int range = overview.width() - 120;
    const QPoint handle(40 + qRound((start + width / 2) * range), overview.height() / 2);
    const QPoint destination = handle - QPoint(range / 5, 0);
    overview.grab();
    sendMouse(overview, QEvent::MouseButtonPress, handle, Qt::LeftButton, Qt::LeftButton);
    sendMouse(overview, QEvent::MouseMove, destination, Qt::NoButton, Qt::LeftButton);
    const QImage dragged = overview.grab().toImage();

    auto shifted = capture;
    shifted.seq++;
    shifted.recT0 += 0.002;
    shifted.recT1 += 0.002;
    scope.setFrame(shifted);
    require(overview.grab().toImage() == dragged,
            "an incoming acquisition does not move the selection while held");

    sendMouse(overview, QEvent::MouseButtonRelease, destination, Qt::LeftButton, Qt::NoButton);
    double released = 0;
    require(scope.overviewBox(released, width, trigger)
            && std::abs(released - (start - 0.2)) < 0.01,
            "the overview releases to the selected part of the record");
    std::puts("PASS: overview selection stays under the mouse");
}

void checkMeterSave()
{
    const QTemporaryDir storage;
    const QDir drive(storage.path());
    require(storage.isValid() && drive.mkpath(QStringLiteral("openosc/UPDATE")),
            "create an isolated Recovery drive fixture");
    const firmwareDrive::Volume meter{firmwareDrive::Mode::Recovery, drive.canonicalPath(),
        QFileInfo(drive.filePath(QStringLiteral("openosc/UPDATE"))).canonicalFilePath(), QString()};

    QImage image(openoscImage::Width, openoscImage::Height, QImage::Format_RGB888);
    image.fill(Qt::yellow);
    const QByteArray firstPng = openoscImage::encodePng(image);
    image.fill(Qt::cyan);
    const QByteArray nextPng = openoscImage::encodePng(image);
    require(!firstPng.isEmpty() && !nextPng.isEmpty(), "prepare two OpenOSC PNGs");
    const auto base = QStringLiteral("diagram");
    const auto first = firmwareDrive::saveScreenshot(meter, base, firstPng);
    require(first == QStringLiteral("diagram-openosc.png"), "direct save creates SCREENSHOTS");
    require(firmwareDrive::saveScreenshot(meter, base, firstPng) == first,
            "saving the same bytes reuses the previous file");
    const auto second = firmwareDrive::saveScreenshot(meter, base, nextPng);
    require(second == QStringLiteral("diagram-openosc-2.png"), "a conflicting file gets a new name");

    const QDir screenshots(drive.filePath(QStringLiteral("openosc/SCREENSHOTS")));
    QFile original(screenshots.filePath(first));
    QFile saved(screenshots.filePath(second));
    require(original.open(QIODevice::ReadOnly) && original.readAll() == firstPng
            && saved.open(QIODevice::ReadOnly) && saved.readAll() == nextPng
            && screenshots.entryList(QDir::Files | QDir::Hidden).size() == 2,
            "both PNGs retain their original bytes and no temporary files remain");

    auto factory = meter;
    factory.mode = firmwareDrive::Mode::Factory;
    require(firmwareDrive::saveScreenshot(factory, base, nextPng).isEmpty(),
            "Factory mode is not used as a screenshot destination");
    std::puts("PASS: saving on the meter preserves existing PNGs");
}

void checkFunctionPanels()
{
    MainWindow window(QString(), false, nullptr, false);
    window.setAttribute(Qt::WA_DontShowOnScreen);
    window.resize(1280, 960);
    window.show();
    QApplication::processEvents();

    auto *paletteButton = window.findChild<QPushButton *>(QStringLiteral("nextThemeButton"));
    auto *menu = window.findChild<QMenu *>(QStringLiteral("appearanceThemeMenu"));
    require(paletteButton && menu, "theme selector exists");
    menu->setAttribute(Qt::WA_DontShowOnScreen);
    const auto original = theme::selected();
    paletteButton->click();
    require(menu->isVisible() && theme::selected() == original, "clicking opens the palette without cycling");
    menu->hide();
    for (auto mode : {theme::Mode::White, theme::Mode::WarmLight, original}) {
        auto *choice = menu->actions().at(int(mode));
        choice->trigger();
        require(theme::selected() == mode && choice->isChecked() && !choice->icon().isNull(),
                "a theme can be selected directly from its swatch");
    }
    std::puts("PASS: direct theme picker");
    for (const char *base : {"scopeScaleDial", "scopeScaleLabel", "scopeScaleValue"}) {
        const QString prefix = QString::fromLatin1(base);
        auto *first = window.findChild<QWidget *>(prefix + QLatin1Char('1'));
        auto *second = window.findChild<QWidget *>(prefix + QLatin1Char('2'));
        require(first && second && first->size() == second->size()
                    && first->mapTo(&window, QPoint()).y() == second->mapTo(&window, QPoint()).y()
                    && first->mapTo(&window, QPoint()).x() < second->mapTo(&window, QPoint()).x(),
                "both channels align their dials, captions and LCDs");
    }
    auto *keys = window.findChild<QWidget *>(QStringLiteral("instrumentKeys"));
    require(keys && keys->findChildren<QPushButton *>().size() == 8,
            "all eight instrument shortcuts are present");
    auto *measurements = window.findChild<MeasBar *>();
    require(measurements && measurements->width() > window.width() * 0.9,
            "the readouts span the scope and the instrument panel");
    auto *audio = window.findChild<QLabel *>(QStringLiteral("scopeAudioVolumeValue"));
    auto *system = window.findChild<QWidget *>(QStringLiteral("scopeAcquisition"));
    auto *sim = system->findChild<QPushButton *>("panelSimulator");
    auto *automatic = system->findChild<QPushButton *>("scopeAutoscale");
    auto *programmer = keys->findChild<QPushButton *>("panelXgecu");
    auto *analyzer = keys->findChild<QPushButton *>("panelLogicAnalyzer");
    require(sim && automatic && sim->x()<automatic->x() && sim->y()==automatic->y()
            && programmer && analyzer && programmer->x()>analyzer->x() && programmer->y()==analyzer->y(),
            "simulator in acquisition row and programmer next to Ulegqin");
    auto *time = window.findChild<QWidget *>(QStringLiteral("horiz"));
    auto *dial = window.findChild<QWidget *>(QStringLiteral("scopeScaleDial1"));
    require(audio && system && time && dial, "the responsive control stack is present");
    auto *dock = window.findChild<ControlDock *>();
    auto *trigger = window.findChild<QWidget *>(QStringLiteral("frontTriggerCard"));
    auto *probe = window.findChild<QComboBox *>(QStringLiteral("scopeProbe1"));
    auto *buffer = window.findChild<QComboBox *>(QStringLiteral("recordDepth"));
    auto *roll = window.findChild<QPushButton *>(QStringLiteral("scopeRoll"));
    auto *center = window.findChild<QPushButton *>(QStringLiteral("scopeTimeCenter"));
    auto *config = window.findChild<QPushButton *>(QStringLiteral("triggerTypeButton"));
    auto *zero = window.findChild<QPushButton *>(QStringLiteral("triggerZeroButton"));
    auto *field = window.findChild<QComboBox *>(QStringLiteral("advancedTriggerField"));
    auto *value = window.findChild<QComboBox *>(QStringLiteral("advancedTriggerValue"));
    require(dock && trigger && probe && buffer && roll && center && config && zero && field && value,
            "the time base and both trigger views have their controls");
    const auto bounds = [dock](QWidget *w) { return QRect(w->mapTo(dock, QPoint()), w->size()); };
    const int compactHeight = window.minimumHeight();
    int compactDiameter = 0;
    auto *secondDial = window.findChild<QWidget *>("scopeScaleDial2");
    auto *timeDial = window.findChild<QWidget *>("scopeTimeDial");
    auto *levelDial = window.findChild<QWidget *>("scopeLevelDial");
    require(secondDial && timeDial && levelDial && dock->width() <= 370,
            "the narrow front panel contains all four dials");
    for (int height : {compactHeight, 1050, 1200, compactHeight}) {
        window.resize(window.width(), height);
        QApplication::processEvents();
        // Resizing the dials posts a second layout request.
        QApplication::sendPostedEvents(nullptr, QEvent::LayoutRequest);
        require(audio->height() == theme::kScopeDisplayHeight && system->height() < 175,
                "the audio LCD and controls stay bounded on a tall display");
        require(dock->rect().contains(bounds(keys)) && dock->mapTo(&window, QPoint(0, dock->height())).y() <= window.height(),
                "the complete control panel fits after shrinking the window");
        require(dial->size() == secondDial->size() && dial->size() == timeDial->size()
                    && dial->size() == levelDial->size()
                    && bounds(timeDial).center().x() == bounds(dial).center().x()
                    && bounds(levelDial).center().x() == bounds(secondDial).center().x()
                    && bounds(timeDial).center().y() == bounds(levelDial).center().y(),
                "all four dials have equal size in two aligned columns");
        if (!compactDiameter)
            compactDiameter = dial->width();
        require((height > compactHeight ? dial->width() > compactDiameter : dial->width() == compactDiameter)
                    && bounds(dial->parentWidget()).contains(bounds(dial)),
                "dials expand and return to compact size when the window shrinks");
        require(bounds(time).right() < bounds(trigger).left()
                    && bounds(time).top() == bounds(trigger).top()
                    && bounds(time).bottom() == bounds(trigger).bottom(),
                "time and trigger share a row with matching margins");
        require(bounds(time).contains(bounds(buffer)) && bounds(time).contains(bounds(center))
                    && bounds(roll).right() < bounds(center).left() && bounds(roll).top() == bounds(center).top()
                    && bounds(zero).right() < bounds(config).left() && bounds(config).top() == bounds(zero).top()
                    && bounds(trigger).right() - bounds(config).right() >= theme::kScopeCardMargins.right()
                    && bounds(config).top() - bounds(trigger).top() >= theme::kScopeCardMargins.top(),
                "time and trigger actions align with an inset from the frame");
        for (auto *key : keys->findChildren<QPushButton *>())
            require(key->isVisible() && bounds(keys).contains(bounds(key)) && !key->text().isEmpty(),
                    "each instrument shortcut fits its panel and has a caption");
        const QRect before = bounds(config);
        const QRect level = bounds(zero);
        dock->showTriggerSettings(true);
        QApplication::processEvents();
        require(field->isVisible() && value->isVisible() && bounds(config) == before && bounds(zero) == level
                    && dock->rect().contains(bounds(field)) && dock->rect().contains(bounds(value))
                    && bounds(field).top() > bounds(trigger).bottom() && bounds(value).top() > bounds(field).bottom()
                    && !bounds(field).intersects(before),
                "advanced settings fit the card without shifting the reset or back button");
        dock->showTriggerSettings(false);
        QApplication::processEvents();
        require(!field->isVisible() && !value->isVisible() && bounds(config) == before,
                "returning from trigger settings restores the same layout");
    }
    window.resize(1600, 960);
    QApplication::processEvents();

    // The function card and the detail card that reserved its height are gone.
    require(!window.findChild<QWidget *>(QStringLiteral("scopeDetails"))
                && !window.findChild<QLabel *>(QStringLiteral("activeScopeFunction")),
            "the function card and its reserved detail card are gone");

    auto *save = window.findChild<QPushButton *>(QStringLiteral("saveButton"));
    auto *connection = window.findChild<QPushButton *>(QStringLiteral("connectionButton"));
    auto *bode = window.findChild<QPushButton *>(QStringLiteral("bodeButton"));
    auto *decoder = window.findChild<QPushButton *>(QStringLiteral("decoderButton"));
    auto *math = window.findChild<QPushButton *>(QStringLiteral("mathButton"));
    require(save && connection && bode && decoder && math,
            "save, connection, Bode, Decoder and MATH keep a button");

    auto *savePanel = window.findChild<QDialog *>(QStringLiteral("savePopover"));
    require(savePanel && savePanel->isHidden(), "the save panel starts closed");
    save->click();
    require(savePanel && !savePanel->isHidden(), "the save button opens its floating panel");
    save->click();
    require(savePanel->isHidden(), "the save button closes the panel again");

    auto *mathPanel = window.findChild<QDialog *>(QStringLiteral("mathPopover"));
    require(mathPanel && mathPanel->isHidden(), "the MATH panel starts closed");
    math->click();
    require(!mathPanel->isHidden(), "MATH opens from the measurement row");
    require(mathPanel->findChild<QWidget *>(QStringLiteral("scopeMathMode")),
            "the MATH panel holds the mode picker");
    math->click();
    require(mathPanel->isHidden(), "MATH closes again");

    auto *bottomRow = window.findChild<QWidget *>(QStringLiteral("bottomRow"));
    require(bottomRow, "the measurement row exists");
    require(bottomRow->isAncestorOf(decoder) && bottomRow->isAncestorOf(math),
            "Decoder and MATH share the measurement row");
    for (const char *name : {"logicLevelsButton", "xyButton", "eyeButton", "bodeButton"}) {
        auto *button = window.findChild<QPushButton *>(QString::fromLatin1(name));
        require(button && bottomRow->isAncestorOf(button),
                "the function switches sit in the measurement row");
    }
    for (const QString &name : {QStringLiteral("markerH"), QStringLiteral("markerV"),
                                QStringLiteral("autoPlaceCursors"), QStringLiteral("markersOff"),
                                QStringLiteral("markerChannel")}) {
        auto *button = window.findChild<QPushButton *>(name);
        require(button && bottomRow->isAncestorOf(button),
                "the marker buttons sit in the measurement row");
    }
    std::puts("PASS: the function pages open in floating panels; MATH and the markers sit in the measurement row");
}

void checkMeasurementHelp(const QString &lowerBound, const QString &uncertain)
{
    WaveView scope;
    scope.resize(800, 420);
    scope.setAttribute(Qt::WA_DontShowOnScreen);
    scope.show();

    MeasBar bar;
    QObject::connect(&bar, &MeasBar::scopeReadoutChanged, &scope, &WaveView::setScopeReadout);
    scope.setScopeReadoutMask(0, (1u << meas::Vpp) | (1u << meas::Rms));
    auto frame = sineCapture(true, 1);
    frame.settled = true;
    frame.ch[0].stride = 2;
    scope.setFrame(frame);
    bar.setFrame(frame);
    meas::Result result;
    result.valid = true;
    result.clipHigh = true;
    result.mask = (1u << meas::Vpp) | (1u << meas::Rms);
    result.v[meas::Vpp] = 0.250;
    result.v[meas::Rms] = 0.088;
    bar.setFirmwareMeas(0, result);

    bool vppTip = false, rmsTip = false;
    for (auto *label : bar.findChildren<QLabel *>()) {
        if (label->property("measCh").toInt() != 0 || !label->property("measKind").isValid())
            continue;
        if (label->property("measKind").toInt() == meas::Vpp)
            vppTip = label->toolTip().startsWith(lowerBound);
        if (label->property("measKind").toInt() == meas::Rms)
            rmsTip = label->toolTip().startsWith(uncertain);
    }
    require(vppTip && rmsTip, "the measurement bar explains marked values");

    scope.grab();
    QFont font(theme::monoFamily());
    font.setPixelSize(theme::kScopeReadoutPixels);
    const int rowHeight = QFontMetrics(font).height() + 5;
    const auto showTip = [&scope](QPoint position) {
        QHelpEvent help(QEvent::ToolTip, position, scope.mapToGlobal(position));
        QApplication::sendEvent(&scope, &help);
        return help.isAccepted();
    };
    require(showTip(QPoint(90, 30)) && QToolTip::text().startsWith(lowerBound),
            "hovering over Vpp in the waveform explains the lower bound");
    require(showTip(QPoint(90, 30 + rowHeight)) && QToolTip::text().startsWith(uncertain),
            "hovering over RMS in the waveform explains the uncertainty");

    result.clipHigh = false;
    bar.setFirmwareMeas(0, result);
    scope.grab();
    require(showTip(QPoint(90, 30)) && !QToolTip::text().startsWith(lowerBound)
                && !QToolTip::text().startsWith(uncertain),
            "unmarked values show the click and drag hint instead of a clipping warning");
    QToolTip::hideText();

    // Changing only the prefix must be visible even when the number is
    // wider than its column. Exercise both corners and both unit lengths.
    for (int width : {800, 440}) {
        scope.resize(width, 420);
        for (auto kind : {meas::Vpp, meas::Fc, meas::Rms}) {
            const auto render = [&](const QString &unit) {
                for (int c = 0; c < 2; ++c) {
                    scope.setScopeReadoutMask(c, 1u << kind);
                    scope.setScopeReadout(c, kind, QStringLiteral("999.813303 ") + unit);
                }
                return scope.grab().toImage();
            };
            const bool fc = kind == meas::Fc;
            const QImage first = render(fc ? QStringLiteral("MHz") : QStringLiteral("mV"));
            const QImage second = render(fc ? QStringLiteral("kHz") : QStringLiteral("µV"));
            for (int c = 0; c < 2; ++c) {
                const QRect corner(c * first.width() / 2, 0, first.width() / 2, first.height() / 4);
                require(first.copy(corner) != second.copy(corner),
                        "both scope readouts retain the unit prefix at narrow widths");
            }
        }
    }
}

void checkSchematicSymbols()
{
    QPalette palette;
    palette.setColor(QPalette::Base, Qt::white);
    palette.setColor(QPalette::WindowText, Qt::black);
    palette.setColor(QPalette::Link, Qt::blue);
    QImage image(560, 420, QImage::Format_RGB32);
    auto render = [&](ToolDiagramKind kind) {
        image.fill(Qt::white);
        QPainter painter(&image);
        ToolSchematicPainter(painter, palette).paint(kind);
    };
    auto outline = [&](int x, int y) { return image.pixelColor(x, y) == QColor(Qt::black); };
    auto clear = [&](int x, int y) { return image.pixelColor(x, y) == QColor(Qt::white); };

    render(ToolDiagramKind::Ohm);
    for (int x = 253; x <= 307; ++x)
        require(outline(x, 130) && outline(x, 150) && clear(x, 140),
                "a horizontal IEC resistor has two straight sides and no wire through it");
    render(ToolDiagramKind::Divider);
    require(outline(270, 175) && outline(290, 175) && clear(280, 175),
            "vertical resistor keeps its rectangular outline");
    render(ToolDiagramKind::Wheatstone);
    require(outline(213, 143) && outline(227, 157) && clear(220, 150),
            "diagonal bridge resistors rotate with their leads");
    render(ToolDiagramKind::LogicGates);
    for (int x : {150, 410})
        for (int y : {112, 292})
            require(outline(x - 48, y - 28) && outline(x + 48, y + 28),
                    "IEC logic gates have rectangular blocks");
    require(outline(468, 292) && clear(463, 292), "inverter has a hollow output bubble");
    std::puts("PASS: IEC resistor outlines and rectangular logic gates");
}

void checkToolset()
{
    MainWindow window(QString(), false, nullptr, false);
    auto *key = window.findChild<QPushButton *>("toolsetButton");
    require(key && key->isEnabled() && !window.findChild<QWidget *>("toolsetPage"),
            "toolset available offline without building the menu at startup");
    key->click();
    auto *tools = window.findChild<QStackedWidget *>("toolPages");
    require(tools && tools->findChildren<QWidget *>("toolDiagram").isEmpty(),
            "opening the menu does not build the calculators");
    require(key->isChecked() && tools->count() == 108, "108 built-in calculators");
    require(window.findChild<QPushButton *>("toolKey107") != nullptr, "the last tool is available");
    auto *menu = window.findChild<QWidget *>("toolMenu");
    auto *toolView = window.findChild<QWidget *>("toolView");
    auto *back = window.findChild<QPushButton *>("toolBack");
    auto *menuTitle = window.findChild<QLabel *>("toolTitle");
    require(menu && toolView && back && menuTitle, "the toolset has a menu, a tool view and a back key");
    auto *findTool = menu->findChild<QLineEdit *>("toolSearch");
    require(findTool, "tool search field");
    findTool->setText("oHm");
    require(!menu->findChild<QPushButton *>("toolKey1")->isHidden()
            && menu->findChild<QPushButton *>("toolKey107")->isHidden(), "tools filtered by name");
    findTool->clear();
    require(!menu->findChild<QPushButton *>("toolKey107")->isHidden(), "tool grid restored");
    require(!menu->isHidden() && toolView->isHidden(), "the menu opens first and the tool view stays hidden");
    require(window.findChildren<QPushButton *>(QRegularExpression("^toolReserved\\d+$")).isEmpty(),
            "no disabled placeholder keys remain in the menu");
    window.findChild<QPushButton *>("toolKey1")->click();
    require(!toolView->isHidden() && menu->isHidden(), "the key strip hides when a tool opens");
    require(tools->currentWidget()->findChildren<QAction *>("toolMeasure").size() == 2,
            "both Ohm calculator inputs have a physical measurement icon");
    require(ToolUnit::fromField("I (mA)").factor == 1e-3
            && ToolUnit::fromField("C (pF)").factor == 1e-12
            && ToolUnit::fromField("R (kΩ)").base == "Ω"
            && ToolUnit::fromField("Rendement (%)").base.isEmpty(), "physical field units");
    DmmPanel meter;
    meter.setActive(true);
    QString base, label;
    double reading = 0;
    meter.onReply(20, "2,4700,0,0,0,0,1,0,0,10,0");
    require(meter.toolReading(base, reading, label) && base == "Ω" && reading == 4700,
            "multimeter resistance in base units");
    meter.onReply(20, "2,4700,6,0,0,0,1,0,0,11,0");
    require(!meter.toolReading(base, reading, label), "overload cannot fill a field");
    meter.setActive(false);
    require(menuTitle->text() == "Wet van Ohm", "the tool title follows the selected key");
    back->click();
    require(!menu->isHidden() && toolView->isHidden(), "the back key returns to the menu");
    require(tools->findChildren<QWidget *>("toolDiagram").size() == 1, "only the requested tool is built");
    window.findChild<QPushButton *>("toolKey0")->click();
    auto *r = tools->findChild<QLabel *>("resistorValue");
    require(r && r->text().startsWith("4.7 kΩ"), "four-band default");
    tools->findChild<QComboBox *>("bandCount")->setCurrentIndex(1);
    require(r->text().startsWith("47 kΩ"), "five-band calculation");
    auto *factor = tools->findChild<QComboBox *>("band3");
    factor->setCurrentIndex(factor->findData(11));
    require(r->text().startsWith("4.7 Ω"), "silver multiplier");
    const QStringList expected = {"", "12 mA", "3.33333 V", "300 Ω", "1.59155 kHz", "2 kΩ",
        "5 V", "480 Hz", "1.1 ms", "460 Ω", "3.5 W", "1 mA",
        "100 nF", "470 Ω", "1.59155 kΩ", "23 V", "712.5 mm", "6.0206 dB",
        "5 h", "300 Ω", "2 kΩ", "-10 ×", "", "466.667 mV"};
    for (int i = 1; i < expected.size(); ++i) {
        window.findChild<QPushButton *>(QStringLiteral("toolKey%1").arg(i))->click();
        auto *page = tools->currentWidget();
        auto *result = page->findChild<QLabel *>("result0");
        require(tools->currentIndex() == i && result, "every tool key opens its page");
        require(page->findChild<QWidget *>("toolDiagram") != nullptr,
                "every tool page has a schematic");
        if (i == 22)
            require(result->text().endsWith("µm"), "trace width shown in micrometres");
        else
            require(result->text() == expected[i], "calculator result");
        auto *input = page->findChild<QLineEdit *>();
        input->setText("0");
        require(result->text() == "—", "invalid input clears result");
    }
    for (int i = 0; i < tools->count(); ++i) {
        window.findChild<QPushButton *>(QStringLiteral("toolKey%1").arg(i))->click();
        auto *page = tools->currentWidget();
        int blocks = 0;
        for (auto *widget : page->findChildren<QWidget *>())
            if (widget->property("toolBlock").toBool())
                ++blocks;
        require(blocks == 4, "every tool page is divided in four blocks");
        require(page->findChild<QWidget *>("toolDiagram") != nullptr, "every tool page has a schematic");
    }
    window.findChild<QPushButton *>("toolKey1")->click();
    auto *ohms = tools->currentWidget();
    ohms->findChild<QLineEdit *>()->setText("1,5");
    require(ohms->findChild<QLabel *>("result0")->text() == "1.5 mA", "decimal comma accepted");

    window.findChild<QPushButton *>("toolKey12")->click();
    auto *codePage = tools->currentWidget();
    auto *codeValue = codePage->findChild<QLabel *>("result0");
    auto *codeDetail = codePage->findChild<QLabel *>("codeDetail");
    auto *codeEdit = codePage->findChild<QLineEdit *>("codeInput");
    auto *codeMode = codePage->findChild<QComboBox *>("codeMode");
    codeEdit->setText("104");
    require(codeValue->text() == "100 nF", "condensator code");
    codeEdit->setText("103K");
    require(codeValue->text() == "10 nF" && codeDetail->text().contains("10 %"),
            "condensator tolerance letter");
    codeMode->setCurrentIndex(1);
    codeEdit->setText("472");
    require(codeValue->text() == "4.7 kΩ", "three-digit SMD code");
    codeEdit->setText("1002");
    require(codeValue->text() == "10 kΩ", "four-digit SMD code");
    codeEdit->setText("4R7");
    require(codeValue->text() == "4.7 Ω", "decimal SMD code");

    window.findChild<QPushButton *>("toolKey13")->click();
    auto *seriesPage = tools->currentWidget();
    auto *seriesValue = seriesPage->findChild<QLineEdit *>("seriesValue");
    seriesValue->setText("500");
    require(seriesPage->findChild<QLabel *>("result0")->text() == "470 Ω"
                && seriesPage->findChild<QLabel *>("result1")->text() == "560 Ω"
                && seriesPage->findChild<QLabel *>("result2")->text() == "470 Ω",
            "E12 neighbours and nearest value");
    seriesValue->setText("1000");
    require(seriesPage->findChild<QLabel *>("result0")->text() == "1 kΩ"
                && seriesPage->findChild<QLabel *>("result1")->text() == "1 kΩ"
                && seriesPage->findChild<QLabel *>("result2")->text() == "1 kΩ",
            "an exact E12 value matches on both sides");

    window.findChild<QPushButton *>("toolKey17")->click();
    auto *dbPage = tools->currentWidget();
    const auto fields = dbPage->findChildren<QLineEdit *>();
    fields.at(0)->setText("2");
    fields.at(1)->setText("1");
    require(dbPage->findChild<QLabel *>("result0")->text() == "6.0206 dB"
                && dbPage->findChild<QLabel *>("result1")->text() == "2 ×",
            "voltage ratio in decibels");
    dbPage->findChild<QComboBox *>("decibelMode")->setCurrentIndex(1);
    require(dbPage->findChild<QLabel *>("result0")->text() == "3.0103 dB", "power ratio in decibels");

    auto openTool = [&](int index) -> QWidget * {
        window.findChild<QPushButton *>(QStringLiteral("toolKey%1").arg(index))->click();
        return tools->currentWidget();
    };
    auto labelText = [](QWidget *page, const QString &name) -> QString {
        auto *label = page->findChild<QLabel *>(name);
        return label ? label->text() : QString();
    };
    auto expectResults = [&](int index, const QStringList &values) {
        QWidget *page = openTool(index);
        for (int i = 0; i < values.size(); ++i) {
            const QString actual = labelText(page, QStringLiteral("result%1").arg(i));
            if (actual != values[i])
                std::fprintf(stderr, "tool %d result %d: expected '%s' got '%s'\n", index, i,
                             qPrintable(values[i]), qPrintable(actual));
            require(actual == values[i], "new tool result matches its formula");
        }
    };

    expectResults(24, {"20 mA", "220 mA"});
    expectResults(25, {"1.2 mC", "7.2 mJ"});
    expectResults(26, {"1.60694 µH"});
    expectResults(27, {"72 W", "434.783 mA"});
    expectResults(28, {"276.802 nF", "11.4996 kΩ"});
    expectResults(29, {"2.4 W", "292.764 nF", "585.529 nF"});
    expectResults(30, {"1.38584 µF", "108.423 Ω", "30 Ω"});
    expectResults(31, {"724.638 Hz", "1.38 ms"});
    expectResults(32, {"5 V", "700 Ω"});
    expectResults(33, {"44 Ω", "862.5 Ω"});
    expectResults(34, {"5.7 V", "315 Ω", "114 mW"});
    expectResults(35, {"1.13 mA", "1.10784 mA"});
    expectResults(36, {"200 mA", "6 Ω", "240 mW"});
    expectResults(37, {"200 mA", "6.25 Ω", "2.5248 kΩ", "18.15 V"});

    QWidget *bjt = openTool(38);
    require(labelText(bjt, "result0") == "10 mA" && labelText(bjt, "result1") == "2 V"
                && labelText(bjt, "resultNote") == "Actief", "BJT in the active region");
    bjt->findChildren<QLineEdit *>().at(2)->setText("1000");
    require(labelText(bjt, "result0") == "12 mA" && labelText(bjt, "result1") == "100 mV"
                && labelText(bjt, "resultNote") == "Verzadigd", "BJT saturation clamps Vce");

    QWidget *mos = openTool(39);
    require(labelText(mos, "result0") == "4.9505 V" && labelText(mos, "result1") == "1.19403 A"
                && labelText(mos, "result2") == "11.9403 V" && labelText(mos, "result3") == "71.2854 mW"
                && labelText(mos, "resultNote") == "Volledig aan", "MOSFET fully on");
    mos->findChildren<QLineEdit *>().at(0)->setText("2.5");
    require(labelText(mos, "resultNote") == "Lineair", "MOSFET linear region");
    mos->findChildren<QLineEdit *>().at(0)->setText("1");
    require(labelText(mos, "resultNote") == "Uit" && labelText(mos, "result1") == "0 A",
            "MOSFET off below Vth");

    expectResults(40, {"1.59155 kHz", "100 µs"});
    expectResults(41, {"2.5 V", "-2.5 V", "5 V"});
    expectResults(42, {"1 ms", "500 µs", "5 Vpp"});
    expectResults(43, {"5000 ×", "3.6 mA", "4.3 mA"});

    QWidget *dac = openTool(44);
    require(labelText(dac, "result0") == "-3.4375 V", "ladder DAC default bits");
    dac->findChild<QLineEdit *>("dacBits")->setText("1111");
    require(labelText(dac, "result0") == "-4.6875 V", "ladder DAC all bits high");
    dac->findChild<QLineEdit *>("dacBits")->setText("102");
    require(labelText(dac, "result0") == "—", "ladder DAC rejects non-binary bits");

    expectResults(45, {"1.13 mA", "565 µA", "21.9712 mS", "219.712 ×", "0.5 ×",
        "52.8577 dB", "2.19712 V"});
    expectResults(46, {"29.4118 %", "117.647 µH", "58.8235 µF"});

    QWidget *logic = openTool(47);
    require(labelText(logic, "result0") == "0" && labelText(logic, "logicDetail") == "1 AND 0 = 0",
            "AND gate default");
    auto *table = logic->findChild<QLabel *>("logicTable");
    require(table && table->text().contains("1 1 | 1") && table->text().contains("0 1 | 0"),
            "truth table follows the selected gate");
    logic->findChild<QComboBox *>("logicGate")->setCurrentIndex(1);
    require(labelText(logic, "result0") == "1" && labelText(logic, "logicDetail") == "1 OR 0 = 1",
            "OR gate output");
    logic->findChild<QComboBox *>("logicGate")->setCurrentIndex(2);
    require(!logic->findChild<QComboBox *>("logicB")->isEnabled() && labelText(logic, "result0") == "0",
            "NOT gate ignores B");
    logic->findChild<QComboBox *>("logicA")->setCurrentIndex(0);
    logic->findChild<QComboBox *>("logicGate")->setCurrentIndex(5);
    logic->findChild<QComboBox *>("logicB")->setCurrentIndex(1);
    require(labelText(logic, "result0") == "1" && labelText(logic, "logicDetail") == "0 XOR 1 = 1",
            "XOR gate output");

    QWidget *units = openTool(48);
    require(labelText(units, "result0") == "1000 Ω" && labelText(units, "unitDetail") == "1 kΩ = 1000 Ω",
            "unit converter default from kΩ to Ω");
    units->findChild<QComboBox *>("unitCategory")->setCurrentIndex(4);
    units->findChild<QComboBox *>("unitFrom")->setCurrentIndex(2);
    units->findChild<QComboBox *>("unitTo")->setCurrentIndex(3);
    require(labelText(units, "result0") == "1000 nF", "unit converter microfarad to nanofarad");
    units->findChild<QLineEdit *>("unitValue")->setText("abc");
    require(labelText(units, "result0") == "—", "unit converter rejects text");

    expectResults(49, {"8.69565 A", "0.900171 mm²", "16 A"});
    expectResults(50, {"15.9155 Hz", "159.155 Hz", "10 Ω"});

    QWidget *seg = openTool(51);
    require(labelText(seg, "result0") == "0x7F" && labelText(seg, "result1") == "0b01111111",
            "seven segment common cathode default");
    auto *segDiagram = static_cast<ToolDiagram *>(seg->findChild<QWidget *>("toolDiagram"));
    require(segDiagram && segDiagram->segments() == 0x7F, "segment drawing follows the mask");
    seg->findChild<QComboBox *>("segDigit")->setCurrentIndex(0);
    require(labelText(seg, "result0") == "0x3F", "seven segment digit zero");
    seg->findChild<QComboBox *>("segMode")->setCurrentIndex(1);
    require(labelText(seg, "result0") == "0xC0" && labelText(seg, "result1") == "0b11000000",
            "seven segment common anode inverts the mask");
    seg->findChild<QCheckBox *>("segDp")->setChecked(true);
    require(labelText(seg, "result0") == "0x40" && segDiagram->segments() == 0xBF,
            "seven segment decimal point sets bit 7");

    expectResults(52, {"32 ×", "55 mm²", "61.2611 mm"});
    expectResults(53, {"3 °C/W", "277.778 cm²"});

    expectResults(54, {"1.82674 kΩ", "-56.8096 °", "1.59155 kΩ", "62.8319 Ω"});
    expectResults(55, {"1.96735 V", "39.3469 %", "1 s", "5 s"});
    expectResults(56, {"5.03292 kHz", "31.6228 ×", "159.155 Hz", "0.0158114 ×"});
    QWidget *wave = openTool(57);
    require(labelText(wave, "result0") == "7.07107 V" && labelText(wave, "result1") == "6.3662 V"
                && labelText(wave, "result2") == "1.41421 ×" && labelText(wave, "result3") == "1.11072 ×",
            "sine RMS, average, crest and form factor");
    wave->findChild<QComboBox *>("waveShape")->setCurrentIndex(1);
    require(labelText(wave, "result0") == "10 V" && labelText(wave, "result3") == "1 ×",
            "square wave RMS and form factor");
    wave->findChild<QComboBox *>("waveShape")->setCurrentIndex(2);
    require(labelText(wave, "result0") == "5.7735 V" && labelText(wave, "result2") == "1.73205 ×",
            "triangle RMS and crest factor");
    QWidget *rise = openTool(58);
    require(labelText(rise, "result0") == "100 MHz", "rise time to bandwidth");
    rise->findChild<QLineEdit *>("riseValue")->setText("100");
    rise->findChild<QComboBox *>("riseMode")->setCurrentIndex(1);
    require(labelText(rise, "result0") == "3.5 ns", "bandwidth to rise time");
    expectResults(59, {"33.3333 nF", "300 nF", "30 mH", "3.33333 mH"});
    QWidget *pair = openTool(60);
    require(labelText(pair, "result0") == "180 Ω + 820 Ω"
                && labelText(pair, "result1") == "1.1 kΩ ∥ 11 kΩ"
                && labelText(pair, "result2") == "0 %" && labelText(pair, "result3") == "0 %",
            "E24 pair finds exact series and parallel values");
    pair->findChild<QLineEdit *>("pairTarget")->setText("2000");
    require(labelText(pair, "result0") == "200 Ω + 1.8 kΩ"
                && labelText(pair, "result1") == "2.2 kΩ ∥ 22 kΩ",
            "E24 pair follows the target value");
    expectResults(61, {"7.5 V", "4.5 mA", "750 µA", "5.625 mW"});
    expectResults(62, {"50 mΩ", "200 mW", "33 ×"});
    QWidget *temp = openTool(63);
    require(labelText(temp, "result0") == "0 °C", "PT100 at 100 ohm is zero degrees");
    temp->findChild<QComboBox *>("sensorType")->setCurrentIndex(2);
    temp->findChild<QLineEdit *>("sensorValue")->setText("10000");
    require(labelText(temp, "result0") == "25 °C", "NTC 10k at 10k is 25 degrees");
    temp->findChild<QComboBox *>("sensorType")->setCurrentIndex(0);
    temp->findChild<QComboBox *>("sensorDir")->setCurrentIndex(1);
    temp->findChild<QLineEdit *>("sensorValue")->setText("25");
    require(labelText(temp, "result0") == "109.625 Ω", "PT100 from temperature to resistance");
    expectResults(64, {"1.59155 kHz", "0.666667 ×", "0.5 ×"});
    expectResults(65, {"10 ×", "20 kΩ", "48.7867 dB"});
    expectResults(66, {"1 MHz", "15.9155 kHz", "15.9155 kHz"});
    expectResults(67, {"966.667 Ω", "3.54066 kΩ", "1.85004 kΩ"});
    expectResults(68, {"805.664 µV", "2.5 V", "3103.03 ×", "250 µA"});
    expectResults(69, {"41.6667 %", "97.2222 µH", "83.3333 µF", "5 W"});
    expectResults(70, {"58.3333 %", "97.2222 µH", "48.6111 µF", "12 W"});
    expectResults(71, {"15.5706 V", "4.54545 V", "16.9706 V", "15.5706 W"});
    expectResults(72, {"2 mA", "20 mW", "1 A", "10 ns"});
    expectResults(73, {"200 mT", "3 A", "66.6667 %"});
    expectResults(74, {"1000 Ω", "300 pF", "17.28 mW"});
    expectResults(75, {"100 W", "1.66667 ×", "13.2 V"});
    expectResults(76, {"1.2 A", "0.0072 A²·s", "72 mJ", "14.4 W"});
    expectResults(77, {"3.6 h", "1800 mAh", "5.661 Wh"});
    expectResults(78, {"1.84 kW", "1380 var", "2300 VA"});
    expectResults(79, {"90.9091 %", "10 W", "4.34783 %"});
    expectResults(80, {"0.811821 mm", "0.517619 mm²", "33.8086 mΩ/m"});
    expectResults(81, {"52.1662 Ω", "3.4 ×", "6.15062 ns/m", "320.855 nH/m", "117.904 pF/m"});
    expectResults(82, {"25 mΩ", "50 mV", "100 mW", "10.1052 A"});
    expectResults(83, {"18 pF", "320 Hz", "16.0003 MHz"});

    expectResults(84, {"16.6139 Ω", "66.931 Ω"});
    expectResults(85, {"150.476 Ω", "37.3519 Ω"});
    expectResults(86, {"0.2 ×", "1.5 ×", "4 %"});
    expectResults(87, {"10 dBm", "707.107 mV", "2 V"});
    expectResults(88, {"70.7107 Ω", "494.658 mm"});
    expectResults(89, {"50.1105 Ω", "0.666667 ×", "50.0346 ns"});
    expectResults(90, {"50 nF", "200 nF"});
    expectResults(91, {"200 µH", "50 µH"});
    expectResults(92, {"366.667 Ω", "1.1 kΩ", "550 Ω"});
    expectResults(93, {"100 Ω", "100 Ω", "100 Ω"});
    expectResults(94, {"988 Ω", "1.012 kΩ", "1.2 %"});
    expectResults(95, {"575.635 nV", "82.8389 aW"});
    expectResults(96, {"10.0066 bit", "74 dB"});
    expectResults(97, {"64.0364 dB", "0.036 °"});
    expectResults(98, {"250 kHz", "500 kHz"});
    expectResults(99, {"25 µs", "75 µs", "1.25 V", "2.5 V"});
    expectResults(100, {"7", "1999", "1 kHz", "0 %"});
    expectResults(101, {"103", "9.61538 kBd", "0.160256 %"});
    expectResults(102, {"2.62144 ms", "40 ns"});
    expectResults(103, {"250 Hz", "40", "10 kHz"});
    expectResults(104, {"90 °", "1 ms"});
    expectResults(105, {"1 ms", "316.06 mA", "500 mA"});
    expectResults(106, {"200 µJ", "20 V"});
    expectResults(107, {"200 mW", "100 mV", "52.4719 mΩ"});
    auto checkInput = [&](int tool, int field, const QString &value, const QString &expected) {
        QWidget *page = openTool(tool);
        page->findChildren<QLineEdit *>().at(field)->setText(value);
        require(labelText(page, "result0") == expected, "bench tool input boundary");
    };
    checkInput(86, 1, "50", "0 ×");
    checkInput(89, 1, "0.5", "—");
    checkInput(99, 1, "0", "0 s");
    checkInput(99, 1, "101", "—");
    checkInput(100, 1, "1.5", "—");
    checkInput(103, 2, "513", "—");

    window.findChild<QPushButton *>("toolsetScreenClose")->click();
    require(!key->isChecked(), "close toolset");
    key->click();
    window.findChild<QPushButton *>("toolKey0")->click();
    require(tools->currentWidget()->findChild<QLabel *>("resistorValue") == r
            && r->text().startsWith("4.7 Ω"), "reopening the tool preserves the edited resistor");
    key->click();
    std::puts("PASS: toolset has 108 tools, four blocks and closing schematics");
}

void checkComposite()
{
    using namespace composite;
    const QImage card(QStringLiteral(":/displays/pm5544.png"));
    require(!card.isNull(), "the PM5544 test card is embedded");
    for (auto s : {Pal, Ntsc, Pal60, P288, P240}) {
        auto signal = simulate(s, Custom, card, 5);
        auto frame = decode(signal);
        const int rows = s == Pal ? 576 : s == P288 ? 288 : s == P240 ? 240 : 480;
        std::printf("video %d standard %d: %d / %d colour %d\n", int(s), int(frame.standard), frame.validLines, rows, frame.colourLines);
        require(frame.lineUs > 63 && frame.lineUs < 65 && frame.burstPeakMv > 1, "line timing and burst measured");
        require(frame.standard == s && frame.validLines == rows && frame.colourLines == rows,
                "composite decoder locks to the full test pattern from voltage samples alone");
        for (int y : {rows * 2 / 5, rows * 2 / 5 + 1}) {
            const auto red = frame.image.pixelColor(480, y);
            require(red.red() > 140 && red.blue() < 55 && red.green() < 55, "red bar survives burst decoding on both lines");
        }
        Stack stack;
        require(stack.add(frame, 2) && stack.progress(2) == 50 && stack.add(frame, 2)
                && stack.progress(2) == 100, "still frame averaging counts each row");
    }
    for (auto s : {Pal, Ntsc}) {
        const auto input = simulate(s, Custom, card);
        const int samples = s == Pal ? 250000 : 208542;
        const auto one = decode({input.volts.mid(0, samples+3000), input.rate});
        const auto two = decode({input.volts.mid(samples), input.rate});
        Stack fields;
        require(fields.add(one, 1) && fields.progress(1) == 50 &&
                fields.add(two, 1) && fields.progress(1) == 100,
                "separate interlaced fields combine into one still");
    }
    for (auto s : {Pal, Ntsc}) {
        const auto clean = simulate(s, Bars);
        const auto test = [s](Fault effect, int strength) {
            return simulate(s, Bars, {}, 0, 1, 12.5e6, effect, strength);
        };
        for (auto effect : {Echo, Hum, WeakSync, ColourLoss}) {
            require(test(effect, 0).volts == clean.volts, "zero impairment preserves every voltage");
            const auto impaired = test(effect, 100);
            require(impaired.volts != clean.volts, "video faults modify the signal before decoding");
            const auto decoded = decode(impaired);
            require(decoded.standard == s && decoded.validLines > 0, "test fault retains field lock");
            if (effect == ColourLoss)
                require(decoded.colourLines == 0, "full colour loss suppresses the burst");
            if (effect == WeakSync)
                require(decoded.validLines < decoded.image.height(), "weak sync reports missing lines");
        }
    }
    require(!decode({QVector<float>(500000, 0.f), 12.5e6}).validLines, "flat input never locks");
    std::puts("PASS: composite still frames with PAL and NTSC timing");
}

void checkInteractiveReadouts()
{
    const QString key = QStringLiteral("trace/readoutCorners");
    const QString kinds = QStringLiteral("trace/readouts/CH1/kinds");
    QSettings settings;
    settings.remove(key);
    settings.remove(kinds);
    WaveView scope;
    scope.resize(800, 420);
    scope.setAttribute(Qt::WA_DontShowOnScreen);
    scope.show();
    scope.setFrame(sineCapture(true, 1));
    scope.setScopeReadoutMask(0, 1u << meas::Vpp);
    scope.setScopeReadoutMask(1, 1u << meas::Rms);
    scope.grab();
    int clicks = 0;
    QObject::connect(&scope, &WaveView::readoutClicked, &scope, [&](int ch, meas::Kind kind, QPoint) {
        require(ch == 0 && kind == meas::Vpp, "the click identifies the correct channel and measurement");
        ++clicks;
    });
    const auto move = [&](QPoint from, QPoint to) {
        sendMouse(scope, QEvent::MouseButtonPress, from, Qt::LeftButton, Qt::LeftButton);
        sendMouse(scope, QEvent::MouseMove, to, Qt::NoButton, Qt::LeftButton);
        sendMouse(scope, QEvent::MouseButtonRelease, to, Qt::LeftButton, Qt::NoButton);
        scope.grab();
    };
    move({90, 30}, {92, 31});
    require(clicks == 1 && !settings.contains(key), "small movements still open measurement selection");
    move({90, 30}, {690, 30});
    require(clicks == 1 && settings.value(key).toInt() == 1, "dropping on CH2 swaps corners without a click");
    move({90, 30}, {90, 350});
    require(clicks == 1 && settings.value(key).toInt() == 9, "CH2 moves independently to the bottom left");
    settings.remove(key);

    ControlDock dock;
    DeviceState state;
    state.ch[0].disp = true;
    state.ch[0].known = 1 << DeviceState::Disp;
    dock.setOnline(true);
    dock.setState(state);
    dock.chooseReadout(0, meas::Vpp, QPoint(100, 100));
    auto *menu = dock.findChild<QMenu *>(QStringLiteral("scopeReadoutMenu"));
    require(menu != nullptr, "a readout has a direct selection menu");
    for (auto *action : menu->actions())
        if (action->data().toInt() == meas::Period)
            action->trigger();
    menu->close();
    require(dock.readoutKinds(0)[0] == meas::Period && dock.scopeReadoutMask(0) & (1u << meas::Period)
                && dock.scopeReadoutMask(1) == 0, "selection updates only the enabled channel");
    ControlDock restored;
    require(restored.readoutKinds(0)[0] == meas::Period, "measurement selection survives reopening");
    settings.remove(kinds);

    QWidget display;
    ScopeDial dial(nullptr);
    dial.linkDisplay(&display);
    dial.setAttribute(Qt::WA_DontShowOnScreen);
    dial.show();
    dial.setValue(31);
    auto *light = display.findChild<QWidget *>();
    require(light && !light->isHidden(), "turning a dial lights its display");
    dial.setFeedback(false);
    dial.setValue(32);
    require(light->isHidden(), "disabling feedback stops and suppresses lighting");
    std::puts("PASS: clickable measurements, corner swapping and dial feedback");
}

void checkPcDecoder()
{
    MainWindow window(QString(), false, nullptr, false);
    window.resize(1600, 1050);
    window.show();
    QApplication::processEvents();
    auto *input = window.findChild<QLineEdit *>("cmdInput");
    int queries = 0, commands = 0;
    QObject::connect(&window, &MainWindow::wantQuery, &window, [&] { ++queries; });
    QObject::connect(&window, &MainWindow::wantCommand, &window, [&] { ++commands; });
    for (const char *line : {"WAV:MEAS? REC", "DEC:LIN:LENG? 3", "CHAN1:DISP 1", R"(SYST:SET "?" 1)"}) {
        input->setText(line);
        QMetaObject::invokeMethod(&window, "sendManual");
    }
    require(queries == 2 && commands == 2, "SCPI query headers can precede arguments");

    auto *pc = window.findChild<PcDecoderPanel *>();
    auto *tabs = window.findChild<QTabWidget *>("decoderTabs");
    auto *table = window.findChild<QTableView *>("pcEvents");
    auto *proto = window.findChild<QComboBox *>("pcProtocol");
    auto *key = window.findChild<QPushButton *>("decoderButton");
    require(pc && tabs && table && proto && key && proto->count() == 13, "both decoder tabs available");
    key->click();
    require(tabs->currentIndex() == 0, "meter decoder remains the default");
    WaveFrame rec = uartCapture();
    auto line = dec::digitize(rec.ch[0].v.constData(), rec.ch[0].v.size(), 1.5f, 0.1f);
    auto guess = dec::detectBaud(line, rec.ch[0].xinc);
    require(guess.baud==115200 && !guess.invert, "automatic UART rate");
    dec::reverseLine(line);
    guess = dec::detectBaud(line, rec.ch[0].xinc*12);
    require(guess.baud==9600 && guess.invert && !dec::detectBaud({},1e-6).baud, "UART polarity and idle rejection");
    pc->setRecord(rec);
    require(!table->model()->rowCount(), "hidden PC decoder waits");
    auto *terminalButton = window.findChild<QPushButton *>("terminalButton");
    require(terminalButton && terminalButton->isVisible(), "Terminal available beside both decoder tabs");
    terminalButton->click();
    auto *rx = pc->findChild<QPlainTextEdit *>("terminalRx");
    auto *baud = pc->findChild<QComboBox *>("terminalBaud");
    auto *probe = pc->findChild<QComboBox *>("terminalProbe");
    auto *format = pc->findChild<QComboBox *>("terminalFormat");
    require(rx && baud && probe && format && rx->toPlainText().startsWith("DGscope 115200")
            && rx->toPlainText().size() == 600, "Terminal reads probe UART");
    format->setCurrentIndex(1);
    require(rx->toPlainText().startsWith("44 47 73"), "Terminal hexadecimal bytes");
    probe->setCurrentIndex(1);
    require(rx->toPlainText().isEmpty(), "missing probe clears Terminal");
    auto other = rec;
    other.ch[1] = other.ch[0];
    other.ch[1].xinc *= 12;
    pc->setRecord(other);
    baud->setCurrentText("9600");
    require(rx->toPlainText().startsWith("44 47 73"), "Terminal CH2 at 9600 baud");
    baud->setCurrentText("Auto");
    require(rx->toPlainText().startsWith("44 47 73"), "Terminal CH2 automatic rate");
    probe->setCurrentIndex(0);
    baud->setCurrentText("115200");
    pc->setRecord(rec);
    rx->window()->close();
    tabs->setCurrentWidget(pc);
    QApplication::processEvents();
    require(waitUntil([&] { return table->model()->rowCount() == 600; }), "full UART capture exceeds the meter event limit");
    auto *scan = pc->findChild<QPushButton *>("pcThresholdCheck");
    require(scan, "threshold scan available");
    scan->click();
    QTableWidget *grid = nullptr;
    require(waitUntil([&] {
        grid = pc->findChild<QTableWidget *>("pcThresholdTable");
        return grid != nullptr;
    }), "threshold scan completed");
    require(grid->rowCount() == 5 && grid->item(2, 2)->text() == "600",
            "UART threshold scan compares five settings to the selected record");
    grid->window()->close();
    require(table->model()->rowCount() == 600, "threshold scan preserves decoding");
    dec::Result baseEvents, otherEvents;
    baseEvents.events = {{0, 10}, {10, 20}, {20, 30}};
    otherEvents.events = {{0, 10}, {21, 31}, {40, 50}};
    otherEvents.events[1].value = 1;
    const auto diff = dec::compareThreshold(baseEvents, otherEvents);
    require(diff.same == 1 && diff.lost == 1 && diff.changed == 1 && diff.extra == 1 && diff.first == 10,
            "a dropped event does not shift later comparisons");
    int spans = 0;
    QObject::connect(pc, &PcDecoderPanel::showSpan, &window, [&](double a, double b) {
        if (a < b) ++spans;
    });
    table->selectRow(550);
    pc->setRecord(rec);
    require(spans == 1 && table->currentIndex().row() == 550, "a repeated record keeps the selection");
    auto *errors = pc->findChild<QCheckBox *>("pcErrors");
    require(errors, "PC error filter available");
    errors->click();
    require(!table->model()->rowCount(), "error filter hides valid UART events");
    require(pc->findChild<QLabel *>("pcCount")->text() == "0/600", "filtered count");
    errors->click();
    require(table->model()->rowCount() == 600, "clearing the filter restores all events");
    proto->setCurrentIndex(3);
    require(!table->model()->rowCount(), "I2C requires the missing second channel");
    proto->setCurrentIndex(0);
    rec.ch[0].stride = 2;
    pc->setRecord(rec);
    require(!table->model()->rowCount(), "decimated data clears the result");
    rec.ch[0].stride = 1;
    pc->setRecord(rec);
    require(waitUntil([&] { return table->model()->rowCount() == 600; }), "raw capture restores the table");
    auto *start = pc->findChild<QPushButton *>("pcDecode");
    require(start, "decode button available");
    start->click();
    start->click(); // stop before completion can reach the GUI
    start->click();
    rec.running = true;
    pc->setRecord(rec);
    require(QThreadPool::globalInstance()->waitForDone(5000), "obsolete decodes finish");
    QApplication::processEvents();
    require(!table->model()->rowCount(), "running discards late results");
    std::puts("PASS: PC decoder and SCPI queries with arguments");
}

void checkScopeControlsGrip()
{
    MainWindow window(QString(), false, nullptr, false);
    window.resize(1440, 960);
    window.show();
    QApplication::processEvents();

    auto *grip = window.findChild<QPushButton *>(QStringLiteral("scopeControlsGrip"));
    auto *dock = window.findChild<QWidget *>(QStringLiteral("channelsDock"));
    auto *view = window.findChild<WaveView *>();
    require(grip && grip->isVisible() && dock && dock->isVisible() && view,
            "scope controls and collapse grip start visible");
    const auto *display = window.centralWidget();
    require(grip->parentWidget() == &window
                && grip->geometry().intersects(display->geometry())
                && grip->geometry().intersects(dock->geometry())
                && window.childAt(grip->geometry().center()) == grip,
            "the grip overlays both panes without taking layout space");
    grip->hide();
    QApplication::processEvents();
    const int uncoveredWidth = view->width();
    grip->show();
    QApplication::processEvents();
    require(view->width() == uncoveredWidth, "showing the grip keeps the same scope width");
    const int originalWidth = view->width();
    const auto clickGrip = [grip] {
        const QPoint point = grip->rect().center();
        sendMouse(*grip, QEvent::MouseButtonPress, point, Qt::LeftButton, Qt::LeftButton);
        sendMouse(*grip, QEvent::MouseButtonRelease, point, Qt::LeftButton, Qt::NoButton);
        QApplication::processEvents();
    };

    clickGrip();
    require(dock->isHidden() && grip->isVisible() && view->width() > originalWidth,
            "one click hides the controls and widens the scope with the grip still available");
    clickGrip();
    require(dock->isVisible() && view->width() == originalWidth,
            "a second click restores the controls and the original scope width");
    std::puts("PASS: scope controls grip collapses and restores the side panel");
}

void checkResizableAnalysis()
{
    const auto prepare = [](MainWindow &window) {
        window.setAttribute(Qt::WA_DontShowOnScreen);
        QObject::disconnect(&window, nullptr, nullptr, nullptr);
        window.resize(1280, 1150);
        window.show();
        require(QMetaObject::invokeMethod(&window, "onOpened", Q_ARG(QString, QStringLiteral("COM6")))
                && QMetaObject::invokeMethod(&window, "onPumpReply", Q_ARG(int, 3),
                                             Q_ARG(QString, QStringLiteral("SCOP")),
                                             Q_ARG(QByteArray, QByteArray())),
                "open a simulated scope connection");
        QApplication::processEvents();
        auto *splitter = window.findChild<QSplitter *>(QStringLiteral("scopePanelSplitter"));
        require(splitter && splitter->count() == 2, "scope and analysis are in a two-pane splitter");
        return splitter;
    };
    const auto select = [](MainWindow &window, const QString &name) {
        for (auto *action : window.findChildren<QAction *>()) {
            if (action->text() == name && action->isCheckable()) {
                require(action->isEnabled(), "analysis action is enabled");
                action->setChecked(true);
                QApplication::processEvents();
                return action;
            }
        }
        require(false, "analysis action exists");
        return static_cast<QAction *>(nullptr);
    };
    int spectrumHeight = 0;
    int bodeHeight = 0;
    int decoderHeight = 0;
    {
        MainWindow window(QString(), false, nullptr, false);
        auto *splitter = prepare(window);
        auto *grip = splitter->handle(1);
        require(!grip->isVisible(), "the splitter grip is hidden when analysis is closed");
        const auto drag = [&](int delta) {
            require(grip->isVisible() && !grip->toolTip().isEmpty(), "analysis offers a visible grip with a tooltip");
            const int before = splitter->sizes().at(1);
            // A short window or a tall font leaves the scope pane at its minimum
            // before the requested height is reached; drag as far as it can go.
            const int room = splitter->sizes().at(0) - splitter->widget(0)->minimumSizeHint().height();
            require(room > 0, "the scope pane can give room to the analysis panel");
            delta = qMin(delta, room);
            const QPoint center = grip->rect().center();
            sendMouse(*grip, QEvent::MouseButtonPress, center, Qt::LeftButton, Qt::LeftButton);
            sendMouse(*grip, QEvent::MouseMove, center - QPoint(0, delta), Qt::NoButton, Qt::LeftButton);
            sendMouse(*grip, QEvent::MouseButtonRelease, center, Qt::LeftButton, Qt::NoButton);
            const int after = splitter->sizes().at(1);
            require(after == before + delta, "dragging the grip changes the analysis height");
            return after;
        };

        select(window, QStringLiteral("Spectrum"));
        require(splitter->sizes().at(1) == theme::kBottomPanelHeight, "Spectrum opens at the default height");
        spectrumHeight = drag(75);
        select(window, QStringLiteral("Bode"));
        require(splitter->sizes().at(1) == theme::kBottomPanelHeight, "Bode starts with its own default height");
        bodeHeight = drag(48);
        select(window, QStringLiteral("Seriële decoder"));
        require(splitter->sizes().at(1) == theme::kBottomPanelHeight, "Decoder starts with its own default height");
        decoderHeight = drag(30);
        auto *spectrum = select(window, QStringLiteral("Spectrum"));
        require(splitter->sizes().at(1) == spectrumHeight, "switching back restores the Spectrum height");

        const QSize fullSize = window.size();
        window.resize(fullSize.width(), window.minimumHeight());
        QApplication::processEvents();
        require(splitter->sizes().at(0) >= splitter->widget(0)->minimumSizeHint().height()
                    && splitter->sizes().at(1) > 0, "both panes fit at the window minimum");
        window.resize(fullSize);
        QApplication::processEvents();
        require(splitter->sizes().at(1) == spectrumHeight, "window resizes preserve the preferred height");

        spectrum->setChecked(false);
        QApplication::processEvents();
        require(!grip->isVisible() && splitter->sizes().at(1) == 0,
                "closing analysis returns the entire splitter to the scope");
    }
    {
        MainWindow window(QString(), false, nullptr, false);
        auto *splitter = prepare(window);
        select(window, QStringLiteral("Spectrum"));
        require(splitter->sizes().at(1) == spectrumHeight, "Spectrum height persists across windows");
        select(window, QStringLiteral("Bode"));
        require(splitter->sizes().at(1) == bodeHeight, "Bode height persists across windows");
        select(window, QStringLiteral("Seriële decoder"));
        require(splitter->sizes().at(1) == decoderHeight, "Decoder height persists across windows");

        select(window, QStringLiteral("Spectrum"));
        auto *grip = splitter->handle(1);
        sendMouse(*grip, QEvent::MouseButtonDblClick, grip->rect().center(), Qt::LeftButton, Qt::LeftButton);
        sendMouse(*grip, QEvent::MouseButtonRelease, grip->rect().center(), Qt::LeftButton, Qt::NoButton);
        require(splitter->sizes().at(1) == theme::kBottomPanelHeight
                    && !QSettings().contains(QStringLiteral("window/lowerPanel/spectrum")),
                "double clicking restores the default height and clears the saved override");
        select(window, QStringLiteral("Bode"));
        require(splitter->sizes().at(1) == bodeHeight, "resetting Spectrum preserves the Bode height");
        select(window, QStringLiteral("Spectrum"));
        require(splitter->sizes().at(1) == theme::kBottomPanelHeight, "Spectrum opens at the reset height");
    }
    std::puts("PASS: resizable analysis panels keep independent heights");
}

void checkVirtualMeter()
{
    VirtualMeter meter;
    QByteArray reply;
    QObject::connect(&meter, &VirtualMeter::reply,
                     [&reply](const QByteArray &bytes) { reply += bytes; });
    const auto ask = [&meter, &reply](const QByteArray &command) {
        reply.clear();
        meter.receive(command + '\n');
        QElapsedTimer clock;
        clock.start();
        while (reply.isEmpty() && clock.elapsed() < 2000)
            QCoreApplication::processEvents(QEventLoop::AllEvents, 10);
        return reply;
    };

    require(QString::fromLatin1(ask("*IDN?")).contains(QStringLiteral("ZT703S")),
            "the virtual meter identifies itself");
    require(QString::fromLatin1(ask("TIM:SCAL?")).trimmed() == QStringLiteral("0.0005"),
            "the virtual timebase matches the default");
    require(QString::fromLatin1(ask("CHAN1:COUP?")).trimmed() == QStringLiteral("DC"),
            "the virtual channel starts DC coupled");

    ask("WAV:SOUR CHAN1");
    ask("WAV:POIN 0");
    ask("WAV:STAR 1");
    ask("WAV:STOP 4000");
    const QStringList pre = QString::fromLatin1(ask("WAV:PRE?")).trimmed().split(QLatin1Char(','));
    require(pre.size() >= 10, "PRE carries the fields the pump reads");
    require(pre.at(2).toInt() == 65536, "PRE describes the whole record");
    require(pre.at(4).toDouble() > 0.0 && pre.at(7).toDouble() > 0.0,
            "PRE carries time and voltage steps");
    const double yinc = pre.at(7).toDouble();
    const int yorg = pre.at(8).toInt();
    const int yref = pre.at(9).toInt();
    const auto readBlock = [](const QByteArray &block, int &count) {
        require(block.size() > 3 && block.at(0) == '#', "DATA is an IEEE block");
        const int digits = block.at(1) - '0';
        require(digits >= 1 && digits <= 9, "the block header has a length");
        const int bytes = block.mid(2, digits).toInt();
        const QByteArray payload = block.mid(2 + digits, bytes);
        count = payload.size();
        return payload;
    };
    int count = 0;
    const QByteArray payload = readBlock(ask("WAV:DATA?"), count);
    require(count == 4000, "the window returns the requested samples");
    double lo = 1e9, hi = -1e9;
    for (char byte : payload) {
        const double volts = (double(quint8(byte)) - yorg - yref) * yinc;
        lo = qMin(lo, volts);
        hi = qMax(hi, volts);
    }
    require(std::abs(hi - 1.0) < 0.03 && std::abs(lo + 1.0) < 0.03,
            "the sine reaches its configured 1 V peak on both sides");

    const QStringList measured = QString::fromLatin1(ask("WAV:MEAS?")).trimmed().split(QLatin1Char(','));
    require(measured.size() == meas::Count + 2, "MEAS returns every firmware field");
    require(std::abs(measured.at(meas::Vpp).toDouble() - 2.0) < 0.01,
            "MEAS reports the sine's peak to peak value");
    require(std::abs(measured.at(meas::Rms).toDouble() - std::sqrt(0.5)) < 0.01,
            "MEAS reports the sine's RMS value");
    require(std::abs(measured.at(meas::Freq).toDouble() - 1000.0) < 1.0,
            "MEAS reports the sine's frequency");
    require(std::abs(QString::fromLatin1(ask("MEAS:FCNT?")).toDouble() - 1000.0) < 1.0,
            "the frequency counter follows the trigger channel");

    ask("WAV:POIN 400");
    const QStringList decimated =
        QString::fromLatin1(ask("WAV:PRE?")).trimmed().split(QLatin1Char(','));
    require(decimated.size() >= 10 && decimated.at(2).toInt() == 400,
            "a decimated window reports its point count");
    readBlock(ask("WAV:DATA?"), count);
    require(count == 400, "the decimated block matches its PRE");

    VirtualSource square;
    square.waveform = VirtualSource::Square;
    square.amplitude = 0.5;
    square.frequency = 500.0;
    square.dc = 1.0;
    meter.setSource(2, square);
    ask("CHAN2:COUP DC");
    ask("WAV:SOUR CHAN2");
    ask("WAV:POIN 0");
    ask("WAV:STAR 1");
    ask("WAV:STOP 4000");
    const QStringList squarePre =
        QString::fromLatin1(ask("WAV:PRE?")).trimmed().split(QLatin1Char(','));
    require(squarePre.size() >= 10, "the square window has a PRE");
    const double squareYinc = squarePre.at(7).toDouble();
    const int squareYorg = squarePre.at(8).toInt();
    const int squareYref = squarePre.at(9).toInt();
    const auto extremes = [&](const QByteArray &block, double &low, double &high) {
        int bytes = 0;
        const QByteArray data = readBlock(block, bytes);
        low = 1e9;
        high = -1e9;
        for (char byte : data) {
            const double volts = (double(quint8(byte)) - squareYorg - squareYref) * squareYinc;
            low = qMin(low, volts);
            high = qMax(high, volts);
        }
        return bytes;
    };
    double low = 0.0, high = 0.0;
    extremes(ask("WAV:DATA?"), low, high);
    require(std::abs(low - 0.5) < 0.03 && std::abs(high - 1.5) < 0.03,
            "DC coupling keeps the 1 V level of the square");

    ask("CHAN2:COUP AC");
    require(QString::fromLatin1(ask("CHAN2:COUP?")).trimmed() == QStringLiteral("AC"),
            "the coupling follows the set");
    extremes(ask("WAV:DATA?"), low, high);
    require(std::abs(low + 0.5) < 0.03 && std::abs(high - 0.5) < 0.03,
            "AC coupling removes the DC level");

    VirtualSource triangle;
    triangle.waveform = VirtualSource::Triangle;
    triangle.amplitude = 1.0;
    triangle.frequency = 1000.0;
    triangle.dc = 0.0;
    meter.setSource(2, triangle);
    ask("CHAN2:COUP DC");
    const QStringList triangleMeas =
        QString::fromLatin1(ask("WAV:MEAS?")).trimmed().split(QLatin1Char(','));
    require(triangleMeas.size() == meas::Count + 2, "triangle MEAS returns every field");
    require(std::abs(triangleMeas.at(meas::Vpp).toDouble() - 2.0) < 0.01,
            "the triangle reports its peak to peak value");
    require(std::abs(triangleMeas.at(meas::Rms).toDouble() - 1.0 / std::sqrt(3.0)) < 0.01,
            "the triangle reports its RMS value, not the sine's");
    std::puts("PASS: the virtual meter serves PRE/DATA and its signal controls");
}

void checkVirtualMeterModes()
{
    VirtualMeter meter;
    QByteArray reply;
    QObject::connect(&meter, &VirtualMeter::reply,
                     [&reply](const QByteArray &bytes) { reply += bytes; });
    const auto ask = [&meter, &reply](const QByteArray &command) {
        reply.clear();
        meter.receive(command + '\n');
        QElapsedTimer clock;
        clock.start();
        while (reply.isEmpty() && clock.elapsed() < 2000)
            QCoreApplication::processEvents(QEventLoop::AllEvents, 10);
        return reply;
    };
    const auto set = [&meter, &reply](const QByteArray &command) {
        reply.clear();
        meter.receive(command + '\n');
        QCoreApplication::processEvents(QEventLoop::AllEvents, 10);
    };
    const auto fields = [](const QByteArray &answer) {
        return QString::fromLatin1(answer).trimmed().split(QLatin1Char(','));
    };

    require(QString::fromLatin1(ask("SYST:MODE?")).trimmed() == QStringLiteral("SCOP"),
            "the virtual meter starts in scope mode");
    set("SYST:MODE DMM");
    require(QString::fromLatin1(ask("SYST:MODE?")).trimmed() == QStringLiteral("DMM"),
            "the virtual meter switches to the multimeter page");
    set("CONF:VOLT:DC");
    QStringList result = fields(ask("SYST:DMM:RES?"));
    require(result.size() >= 10 && result.at(0) == QStringLiteral("0")
                && std::abs(result.at(1).toDouble()) < 1e-9
                && result.at(2) == QStringLiteral("0"),
            "V DC follows the simulated DC level");
    set("CONF:VOLT:AC");
    result = fields(ask("SYST:DMM:RES?"));
    require(std::abs(result.at(1).toDouble() - std::sqrt(0.5)) < 0.01,
            "V AC follows the simulated sine");
    set("FUNC2 FREQ");
    result = fields(ask("SYST:DMM:RES?"));
    require(result.at(4) == QStringLiteral("5")
                && std::abs(result.at(3).toDouble() - 1000.0) < 1.0,
            "the secondary frequency follows CH1");
    set("CONF:RES");
    result = fields(ask("SYST:DMM:RES?"));
    require(std::abs(result.at(1).toDouble() - 1000.0) < 1e-6,
            "the resistance function has a stable simulator value");
    set("CONF:TEMP");
    set("SYST:DMM:TEMP:UNIT F");
    result = fields(ask("SYST:DMM:RES?"));
    require(std::abs(result.at(1).toDouble() - 73.4) < 0.01,
            "the temperature function follows its unit");

    set("CONF:VOLT:DC");
    set("SYST:DMM:HOLD 1");
    VirtualSource held = meter.source(1);
    held.dc = 1.0;
    meter.setSource(1, held);
    result = fields(ask("SYST:DMM:RES?"));
    require(std::abs(result.at(1).toDouble()) < 1e-9 && result.at(7) == QStringLiteral("1"),
            "hold keeps the captured reading");
    set("SYST:DMM:HOLD 0");
    result = fields(ask("SYST:DMM:RES?"));
    require(std::abs(result.at(1).toDouble() - 1.0) < 1e-9,
            "releasing hold follows the source again");
    set("SYST:DMM:REL 1");
    held.dc = 2.0;
    meter.setSource(1, held);
    result = fields(ask("SYST:DMM:RES?"));
    require(std::abs(result.at(1).toDouble() - 1.0) < 1e-9 && result.at(8) == QStringLiteral("1"),
            "relative mode subtracts the captured zero");
    set("SYST:DMM:REL 0");
    set("RANG 2");
    result = fields(ask("SYST:DMM:RES?"));
    require(result.at(5) == QStringLiteral("2") && result.at(6) == QStringLiteral("0"),
            "a manual range is reported");
    set("AUTO 1");
    result = fields(ask("SYST:DMM:RES?"));
    require(result.at(6) == QStringLiteral("1"), "auto range is reported");
    require(fields(ask("SYST:DMM:RANG:LIST?")).size() == 5,
            "the range list matches the DMM function");

    set("SYST:MODE GEN");
    require(QString::fromLatin1(ask("SYST:MODE?")).trimmed() == QStringLiteral("GEN"),
            "the virtual meter switches to the generator page");
    require(QString::fromLatin1(ask("SOUR:FUNC?")).trimmed() == QStringLiteral("SIN"),
            "the generator starts with a sine");
    set("SOUR:FUNC SQU");
    require(QString::fromLatin1(ask("SOUR:FUNC?")).trimmed() == QStringLiteral("SQU"),
            "the generator shape follows the set");
    set("SOUR:FREQ 2500");
    require(std::abs(QString::fromLatin1(ask("SOUR:FREQ?")).toDouble() - 2500.0) < 1e-6,
            "the generator frequency follows the set");
    set("SOUR:PULS:DCYC 25");
    require(std::abs(QString::fromLatin1(ask("SOUR:PULS:DCYC?")).toDouble() - 25.0) < 1e-6,
            "the generator duty cycle follows the set");
    set("SOUR:LEV:PROF LOW");
    require(QString::fromLatin1(ask("SOUR:LEV:PROF?")).trimmed() == QStringLiteral("LOW"),
            "the generator profile follows the set");
    set("SOUR:LEV:LOW 100");
    set("SOUR:LEV:HIGH 4000");
    require(QString::fromLatin1(ask("SOUR:LEV:PROF?")).trimmed() == QStringLiteral("CUST")
                && QString::fromLatin1(ask("SOUR:LEV:LOW?")).trimmed() == QStringLiteral("100")
                && QString::fromLatin1(ask("SOUR:LEV:HIGH?")).trimmed() == QStringLiteral("4000"),
            "custom DAC levels select the custom profile");
    set("SOUR:SQU:DRIV PWM");
    require(QString::fromLatin1(ask("SOUR:SQU:DRIV?")).trimmed() == QStringLiteral("PWM"),
            "the square drive follows the set");
    set("OUTP 1");
    require(QString::fromLatin1(ask("OUTP?")).trimmed() == QStringLiteral("1"),
            "the generator output follows the set");
    set("OUTP:STAR REST");
    require(QString::fromLatin1(ask("OUTP:STAR?")).trimmed() == QStringLiteral("REST"),
            "the generator startup mode follows the set");

    QByteArray payload;
    payload.append('\n');
    payload.append('\r');
    payload.append('#');
    payload.append('\0');
    payload.append(char(0x0a));
    payload.append(char(0x23));
    payload.append(char(0x0d));
    payload.append('\0');
    const QByteArray length = QByteArray::number(payload.size());
    const QByteArray header = "SOUR:ARB:DATA #" + QByteArray::number(length.size()) + length;
    meter.receive(header + payload.left(2));
    QCoreApplication::processEvents(QEventLoop::AllEvents, 10);
    meter.receive(payload.mid(2) + '\n');
    QCoreApplication::processEvents(QEventLoop::AllEvents, 10);
    require(QString::fromLatin1(ask("SOUR:ARB:POIN?")).trimmed() == QStringLiteral("4"),
            "the arbitrary waveform keeps its point count");
    const QByteArray data = ask("SOUR:ARB:DATA?");
    require(data.size() > 4 && data.at(0) == '#', "the arbitrary waveform returns a block");
    const int digits = data.at(1) - '0';
    const int bytes = data.mid(2, digits).toInt();
    require(data.mid(2 + digits, bytes) == payload,
            "binary waveform bytes survive LF, CR and a hash");
    set("SYST:MODE SCOP");
    require(QString::fromLatin1(ask("SYST:MODE?")).trimmed() == QStringLiteral("SCOP"),
            "the virtual meter returns to scope mode");

    MainWindow window(QString(), false, nullptr, false);
    auto *view = window.findChild<WaveView *>();
    auto *generator = window.findChild<QPushButton *>(QStringLiteral("generatorButton"));
    auto *multimeter = window.findChild<QPushButton *>(QStringLiteral("multimeterButton"));
    auto *multimeterPanel = window.findChild<QWidget *>(QStringLiteral("dmmPanel"));
    auto *generatorPanel = window.findChild<QWidget *>(QStringLiteral("genPanel"));
    auto *readout = multimeterPanel
        ? multimeterPanel->findChild<QLabel *>(QStringLiteral("dmmReadout")) : nullptr;
    require(view && generator && multimeter && multimeterPanel && generatorPanel && readout,
            "the window has both instrument pages");
    const auto lit = [](QPushButton *key) {
        auto *led = key->findChild<QWidget *>("functionLed");
        require(led && !led->isHidden(), "instrument key has a visible lamp");
        return led->property("lit").toBool();
    };
    require(!lit(generator) && !lit(multimeter), "both instrument lamps start off");
    window.startVirtualMeter();
    QElapsedTimer clock;
    clock.start();
    while (!view->hasFrame() && clock.elapsed() < 8000)
        QCoreApplication::processEvents(QEventLoop::AllEvents, 20);
    require(view->hasFrame() && generator->isEnabled() && multimeter->isEnabled(),
            "a virtual link enables the instrument shortcuts");
    multimeter->click();
    clock.restart();
    while ((!multimeterPanel->isEnabled() || readout->text() == QStringLiteral("-----"))
           && clock.elapsed() < 6000)
        QCoreApplication::processEvents(QEventLoop::AllEvents, 20);
    require(multimeterPanel->isEnabled() && readout->text() != QStringLiteral("-----"),
            "the virtual meter opens a live multimeter page");
    require(lit(multimeter) && !lit(generator), "only the meter lamp lights in DMM mode");
    generator->click();
    clock.restart();
    while (!generatorPanel->isEnabled() && clock.elapsed() < 6000)
        QCoreApplication::processEvents(QEventLoop::AllEvents, 20);
    require(generatorPanel->isEnabled(), "the virtual meter opens the generator page");
    require(lit(generator) && !lit(multimeter), "only the generator lamp lights in GEN mode");
    generator->click();
    clock.restart();
    while ((generatorPanel->isEnabled() || !view->hasFrame()) && clock.elapsed() < 6000)
        QCoreApplication::processEvents(QEventLoop::AllEvents, 20);
    require(!generatorPanel->isEnabled() && view->hasFrame(),
            "the virtual meter returns to the scope page");
    require(!lit(generator) && !lit(multimeter), "both instrument lamps go out in scope mode");
    QMetaObject::invokeMethod(&window, "toggleConnect");
    std::puts("PASS: virtual meter serves DMM and GEN without hardware");
}

void checkPortRecovery()
{
    scopeports::List list;
    list.names = {"COM9", "COM5", "COM7"};
    list.wireless.insert("COM9");
    list.serials.insert("COM7", "meter");
    list.preferred = "COM5";
    require(list.startup({}) == "COM5" && list.startup("COM7") == "COM7",
            "prefer meter USB ID unless an explicit port was requested");
    require(list.startup("COM3").isEmpty(), "wait for missing explicit startup port");
    require(list.retry("COM3", "meter", {}) == "COM7", "follow a renumbered meter");
    require(list.retry("COM5", "meter", {}) == "COM7", "avoid a reassigned port");
    require(list.retry("COM3", {}, {}).isEmpty(), "never guess a replacement without a serial");
    require(list.retry("COM5", {}, {}) == "COM5", "retain a known serial-less port");
    require(list.retry({}, {}, {"COM5"}) == "COM7", "skip failed probes and defer Bluetooth");
    list.serials.insert("COM5", "meter");
    require(list.retry("COM3", "meter", {}).isEmpty(), "never guess between matching devices");
    QSet<QString> failed{"COM7", "COM5", "COM3"};
    auto next = list;
    next.serials.insert("COM5", "different");
    next.updateFailures(list, failed);
    require(failed == QSet<QString>{"COM7"}, "retry only removed or replaced ports");
    // Give the user a chance to select simulation before startup discovery returns.
    MainWindow window(QStringLiteral("DGscope-absent-test-port"), false, nullptr, true);
    auto *view = window.findChild<WaveView *>();
    QObject::connect(&window, &MainWindow::wantOpen, &window, [](const QString &) {
        require(false, "startup discovery cannot replace an explicit simulator session");
    });
    window.startVirtualMeter();
    require(waitUntil([&] { return view && view->simulated() && view->hasFrame(); }),
            "manual simulator selection wins during startup");
    require(QThreadPool::globalInstance()->waitForDone(5000), "startup discovery completed");
    QApplication::processEvents();
    require(view->simulated() && view->hasFrame(), "late scan leaves simulator active");
    std::puts("PASS: USB recovery after disconnect, reassignment and ambiguous identity");
}

void soakSimulator(int seconds)
{
    QElapsedTimer clock;
    clock.start();
    MainWindow window(QString(), false, nullptr, false);
    auto *view = window.findChild<WaveView *>();
    require(view, "simulator soak has a scope");
    window.setAttribute(Qt::WA_DontShowOnScreen);
    window.show();
    QApplication::processEvents();
    std::printf("SOAK: window ready in %lld ms\n", static_cast<long long>(clock.elapsed()));
    auto running = [&] {
        const auto &f = view->frame();
        return view->hasFrame() && view->simulated() && f.running && f.settled
            && f.ch[0].valid && !f.ch[0].v.isEmpty() && f.ch[1].valid && !f.ch[1].v.isEmpty();
    };
    auto disconnect = [&] {
        require(QMetaObject::invokeMethod(&window, "toggleConnect"), "disconnect simulator");
        require(waitUntil([&] { return !view->simulated(); }), "disconnect completed");
        require(!view->hasFrame() && !view->hasRecord() && view->frame().ch[0].v.isEmpty(),
                "no stale samples after disconnect");
    };
    for (int i = 0; i < 100; ++i) {
        window.startVirtualMeter();
        require(waitUntil(running), "both channels after simulator reconnect");
        disconnect();
    }
    std::puts("SOAK: 100 connect/disconnect cycles passed");
    std::fflush(stdout);
    window.startVirtualMeter();
    require(waitUntil(running), "simulator ready");
    for (int i = 0; i < 100; ++i) {
        window.wantRunStop(false);
        require(waitUntil([&] { return view->hasRecord() && !view->frame().running
            && view->record().full && !view->record().running; }), "STOP holds the full record");
        window.wantRunStop(true);
        require(waitUntil(running), "RUN restores live samples");
    }
    std::puts("SOAK: 100 STOP/RUN cycles passed");
    std::fflush(stdout);
    for (int i = 0; i < 1000; ++i) {
        const double target = view->frame().scal > 0.00015 ? 0.0001 : 0.0002;
        view->scaleChangeRequested(target);
        require(waitUntil([&] { return running() && qAbs(view->frame().scal - target) < 1e-10; }),
                "timebase settles at the requested scale");
    }
    std::puts("SOAK: 1000 timebase changes passed");
    std::fflush(stdout);
    const auto previous = theme::selected();
    for (int i = 0; i < int(theme::Mode::Count); ++i) {
        theme::apply(theme::Mode(i));
        QApplication::processEvents();
        require(!view->grab().isNull(), "scope renders after theme switch");
    }
    theme::apply(previous);
    std::puts("SOAK: all themes rendered");
    std::fflush(stdout);
    clock.restart();
    int updates = 0;
#ifdef Q_OS_WIN
    auto privateMiB = [] {
        PROCESS_MEMORY_COUNTERS_EX usage{};
        require(GetProcessMemoryInfo(GetCurrentProcess(), reinterpret_cast<PROCESS_MEMORY_COUNTERS *>(&usage),
                                     sizeof(usage)), "read private memory");
        return double(usage.PrivateUsage) / (1024 * 1024);
    };
    const double baseline = privateMiB();
    qint64 nextReport = 60000;
#endif
    while (clock.elapsed() < qint64(seconds) * 1000) {
        const auto stamp = view->frame().stampMs;
        require(waitUntil([&] { return running() && view->frame().stampMs != stamp; }),
                "simulator keeps producing fresh frames");
        ++updates;
#ifdef Q_OS_WIN
        if (clock.elapsed() >= nextReport) {
            std::printf("SOAK: %lld s, %d updates, %.1f MiB private\n",
                        static_cast<long long>(clock.elapsed() / 1000), updates, privateMiB());
            std::fflush(stdout);
            nextReport += 60000;
        }
#endif
    }
#ifdef Q_OS_WIN
    std::printf("SOAK: private memory %.1f -> %.1f MiB\n", baseline, privateMiB());
#endif
    disconnect();
    std::printf("PASS: simulator soak (%d s, %d fresh updates)\n", seconds, updates);
}

void checkVirtualMeterLink()
{
    MainWindow window(QString(), false, nullptr, false);
    auto *view = window.findChild<WaveView *>();
    require(view, "the window has a wave view");
    require(window.findChild<QPushButton *>(QStringLiteral("virtualButton")),
            "the toolbar offers the virtual button");
    auto *key = window.findChild<QPushButton *>(QStringLiteral("panelSimulator"));
    require(key && !key->icon().isNull(), "the simulator key has a CPU icon");
    key->click();
    auto *dialog = window.findChild<VirtualDialog *>();
    require(dialog && !dialog->isHidden(), "the simulator key opens the virtual meter");
    dialog->close();
    window.startVirtualMeter();
    QElapsedTimer clock;
    clock.start();
    while (!view->hasFrame() && clock.elapsed() < 8000)
        QCoreApplication::processEvents(QEventLoop::AllEvents, 20);
    require(view->hasFrame(), "the virtual meter feeds the real pump");
    require(view->simulated(), "the plot carries the simulation mark");
    const WaveFrame frame = view->frame();
    require(frame.running && frame.ch[0].valid && frame.ch[1].valid,
            "both simulated channels arrive through the pump");
    require(frame.settled, "the virtual frame is settled");
    require(frame.ch[0].v.size() > 1000 && frame.ch[1].v.size() > 1000,
            "the frame holds a full screen of samples");
    double peak = 0.0;
    for (float volts : frame.ch[0].v)
        peak = qMax(peak, std::abs(double(volts)));
    require(std::abs(peak - 1.0) < 0.08, "CH1 keeps its configured amplitude");

    auto *pal = dialog->findChild<QPushButton *>("virtualCh1Pal");
    auto *video = window.findChild<QPushButton *>("videoButton");
    auto *status = window.findChild<QLabel *>("videoStatus");
    require(pal && video && status, "the simulator and measurement row offer video");
    pal->click();
    clock.restart();
    while (view->frame().recN != 524288 && clock.elapsed() < 5000)
        QCoreApplication::processEvents(QEventLoop::AllEvents, 20);
    video->click();
    clock.restart();
    while (!status->text().contains("LOCK") && clock.elapsed() < 6000)
        QCoreApplication::processEvents(QEventLoop::AllEvents, 20);
    require(status->text().contains("CH1") && status->text().contains("576/576"),
            "switching a live virtual probe to PAL sends a whole PM5544 through the pump");
    for (int i=0; i<3; ++i) {
        auto *button = window.findChild<QPushButton *>("videoMonitor"+QString::number(i));
        require(button && !button->isChecked(), "video monitors start closed");
        button->click();
    }
    for (int i=0; i<3; ++i) {
        auto *button = window.findChild<QPushButton *>("videoMonitor"+QString::number(i));
        auto *plot = window.findChild<QDialog *>("videoPlot"+QString::number(i));
        require(plot && !plot->isHidden() && button->isChecked(), "video monitors open independently");
        if (i == 1) button->click();
        else plot->reject();
        require(plot->isHidden() && !button->isChecked() && status->text().contains("576/576"),
                "closing a floating monitor preserves the captured frame");
    }
    dialog->findChild<QPushButton *>("virtualCh1Sine")->click();

    QMetaObject::invokeMethod(&window, "toggleConnect");
    clock.restart();
    while (view->simulated() && clock.elapsed() < 4000)
        QCoreApplication::processEvents(QEventLoop::AllEvents, 20);
    require(!view->simulated(), "disconnecting ends the virtual link");
    require(!view->hasFrame() && !view->hasRecord() && view->frame().ch[0].v.isEmpty(),
            "disconnecting cannot leave unlabeled simulation samples");
    for (const char *name : {"copyWaveAction", "reportAction"}) {
        auto *action = window.findChild<QAction *>(name);
        require(action && !action->isEnabled(), "offline exports are disabled");
    }
    std::puts("PASS: the virtual meter runs through the pump and stops on disconnect");
}

void checkRemoteHub()
{
    // The hub belongs in the pump's worker thread, as in the app. Calls from
    // this thread go through a blocking invoke, so the test also proves that
    // none of the shared layer runs on the UI thread.
    QThread thread;
    auto *client = new ScpiClient;
    auto *pump = new FramePump;
    auto *hub = new RemoteHub;
    pump->setClient(client);
    client->moveToThread(&thread);
    pump->moveToThread(&thread);
    hub->moveToThread(&thread);
    thread.start();
    QObject::connect(&thread, &QThread::finished, hub, &QObject::deleteLater);
    QObject::connect(&thread, &QThread::finished, pump, &QObject::deleteLater);
    QObject::connect(&thread, &QThread::finished, client, &QObject::deleteLater);
    QMetaObject::invokeMethod(hub, [hub, pump] { hub->attachPump(pump); },
                             Qt::BlockingQueuedConnection);
    QMetaObject::invokeMethod(client, [client, pump] {
        // The same wiring MainWindow uses: replies and resyncs feed the pump.
        QObject::connect(client, &ScpiClient::response, pump, &FramePump::onText);
        QObject::connect(client, &ScpiClient::rawResponse, pump, &FramePump::onRaw);
        QObject::connect(client, &ScpiClient::resynced, pump, &FramePump::onResynced);
        QObject::connect(client, &ScpiClient::opened, pump, &FramePump::start);
        client->openVirtual();
    }, Qt::BlockingQueuedConnection);

    const auto call = [hub](const QString &clientId, const QString &op,
                            const QJsonObject &args) {
        QJsonObject reply;
        QMetaObject::invokeMethod(hub, [&reply, hub, clientId, op, args] {
            reply = hub->execute(clientId, op, args);
        }, Qt::BlockingQueuedConnection);
        return reply;
    };
    const auto snapshot = [hub] {
        QJsonObject s;
        QMetaObject::invokeMethod(hub, [&s, hub] {
            s.insert(QStringLiteral("has_frame"), hub->hasFrame());
            s.insert(QStringLiteral("frame400"), hub->frame(1, RemoteHub::kDefaultColumns));
            s.insert(QStringLiteral("frame137"), hub->frame(1, 137));
            s.insert(QStringLiteral("frame3"), hub->frame(3, 10));
            s.insert(QStringLiteral("settings"), hub->settings());
            s.insert(QStringLiteral("lease"), hub->leaseOwner());
        }, Qt::BlockingQueuedConnection);
        return s;
    };
    const auto vdiv = [hub] {
        double value = 0.0;
        QMetaObject::invokeMethod(hub, [&value, hub] {
            const QJsonObject ch =
                hub->settings().value(QStringLiteral("channels")).toArray().at(0).toObject();
            value = ch.value(QStringLiteral("vdiv")).toDouble();
        }, Qt::BlockingQueuedConnection);
        return value;
    };

    QElapsedTimer clock;
    clock.start();
    QJsonObject snap;
    while (!snap.value(QStringLiteral("has_frame")).toBool() && clock.elapsed() < 8000) {
        QThread::msleep(20);
        snap = snapshot();
    }
    require(snap.value(QStringLiteral("has_frame")).toBool(),
            "the hub receives the virtual meter's frames");

    const QJsonObject first = snap.value(QStringLiteral("frame400")).toObject();
    require(first.value(QStringLiteral("available")).toBool(), "a live frame is encoded");
    require(first.value(QStringLiteral("columns")).toInt() == RemoteHub::kDefaultColumns,
            "a frame encodes the requested column count");
    require(first.value(QStringLiteral("min")).toArray().size() == RemoteHub::kDefaultColumns
                && first.value(QStringLiteral("max")).toArray().size()
                       == RemoteHub::kDefaultColumns,
            "both column arrays are full");
    double peak = 0.0;
    for (const QJsonValue &v : first.value(QStringLiteral("max")).toArray())
        peak = qMax(peak, v.toDouble());
    require(peak > 0.5, "the encoded columns carry the signal");
    require(snap.value(QStringLiteral("frame137"))
                    .toObject()
                    .value(QStringLiteral("columns"))
                    .toInt()
                == 137,
            "any column count is exact");
    require(snap.value(QStringLiteral("frame3"))
                    .toObject()
                    .value(QStringLiteral("channel"))
                    .toInt()
                == 2,
            "a channel outside 1-2 is clamped");

    const QJsonObject before = snap.value(QStringLiteral("settings")).toObject();
    require(before.value(QStringLiteral("channels")).toArray().size() == 2,
            "settings describe both channels");

    QJsonObject args;
    args.insert(QStringLiteral("channel"), 1);
    args.insert(QStringLiteral("vdiv"), 1.0);
    const QJsonObject reply =
        call(QStringLiteral("phone"), QStringLiteral("channel.set"), args);
    require(reply.value(QStringLiteral("ok")).toBool(), "the hub accepts a channel set");

    bool changed = false;
    clock.restart();
    while (!changed && clock.elapsed() < 6000) {
        QThread::msleep(20);
        changed = std::abs(vdiv() - 1.0) < 1e-6;
    }
    require(changed, "the set reaches the device state model");

    QJsonObject runArgs;
    runArgs.insert(QStringLiteral("run"), true);
    require(call(QStringLiteral("phone"), QStringLiteral("run.set"), runArgs)
                .value(QStringLiteral("ok"))
                .toBool(),
            "the hub accepts a run control");
    require(snapshot().value(QStringLiteral("lease")).toString() == QStringLiteral("phone"),
            "the writer holds control");
    require(call(QStringLiteral("ai"), QStringLiteral("run.set"), runArgs)
                .value(QStringLiteral("ok"))
                .toBool(),
            "a second writer can take over");
    require(snapshot().value(QStringLiteral("lease")).toString() == QStringLiteral("ai"),
            "the newest writer holds control");

    const QJsonObject unknown = call(QStringLiteral("ai"), QStringLiteral("bogus.op"), {});
    require(unknown.value(QStringLiteral("error"))
                    .toObject()
                    .value(QStringLiteral("code"))
                    .toString()
                == QStringLiteral("unknown_op"),
            "an unknown op returns an error");
    QJsonObject bad;
    bad.insert(QStringLiteral("channel"), 3);
    require(call(QStringLiteral("ai"), QStringLiteral("channel.set"), bad)
                    .value(QStringLiteral("error"))
                    .toObject()
                    .value(QStringLiteral("code"))
                    .toString()
                == QStringLiteral("bad_argument"),
            "a bad channel is refused");
    QJsonObject offLadder;
    offLadder.insert(QStringLiteral("s_div"), 0.3);
    require(call(QStringLiteral("ai"), QStringLiteral("timebase.set"), offLadder)
                    .value(QStringLiteral("error"))
                    .toObject()
                    .value(QStringLiteral("code"))
                    .toString()
                == QStringLiteral("bad_argument"),
            "a timebase off the 1-2-5 ladder is refused");

    int accepted = 0;
    int limited = 0;
    for (int i = 0; i < RemoteHub::kMaxWritesPerSecond + 5; ++i) {
        const QJsonObject burst =
            call(QStringLiteral("burst"), QStringLiteral("run.set"), runArgs);
        if (burst.value(QStringLiteral("ok")).toBool())
            ++accepted;
        else if (burst.value(QStringLiteral("error"))
                         .toObject()
                         .value(QStringLiteral("code"))
                         .toString()
                     == QStringLiteral("rate_limited"))
            ++limited;
    }
    require(accepted == RemoteHub::kMaxWritesPerSecond && limited == 5,
            "a write burst hits the per-second limit");

    QThread::msleep(1100); // the burst filled the write window of this second
    QJsonObject modeArgs;
    modeArgs.insert(QStringLiteral("mode"), QStringLiteral("bogus"));
    require(call(QStringLiteral("phone"), QStringLiteral("mode.set"), modeArgs)
                    .value(QStringLiteral("error"))
                    .toObject()
                    .value(QStringLiteral("code"))
                    .toString()
                == QStringLiteral("bad_argument"),
            "a mode outside scope, dmm and gen is refused");
    modeArgs.insert(QStringLiteral("mode"), QStringLiteral("dmm"));
    require(call(QStringLiteral("phone"), QStringLiteral("mode.set"), modeArgs)
                .value(QStringLiteral("ok"))
                .toBool(),
            "the hub accepts a switch to the multimeter");
    bool dmmMode = false;
    clock.restart();
    while (!dmmMode && clock.elapsed() < 5000) {
        QThread::msleep(50);
        QMetaObject::invokeMethod(hub, [&dmmMode, hub] {
            dmmMode = hub->instrument().value(QStringLiteral("mode")).toString()
                == QStringLiteral("dmm");
        }, Qt::BlockingQueuedConnection);
    }
    require(dmmMode, "the multimeter switch reaches the meter");
    QJsonObject functionArgs;
    functionArgs.insert(QStringLiteral("function"), 2);
    require(call(QStringLiteral("phone"), QStringLiteral("dmm.set"), functionArgs)
                .value(QStringLiteral("ok"))
                .toBool(),
            "the hub accepts a multimeter function");
    modeArgs.insert(QStringLiteral("mode"), QStringLiteral("scope"));
    require(call(QStringLiteral("phone"), QStringLiteral("mode.set"), modeArgs)
                .value(QStringLiteral("ok"))
                .toBool(),
            "the hub switches back to the scope");

    QMetaObject::invokeMethod(client, [client, pump] {
        pump->stop();
        client->closePort();
    }, Qt::BlockingQueuedConnection);
    thread.quit();
    thread.wait();
    std::puts("PASS: remote hub drives the virtual meter, encodes frames and guards writes");
}

void checkMcpServer()
{
    // MCP over Streamable HTTP: the hub and the JSON-RPC dispatcher live in
    // the pump thread (as in the app); the HTTP server stays on this thread and
    // forwards with a blocking invoke. Every request goes over a real socket.
    QThread thread;
    auto *client = new ScpiClient;
    auto *pump = new FramePump;
    auto *hub = new RemoteHub;
    auto *mcp = new McpServer(hub);
    ScreenshotCache shots;
    shots.set(QByteArrayLiteral("VIEW-PNG"), QByteArrayLiteral("WINDOW-PNG"));
    mcp->setScreenshotCache(&shots);
    pump->setClient(client);
    client->moveToThread(&thread);
    pump->moveToThread(&thread);
    hub->moveToThread(&thread);
    mcp->moveToThread(&thread);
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

    RemoteServer server;
    server.setMcp(mcp);
    require(server.listen(QHostAddress(QHostAddress::LocalHost), 0),
            "the MCP server binds to loopback");
    require(server.port() != 0, "the MCP server reports its port");
    require(server.url().startsWith(QStringLiteral("http://127.0.0.1:")),
            "the MCP URL is loopback only");
    const QUrl url(server.url());

    QElapsedTimer clock;
    clock.start();
    bool haveFrame = false;
    while (!haveFrame && clock.elapsed() < 8000) {
        QThread::msleep(20);
        QMetaObject::invokeMethod(hub, [&haveFrame, hub] { haveFrame = hub->hasFrame(); },
                                 Qt::BlockingQueuedConnection);
    }
    require(haveFrame, "the MCP test feeds on a live virtual frame");

    struct HttpResponse {
        int status = 0;
        QByteArray body;
        QByteArray protocol;
    };
    QNetworkAccessManager net;
    const auto post = [&net, &url](const QByteArray &body) {
        QNetworkRequest request(url);
        request.setHeader(QNetworkRequest::ContentTypeHeader, QStringLiteral("application/json"));
        request.setTransferTimeout(5000);
        QNetworkReply *reply = net.post(request, body);
        QEventLoop loop;
        QObject::connect(reply, &QNetworkReply::finished, &loop, &QEventLoop::quit);
        loop.exec();
        HttpResponse out;
        out.status = reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
        out.body = reply->readAll();
        out.protocol = reply->rawHeader("MCP-Protocol-Version");
        reply->deleteLater();
        return out;
    };
    const auto rpc = [](int id, const QString &method, const QJsonObject &params) {
        QJsonObject message;
        message.insert(QStringLiteral("jsonrpc"), QStringLiteral("2.0"));
        message.insert(QStringLiteral("id"), id);
        message.insert(QStringLiteral("method"), method);
        if (!params.isEmpty())
            message.insert(QStringLiteral("params"), params);
        return QJsonDocument(message).toJson(QJsonDocument::Compact);
    };
    const auto toolCall = [&rpc](int id, const QString &name, const QJsonObject &args) {
        QJsonObject params;
        params.insert(QStringLiteral("name"), name);
        params.insert(QStringLiteral("arguments"), args);
        return rpc(id, QStringLiteral("tools/call"), params);
    };
    const auto parse = [](const HttpResponse &response) {
        return QJsonDocument::fromJson(response.body).object();
    };

    QJsonObject initParams;
    initParams.insert(QStringLiteral("protocolVersion"), QStringLiteral("2026-07-28"));
    initParams.insert(QStringLiteral("capabilities"), QJsonObject());
    initParams.insert(QStringLiteral("clientInfo"),
                      QJsonObject{{QStringLiteral("name"), QStringLiteral("regressions")},
                                  {QStringLiteral("version"), QStringLiteral("1")}});
    const HttpResponse init = post(rpc(1, QStringLiteral("initialize"), initParams));
    require(init.status == 200, "initialize is answered with HTTP 200");
    require(init.protocol == QByteArray("2026-07-28"),
            "the reply carries the pinned MCP protocol version");
    const QJsonObject initResult = parse(init).value(QStringLiteral("result")).toObject();
    require(initResult.value(QStringLiteral("protocolVersion")).toString()
                == QStringLiteral("2026-07-28"),
            "initialize negotiates the known revision");
    require(initResult.value(QStringLiteral("capabilities"))
                .toObject()
                .contains(QStringLiteral("tools")),
            "initialize lists the tools capability");
    require(initResult.value(QStringLiteral("serverInfo"))
                    .toObject()
                    .value(QStringLiteral("name"))
                    .toString()
                == QStringLiteral("DGscope"),
            "initialize names the server");

    QJsonObject ready;
    ready.insert(QStringLiteral("jsonrpc"), QStringLiteral("2.0"));
    ready.insert(QStringLiteral("method"), QStringLiteral("notifications/initialized"));
    const HttpResponse notified = post(QJsonDocument(ready).toJson(QJsonDocument::Compact));
    require(notified.status == 202 && notified.body.isEmpty(),
            "a notification gets 202 and no body");

    const HttpResponse list = post(rpc(2, QStringLiteral("tools/list"), {}));
    require(list.status == 200, "tools/list is answered");
    const QJsonArray tools = parse(list).value(QStringLiteral("result"))
                                 .toObject()
                                 .value(QStringLiteral("tools"))
                                 .toArray();
    QStringList toolNames;
    for (const QJsonValue &value : tools)
        toolNames.append(value.toObject().value(QStringLiteral("name")).toString());
    require(toolNames == McpServer::toolNames(), "tools/list names every read tool");
    require(tools.first().toObject().value(QStringLiteral("inputSchema")).isObject(),
            "each tool describes its arguments");

    const HttpResponse status = post(toolCall(3, QStringLiteral("device_status"), {}));
    require(status.status == 200, "device_status is answered");
    const QJsonObject statusResult = parse(status).value(QStringLiteral("result")).toObject();
    require(!statusResult.value(QStringLiteral("isError")).toBool(),
            "device_status reports no error");
    const QJsonObject statusData =
        statusResult.value(QStringLiteral("structuredContent")).toObject();
    require(statusData.value(QStringLiteral("frame_available")).toBool(),
            "device_status sees the live frame");
    require(statusData.value(QStringLiteral("timebase")).toDouble() > 0.0,
            "device_status carries the timebase");

    const HttpResponse settings = post(toolCall(4, QStringLiteral("get_settings"), {}));
    const QJsonObject settingsData = parse(settings)
                                         .value(QStringLiteral("result"))
                                         .toObject()
                                         .value(QStringLiteral("structuredContent"))
                                         .toObject();
    require(settingsData.value(QStringLiteral("channels")).toArray().size() == 2,
            "get_settings describes both channels");
    require(settingsData.value(QStringLiteral("trigger")).toObject().contains(
                QStringLiteral("level")),
            "get_settings carries the trigger");

    QJsonObject waveArgs;
    waveArgs.insert(QStringLiteral("channel"), 1);
    waveArgs.insert(QStringLiteral("points"), 120);
    const QJsonObject waveData =
        parse(post(toolCall(5, QStringLiteral("capture_waveform"), waveArgs)))
            .value(QStringLiteral("result"))
            .toObject()
            .value(QStringLiteral("structuredContent"))
            .toObject();
    require(waveData.value(QStringLiteral("available")).toBool(),
            "capture_waveform returns the live frame");
    require(waveData.value(QStringLiteral("columns")).toInt() == 120,
            "capture_waveform honours the column count");
    require(waveData.value(QStringLiteral("min")).toArray().size() == 120
                && waveData.value(QStringLiteral("max")).toArray().size() == 120,
            "capture_waveform fills both column arrays");
    double peak = 0.0;
    for (const QJsonValue &value : waveData.value(QStringLiteral("max")).toArray())
        peak = qMax(peak, value.toDouble());
    require(peak > 0.5, "capture_waveform carries the signal");
    require(waveData.value(QStringLiteral("dt")).toDouble() > 0.0,
            "capture_waveform carries the sample interval");

    const QJsonObject measData =
        parse(post(toolCall(6, QStringLiteral("get_measurements"), QJsonObject())))
            .value(QStringLiteral("result"))
            .toObject()
            .value(QStringLiteral("structuredContent"))
            .toObject();
    require(measData.value(QStringLiteral("channels")).toArray().size() == 2,
            "get_measurements answers for both channels");

    const QJsonObject unknownMethod = parse(post(rpc(7, QStringLiteral("bogus/method"), {})));
    require(unknownMethod.value(QStringLiteral("error"))
                    .toObject()
                    .value(QStringLiteral("code"))
                    .toInt()
                == -32601,
            "an unknown method returns -32601");
    const QJsonObject unknownTool =
        parse(post(toolCall(8, QStringLiteral("bogus_tool"), {})));
    require(unknownTool.value(QStringLiteral("error"))
                    .toObject()
                    .value(QStringLiteral("code"))
                    .toInt()
                == -32602,
            "an unknown tool returns -32602");
    QJsonObject badChannel;
    badChannel.insert(QStringLiteral("channel"), 3);
    const QJsonObject badArgs =
        parse(post(toolCall(9, QStringLiteral("capture_waveform"), badChannel)));
    require(badArgs.value(QStringLiteral("error"))
                    .toObject()
                    .value(QStringLiteral("code"))
                    .toInt()
                == -32602,
            "a channel outside 1-2 returns -32602");
    const QJsonObject badJson = parse(post(QByteArrayLiteral("{not json")));
    require(badJson.value(QStringLiteral("error"))
                    .toObject()
                    .value(QStringLiteral("code"))
                    .toInt()
                == -32700,
            "a broken body returns -32700");

    // Control tools answer at once and carry the lease of the writer.
    QJsonObject setChannel;
    setChannel.insert(QStringLiteral("channel"), 1);
    setChannel.insert(QStringLiteral("vdiv"), 2.0);
    const QJsonObject setReply =
        parse(post(toolCall(10, QStringLiteral("set_channel"), setChannel)));
    const QJsonObject setResult = setReply.value(QStringLiteral("result")).toObject();
    require(!setResult.value(QStringLiteral("isError")).toBool(),
            "set_channel is accepted");
    require(setResult.value(QStringLiteral("structuredContent"))
                    .toObject()
                    .value(QStringLiteral("control"))
                    .toObject()
                    .value(QStringLiteral("owner"))
                    .toString()
                == QStringLiteral("mcp"),
            "set_channel carries the lease owner");
    QJsonObject stopArgs;
    stopArgs.insert(QStringLiteral("action"), QStringLiteral("stop"));
    require(parse(post(toolCall(11, QStringLiteral("run_control"), stopArgs)))
                .value(QStringLiteral("result"))
                .toObject()
                .value(QStringLiteral("isError"))
                .toBool()
                == false,
            "run_control stop is accepted");
    QJsonObject runArgs;
    runArgs.insert(QStringLiteral("action"), QStringLiteral("run"));
    require(parse(post(toolCall(12, QStringLiteral("run_control"), runArgs)))
                .value(QStringLiteral("result"))
                .toObject()
                .value(QStringLiteral("isError"))
                .toBool()
                == false,
            "run_control run is accepted");

    // Resources read the same data without a tool call.
    QJsonObject readParams;
    readParams.insert(QStringLiteral("uri"), QStringLiteral("dgscope://waveform/1"));
    const QJsonObject resource = parse(post(rpc(13, QStringLiteral("resources/read"),
                                               readParams)))
                                     .value(QStringLiteral("result"))
                                     .toObject()
                                     .value(QStringLiteral("contents"))
                                     .toArray()
                                     .first()
                                     .toObject();
    require(!resource.value(QStringLiteral("text")).toString().isEmpty(),
            "resources/read returns the waveform");
    const QJsonArray resources = parse(post(rpc(14, QStringLiteral("resources/list"), {})))
                                     .value(QStringLiteral("result"))
                                     .toObject()
                                     .value(QStringLiteral("resources"))
                                     .toArray();
    require(resources.size() == McpServer::resourceList().size(),
            "resources/list names every resource");

    // The screenshot tool returns an image block from the cache.
    const QJsonArray shotContent = parse(post(toolCall(15, QStringLiteral("screenshot"), {})))
                                       .value(QStringLiteral("result"))
                                       .toObject()
                                       .value(QStringLiteral("content"))
                                       .toArray();
    require(shotContent.first().toObject().value(QStringLiteral("type")).toString()
                == QStringLiteral("image"),
            "screenshot returns an image block");
    require(shotContent.first().toObject().value(QStringLiteral("data")).toString()
                == QString::fromLatin1(QByteArrayLiteral("VIEW-PNG").toBase64()),
            "screenshot sends the cached PNG");

    server.close();
    QMetaObject::invokeMethod(client, [client, pump] {
        pump->stop();
        client->closePort();
    }, Qt::BlockingQueuedConnection);
    thread.quit();
    thread.wait();
    std::puts("PASS: MCP over HTTP serves initialize, tools/list and the read tools");
}

void checkPhoneApi()
{
    // Pairing, REST and the WebSocket, against the virtual meter.
    QThread thread;
    auto *client = new ScpiClient;
    auto *pump = new FramePump;
    auto *hub = new RemoteHub;
    auto *api = new RemoteApi(hub);
    pump->setClient(client);
    client->moveToThread(&thread);
    pump->moveToThread(&thread);
    hub->moveToThread(&thread);
    api->moveToThread(&thread);
    thread.start();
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

    ScreenshotCache shots;
    shots.set(QByteArrayLiteral("VIEW-PNG"), QByteArrayLiteral("WINDOW-PNG"));
    RemoteServer server;
    server.setApi(api);
    VideoPanel video(nullptr);
    server.setVideoProvider([&video](bool capture) {
        if (capture) video.start();
        QJsonObject result;
        result.insert("busy", video.busy());
        if (!capture) result.insert("png", QString::fromLatin1(video.png().toBase64()));
        return result;
    });
    server.setScreenshots(&shots);
    server.setInfoProvider([] {
        QJsonObject device;
        device.insert(QStringLiteral("model"), QStringLiteral("ZT703S"));
        device.insert(QStringLiteral("firmware"), QStringLiteral("VIRTUAL 1.0"));
        return device;
    });
    require(server.listen(QHostAddress(QHostAddress::LocalHost), 0),
            "the phone server binds to loopback");
    require(server.pageUrl().startsWith(QStringLiteral("http://127.0.0.1:")),
            "the phone page is on the loopback address");
    const QString base = server.pageUrl();

    QElapsedTimer clock;
    clock.start();
    bool haveFrame = false;
    while (!haveFrame && clock.elapsed() < 8000) {
        QThread::msleep(20);
        QMetaObject::invokeMethod(hub, [&haveFrame, hub] { haveFrame = hub->hasFrame(); },
                                 Qt::BlockingQueuedConnection);
    }
    require(haveFrame, "the phone API test has a live frame");

    struct Result {
        int status = 0;
        QByteArray body;
        QString error;
    };
    const auto request = [](const QUrl &url, bool post, const QByteArray &body,
                            const QByteArray &token, bool videoRequest = false) {
        QNetworkRequest network(url);
        if (videoRequest) network.setRawHeader("X-DGscope-Video", "1");
        if (!body.isEmpty())
            network.setHeader(QNetworkRequest::ContentTypeHeader, QStringLiteral("application/json"));
        if (!token.isEmpty())
            network.setRawHeader("Authorization", QByteArrayLiteral("Bearer ") + token);
        network.setTransferTimeout(5000);
        QNetworkAccessManager manager;
        QNetworkReply *reply = post ? manager.post(network, body) : manager.get(network);
        QEventLoop loop;
        QObject::connect(reply, &QNetworkReply::finished, &loop, &QEventLoop::quit);
        loop.exec();
        Result result;
        result.status = reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
        result.body = reply->readAll();
        result.error = reply->errorString();
        reply->deleteLater();
        return result;
    };
    const auto waitFor = [](const std::function<bool()> &done, int timeoutMs) {
        QElapsedTimer timer;
        timer.start();
        while (!done() && timer.elapsed() < timeoutMs)
            QCoreApplication::processEvents(QEventLoop::AllEvents, 20);
        return done();
    };

    const QUrl endpoint(base + QStringLiteral("api/v1/video"));
    require(request(endpoint, true, {}, {}).status == 403, "video requires the app header");
    require(request(endpoint, true, {}, {}, true).status == 200, "phone can request a still");
    const auto still = request(endpoint, false, {}, {}, true);
    const auto encoded = QJsonDocument::fromJson(still.body).object().value("png").toString();
    const auto decoded = QImage::fromData(QByteArray::fromBase64(encoded.toLatin1()));
    require(still.status == 200 && decoded.size() == QSize(768,576),
            "phone receives a square-pixel 4:3 PAL still");
    const Result info = request(QUrl(base + QStringLiteral("api/v1/info")), false, {}, {});
    require(info.status == 200, "api/v1/info answers without a token");
    require(QJsonDocument::fromJson(info.body)
                    .object()
                    .value(QStringLiteral("device"))
                    .toObject()
                    .value(QStringLiteral("model"))
                    .toString()
                == QStringLiteral("ZT703S"),
            "api/v1/info names the device");

    const Result page = request(QUrl(base), false, {}, {});
    require(page.status == 200 && page.body.contains("DGscope telefoon"),
            "the phone page is served");


    const Result shot =
        request(QUrl(base + QStringLiteral("api/v1/screenshot.png")), false, {}, {});
    require(shot.status == 200 && shot.body == QByteArrayLiteral("VIEW-PNG"),
            "api/v1/screenshot.png answers without a token");

    // The WebSocket: welcome, subscribe, five frames, one command.
    QWebSocket socket;
    QStringList messages;
    QObject::connect(&socket, &QWebSocket::textMessageReceived,
                     [&messages](const QString &text) { messages.append(text); });
    const QUrl wsUrl(QStringLiteral("ws://127.0.0.1:%1/api/v1/ws").arg(server.port()));
    // Reproduce an immediate hello while the pump is busy. Hold the API
    // queue until the server has actually received the first message.
    QSemaphore resumeApi;
    QMetaObject::invokeMethod(api, [&resumeApi] { resumeApi.tryAcquire(1, 15000); },
                              Qt::QueuedConnection);
    socket.open(wsUrl);
    require(waitFor([&socket] {
                return socket.state() == QAbstractSocket::ConnectedState;
            }, 5000),
            "the WebSocket upgrade is accepted");
    const auto hasType = [&messages](const char *type) {
        for (const QString &text : messages) {
            if (QJsonDocument::fromJson(text.toUtf8())
                    .object()
                    .value(QStringLiteral("type"))
                    .toString()
                == QLatin1String(type))
                return true;
        }
        return false;
    };
    auto *peer = server.findChild<QWebSocket *>();
    require(peer, "server accepted the WebSocket");
    bool received = false;
    QObject::connect(peer, &QWebSocket::textMessageReceived, &socket,
                     [&received](const QString &) { received = true; });
    socket.sendTextMessage(QStringLiteral(
        "{\"type\":\"hello\",\"client\":\"regressions\",\"proto\":1}"));
    const bool earlyHello = waitFor([&received] { return received; }, 5000);
    resumeApi.release();
    require(earlyHello, "server received hello while registration was queued");
    require(waitFor([&hasType] { return hasType("welcome"); }, 5000),
            "the client gets a welcome");
    socket.sendTextMessage(QStringLiteral(
        "{\"type\":\"sub\",\"streams\":[\"frame\",\"state\",\"meas\"],\"fps\":10,\"columns\":200}"));
    require(waitFor([&hasType] { return hasType("frame"); }, 5000),
            "a subscribed client gets frames");
    int frameCount = 0;
    QJsonObject lastFrame;
    for (const QString &text : messages) {
        const QJsonObject message = QJsonDocument::fromJson(text.toUtf8()).object();
        if (message.value(QStringLiteral("type")).toString() == QLatin1String("frame")) {
            ++frameCount;
            lastFrame = message;
        }
    }
    require(frameCount >= 1, "the frame message arrived");
    const QJsonArray channels = lastFrame.value(QStringLiteral("channels")).toArray();
    require(channels.size() == 2, "a frame carries both channels");
    require(channels.first()
                    .toObject()
                    .value(QStringLiteral("min"))
                    .toArray()
                    .size()
                == 200,
            "the frame honours the column count");

    // The pump asks for CH1 and CH2 in the same cycle. A 4 Hz clock shared by
    // both channels sent CH1 and dropped CH2 every time, so the phone showed
    // dashes for the second trace.
    const auto hasMeas = [&messages](int channel) {
        for (const QString &text : messages) {
            const QJsonObject message = QJsonDocument::fromJson(text.toUtf8()).object();
            if (message.value(QStringLiteral("type")).toString() != QLatin1String("meas"))
                continue;
            if (message.value(QStringLiteral("channel")).toInt() == channel)
                return true;
        }
        return false;
    };
    require(waitFor([&hasMeas] { return hasMeas(1); }, 8000),
            "measurements reach the client for channel 1");
    require(waitFor([&hasMeas] { return hasMeas(2); }, 8000),
            "measurements reach the client for channel 2");

    socket.sendTextMessage(QStringLiteral(
        "{\"type\":\"cmd\",\"id\":7,\"op\":\"run\",\"arguments\":{}}"));
    require(waitFor([&messages] {
                return messages.join(QLatin1Char('\n'))
                    .contains(QStringLiteral("\"type\":\"ack\""));
            }, 5000),
            "a command is acknowledged");
    QJsonObject ack;
    for (const QString &text : messages) {
        const QJsonObject message = QJsonDocument::fromJson(text.toUtf8()).object();
        if (message.value(QStringLiteral("type")).toString() == QLatin1String("ack"))
            ack = message;
    }
    require(ack.value(QStringLiteral("ok")).toBool()
                && ack.value(QStringLiteral("id")).toInt() == 7,
            "the ack matches the command");
    socket.close();

    server.close();
    QMetaObject::invokeMethod(client, [client, pump] {
        pump->stop();
        client->closePort();
    }, Qt::BlockingQueuedConnection);
    // Remove the API in its own thread; a leaked one would keep receiving
    // queued frames after the thread is gone.
    QMetaObject::invokeMethod(hub, [api] {
        api->closeClients();
        delete api;
    }, Qt::BlockingQueuedConnection);
    thread.quit();
    thread.wait();
    std::puts("PASS: phone API pairs, serves the page and streams frames over WebSocket");
}

void checkUsbTools()
{
    using U = UsbTools;
    require(U::scanResult("The following devices were found:\nfx2lafw:conn=3.7 - 8 channels\n",{},true)==U::Ready
        && U::scanResult("No devices",{},true)==U::Missing
        && U::scanResult({},"LIBUSB_ERROR_BUSY",false)==U::Busy
        && U::scanResult({},"LIBUSB_ERROR_ACCESS",false)==U::Driver
        && U::scanResult({}, {},false)==U::Failed, "sigrok scan distinguishes FX2 from errors");

    QWidget parent;
    QTemporaryDir dir;
    QString file=dir.filePath("Test Xgpro.exe");
    QFile stub(file);
    require(stub.open(QIODevice::WriteOnly),"test Xgpro path");
    stub.close();
    QSettings prefs;
    prefs.remove("external/xgecu");
    int finds=0, launches=0, demos=0, opened=0;
    U::Result result=U::Missing;
    U usb(&parent,{[&] { ++finds; return file; },
                   [&](U::Device) { return result; },
                   [&](QString path) { require(path==file,"launch exact path"); ++launches; return true; }});
    usb.showAnalyzer=[&](bool demo) { demo ? ++demos : ++opened; };
    auto button=[&](const char *id) {
        QPushButton *found=nullptr;
        require(waitUntil([&] {
            for (auto *b : parent.findChildren<QPushButton *>(id))
                if (b->isVisible()) { found=b; return true; }
            return false;
        }),id);
        return found;
    };
    usb.open(U::Programmer);
    usb.open(U::Programmer);
    button("usbCancel")->click();
    require(finds==1 && launches==0 && prefs.value("external/xgecu").toString()==file,
            "single discovery saved even if USB is absent");
    usb.open(U::Programmer);
    button("usbOffline")->click();
    require(finds==1 && launches==1,"offline launch uses saved path");
    usb.open(U::Programmer);
    auto *retry=button("usbRetry");
    result=U::Ready;
    retry->click();
    require(waitUntil([&]{return launches==2;}) && finds==1,"USB retry after plugging in");
    prefs.setValue("external/xgecu",file+".missing");
    usb.open(U::Programmer);
    auto *save=button("xgecuSave");
    require(!save->isEnabled() && finds==1,"missing saved executable opens settings directly");
    button("xgecuFind")->click();
    require(save->isEnabled() && finds==2,"manual rediscovery");
    save->click();
    require(waitUntil([&]{return launches==3;}),"resume after path repair");
    usb.settings();
    button("xgecuSave")->click();
    require(launches==3,"global settings never launch software");
    prefs.remove("external/xgecu");
    file=dir.filePath("missing.exe");
    usb.settings();
    require(!button("xgecuSave")->isEnabled(),"empty first search opens settings");
    parent.findChildren<QDialog *>("xgecuSettings").last()->reject();
    usb.open(U::Programmer);
    require(!button("xgecuSave")->isEnabled() && finds==3,"unsuccessful discovery is cached");
    parent.findChildren<QDialog *>("xgecuSettings").last()->reject();
    prefs.remove("external/xgecu");
    result=U::NoCli;
    usb.open(U::Analyzer);
    require(button("usbCli")!=nullptr,"CLI picker available");
    button("usbOffline")->click();
    require(demos==1 && !opened,"analyzer demo without sigrok");
    result=U::Ready;
    usb.open(U::Analyzer);
    require(waitUntil([&]{return opened==1;}),"attached analyzer opens without demo");
    std::puts("PASS: external USB tools, settings, retry and offline modes");
}

void checkLogicAnalyzer()
{
    logic::Capture record{QByteArray::fromHex("000180ff00"), 1000000, 2, "TEST"};
    QTemporaryDir csvDir;
    require(csvDir.isValid(), "CSV temporary directory");
    QFile csv(csvDir.filePath("digital.csv"));
    require(logic::writeCsv(csv.fileName(), record, [](int) { return true; }), "digital export");
    require(csv.open(QIODevice::ReadOnly), "read digital CSV");
    const auto saved = csv.readAll();
    csv.close();
    require(saved.count('\n') == 6 && saved.contains("TEST,1000000,1,-1e-06,1,0,0,0,0,0,0,0\n")
            && saved.contains("TEST,1000000,2,0,0,0,0,0,0,0,0,1\n"), "trigger time and D0 to D7 order");
    auto large = record;
    large.data.resize(logic::maxSamples);
    require(!logic::writeCsv(csv.fileName(), large, [](int percent) { return percent < 1; }),
            "cancel multi-block CSV");
    require(!logic::writeCsv(csv.fileName(), record, [](int percent) { return percent < 100; }),
            "cancel immediately before committing CSV");
    require(csv.open(QIODevice::ReadOnly) && csv.readAll() == saved, "cancel preserves previous file");
    csv.close();
    require(record.valid() && record.firstEdge(7, true) == 2 && record.firstEdge(7, false) == 4,
            "D7 rising and falling software triggers");
    require(record.firstEdge(3, true) == 3 && record.time(2) == 0 && record.time(1) < 0,
            "channel order and trigger-relative timing");
    const auto high = record.line(7, false);
    require(!high.initial && high.edges.size() == 2 && high.levelAt(3) && !high.levelAt(4)
                && record.line(7, true).initial, "digital line polarity and edges");
    MainWindow window(QString(), false, nullptr, false);
    auto *key = window.findChild<QPushButton *>("panelLogicAnalyzer");
    require(key && key->isEnabled() && key->text() == "ULEGQIN", "Ulegqin available without the scope");
    window.showLogicAnalyzer(false);
    auto *dialog = window.findChild<QDialog *>("logicAnalyzer");
    require(dialog && dialog->isVisible() && key->isChecked(), "logic analyzer opens");
    logic::Stream ring;
    ring.mode = logic::Stream::Rising;
    ring.start(8, 50);
    ring.feed(QByteArray(12, 0));
    ring.feed(QByteArray(2, 1));
    ring.feed(QByteArray(5, 2));
    require(ring.done && ring.snapshot().toHex()=="0000000001010202", "stream trigger across chunks");
    ring.mode = logic::Stream::ShortHigh;
    ring.width = 3;
    ring.start(8, 0);
    ring.feed(QByteArray::fromHex("00010100"));
    require(ring.match==3, "pulse width trigger");
    require(component::estimate(0,1000,2,1,0)==1000, "divider resistance");
    const auto obs = component::check({QByteArray::fromHex("0404050506060303"),1000,-1,"test"},
                                      component::Gate::Nand,0,1,2,1);
    for (int i=0;i<4;i++) require(obs.good[i]==1 && !obs.bad[i], "NAND stable rows");
    for (int count : {3,4}) {
        QVector<int> channels{5,0,3};
        if (count==4) channels.append(1);
        QByteArray samples;
        for (int row=0; row<(1<<count); ++row) {
            int value=row==(1<<count)-1 ? 0 : 128;
            for (int i=0;i<count;++i) value|=((row>>i)&1)<<channels[i];
            samples.append(char(value^128)).append(char(value));
        }
        const logic::Capture capture{samples,1000,-1,"test"};
        const auto result=component::check(capture,component::Gate::Nand,channels,7,1);
        for (int row=0;row<(1<<count);++row)
            require(result.good[row]==1 && result.bad[row]==0,"multi-input NAND stable combinations");
        const auto invalid=component::check(capture,component::Gate::Nand,channels,5,0);
        require(!invalid.good[0] && !invalid.bad[0],"reject duplicate channels");
    }
    QFile chips(":/displays/chips.json");
    require(chips.open(QIODevice::ReadOnly), "embedded gate profiles");
    int supported=0,retroCount=0;
    QMap<int,int> kinds;
    for (const auto &entry : QJsonDocument::fromJson(chips.readAll()).array()) {
        const auto part=entry.toArray();
        const auto name=part.at(0).toString();
        QStringList pins;
        for (auto v : part.at(4).toArray()) pins<<v.toString();
        const auto c=component::circuit(name,pins);
        const auto profile=component::profile(part);
        ++kinds[int(profile.drawing)];
        if (profile.retro) ++retroCount;
        if (name=="uPD23128" || name=="HN613128P")
            require(profile.function=="ROM" && pins.size()==28,"Spectrum ROM role and package");
        if (name=="6510" || name=="6502") {
            require(profile.retro && profile.stages.contains("CLK") && profile.stages.contains("RESET") &&
                profile.units.at(profile.stages.indexOf("ADDR")).size()==16 &&
                profile.units.at(profile.stages.indexOf("DATA")).size()==8 &&
                pins[39]=="/RES" && pins[20]=="VSS","MOS bus and reset");
            require(pins[name=="6510" ? 5 : 7]=="VCC","MOS supply");
        }
        if (name=="74LS193") require(profile.units.value(1)==QVector<int>({5,4}),"counter clock order");
        if (profile.drawing==component::Drawing::Darlington) {
            const int e=pins.size()/2;
            require((pins[e-1]=="E" || pins[e-1]=="GND") && pins[e]=="COM" &&
                    profile.units.size()==e-1,"Darlington rail terminals");
            for (int i=1;i<e;++i)
                require(profile.units[i-1]==QVector<int>({i,int(pins.size())+1-i}),"Darlington channel pair");
            if (name=="ULN2801A") require(profile.baseInput==component::BaseInput::Direct,"direct base");
            if (name=="ULN2002A" || name=="ULN2802A")
                require(profile.baseInput==component::BaseInput::ZenerResistor,"series Zener");
        }
        if (name=="ULN2803A") require(profile.units.value(7)==QVector<int>({8,11}),"driver pair");
        if (profile.drawing==component::Drawing::Blocks) {
            require(profile.stages.size()==profile.units.size(),"block labels");
            for (const auto &unit:profile.units) require(!unit.isEmpty(),"no empty terminal block");
        }
        if (name=="MAX3485" || name=="SN75176AP")
            require(profile.drawing==component::Drawing::Bus485,"half duplex transceiver");
        if (name=="PIC12F675-xP")
            require(profile.drawing==component::Drawing::PicGpio,"PIC GPIO map");
        if (name=="REF5025AD")
            require(profile.drawing==component::Drawing::VoltageReference,"voltage reference");
        if (name=="MAX3485") {
            auto shuffled=part;
            auto terminals=part.at(4).toArray();
            terminals[5]="B";
            terminals[6]="A";
            shuffled[4]=terminals;
            require(component::profile(shuffled).drawing==component::Drawing::Ports,"reject reversed bus layout");
        }
        for (const auto &unit:profile.units)
            for (int n:unit)
                require(n>0 && n<=pins.size() && pins[n-1]!="NC", "numbered section pin exists");
        require(!profile.family.isEmpty() && !profile.function.isEmpty(), "every part has a functional family");
        require((profile.drawing==component::Drawing::Gates)==!c.gates.isEmpty(), "live filter agrees with gate wiring");
        if (name=="LM358" || name=="LM393") {
            require(profile.amplifiers.size()==2 && profile.amplifiers[0].a==3 &&
                    profile.amplifiers[1].y==7, "dual analogue pin mapping");
        }
        if (name=="LM324") require(profile.amplifiers.size()==4 && profile.amplifiers[3].a==12,
                                   "quad op amp polarity");
        if (name=="NE555P" || name=="NE556") require(profile.drawing==component::Drawing::Timer,"timer profile");
        if (component::gate(name)==component::Gate::None) {
            require(c.gates.isEmpty(), "no invented gate layout");
            continue;
        }
        ++supported;
        const bool inv=component::unary(c.type);
        const int half=pins.size()/2;
        require(c.gates.size()==(half==4 ? (inv?3:2) : (inv?6:4)), "complete package");
        for (int n=1;n<=pins.size();++n)
            require((c.indexForPin(n)<0)==(n==c.ground || n==c.power || pins[n-1]=="NC"), "signal and supply pins");
        const auto first=c.gates.first();
        const bool nor=c.type==component::Gate::Nor && name!="4001";
        if (half==8) require(first.a==3 && first.y==2 && c.power==1 && c.ground==8, "converter power and signal pins");
        else require(first.a==(nor && half==7 ? 2:1) && first.b==(inv?0:nor && half==7 ? 3:2) &&
                first.y==(half==4 ? 7:inv?2:nor?1:3), "physical pin roles match package orientation");
        if (name=="4011") require(c.gates[1].y==4 && c.gates[2].y==10, "CMOS output order");
        if (name=="74HC00") require(c.supply=="2–6 V", "HC operating range");
        if (name=="74HCT00") require(c.supply=="4.5–5.5 V", "HCT operating range");
        if (name=="74LS00") require(c.supply=="4.75–5.25 V", "LS operating range");
        pins[0]="NC";
        require(component::circuit(name,pins).gates.isEmpty(), "reject missing gate pins");
    }
    require(kinds[int(component::Drawing::Bus485)]==47 &&
            kinds[int(component::Drawing::PicGpio)]==68 &&
            kinds[int(component::Drawing::VoltageReference)]==94,"eight-pin diagram coverage");
    require(kinds[int(component::Drawing::BufferBank)]==12 && kinds[int(component::Drawing::SwitchBank)]==1,
            "buffer and switch diagrams");
    require(supported==63 && kinds[int(component::Drawing::Ports)]==2162 &&
            kinds[int(component::Drawing::Blocks)]==1093 && kinds[int(component::Drawing::Darlington)]==21,
            "published diagram coverage");
    require(component::expected(component::Gate::Xnor,1,1) && !component::expected(component::Gate::Xnor,1,0)
        && component::expected(component::Gate::Buffer,1,0),"XNOR and buffer truth tables");
    auto *db = window.findChild<QPushButton *>("databaseButton");
    require(db, "database key");
    db->click();
    auto *search = window.findChild<QLineEdit *>("icSearch");
    auto *list = window.findChild<QListWidget *>("icList");
    auto *pin = window.findChild<QComboBox *>("icPin");
    require(search && list && pin && list->count()>=500, "embedded IC library");
    search->setText("SN74HC00");
    require(pin->count()==14 && pin->itemText(13).contains("VCC"), "NAND pinout");
    auto *view=window.findChild<QTabBar *>("icView");
    auto *group=window.findChild<QComboBox *>("icGate");
    auto *truth=window.findChild<QTableWidget *>("icTruth");
    auto *browser=static_cast<IcBrowser *>(window.findChild<QDialog *>("icBrowser"));
    require(view && group && truth && browser && view->isTabEnabled(1), "gate controls");
    view->setCurrentIndex(1);
    auto *symbols=window.findChild<QComboBox *>("icSymbols");
    auto *package=window.findChild<QWidget *>("icPackage");
    require(symbols && symbols->isVisible() && symbols->currentIndex()==0 && package, "default gate shapes");
    auto *icMin=browser->findChild<QPushButton *>("icMinimize");
    auto *icMax=browser->findChild<QPushButton *>("icMaximize");
    auto *icClose=browser->findChild<QPushButton *>("icScreenClose");
    require(icMin && icMax && icClose && browser->windowFlags().testFlag(Qt::FramelessWindowHint),
            "database shares the instrument window controls");
    const auto original=browser->size();
    for (QSize size : {QSize(980,680), QSize(1600,1050)}) {
        browser->resize(size);
        QApplication::processEvents();
        require(browser->size()==size && !package->grab().isNull(), "resizable IC diagram");
        // On the 74HC00 the second gate is half a pin pitch below centre.
        const qreal scale=qMax(0.86,qMin(package->width()/480., package->height()/602.));
        const QPoint gate2(package->width()/2-qRound(54*scale),package->height()/2+qRound(35*scale));
        group->setCurrentIndex(0);
        sendMouse(*package,QEvent::MouseButtonPress,gate2,Qt::LeftButton,Qt::LeftButton);
        sendMouse(*package,QEvent::MouseButtonRelease,gate2,Qt::LeftButton,Qt::NoButton);
        require(group->currentIndex()==1 && pin->currentIndex()==5, "scaled gate click selects output 6");
    }
    browser->resize(original);
    for (QString code : {"74HC86","74HC14","74HC04","74HC00"}) {
        search->setText(code);
        QApplication::processEvents();
        require(view->currentIndex()==1 && !package->grab().isNull(), "keep internal view across supported searches");
    }
    icMax->click();
    require(browser->isMaximized(), "maximize database window");
    icMax->click();
    require(!browser->isMaximized(), "restore database window");
    icMin->click();
    require(browser->isMinimized(), "minimize database window");
    browser->showNormal();
    QApplication::processEvents();
    symbols->setCurrentIndex(1);
    require(!package->grab().isNull(), "IEC render");
    symbols->setCurrentIndex(0);
    group->setCurrentIndex(3);
    require(pin->currentIndex()==10 && truth->item(3,2)->text()=="0", "gate four drives pin 11");
    const auto savedPreview=browser->preview;
    browser->preview=[] { return logic::Capture{QByteArray::fromHex("040404030307"),1000,-1,"LIVE"}; };
    view->setCurrentIndex(2);
    require(waitUntil([&] { return truth->item(3,3)->text()=="1"; }), "live NAND mismatch");
    require(truth->item(0,3)->text()=="1" && truth->item(1,3)->text()=="—", "valid and unseen rows");
    browser->preview=savedPreview;
    require(waitUntil([&] { return truth->item(3,3)->text()=="—"; }), "clear stopped stream");
    search->setText("74HC14");
    require(group->count()==6 && truth->isColumnHidden(1) && truth->isRowHidden(2), "Schmitt single input");
    search->setText("74HC02");
    require(group->count()==4 && truth->item(1,2)->text()=="0", "NOR truth table");
    search->setText("LM358");
    view->setCurrentIndex(1);
    QApplication::processEvents();
    package->grab();
    const qreal factor=qBound(0.86,qMin(package->width()/480.,package->height()/424.),2.5);
    auto clickAmp=[&](int x,int y,int expected) {
        const QPoint pos(package->width()/2+qRound(x*factor),package->height()/2+qRound(y*factor));
        sendMouse(*package,QEvent::MouseButtonPress,pos,Qt::LeftButton,Qt::LeftButton);
        sendMouse(*package,QEvent::MouseButtonRelease,pos,Qt::LeftButton,Qt::NoButton);
        require(pin->currentIndex()==expected-1,"op amp terminal click");
    };
    clickAmp(-66,12,3);
    clickAmp(-66,-12,2);
    clickAmp(0,-100,2);
    clickAmp(-51,0,1);
    search->setText("74LS10");
    require(group->count()==3 && view->isTabEnabled(2) && truth->item(7,2)->text()=="0","triple NAND");
    group->setCurrentIndex(1);
    require(pin->currentIndex()==5,"second NAND output pin");
    search->setText("7421");
    require(truth->item(15,2)->text()=="1" && truth->item(14,2)->text()=="0","four-input AND");
    search->setText("74LS133");
    require(!view->isTabEnabled(2),"13 inputs exceed live capture");
    search->setText("no_such_device");
    require(view->currentIndex()==0 && !view->isTabEnabled(2), "missing diagram fallback");
    require(!pin->count(), "empty search clears pinout");
    search->setText("NE555");
    require(pin->count()==8 && pin->itemText(0).contains("GND"), "timer pinout");
    view->setCurrentIndex(1);
    auto *family=browser->findChild<QComboBox *>("icFamily");
    auto *probe=browser->findChild<QComboBox *>("icProbe");
    auto *reading=browser->findChild<QLabel *>("icReading");
    require(family && probe && reading && probe->count()==10,"IC probe selectors");
    search->clear();
    auto *category=browser->findChild<QComboBox *>("icCategory");
    require(category && !category->isEditable() && !family->isEditable(),"browse categories without typing");
    const int totalParts=list->count();
    category->setCurrentText("Retro-pc’s");
    require(family->count()==5 && family->findText("IBM XT")>0 && family->findText("MSX")<0,
            "retro PC systems are separate from home computers");
    family->setCurrentText("IBM AT");
    require(list->findItems("80286",Qt::MatchExactly).size()==1 &&
            list->findItems("6510",Qt::MatchExactly).isEmpty(),"PC membership works without search");
    auto *clearFilters=browser->findChild<QPushButton *>("icClearFilters");
    require(clearFilters,"clear IC filters button");
    search->setText("U74");
    require(list->count()==1 && list->item(0)->text()=="80286","AT processor position");
    search->clear();
    family->setCurrentText("Tandy 1000");
    search->setText("U64");
    require(list->count()==1 && list->item(0)->text()=="8088_Min_Mode","Tandy bus mode");
    clearFilters->click();
    require(list->count()==totalParts && search->text().isEmpty() && family->isHidden(),
            "reset restores all parts and removes the active system and search");
    category->setCurrentText("Digitale logica");
    family->setCurrentText("74HCxxx");
    require(list->count()>20 && list->findItems("74HCT00",Qt::MatchExactly).isEmpty(),"74HC excludes 74HCT");
    category->setCurrentText("74LSxxx");
    require(list->count()>100 && family->isHidden(),"direct 74LS family with no search text");
    for (int i=0;i<list->count();++i)
        require(list->item(i)->text().startsWith("74LS"),"only 74LS results");
    category->setCurrentIndex(1);
    require(list->count()>=retroCount && retroCount>100,"retro filter");
    search->setText("MOS 6510");
    require(pin->count()==40 && pin->itemText(39).contains("/RES"),"MOS alias");
    browser->preview=[] {return logic::Capture{QByteArray::fromHex("00808000"),1000,-1,"RetroTest"};};
    probe->setCurrentIndex(9);
    require(waitUntil([&]{return reading->text().contains("RetroTest") && reading->text().contains("50.0%");}),
            "D7 activity from capture");
    probe->setCurrentIndex(0);
    browser->preview=savedPreview;
    for (QString code:{"6502","6510","6522","6526","6581","Z80","6800","6809","8255A","2114","6116","MK4164N"}) {
        search->setText(code);
        require(list->count() && pin->count() && !package->grab().isNull(),"retro package render");
    }
    auto *scope=browser->findChild<QComboBox *>("icScope");
    auto *model=browser->findChild<QComboBox *>("icModel");
    auto *icClockLabel=browser->findChild<QLabel *>("icClock");
    auto *collection=browser->findChild<QComboBox *>("icCollection");
    auto *star=browser->findChild<QPushButton *>("icFavorite");
    require(scope && model && icClockLabel && collection && star,"IC navigation");
    family->setCurrentIndex(family->findText("ZX Spectrum"));
    auto *issues=browser->findChild<QComboBox *>("icRevision");
    require(issues && issues->findText("48K · Issue 2")>0,"Spectrum issue selection");
    issues->setCurrentText("48K · Issue 2");
    search->setText("IC5");
    require(list->count()==2 && list->findItems("uPD23128",Qt::MatchExactly).size()==1,"Spectrum ROM alternatives");
    search->setText("IC23");
    require(list->count()==1 && list->item(0)->text()=="74LS32","Issue 2 OR gate");
    issues->setCurrentText("48K · Issue 4A / 4B");
    require(list->count()==2 && list->findItems("74ALS32",Qt::MatchExactly).size()==1,"Issue 4 OR gate alternatives");
    search->setText("IC27");
    require(!list->count(),"early board has no ZX8401");
    issues->setCurrentText("48K · Issue 5 / 6A");
    require(list->count()==1 && list->item(0)->text()=="ZX8401","integrated memory control");
    search->setText("IC3");
    require(!list->count(),"late board omits discrete multiplexer");
    issues->setCurrentIndex(0);
    search->setText("Z80");
    require(model->currentText().contains("48K") && icClockLabel->text().contains("3,5"),"Spectrum clock");
    family->setCurrentIndex(family->findText("MSX"));
    require(model->currentText().contains("MSX") && icClockLabel->text().contains("579545"),"MSX clock");
    search->setText("8371");
    require(!list->count(),"limit to family");
    scope->setCurrentIndex(1);
    require(pin->count()==84 && !package->grab().isNull(),"Agnus PLCC");
    view->setCurrentIndex(1);
    QApplication::processEvents();
    package->grab();
    const qreal plccScale=qBound(0.8,qMin(package->width(),package->height())/600.,2.5);
    for (auto [x,y,n]:{std::tuple{0,-210,1},std::tuple{-210,0,22},std::tuple{0,210,43},std::tuple{210,0,64}}) {
        const QPoint pos(package->width()/2+qRound(x*plccScale),package->height()/2+qRound(y*plccScale));
        sendMouse(*package,QEvent::MouseButtonPress,pos,Qt::LeftButton,Qt::LeftButton);
        sendMouse(*package,QEvent::MouseButtonRelease,pos,Qt::LeftButton,Qt::NoButton);
        require(pin->currentIndex()==n-1,"PLCC orientation and hit target");
    }
    for (const auto &id:{"8520PL","8364PL","C025915"}) {
        search->setText(id);
        const int count=pin->count();
        require(count==(QString(id)=="8520PL"?44:QString(id)=="8364PL"?52:68),"PLCC package size");
        QApplication::processEvents();
        package->grab();
        const qreal scale=qBound(0.8,qMin(package->width(),package->height())/600.,2.5);
        const QPoint pos(package->width()/2-qRound(210*scale),package->height()/2);
        sendMouse(*package,QEvent::MouseButtonPress,pos,Qt::LeftButton,Qt::LeftButton);
        sendMouse(*package,QEvent::MouseButtonRelease,pos,Qt::LeftButton,Qt::NoButton);
        require(pin->currentIndex()==count/4,"PLCC left midpoint");
    }
    search->setText("8371");
    QSettings().remove("ic/recent");
    star->click();
    search->returnPressed();
    search->clear();
    for (int i:{1,2}) {
        collection->setCurrentIndex(i);
        require(list->count()==1 && list->currentItem()->text()=="8371","explicit IC history and favourites");
    }
    star->click();
    collection->setCurrentIndex(0);
    search->setText("C64 CIA");
    require(list->count() && list->currentItem()->text()=="6526","machine and function");
    category->setCurrentText("74LSxxx");
    search->setText("244");
    require(list->count()==1 && list->currentItem()->text()=="74LS244","TTL subfamily");
    category->setCurrentIndex(0);
    auto *rev=browser->findChild<QComboBox *>("icRevision");
    auto *posLabel=browser->findChild<QLabel *>("icPosition");
    require(rev && posLabel,"retro revision selector");
    category->setCurrentIndex(1);
    family->setCurrentIndex(family->findText("Commodore 64"));
    search->setText("U31");
    rev->setCurrentIndex(rev->findText("C64 · 250407-04"));
    require(list->count()==1 && list->currentItem()->text()=="74LS629","C64 discrete clock");
    rev->setCurrentIndex(rev->findText("C64 · 250425-01"));
    require(list->count()==2 && posLabel->text().contains("U31"),"C64 clock alternatives");
    search->setText("U1");
    require(list->count()==1 && list->currentItem()->text()=="6526","exact position excludes U10");
    category->setCurrentIndex(0);
    search->setText("C64 U5");
    require(list->count()==1 && list->currentItem()->text()=="901225-01","C64 character ROM");
    auto *reference=browser->findChild<QPushButton *>("icBoardReference");
    search->setText("250466 U10");
    require(list->count()==1 && list->currentItem()->text()=="41464","250466 U10 position");
    search->setText("326298 U32");
    require(list->count()==1 && list->currentItem()->text()=="MC4044","326298 U32 position");
    search->setText("Apple IIe B4");
    require(list->count()==1 && list->currentItem()->text()=="6502","Apple IIe B4 position");
    search->setText("800XL U22");
    require(list->count()==1 && list->currentItem()->text()=="POKEY","800XL U22 position");
    search->setText("A1200 U34");
    require(list->count()==1 && list->currentItem()->text()=="74LS166D","A1200 U34 position");
    search->setText("250466 U9 U10");
    require(list->count()==1 && list->currentItem()->text()=="41464" && pin->count()==18,
            "both locations belong to the selected DRAM");
    search->setText("250466 U9 U17");
    require(!list->count() && !pin->count(),"unrelated locations clear the previous pin list");
    search->setText("VG8235 U38");
    require(list->count()==1 && list->currentItem()->text()=="Z80","VG8235 U38 position");
    search->setText("CPC464 IC103");
    require(list->count()==1 && list->currentItem()->text()=="TMM23256P","CPC464 IC103 position");
    search->setText("128K IC27");
    require(list->count()==1 && list->currentItem()->text()=="ZX8401","128K IC27 position");
    search->setText("NMS8255 IC166");
    require(list->count()==1 && list->currentItem()->text()=="74LS245","NMS8255 IC166 position");
    search->setText("A4000 U890");
    require(list->count()==1 && list->currentItem()->text()=="RAMSEY" &&
            reference && reference->toolTip().contains("A4000"),"A4000 memory controller and manual");
    search->setText("NMS8255 IC153");
    require(list->count()==1 && list->currentItem()->text()=="WD2793" &&
            model->currentText().contains("8255"),"Philips compact model and FDC");
    search->setText("Falcon030 U31");
    require(pin->count()==52 && model->currentText().contains("Falcon030"),"Falcon PLCC MFP");
    search->setText("SX64 UD7");
    require(list->count()==1 && list->currentItem()->text()=="6510","SX-64 CPU board");
    search->setText("250469 U9");
    require(list->count()==1 && list->currentItem()->text()=="8580" &&
            model->currentText().contains("250469"),"short board SID position");
    search->setText("324003 UAB1");
    require(list->count()==1 && list->currentItem()->text()=="6522","VIC-20 double-letter position");
    search->setText("128K IC32");
    require(list->count()==1 && list->currentItem()->text()=="AY-3-8912","Spectrum PSG position");
    search->setText("1581 U4");
    require(list->count()==2,"drive controller options");
    auto *details=browser->findChild<QTabWidget *>("icDetails");
    auto *compareButton=browser->findChild<QPushButton *>("icCompare");
    auto *point=browser->findChild<QComboBox *>("icPoint");
    auto *preset=browser->findChild<QPushButton *>("icPreset");
    auto *input=browser->findChild<QComboBox *>("icSignalChannel");
    auto *signalVerdict=browser->findChild<QLabel *>("icComparison");
    auto *speed=browser->findChild<QComboBox *>("icSpeed");
    require(details && compareButton && point && preset && input && signalVerdict && speed,"comparison controls");
    search->setText("C64 U5");
    details->setCurrentIndex(3);
    const auto oldGuard=browser->scopeGuard;
    const auto oldPreset=browser->scopePreset;
    const auto oldReading=browser->scope;
    int applied=-1;
    double seconds=0;
    browser->scopePreset=[&](int ch,double div){ applied=ch; seconds=div; };
    browser->scopeGuard=[](int,bool){return QString("STOP");};
    compareButton->click();
    require(list->currentItem()->text()=="6510" && point->count()==3 && pin->currentIndex()==0,
            "navigate from character ROM to the CPU clock pin");
    require(!preset->isEnabled() && signalVerdict->text()=="STOP","no preset while stopped");
    meas::Result readingTest;
    readingTest.valid=true;
    readingTest.mask=(1u<<meas::Freq)|(1u<<meas::Mean)|(1u<<meas::Max)|(1u<<meas::Min);
    readingTest.v[meas::Freq]=985000;
    readingTest.v[meas::Mean]=5.;
    readingTest.v[meas::Min]=4.9;
    readingTest.v[meas::Max]=5.1;
    browser->scope=[&](int){return readingTest;};
    browser->scopeGuard=[](int,bool){return QString();};
    input->setCurrentIndex(1);
    require(signalVerdict->text().contains("Binnen") && applied<0,"within PAL reference without changing scope");
    speed->setCurrentIndex(1);
    require(signalVerdict->text().contains("Buiten"),"regional clock comparison");
    point->setCurrentIndex(1);
    require(pin->currentIndex()==5 && signalVerdict->text().contains("Binnen"),"supply check follows physical pin");
    pin->setCurrentIndex(39);
    require(point->currentData().toInt()==40 && signalVerdict->text().contains("Binnen"),"released reset");
    readingTest.v[meas::Min]=0;
    require(iccheck::compare({iccheck::ResetLow,40,1.},readingTest,2.)==iccheck::Uncertain,"reject reset transition");
    readingTest.clipHigh=true;
    require(iccheck::compare({iccheck::Clock,1,985000},readingTest,2.)==iccheck::Clipped,"reject clipping");
    require(iccheck::compare({iccheck::Clock,1,985000},{},2.)==iccheck::Missing,"reject missing measurement");
    point->setCurrentIndex(0);
    preset->click();
    require(applied==1 && qAbs(seconds-5e-7)<1e-12,"apply clock timebase to CH2 on request");
    browser->scopeGuard=oldGuard;
    browser->scopePreset=oldPreset;
    browser->scope=oldReading;
    compareButton->click();
    category->setCurrentIndex(0);
    QFile layouts(":/displays/controllers.json");
    require(layouts.open(QIODevice::ReadOnly),"controller resource embedded");
    const auto records=QJsonDocument::fromJson(layouts.readAll()).array();
    QSet<QString> models;
    for (auto record:records) {
        const auto row=record.toArray();
        const auto id=row.at(0).toString().toUpper();
        const auto labels=row.at(4).toArray(), coords=row.at(7).toArray();
        require(!id.isEmpty() && !models.contains(id) && row.size()==8,"unique mapped part");
        models.insert(id);
        require(!labels.isEmpty() && coords.size()==labels.size(),"one position per pin");
        QSet<QPair<int,int>> points;
        for (int i=0;i<coords.size();++i) {
            const auto xy=coords[i].toArray();
            require(!labels[i].toString().isEmpty() && xy.size()==2 && xy[0].isDouble() && xy[1].isDouble(),
                    "named pad with coordinates");
            points.insert({qRound(xy[0].toDouble()*1000),qRound(xy[1].toDouble()*1000)});
        }
        require(points.size()==coords.size(),"distinct controller pads");
    }
    require(models.size()>=1244,"controller catalogue coverage");
    auto *functions=browser->findChild<QComboBox *>("icFunction");
    search->setText("ESP32-DevKitC");
    require(functions && pin->count()==38 && pin->itemText(0).contains("3V3"),"ESP32 header orientation");
    search->setText("Arduino Nano ESP32");
    require(pin->count()==30 && pin->itemText(1).contains("GPIO44"),"Nano ESP32 RX");
    functions->setCurrentIndex(functions->findText("UART"));
    require(functions->currentIndex()>0 && pin->currentText().contains("TX"),"select UART pin");
    pin->setCurrentIndex(1);
    view->setCurrentIndex(1);
    require(view->currentIndex()==1 && pin->currentIndex()==1,"bottom view preserves physical pin");
    view->setCurrentIndex(0);
    search->setText("Raspberry Pi Pico 2 W");
    require(functions->currentIndex()==0 && pin->count()==40 && pin->itemText(39).contains("VBUS"),
            "Pico supply and reset function filter");
    search->setText("Raspberry Pi 5");
    require(pin->count()==40 && pin->itemText(2).contains("GPIO2"),"Pi BCM numbering");
    search->setText("Teensy 4.1");
    require(pin->count()==48 && pin->itemText(47).contains("VIN"),"Teensy rails");
    search->setText("STM32F103C8Tx");
    require(pin->count()==48 && pin->itemText(0).contains("VBAT"),"LQFP pin one");
    auto *boardInfo=browser->findChild<QTextBrowser *>("icBoardInfo");
    pin->setCurrentIndex(29);
    require(boardInfo && boardInfo->toPlainText().contains("FT") &&
            pin->currentText().contains("USART1_TX"),"F103 PA9 digital tolerance and alternate function");
    search->setText("M5Stack AtomS3 Grove");
    require(pin->count()==4 && pin->itemText(2).contains("GPIO2"),"Grove cable order");
    view->setCurrentIndex(1);
    package->grab();
    const auto cableScale=qBound(.85,qMin(package->width()/506.,package->height()/282.),1.6);
    const QPoint yellow(package->width()/2-qRound(29*cableScale),package->height()/2);
    sendMouse(*package,QEvent::MouseButtonPress,yellow,Qt::LeftButton,Qt::LeftButton);
    sendMouse(*package,QEvent::MouseButtonRelease,yellow,Qt::LeftButton,Qt::NoButton);
    require(view->currentIndex()==1 && pin->currentIndex()==2,"mirrored Grove contact stays on bottom");
    view->setCurrentIndex(0);
    search->setText("LILYGO T-Display-S3");
    require(pin->count()==24 && pin->itemText(19).contains("GPIO18"),"LilyGO P1 SDA");
    search->setText("ESP32-S3-DevKitC-1 v1.1");
    require(pin->count()==44 && pin->itemText(34).contains("RGB"),"DevKitC v1.1 RGB on IO38");
    search->setText("A1200 Lisa");
    require(list->count()==1 && pin->count()==84,"AGA package");
    search->clear();
    QSet<QString> parts;
    for (int i=0;i<list->count();++i) parts.insert(list->item(i)->text());
    for (const auto &board:icboards::boards()) {
        for (auto it=board.positions.cbegin();it!=board.positions.cend();++it)
            require(board.parts.contains(it.key()) && !it.value().isEmpty(),"board position resolves");
        if (board.family=="ZX Spectrum" && board.model.startsWith("48K")) {
            for (int i=1;i<=28;++i) {
                const bool late=board.model.endsWith("6A");
                const bool discrete=i==3 || i==4 || (i>=23 && i<=26);
                const bool expected=board.model=="48K" || (late ? !discrete : i<=26);
                bool present=false;
                for (const auto &refs:board.positions) present|=refs.split(',').contains("IC"+QString::number(i));
                require(present==expected,"Spectrum populated IC locations per revision");
            }
        }
        if (icboards::retroPc(board.family)) {
            QSet<QString> sockets;
            for (const auto &refs:board.positions) for (const auto &ref:refs.split(',')) {
                require(!ref.isEmpty() && !sockets.contains(ref),"unique PC socket within a revision");
                sockets.insert(ref);
            }
            require(board.positions.size()==board.parts.size() && !board.reference().isEmpty(),"PC board documentation");
            if (board.family=="IBM XT")
                for (int i=1;i<=89;++i) require(sockets.contains("U"+QString::number(i)),"XT component map");
        }
        require(board.parts.contains(board.clockPart) && board.mhz>0,"board reference");
        if (board.family=="Commodore MAX") require(board.mhz==1.023 && board.alternate==0,"NTSC MAX");
        else if (board.clockPart=="6510" || board.clockPart=="8500")
            require(board.mhz==.985 && board.alternate==1.023,"PAL before NTSC");
        search->setText(board.clockPart);
        require(list->currentItem() && list->currentItem()->text()==board.clockPart &&
                pin->count()>=board.clockPin && board.clockPin>0,"clock pin in reference package");
        const auto label=pin->itemText(board.clockPin-1).toUpper();
        require(label.contains("CLK") || label.contains("CLOCK") || label.contains("Φ") ||
                label.contains("MHZ") || label.contains("XIN"),"clock pin role");
        for (const auto &part:board.parts) require(parts.contains(part),"board pinout exists");
    }
    search->clear();
    auto *pkg=browser->findChild<QComboBox *>("icPackageFilter");
    auto *pinsFilter=browser->findChild<QComboBox *>("icPinFilter");
    auto *notes=browser->findChild<QPushButton *>("icNotes");
    require(pkg && pinsFilter && notes,"package filters and notes");
    pkg->setCurrentIndex(pkg->findText("DIP"));
    pinsFilter->setCurrentIndex(pinsFilter->findData(14));
    search->setText("DM74LS00N");
    require(list->count() && list->currentItem()->text()=="74LS00","manufacturer and DIP alias");
    pinsFilter->setCurrentIndex(pinsFilter->findData(16));
    require(!list->count() && !notes->isEnabled(),"exclude incompatible pin count");
    pinsFilter->setCurrentIndex(0);
    pkg->setCurrentIndex(0);
    const QMap<QString,QString> markings={
        {"SN74ALS245N","74ALS245"},{"74F74N","74F74"},{"DM74S00N","74S00"},
        {"SN74LS125AN","74LS125A"},{"sn74ahc244pwr","74AHC244"},
        {"SN74AHCT2G00D","74AHCT2G00"},{"HD 74LS00P","74LS00"},
        {"SN74LV8153N","SN74LV8153N"},{"CD4011BE","4011"}};
    for (auto it=markings.cbegin();it!=markings.cend();++it) {
        search->setText(it.key());
        require(list->currentItem() && list->currentItem()->text()==it.value(),"IC marking and exact package priority");
    }
    search->setText("74AS245N");
    require(list->findItems("74ALS245",Qt::MatchExactly).isEmpty(),"never substitute another logic family");
    search->setText("DM74LS00N");
    for (bool remove:{false,true}) {
        QTimer::singleShot(0,[remove] {
            auto *dialog=QApplication::activeModalWidget();
            auto *editor=dialog->findChild<QPlainTextEdit *>("icNoteEditor");
            require(editor && editor->toPlainText().isEmpty()!=remove,"note persistence");
            editor->setPlainText(remove ? "" : "Bench A");
            dialog->findChild<QDialogButtonBox *>()->accepted();
        });
        notes->click();
        search->clear();
        collection->setCurrentIndex(3);
        require(list->count()==(remove?0:1),"notes collection");
    }
    collection->setCurrentIndex(0);
    // Empty search results reset the view to the pinout.
    view->setCurrentIndex(1);
    for (QString code:{"74LS240","74LS244","74LS125A","74LS126A","4066","74LS193","ULN2003","L293D","MC34063","AT25SF081-SSHD-X","MAX232","MCP3008",
                       "MCP4922","ATtiny85-20P","ATMEGA8","PIC16F84A","PC817","4N35"}) {
        search->setText(code);
        require(pin->count() && view->tabText(1)!=QString() && !package->grab().isNull(),"expanded package render");
    }
    for (QString code : {"ULN2003","ULN2801A","ULN2802A","ULN2803A"}) {
        search->setText(code);
        QApplication::processEvents();
        require(!package->grab().isNull(),"Darlington package");
        const int half=pin->count()/2;
        const qreal scale=qBound(0.86,qMin(package->width()/480.,package->height()/(82.*half+112)),2.5);
        for (int x : {43,82}) {
            const QPoint point(package->width()/2+qRound(x*scale),
                               package->height()/2+qRound((82*(1.5-half/2.)+13)*scale));
            sendMouse(*package,QEvent::MouseButtonPress,point,Qt::LeftButton,Qt::LeftButton);
            sendMouse(*package,QEvent::MouseButtonRelease,point,Qt::LeftButton,Qt::NoButton);
            require(pin->currentIndex()==half-1+(x==82),"Darlington bus selects physical rail pin");
        }
    }
    auto *filter=browser->findChild<QComboBox *>("icCoverage");
    require(filter && !view->isTabEnabled(2),"no live logic on analog parts");
    for (QString code : {"MAX3485","PIC12F675-xP","REF5025AD","LM358","LM324","NE555P","NE556","4011","74LVC2G00","74HC595","4N35M","Z80","74HC74","74LVC3G17","4077","PS2501","24LC256","Si8660BA-AS1","ACS706xLC-05C","HCPL-0630","L78L05_SO8","74LS10","74HC138","Z80","LM339","74LS133","4050","74HC7014","4093"}) {
        search->setText(code);
        QApplication::processEvents();
        require(view->currentIndex()==1 && !package->grab().isNull(), "functional diagram render");
    }
    search->clear();
    filter->setCurrentIndex(2);
    require(list->count()==supported+16,"live test catalogue filter");
    filter->setCurrentIndex(3);
    require(list->count()==kinds[int(component::Drawing::Ports)],"functional block filter");
    icClose->click();
    require(!browser->isVisible() && !db->isChecked(), "database close resets shortcut");
    auto *source = dialog->findChild<QComboBox *>("logicChannel");
    auto *trigger = dialog->findChild<QComboBox *>("logicEdge");
    auto *demo = dialog->findChild<QPushButton *>("logicDemo");
    auto *save = dialog->findChild<QPushButton *>("logicSave");
    auto *events = dialog->findChild<QTableView *>("pcEvents");
    require(source && source->count() == 8 && trigger && demo && save && !save->isEnabled() && events,
            "eight digital channels with no implicit capture");
    trigger->setCurrentIndex(2);
    demo->click();
    QApplication::processEvents();
    require(waitUntil([&] { return save->isEnabled() && events->model()->rowCount() > 10; }), "UART demo reaches decoder");
    require(!dialog->findChild<QPushButton *>("pcThresholdCheck")->isVisible(),
            "logic samples have no adjustable voltage threshold");
    auto *protocol = dialog->findChild<QComboBox *>("pcProtocol");
    auto *clock = dialog->findChild<QComboBox *>("logicInput0");
    auto *data = dialog->findChild<QComboBox *>("logicInput1");
    auto *decode = dialog->findChild<QPushButton *>("pcDecode");
    require(protocol && clock && data && decode, "digital protocol and input selectors");
    protocol->setCurrentText("SPI");
    clock->setCurrentIndex(1);
    data->setCurrentIndex(2);
    decode->click();
    require(waitUntil([&] { return events->model()->rowCount() > 10; }), "SPI demo uses D1 and D2");
    data->setCurrentIndex(1);
    decode->click();
    require(!events->model()->rowCount(), "duplicate SPI inputs rejected");
    logic::Capture bus{{}, 1000000, -1, "TEST"};
    auto put = [&](bool scl, bool sda) {
        bus.data.append(5, char((scl ? 0x80 : 0) | (sda ? 0x40 : 0)));
    };
    put(true, true);
    put(true, false);
    for (int byte : {0xa0, 0x53}) {
        for (int i = 7; i >= -1; --i) {
            const bool bit = i >= 0 && (byte & (1 << i));
            put(false, bit);
            put(true, bit);
            put(false, bit);
        }
    }
    put(true, false);
    put(true, true);
    dec::Result result;
    dec::decodeI2c(bus.line(7, false), bus.line(6, false), 1e-6, result);
    require(result.events.size() >= 4 && result.events[1].value == 0x50 && result.events[2].value == 0x53,
            "I2C address and byte decoded on D7/D6");
    auto *form = dialog->findChild<QWidget *>("logicSettings");
    auto *maximize = dialog->findChild<QPushButton *>("logicMaximize");
    auto *minimize = dialog->findChild<QPushButton *>("logicMinimize");
    auto *closeKey = dialog->findChild<QPushButton *>("logicScreenClose");
    require(form && maximize && minimize && closeKey && dialog->windowFlags().testFlag(Qt::FramelessWindowHint),
            "analyzer has the instrument case and window controls");
    require(!dialog->findChild<QScrollArea *>(), "settings are not in a scroll area");
    const QSize initial = dialog->size();
    dialog->resize(dialog->minimumSizeHint());
    QApplication::processEvents();
    require(dialog->width() < initial.width() && dialog->height() < initial.height(),
            "analyzer can shrink from the opening size");
    for (int i = 0; i < protocol->count(); ++i) {
        protocol->setCurrentIndex(i);
        QApplication::processEvents();
        for (auto *widget : form->findChildren<QWidget *>()) {
            if (!widget->isVisible() || !(qobject_cast<QComboBox *>(widget)
                    || qobject_cast<QAbstractSpinBox *>(widget) || qobject_cast<QCheckBox *>(widget)))
                continue;
            const QRect field(widget->mapTo(form, QPoint()), widget->size());
            require(form->rect().contains(field) && field.height() >= widget->minimumSizeHint().height(),
                    "each digital protocol setting fits at minimum window size");
        }
    }
    maximize->click();
    QApplication::processEvents();
    require(dialog->isMaximized(), "analyzer maximizes");
    maximize->click();
    QApplication::processEvents();
    require(!dialog->isMaximized(), "analyzer restores");
    minimize->click();
    QApplication::processEvents();
    require(dialog->isMinimized(), "analyzer minimizes");
    dialog->showNormal();
    closeKey->click();
    require(!key->isChecked(), "closing logic analyzer releases panel key");
    std::puts("PASS: logic analyzer capture, timing and digital decoding");
}

void checkServerPage()
{
    MainWindow window(QString(), false, nullptr, false);
    auto *toolbarToggle = window.findChild<QPushButton *>(QStringLiteral("serverToggleButton"));
    require(toolbarToggle && toolbarToggle->isCheckable(),
            "the toolbar offers the MCP server button");
    require(toolbarToggle->contextMenuPolicy() == Qt::CustomContextMenu,
            "the MCP button opens the server panel on right-click");
    auto *panel = window.findChild<QPushButton *>(QStringLiteral("serverSettingsButton"));
    require(panel && panel->parentWidget() == toolbarToggle->parentWidget(),
            "the toolbar offers MCP settings next to its toggle");
    panel->click();
    auto *dialog = window.findChild<ServerDialog *>();
    require(dialog && !dialog->isHidden(), "the Server page opens");
    require(!dialog->findChild<QLabel *>(QStringLiteral("serverPairingCode")),
            "the Server page has no pairing code field");
    auto *qr = dialog->findChild<QLabel *>(QStringLiteral("serverQr"));
    require(qr && qr->isHidden(), "the Server page shows no code while the server is off");
    auto *toggle = dialog->findChild<QCheckBox *>(QStringLiteral("serverEnabled"));
    require(toggle && !toggle->isChecked(), "the server starts off");
    require(!toolbarToggle->isChecked(), "the toolbar button starts off");
    toolbarToggle->click();
    require(toolbarToggle->isChecked(), "the toolbar shows the running server");
    require(toggle->isChecked(), "the Server window follows the toolbar button");
    require(qr->isHidden(), "a loopback server shows no code a phone could scan");
    toolbarToggle->click();
    require(!toolbarToggle->isChecked(), "the toolbar button turns the server off");
    require(!toggle->isChecked(), "the Server window follows the button off again");
    const QImage code =
        qrImage(QStringLiteral("dgscope://connect?host=127.0.0.1&port=8731"), 216);
    require(!code.isNull() && code.width() == 216 && code.height() == 216,
            "the server page can make a QR code");
    require(code.pixelColor(0, 0) == QColor(Qt::white), "the QR code has a white quiet zone");
    std::puts("PASS: the Server page opens from the MCP button");
}

void checkVirtualGeneratorCoupling()
{
    VirtualMeter meter;
    QByteArray reply;
    QObject::connect(&meter, &VirtualMeter::reply,
                     [&reply](const QByteArray &bytes) { reply += bytes; });
    const auto ask = [&meter, &reply](const QByteArray &command) {
        reply.clear();
        meter.receive(command + '\n');
        QElapsedTimer clock;
        clock.start();
        while (reply.isEmpty() && clock.elapsed() < 2000)
            QCoreApplication::processEvents(QEventLoop::AllEvents, 10);
        return reply;
    };
    const auto set = [&meter, &reply](const QByteArray &command) {
        reply.clear();
        meter.receive(command + '\n');
        QCoreApplication::processEvents(QEventLoop::AllEvents, 10);
    };
    const auto fields = [](const QByteArray &answer) {
        return QString::fromLatin1(answer).trimmed().split(QLatin1Char(','));
    };
    const auto readBlock = [](const QByteArray &block, int &count) {
        require(block.size() > 3 && block.at(0) == '#', "coupling DATA is an IEEE block");
        const int digits = block.at(1) - '0';
        require(digits >= 1 && digits <= 9, "coupling DATA has a block length");
        const int bytes = block.mid(2, digits).toInt();
        const QByteArray payload = block.mid(2 + digits, bytes);
        count = payload.size();
        return payload;
    };
    const auto measure = [&](const char *source) {
        set(QByteArray("WAV:SOUR ") + source);
        return fields(ask("WAV:MEAS?"));
    };

    set("SOUR:FUNC SQU");
    set("SOUR:FREQ 2000");
    set("SOUR:PULS:DCYC 25");
    set("SOUR:LEV:PROF LOW");
    set("OUTP 1");
    set("SYST:MODE SCOP");

    VirtualSource coupled = meter.source(1);
    coupled.generatorCoupled = true;
    meter.setSource(1, coupled);
    set("WAV:SOUR CHAN1");
    set("WAV:POIN 0");
    set("WAV:STAR 1");
    set("WAV:STOP 4000");
    const QStringList pre = fields(ask("WAV:PRE?"));
    require(pre.size() >= 10, "the coupled channel has a PRE");
    const double yinc = pre.at(7).toDouble();
    const int yorg = pre.at(8).toInt();
    const int yref = pre.at(9).toInt();
    int count = 0;
    const QByteArray payload = readBlock(ask("WAV:DATA?"), count);
    require(count == 4000, "the coupled channel returns a full window");
    double low = 1e9;
    double high = -1e9;
    for (char byte : payload) {
        const double volts = (double(quint8(byte)) - yorg - yref) * yinc;
        low = qMin(low, volts);
        high = qMax(high, volts);
    }
    require(std::abs(low) < 0.05 && std::abs(high - 1.0) < 0.05,
            "the probe sees the 1 Vpp generator square between 0 and 1 V");

    QStringList measured = measure("CHAN1");
    require(measured.size() == meas::Count + 2, "coupled MEAS returns every field");
    require(std::abs(measured.at(meas::Vpp).toDouble() - 1.0) < 0.02,
            "the coupled channel reports the generator's Vpp");
    require(std::abs(measured.at(meas::Freq).toDouble() - 2000.0) < 1.0,
            "the coupled channel reports the generator's frequency");
    require(std::abs(measured.at(meas::Duty).toDouble() - 25.0) < 1.0,
            "the coupled channel reports the generator's duty cycle");
    set("SOUR:FREQ 1000");
    measured = measure("CHAN1");
    require(std::abs(measured.at(meas::Freq).toDouble() - 1000.0) < 1.0,
            "a coupled channel follows generator changes immediately");
    set("SOUR:FREQ 2000");

    set("SYST:MODE DMM");
    set("CONF:VOLT:DC");
    QStringList dmm = fields(ask("SYST:DMM:RES?"));
    require(std::abs(dmm.at(1).toDouble() - 0.25) < 0.01 && dmm.at(2) == QStringLiteral("0"),
            "CH1 V DC follows the coupled generator's mean level");
    set("CONF:VOLT:AC");
    dmm = fields(ask("SYST:DMM:RES?"));
    require(std::abs(dmm.at(1).toDouble() - std::sqrt(0.25 * 0.75)) < 0.01,
            "CH1 V AC follows the coupled generator's RMS value");
    set("FUNC2 FREQ");
    dmm = fields(ask("SYST:DMM:RES?"));
    require(std::abs(dmm.at(3).toDouble() - 2000.0) < 1.0,
            "the DMM frequency follows the coupled generator");

    set("OUTP 0");
    set("CONF:VOLT:DC");
    dmm = fields(ask("SYST:DMM:RES?"));
    require(dmm.at(2) == QStringLiteral("1"),
            "an off generator is not live on a coupled probe");
    measured = measure("CHAN1");
    require(std::abs(measured.at(meas::Vpp).toDouble()) < 1e-9,
            "an off generator produces a flat coupled channel");
    set("OUTP 1");

    VirtualSource manual = meter.source(1);
    manual.generatorCoupled = false;
    manual.waveform = VirtualSource::Sine;
    manual.amplitude = 1.0;
    manual.frequency = 1000.0;
    manual.dc = 0.0;
    meter.setSource(1, manual);
    VirtualSource ch2 = meter.source(2);
    ch2.generatorCoupled = true;
    meter.setSource(2, ch2);
    measured = measure("CHAN1");
    require(std::abs(measured.at(meas::Vpp).toDouble() - 2.0) < 0.02
                && std::abs(measured.at(meas::Freq).toDouble() - 1000.0) < 1.0,
            "CH1 keeps its manual signal when only CH2 is coupled");
    measured = measure("CHAN2");
    require(std::abs(measured.at(meas::Vpp).toDouble() - 1.0) < 0.02
                && std::abs(measured.at(meas::Freq).toDouble() - 2000.0) < 1.0,
            "CH2 follows the generator while CH1 stays manual");

    manual.generatorCoupled = true;
    meter.setSource(1, manual);
    measured = measure("CHAN1");
    require(std::abs(measured.at(meas::Freq).toDouble() - 2000.0) < 1.0,
            "both channels can follow the same generator");
    manual.generatorCoupled = false;
    meter.setSource(1, manual);
    measured = measure("CHAN1");
    require(std::abs(measured.at(meas::Vpp).toDouble() - 2.0) < 0.02
                && std::abs(measured.at(meas::Freq).toDouble() - 1000.0) < 1.0,
            "uncoupling restores the existing manual waveform settings");
    std::puts("PASS: generator coupling follows CH1, CH2 and both, and restores manual settings");
}

void checkVirtualGeneratorDialog()
{
    VirtualDialog dialog;
    VirtualSource ch1;
    ch1.waveform = VirtualSource::Triangle;
    ch1.amplitude = 3.25;
    ch1.frequency = 1234.0;
    ch1.dc = 0.5;
    ch1.generatorCoupled = true;
    VirtualSource ch2;
    ch2.waveform = VirtualSource::Square;
    ch2.amplitude = 0.75;
    ch2.frequency = 4321.0;
    dialog.setSources(ch1, ch2);

    auto *generator1 = dialog.findChild<QCheckBox *>(QStringLiteral("virtualGeneratorCh1"));
    auto *generator2 = dialog.findChild<QCheckBox *>(QStringLiteral("virtualGeneratorCh2"));
    auto *amplitude1 =
        dialog.findChild<QDoubleSpinBox *>(QStringLiteral("virtualCh1Amplitude"));
    auto *amplitude2 =
        dialog.findChild<QDoubleSpinBox *>(QStringLiteral("virtualCh2Amplitude"));
    auto *status1 =
        dialog.findChild<QLabel *>(QStringLiteral("virtualCh1GeneratorStatus"));
    require(generator1 && generator2 && amplitude1 && amplitude2 && status1,
            "the virtual dialog exposes both coupling choices and status labels");
    require(generator1->isChecked() && !generator2->isChecked(),
            "the saved channel coupling is shown per channel");
    require(!amplitude1->isEnabled() && amplitude2->isEnabled(),
            "a coupled channel disables its manual signal settings");
    require(!status1->isHidden(), "a coupled channel shows the generator status");

    VirtualSource changed;
    int changedChannel = 0;
    QObject::connect(&dialog, &VirtualDialog::sourceChanged, &dialog,
                     [&changed, &changedChannel](int channel, const VirtualSource &source) {
                         changed = source;
                         changedChannel = channel;
                     });
    generator1->setChecked(false);
    require(changedChannel == 1 && !changed.generatorCoupled
                && changed.waveform == VirtualSource::Triangle
                && std::abs(changed.amplitude - 3.25) < 1e-9,
            "uncoupling keeps the existing waveform and amplitude");
    require(amplitude1->isEnabled(), "uncoupling enables the manual signal settings again");
    generator1->setChecked(true);
    generator2->setChecked(true);
    require(generator1->isChecked() && generator2->isChecked(),
            "channel 1 and channel 2 can both be coupled");

    dialog.setLinkState(false, true);
    require(!generator1->isEnabled() && !generator2->isEnabled(),
            "hardware disables the virtual generator coupling controls");
    dialog.setLinkState(false, false);
    require(generator1->isEnabled() && generator2->isEnabled(),
            "the coupling controls return when no hardware is connected");
    std::puts("PASS: the virtual settings page owns the generator coupling per channel");
}

void checkHardwarePriority()
{
    MainWindow window(QString(), false, nullptr, false);
    bool virtualRequested = false;
    QObject::connect(&window, &MainWindow::wantOpenVirtual, &window,
                     [&virtualRequested] { virtualRequested = true; });
    QMetaObject::invokeMethod(&window, "onOpened", Qt::DirectConnection,
                              Q_ARG(QString, QStringLiteral("COM_HARDWARE_TEST")));
    window.startVirtualMeter();
    require(!virtualRequested, "hardware blocks the virtual meter before it starts");
    QMetaObject::invokeMethod(&window, "onClosed", Qt::DirectConnection);

    VirtualDialog dialog;
    VirtualSource ch1;
    ch1.generatorCoupled = true;
    dialog.setSources(ch1, VirtualSource{});
    dialog.setLinkState(false, true);
    auto *generator1 = dialog.findChild<QCheckBox *>(QStringLiteral("virtualGeneratorCh1"));
    require(generator1 && !generator1->isEnabled(),
            "a connected hardware meter owns the generator; virtual coupling is unavailable");
    std::puts("PASS: hardware always has priority over the virtual generator coupling");
}

void checkMathAndReference()
{
    MainWindow window(QString(), false, nullptr, false);
    auto *view = window.findChild<WaveView *>();
    require(view, "the math test window has a wave view");
    auto *math = window.findChild<QComboBox *>(QStringLiteral("scopeMathMode"));
    require(math && math->count() == 3, "the scope offers off, CH1 + CH2 and CH1 - CH2");
    auto *ref1 = window.findChild<QPushButton *>(QStringLiteral("referenceCh1Button"));
    auto *ref2 = window.findChild<QPushButton *>(QStringLiteral("referenceCh2Button"));
    auto *clearRef = window.findChild<QPushButton *>(QStringLiteral("clearReferenceButton"));
    require(ref1 && ref2 && clearRef, "the comparison section offers both REF buttons and clear");

    window.startVirtualMeter();
    QElapsedTimer clock;
    clock.start();
    while (!view->hasFrame() && clock.elapsed() < 8000)
        QCoreApplication::processEvents(QEventLoop::AllEvents, 20);
    require(view->hasFrame(), "the virtual meter feeds the math test");

    // The comparison code follows the stable frame when it is active; turn that
    // off so the test can compare against the frame the view reports.
    view->setStabilized(false);
    view->setStableTrigger(false);
    math->setCurrentIndex(0);
    QCoreApplication::processEvents();

    const WaveFrame frame = view->frame();
    require(frame.ch[0].valid && frame.ch[1].valid, "both channels are available for math");
    const auto channelAt = [](const ChannelFrame &channel, double time) {
        const double point = (time - channel.xorig) / channel.xinc;
        const int low = int(point);
        const int high = qMin(low + 1, int(channel.v.size()) - 1);
        const double weight = point - low;
        const auto voltage = [&channel](int index) {
            return channel.isPeak() ? 0.5 * (channel.v[index] + channel.vHi[index])
                                    : double(channel.v[index]);
        };
        return (1.0 - weight) * voltage(low) + weight * voltage(high);
    };
    const double span = qMin(frame.ch[0].xinc * (frame.ch[0].v.size() - 1),
                             frame.ch[1].xinc * (frame.ch[1].v.size() - 1));
    const double time = qMax(frame.ch[0].xorig, frame.ch[1].xorig) + span * 0.33;
    const double ch1 = channelAt(frame.ch[0], time);
    const double ch2 = channelAt(frame.ch[1], time);
    require(!view->mathValue(time), "math starts off");

    math->setCurrentIndex(1);
    QCoreApplication::processEvents();
    const auto sum = view->mathValue(time);
    require(sum && std::abs(*sum - (ch1 + ch2)) < 1e-6, "CH1 + CH2 adds the channels");

    math->setCurrentIndex(2);
    QCoreApplication::processEvents();
    const auto difference = view->mathValue(time);
    require(difference && std::abs(*difference - (ch1 - ch2)) < 1e-6,
            "CH1 - CH2 subtracts the channels");

    require(!clearRef->isEnabled(), "clear REF starts disabled");
    require(!view->referenceValue(time), "no reference is held yet");

    ref1->click();
    QCoreApplication::processEvents();
    require(clearRef->isEnabled(), "REF CH1 enables clear REF");
    const auto reference = view->referenceValue(time);
    require(reference && std::abs(*reference - ch1) < 1e-6,
            "REF CH1 keeps channel 1's samples");

    ref2->click();
    QCoreApplication::processEvents();
    const auto replaced = view->referenceValue(time);
    require(replaced && std::abs(*replaced - ch2) < 1e-6,
            "REF CH2 replaces the reference");

    clearRef->click();
    QCoreApplication::processEvents();
    require(!clearRef->isEnabled(), "clear REF disables itself");
    require(!view->referenceValue(time), "no reference value after clearing");
    std::puts("PASS: the math trace and reference use the simulated channels");
}

void checkMathAutoScale()
{
    MainWindow window(QString(), false, nullptr, false);
    auto *view = window.findChild<WaveView *>();
    auto *math = window.findChild<QComboBox *>(QStringLiteral("scopeMathMode"));
    require(view && math, "the math scale test window has a wave view and a math selector");
    view->setStabilized(false);
    view->setStableTrigger(false);

    // CH1: 6 V DC with a 0.4 V sine at 0.2 V/div. CH2: -1 V DC with a 0.4 V
    // square at 1 V/div. The sum is 5 V DC: on the larger channel scale that
    // is five divisions up, outside the eight-division grid. MATH needs its
    // own scale and center to keep the sum and the difference in view.
    WaveFrame frame;
    frame.running = true;
    frame.settled = true;
    frame.scal = 0.0005;
    frame.pos = 50.0;
    constexpr int kCount = 600;
    constexpr double kSpan = 0.005;
    constexpr double kPi = 3.14159265358979323846;
    for (int c = 0; c < 2; ++c) {
        ChannelFrame &channel = frame.ch[c];
        channel.valid = true;
        channel.count = kCount;
        channel.xorig = -kSpan / 2.0;
        channel.xinc = kSpan / (kCount - 1);
        channel.vdiv = c == 0 ? 0.2 : 1.0;
        channel.offs = 0.0;
        channel.yinc = channel.vdiv / kCodesPerDiv;
        channel.v.resize(kCount);
        for (int i = 0; i < kCount; ++i) {
            const double time = channel.xorig + i * channel.xinc;
            const double phase = 2.0 * kPi * 1000.0 * time;
            const double signal = c == 0 ? std::sin(phase)
                                         : (std::sin(phase) >= 0.0 ? 1.0 : -1.0);
            channel.v[i] = float((c == 0 ? 6.0 : -1.0) + 0.4 * signal);
        }
    }

    const auto requireInside = [&](const char *description) {
        double vdiv = 0.0, offs = 0.0;
        require(view->mathMap(vdiv, offs), description);
        require(vdiv > 0.0, "the math trace has a positive volts-per-division");
        for (int i = 0; i <= 400; ++i) {
            const double time = frame.ch[0].xorig + kSpan * i / 400.0;
            const auto value = view->mathValue(time);
            require(value.has_value(), "the math trace covers the visible window");
            require(std::abs((*value + offs) / vdiv) <= 4.0 + 1e-9,
                    "the math trace stays inside the eight divisions");
        }
    };

    double vdiv = 0.0, offs = 0.0;
    math->setCurrentIndex(0);
    require(!view->mathMap(vdiv, offs), "math off has no vertical mapping");

    view->setFrame(frame);
    math->setCurrentIndex(1);
    requireInside("the sum gets an automatic vertical mapping");

    math->setCurrentIndex(2);
    requireInside("the difference gets an automatic vertical mapping");
    std::puts("PASS: the math trace gets its own scale and center");
}

void checkMeasurementStats()
{
    using namespace measstats;
    Series series;
    require(series.empty() && std::isnan(series.value(Average)),
            "an empty window has no statistics");
    series.add(0.0, 1.0);
    series.add(1.0, 3.0);
    series.add(2.0, 5.0);
    require(series.count() == 3, "every update lands in the window");
    require(std::abs(series.value(Average) - 3.0) < 1e-9, "the average is the mean of the window");
    require(std::abs(series.value(Minimum) - 1.0) < 1e-9, "the minimum is the lowest sample");
    require(std::abs(series.value(Maximum) - 5.0) < 1e-9, "the maximum is the highest sample");
    require(std::abs(series.value(Deviation) - std::sqrt(8.0 / 3.0)) < 1e-9,
            "the deviation is the distance to the average");
    require(text(1.0, meas::Vpp) == QStringLiteral("1.00 V"),
            "a statistic uses the readout's digits and unit");
    require(text(qQNaN(), meas::Vpp) == QStringLiteral("--"),
            "an empty statistic shows a dash");

    // The window holds ten seconds: 0..12 s leaves 2..12.
    series.clear();
    for (int i = 0; i <= 12; ++i)
        series.add(i, i);
    require(series.count() == 11 && std::abs(series.value(Minimum) - 2.0) < 1e-9,
            "samples older than the window are dropped");
    require(series.values().size() == series.count(), "the trend sees the whole window");

    // ...and at most kWindowSamples of them.
    series.clear();
    for (int i = 0; i < 400; ++i)
        series.add(0.0, i);
    require(series.count() == kWindowSamples && std::abs(series.value(Maximum) - 399.0) < 1e-9,
            "a full window keeps the newest samples");
    std::puts("PASS: measurement statistics window");
}

void checkMeasurementLog()
{
    QTemporaryDir dir;
    require(dir.isValid(), "create a temporary directory for the measurement log");
    const QString path = dir.filePath(QStringLiteral("metingen.csv"));

    const QVector<measlog::Column> columns = {{0, meas::Vpp}, {0, meas::Freq}, {1, meas::Duty}};
    require(columns.at(0).header() == QStringLiteral("ch1_vpp_V"),
            "a column names its channel, readout and unit");
    require(columns.at(2).header() == QStringLiteral("ch2_duty_pct"),
            "a percentage gets a readable suffix");

    measlog::Csv log;
    QString error;
    require(log.open(path, columns, &error), "the measurement log opens a csv file");
    require(log.isOpen() && log.rows() == 0, "an open log starts empty");
    log.write(QStringLiteral("2026-12-07T10:00:00.000"), {1.5, 1000.0, 45.25});
    log.write(QStringLiteral("2026-12-07T10:00:00.250"), {qQNaN(), 1001.0, qQNaN()});
    require(log.rows() == 2, "every update adds a row");
    log.close();
    require(!log.isOpen(), "closing the log releases the file");

    QFile file(path);
    require(file.open(QIODevice::ReadOnly | QIODevice::Text), "the log is on disk");
    const QStringList lines = QString::fromUtf8(file.readAll()).split(QLatin1Char('\n'));
    require(lines.value(0) == QStringLiteral("time,ch1_vpp_V,ch1_f_Hz,ch2_duty_pct"),
            "the header names the time and every column");
    require(lines.value(1) == QStringLiteral("2026-12-07T10:00:00.000,1.5,1000,45.25"),
            "a row holds the timestamp and the values");
    require(lines.value(2) == QStringLiteral("2026-12-07T10:00:00.250,,1001,"),
            "a missing value leaves its cell empty");
    file.close();
    require(!log.write("closed", {}) && log.rows() == 2, "a rejected write never counts as a row");
    require(!log.open(dir.path(), columns, &error), "a directory cannot be opened for logging");
    require(log.open(path, columns, &error, "simulation") && log.write("t", {1, 2, 3}),
            "logging restarts after a failed open");
    log.close();
    require(file.open(QIODevice::ReadOnly | QIODevice::Text)
            && file.readAll().endsWith("t,1,2,3,simulation\n"), "logged values identify their source");
    std::puts("PASS: measurement csv log");
}

void checkMeasurementOptions()
{
    QTemporaryDir dir;
    require(dir.isValid(), "create a temporary directory for the bar log");
    const QString path = dir.filePath(QStringLiteral("balk.csv"));

    // Preserve the column order and CH2 duty cycle in an existing user's selection.
    QSettings preferences;
    preferences.setValue(QStringLiteral("measurements/channel1"),
                         QVariantList{int(meas::Freq), int(meas::Vpp), int(meas::Rms)});
    preferences.setValue(QStringLiteral("measurements/channel2"),
                         QVariantList{int(meas::Freq), int(meas::Vpp), int(meas::Duty)});
    MeasBar bar;
    preferences.remove(QStringLiteral("measurements/channel1"));
    preferences.remove(QStringLiteral("measurements/channel2"));
    auto frame = sineCapture(true, 1);
    frame.settled = true;
    frame.ch[0].yorg = 128.0; // centre the sine: zero volts is code 0
    bar.setFrame(frame);

    require((bar.options(0, meas::Vpp) & MeasBar::Log) != 0, "a measurement logs by default");
    auto *stats = bar.findChild<QWidget *>(QStringLiteral("measStats"));
    require(stats && stats->isHidden(), "statistics stay out of sight until they are asked for");

    bar.setOptions(0, meas::Vpp, MeasBar::Stats | MeasBar::Trend | MeasBar::Log);
    require(stats && !stats->isHidden(), "the statistics table appears when enabled");
    auto *mean = bar.findChild<QLabel *>(QStringLiteral("measMean0_1"));
    auto *trend = bar.findChild<QWidget *>(QStringLiteral("measTrend0_1"));
    require(mean && mean->text().endsWith(QStringLiteral("V")),
            "the average carries the readout's unit");
    require(trend && !trend->isHidden(), "the trend line sits next to the statistics");

    QString error;
    require(bar.startLog(path, &error), "the measurement log opens");
    require(bar.logging() && bar.logPath() == path, "the bar reports its log");
    bar.stopLog();
    require(!bar.logging(), "the log stops on request");

    QFile file(path);
    require(file.open(QIODevice::ReadOnly | QIODevice::Text), "the bar log is on disk");
    const QStringList lines = QString::fromUtf8(file.readAll()).split(QLatin1Char('\n'));
    require(lines.value(0) == QStringLiteral("time,ch1_f_Hz,ch1_vpp_V,ch1_rms_V,ch2_f_Hz,ch2_vpp_V,ch2_duty_pct"),
            "the log names every logged measurement");
    const QStringList cells = lines.value(1).split(QLatin1Char(','));
    require(cells.size() == 7, "a row has a cell per logged measurement plus the time");
    require(cells.value(2).toDouble() > 0.2, "the row holds the measured value");
    require(cells.value(4).isEmpty() && cells.value(5).isEmpty(),
            "a channel without data leaves its cells empty");
    std::puts("PASS: measurement statistics, trend and csv log on the bar");
}

void checkMeterThemeWrite()
{
    QTemporaryDir dir;
    require(dir.isValid(), "create a temporary directory for the recovery drive");
    const QString root = QFileInfo(dir.path()).canonicalFilePath();
    QDir drive(root);
    require(drive.mkpath(QStringLiteral("openosc/SETTINGS"))
                && drive.mkpath(QStringLiteral("openosc/UI")),
            "create the recovery folders");

    const auto settingsPath = drive.filePath(QStringLiteral("openosc/SETTINGS/settings.json"));
    const auto themePath = drive.filePath(QStringLiteral("openosc/UI/theme.json"));
    const QByteArray settings = R"({"schema":1,"mode":"SCOPE","display":{"brightness":65,"theme":"builtin","remember_plot":true},"scope":{"timebase_ns":1000000}})";
    const QByteArray oldTheme = R"({"schema":1,"palette_revision":1,"layout":"cards","colors":{"accent":"#38BDF8"}})";
    const QByteArray newTheme = R"({"schema":1,"palette_revision":1,"layout":"cards","colors":{"accent":"#F6A842"}})";
    const auto put = [](const QString &path, const QByteArray &bytes) {
        QFile file(path);
        return file.open(QIODevice::WriteOnly) && file.write(bytes) == bytes.size();
    };
    require(put(settingsPath, settings) && put(themePath, oldTheme),
            "write the files of the instrument");

    QString detail;
    require(meterTheme::write(root, newTheme, &detail) == meterTheme::Result::Saved,
            "the theme is written to the recovery drive");

    QFile themeFile(themePath);
    require(themeFile.open(QIODevice::ReadOnly) && themeFile.readAll() == newTheme,
            "theme.json holds the edited theme");
    themeFile.close();

    QFile settingsFile(settingsPath);
    require(settingsFile.open(QIODevice::ReadOnly), "settings.json is readable");
    const auto patched = QJsonDocument::fromJson(settingsFile.readAll()).object();
    settingsFile.close();
    const auto display = patched.value(QStringLiteral("display")).toObject();
    require(display.value(QStringLiteral("theme")).toString() == QStringLiteral("custom")
                && !display.contains(QStringLiteral("remember_plot")),
            "settings.json switches to the custom theme");
    require(display.value(QStringLiteral("brightness")).toInt() == 65
                && patched.value(QStringLiteral("mode")).toString() == QStringLiteral("SCOPE")
                && patched.value(QStringLiteral("scope")).toObject()
                       .value(QStringLiteral("timebase_ns")).toDouble() == 1000000.0,
            "the other settings stay as they were");

    QFile settingsBackup(settingsPath + QStringLiteral(".bak"));
    require(settingsBackup.open(QIODevice::ReadOnly) && settingsBackup.readAll() == settings,
            "the previous settings.json is kept as a backup");
    settingsBackup.close();
    QFile themeBackup(themePath + QStringLiteral(".bak"));
    require(themeBackup.open(QIODevice::ReadOnly) && themeBackup.readAll() == oldTheme,
            "the previous theme.json is kept as a backup");
    themeBackup.close();

    QFile snapshot(settingsPath + QStringLiteral(".dgscope"));
    require(snapshot.open(QIODevice::ReadOnly), "the original display settings are snapshotted");
    const auto snapshotRoot = QJsonDocument::fromJson(snapshot.readAll()).object();
    snapshot.close();
    const auto snapshotDisplay = snapshotRoot.value(QStringLiteral("display")).toObject();
    require(snapshotRoot.value(QStringLiteral("schema")).toInt() == 1
                && snapshotDisplay.value(QStringLiteral("theme")).toString() == QStringLiteral("builtin")
                && snapshotDisplay.value(QStringLiteral("remember_plot")).toBool(),
            "the snapshot keeps the pre-custom theme and plot preference");

    require(meterTheme::write(root, oldTheme, &detail) == meterTheme::Result::Saved,
            "a second theme can be written");
    require(snapshot.open(QIODevice::ReadOnly)
                && QJsonDocument::fromJson(snapshot.readAll()).object() == snapshotRoot,
            "a later write leaves the original snapshot alone");
    snapshot.close();

    require(meterTheme::restorePrevious(root, &detail) == meterTheme::Result::Saved,
            "the state before the last write can be restored");
    require(themeFile.open(QIODevice::ReadOnly) && themeFile.readAll() == newTheme,
            "restoring the previous state brings back the previous theme.json");
    themeFile.close();
    require(settingsFile.open(QIODevice::ReadOnly), "the restored settings.json is readable");
    const auto restored = QJsonDocument::fromJson(settingsFile.readAll()).object();
    settingsFile.close();
    const auto restoredDisplay = restored.value(QStringLiteral("display")).toObject();
    require(restoredDisplay.value(QStringLiteral("theme")).toString() == QStringLiteral("custom")
                && !restoredDisplay.contains(QStringLiteral("remember_plot")),
            "restoring the previous state brings back the previous settings.json");

    require(meterTheme::restoreBuiltin(root, &detail) == meterTheme::Result::Saved,
            "the built-in theme can be restored");
    require(settingsFile.open(QIODevice::ReadOnly), "the built-in settings are readable");
    const auto builtin = QJsonDocument::fromJson(settingsFile.readAll()).object();
    settingsFile.close();
    const auto builtinDisplay = builtin.value(QStringLiteral("display")).toObject();
    require(builtinDisplay.value(QStringLiteral("theme")).toString() == QStringLiteral("builtin")
                && builtinDisplay.value(QStringLiteral("remember_plot")).toBool(),
            "the built-in theme brings back the snapshotted plot preference");
    require(themeFile.open(QIODevice::ReadOnly) && themeFile.readAll() == newTheme,
            "restoring the built-in theme leaves theme.json in place");
    themeFile.close();

    require(put(settingsPath + QStringLiteral(".bak"), R"({"schema":2,"display":{}})"),
            "damage the settings backup");
    require(meterTheme::restorePrevious(root, &detail) == meterTheme::Result::InvalidBackup,
            "an invalid settings backup is refused");
    require(QFile::remove(settingsPath + QStringLiteral(".bak")), "remove the settings backup");
    require(meterTheme::restorePrevious(root, &detail) == meterTheme::Result::NoBackup,
            "a missing settings backup is reported");

    require(put(settingsPath, R"({"schema":2,"display":{}})"), "damage settings.json");
    require(meterTheme::write(root, oldTheme, &detail) == meterTheme::Result::InvalidSettings,
            "an invalid settings.json is refused");
    require(themeFile.open(QIODevice::ReadOnly) && themeFile.readAll() == newTheme,
            "a refused write leaves theme.json alone");
    themeFile.close();

    require(QFile::remove(settingsPath), "remove settings.json");
    require(meterTheme::write(root, oldTheme, &detail) == meterTheme::Result::MissingSettings,
            "a missing settings.json is refused");
    std::puts("PASS: writing an instrument theme to the recovery drive");
}

} // namespace


void checkWaterfall()
{
    waterfall::History history(3, 4);
    require(history.isEmpty(), "the waterfall starts empty");
    const QVector<double> dark{-100, -100, -100, -100};
    history.push(dark, -100, 0);
    require(history.count() == 1 && history.at(0, 0) == 0,
            "the waterfall maps the floor to black");
    const QVector<double> peak{-100, -100, 0, -100};
    history.push(peak, -100, 0);
    require(history.at(0, 2) == 255 && history.at(0, 0) == 0,
            "the waterfall maps the strongest bin per column");
    history.push(dark, -100, 0);
    history.push(dark, -100, 0);
    require(history.count() == 3 && history.at(2, 2) == 255 && history.at(1, 2) == 0,
            "the waterfall drops the oldest row");
    const auto picture = history.image(QColor(0, 0, 0), QColor(0, 255, 0));
    require(picture.size() == QSize(4, 3), "the waterfall renders its history");
    history.clear();
    require(history.isEmpty(), "the waterfall clears");
    std::puts("PASS: waterfall history rows, wrap and rendering");
}

void checkWaveStatus()
{
    ScpiClient client;
    client.setPipelineDepth(4);
    QEventLoop loop;
    QObject::connect(&client, &ScpiClient::opened, &loop, &QEventLoop::quit);
    client.openVirtual();
    QTimer::singleShot(2000, &loop, &QEventLoop::quit);
    loop.exec();
    auto *meter = client.findChild<VirtualMeter *>();
    require(meter, "virtual waveform endpoint");
    QList<QByteArray> blocks;
    QObject::connect(&client, &ScpiClient::rawResponse, &client,
                     [&](qint64 id, const QString &cmd, const QByteArray &data) {
        require(id == blocks.size() + 1 && cmd == "WAV:FRAM?", "wave status preserves identity");
        blocks.append(data);
    });
    // Inject replies synchronously before the virtual endpoint's queued flush.
    client.submit("WAV:FRAM?", 1, true, true, true);
    client.submit("WAV:FRAM?", 2, true, true, true);
    const QByteArray zeros(8, '\0');
    const QByteArray packet = QByteArray("#18") + zeros + "\n";
    meter->reply(packet);
    require(blocks.isEmpty(), "length alone does not validate a waveform");
    meter->reply("-230,\"Data corrupt\"\n");
    meter->reply("0,\"No error\"\n");
    require(blocks.size() == 1 && blocks.first().isEmpty(), "padded waveform rejected");
    meter->reply(packet);
    meter->reply("0,\"No error\"\n");
    require(blocks.size() == 2 && blocks.last() == zeros, "genuine zero samples preserved");
    client.closePort();
    std::puts("PASS: waveform status and interrupted acquisition");
}

void checkMask()
{
    ChannelFrame reference;
    reference.valid = true;
    reference.xinc = 1e-6;
    reference.xorig = -0.0005;
    for (int i = 0; i < 1000; ++i)
        reference.v.append(float(0.5 * std::sin(2 * 3.14159265358979 * 1000 * i * 1e-6)));
    reference.count = reference.v.size();

    const auto band = mask::build(reference, 200, 0.05);
    require(band.valid(), "the mask band builds from a capture");
    const auto same = mask::compare(reference, band);
    require(same.samples > 900 && same.outside == 0, "a capture fits its own mask");

    ChannelFrame shifted = reference;
    for (float &value : shifted.v)
        value += 0.2f;
    const auto moved = mask::compare(shifted, band);
    require(moved.outside > moved.samples / 4, "a shifted trace leaves the mask");

    const auto wide = mask::build(reference, 200, 0.5);
    require(mask::compare(shifted, wide).outside == 0, "a wider tolerance absorbs the shift");

    ChannelFrame peak = reference;
    peak.v.fill(1.f, 20);
    peak.vHi.fill(1.02f, 20);
    const auto flat = mask::build(peak, 20, 0.05);
    peak.vHi[8] = 1.25f;
    const auto single = mask::compare(peak, flat);
    require(single.outside == 1 && single.ratio() == 0.05 && single.worst > 0.17,
            "a single upper peak counts immediately, once per interval");
    require(mask::compare(peak, mask::build(peak, 20, 0.01)).outside == 0,
            "the reference includes its upper peaks");
    peak.vHi.removeLast();
    require(!mask::compare(peak, flat).valid(), "missing maxima cannot pass");
    ChannelFrame empty;
    require(!mask::build(empty, 200, 0.05).valid(), "an empty capture makes no mask");
    std::puts("PASS: mask band, tolerance and violation count");
}

void checkEye()
{
    ChannelFrame frame;
    frame.valid = true;
    frame.xinc = 1e-6;
    frame.xorig = -0.002;
    const double period = 1e-3;
    for (int i = 0; i < 5000; ++i) {
        const double time = frame.xorig + i * frame.xinc;
        const double phase = std::fmod(time + 0.002, period) / period;
        frame.v.append(phase < 0.5 ? 1.0f : -1.0f);
    }
    frame.count = frame.v.size();

    const double found = eye::estimatePeriod(frame);
    require(std::abs(found - period) < period * 0.02, "the eye finds the bit period");

    eye::Grid grid;
    grid.reset(120, 80, 32);
    require(eye::add(grid, frame, found), "the eye folds a capture");
    require(grid.frames == 1 && std::abs(grid.period - found) < 1e-12, "the eye keeps the period");
    require(grid.top > grid.bottom, "the eye keeps a vertical range");
    int lit = 0;
    for (float cell : grid.cells)
        if (cell > 0)
            ++lit;
    require(lit > 100, "the eye has lit cells");
    float crossings = 0;
    for (float bin : grid.hist)
        crossings += bin;
    require(crossings >= 3, "the eye counts the crossings");
    require(!eye::add(grid, ChannelFrame{}, found), "the eye refuses an empty capture");
    const auto picture = eye::render(grid, QColor(0, 255, 0), QColor(0, 0, 0));
    require(!picture.isNull() && picture.size() == QSize(120, 80), "the eye renders");

    ChannelFrame noise;
    noise.valid = true;
    noise.xinc = 1e-6;
    for (int i = 0; i < 1000; ++i)
        noise.v.append(0.0f);
    require(eye::estimatePeriod(noise) == 0.0, "the eye rejects a signal without edges");
    std::puts("PASS: eye period, folding, jitter and rendering");
}

void checkAudio()
{
    QVector<float> sine;
    const double rate = 480000;
    for (int i = 0; i < 4800; ++i)
        sine.append(float(0.5 * std::sin(2 * 3.14159265358979 * 1000 * i / rate)));
    const auto out = audio::resample(sine, rate, 48000);
    require(out.size() >= 470 && out.size() <= 481, "the resampler keeps the duration");
    double peak = 0.0;
    for (float value : out)
        peak = std::max(peak, std::abs(double(value)));
    require(peak > 0.3 && peak < 0.55, "the resampler keeps the amplitude");

    audio::Ring ring(5);
    const float values[8] = {0, 1, 2, 3, 4, 5, 6, 7};
    ring.append(values, 8);
    require(ring.size() == 5, "the audio ring keeps its capacity");
    float read[5]{};
    ring.read(read, 5);
    require(read[0] == 3 && read[4] == 7, "the audio ring drops the oldest samples");
    float silence[4]{};
    require(ring.read(silence, 4) == 0 && silence[0] == 0, "the audio ring pads with silence");
    std::puts("PASS: audio resampler and ring");
}

void checkSettle()
{
    using logiclevel::State;
    State candidate = State::Unknown;
    int frames = 0;
    auto shown = State::Unknown;
    shown = settle(State::Unknown, State::High, candidate, frames, State::Unknown);
    require(shown == State::High, "the first verdict after enabling is shown at once");
    shown = settle(shown, State::Low, candidate, frames, State::Unknown);
    require(shown == State::High, "one new verdict does not replace the shown state");
    shown = settle(shown, State::Low, candidate, frames, State::Unknown);
    require(shown == State::Low, "two matching verdicts replace the shown state");

    // Alternating verdicts never settle, so a noisy edge cannot flicker.
    for (int i = 0; i < 4; ++i) {
        shown = settle(shown, State::High, candidate, frames, State::Unknown);
        require(shown == State::Low, "an alternating verdict does not replace the shown state");
        shown = settle(shown, State::Low, candidate, frames, State::Unknown);
        require(shown == State::Low, "a repeating verdict keeps the shown state");
    }

    // The same rule settles the ripple status, which is compared by status
    // while the whole result stays on screen.
    ripple::Status rippleCandidate = ripple::Status::Unknown;
    int rippleFrames = 0;
    require(settle(ripple::Status::Valid, ripple::Status::NoRipple, rippleCandidate,
                   rippleFrames, ripple::Status::Unknown) == ripple::Status::Valid,
            "the settle rule is generic over the verdict type");

    std::puts("PASS: steady verdicts settle without flicker");
}

static void checkLinkMark()
{
    require(liveMark::text(true, 120) == QStringLiteral("LIVE"),
            "a new frame says LIVE");
    require(liveMark::text(true, 2400) == QStringLiteral("OLD 2.4 s"),
            "an old frame shows its age");
    require(liveMark::text(false, -1) == QStringLiteral("NO LINK"),
            "a closed link says NO LINK");
    std::puts("PASS: the link mark says live, old or no link");
}

static void checkGeneratorSet()
{
    require(replay::tableSize(1000, 1000, 2, 1024, 6.25e6)==1000 &&
            replay::tableSize(1000, 1000, 20, 255, 200e6)==255 &&
            replay::tableSize(1000, 25000, 2, 1024, 6.25e6)==250 &&
            replay::tableSize(1000, 4000000, 2, 1024, 6.25e6)==0, "replay table and rate limits");
    for (int n : {200,255,1000}) for (float idle : {0.f,1.f}) {
        QVector<float> samples(1000,idle);
        for (int pos : {0,1,2,4,125,501,998,999}) {
            samples[pos]=1-idle;
            const auto codes=replay::encode(samples,n);
            const int bin=((pos+1)*n-1)/1000;
            require(codes.size()==2*n && qFromLittleEndian<quint16>(codes.constData()+2*bin)==(idle?0:4095),
                    "replay preserves isolated pulses of either polarity");
            samples[pos]=idle;
        }
    }
    require(replay::encode({0.f,1.f},20).size()==40 && replay::encode({0.f,NAN},20).isEmpty(),
            "short and invalid replay captures");
    MainWindow window(QString(), false, nullptr, false);
    auto *view = window.findChild<WaveView *>();
    auto *gen = window.findChild<QPushButton *>("generatorButton");
    auto *set = window.findChild<QPushButton *>("generatorSet");
    auto *out = window.findChild<QPushButton *>("generatorOutput");
    auto *shape = window.findChild<QComboBox *>("generatorShape");
    auto *freq = window.findChild<QDoubleSpinBox *>("generatorFrequency");
    auto *unit = window.findChild<QComboBox *>("generatorFrequencyUnit");
    require(view && gen && set && out && shape && freq && unit, "generator SET controls");
    window.startVirtualMeter();
    require(waitUntil([&] { return view->hasFrame() && gen->isEnabled(); }), "scope ready for SET");
    VirtualSource src;
    src.generatorCoupled = true;
    window.wantVirtualSource(1, src);
    window.wantRunStop(false);
    require(waitUntil([&] { return !view->frame().running; }), "hold the previous trace before SET");
    int starts = 0;
    QObject::connect(&window, &MainWindow::wantGeneratorScopeStart, &window, [&] { ++starts; });
    for (int pass = 0; pass < 2; ++pass) {
        gen->click();
        require(waitUntil([&] {
            return set->isEnabled() && out->property("cls").toString() ==
                   (pass ? QStringLiteral("primary") : QString()) && out->text().endsWith(pass ? "AAN" : "UIT");
        }), "generator reads the previous output state");
        shape->setCurrentIndex(shape->findData(pass ? "SIN" : "SQU"));
        unit->setCurrentIndex(0);
        const double hz = pass ? 4000 : 2000;
        freq->setValue(hz);
        set->click();
        require(waitUntil([&] {
            const auto &f = view->frame();
            return starts == pass + 1 && view->hasFrame() && f.running && f.settled && f.ch[0].valid
                   && std::abs(f.scal - 0.4 / hz) < 1e-10;
        }), "SET enables the output, resumes acquisition and scales the new signal");
        const auto &samples = view->frame().ch[0].v;
        const auto limits = std::minmax_element(samples.begin(), samples.end());
        require(!samples.empty() && *limits.second - *limits.first > 0.1, "SET displays live generator data");
        const double mid = (*limits.first + *limits.second) / 2;
        const double band = (*limits.second - *limits.first) / 4;
        const int middle = std::count_if(samples.begin(), samples.end(),
                                         [&](double y) { return std::abs(y - mid) < band; });
        require(pass ? middle > samples.size() / 5 : middle < samples.size() / 10,
                "SET replaces the displayed waveform without manual AUTO");
    }
    gen->click();
    require(waitUntil([&] { return out->isEnabled() && out->isChecked(); }), "SET left the output on");
    gen->click();
    require(waitUntil([&] { return view->hasFrame() && !set->isEnabled(); }) && starts == 2,
            "closing the generator normally does not request another AUTO");
    std::puts("PASS: generator SET enables output, runs and scales fresh square and sine captures");
}

static void checkLinkMarkInStatusBar()
{
    MainWindow window(QString(), false, nullptr, false);
    auto *view = window.findChild<WaveView *>();
    auto *mark = window.findChild<QLabel *>(QStringLiteral("linkMark"));
    require(view && mark, "the status bar carries a link mark");
    require(mark->text().isEmpty(), "the link mark is empty before any frame");

    window.startVirtualMeter();
    QElapsedTimer clock;
    clock.start();
    while (!view->hasFrame() && clock.elapsed() < 8000)
        QCoreApplication::processEvents(QEventLoop::AllEvents, 20);
    require(view->hasFrame(), "the virtual meter feeds the link mark test");
    while (!mark->text().contains(QLatin1String("LIVE")) && clock.elapsed() < 10000) {
        QCoreApplication::processEvents(QEventLoop::AllEvents, 20);
        QThread::msleep(10);
    }
    require(mark->text().contains(QLatin1String("LIVE")),
            "the status bar says LIVE while frames arrive");
    std::puts("PASS: the link mark sits in the status bar");
}

static void checkLissajous()
{
    constexpr double kPi = 3.14159265358979323846;
    const double dt = 1e-6;
    const int n = 4096;
    const double hz = 2500.0;
    QVector<float> a(n);
    QVector<float> b(n);
    for (int i = 0; i < n; ++i) {
        const double t = i * dt;
        a[i] = float(std::sin(2.0 * kPi * hz * t));
        b[i] = float(2.0 * std::sin(2.0 * kPi * hz * t + kPi / 2.0));
    }
    const lissajous::Result result = lissajous::measure(a.constData(), b.constData(), n, dt);
    require(result.ok, "two sines give a phase and a gain");
    require(std::fabs(result.phaseDeg - 90.0) < 2.0,
            "CH2 a quarter period ahead reads +90 degrees");
    require(std::fabs(result.gainDb - 6.02) < 0.2, "twice the amplitude reads +6 dB");
    require(std::fabs(result.freqHz - hz) < hz * 0.01, "the crossings give the frequency");

    QVector<float> flat(n, 0.0f);
    require(!lissajous::measure(flat.constData(), b.constData(), n, dt).ok,
            "a flat channel cannot be compared");
    std::puts("PASS: the X-Y view measures phase and gain");
}

static void checkXyDialog()
{
    XyDialog dialog;
    dialog.setAttribute(Qt::WA_DontShowOnScreen);
    dialog.show();
    QCoreApplication::processEvents(QEventLoop::AllEvents, 50);
    const QImage empty = dialog.grab().toImage();
    require(!empty.isNull(), "the X-Y window paints before data");

    WaveFrame frame;
    const int n = 1024;
    for (int c = 0; c < 2; ++c) {
        ChannelFrame &channel = frame.ch[c];
        channel.valid = true;
        channel.count = n;
        channel.vdiv = 0.5;
        channel.xinc = 1e-6;
        channel.v.resize(n);
        for (int i = 0; i < n; ++i) {
            const double phase = c == 1 ? 3.14159265358979323846 / 2.0 : 0.0;
            channel.v[i] = float(std::sin(2.0 * 3.14159265358979323846 * 2500.0 * i * 1e-6
                                          + phase));
        }
    }
    dialog.setFrame(frame);
    QCoreApplication::processEvents(QEventLoop::AllEvents, 50);
    require(dialog.grab().toImage() != empty, "the X-Y window draws CH1 against CH2");

    dialog.clear();
    QCoreApplication::processEvents(QEventLoop::AllEvents, 50);
    require(dialog.grab().toImage() == empty, "clearing the X-Y window empties the plot");
    MainWindow window(QString(), false, nullptr, false);
    auto *button = window.findChild<QPushButton *>(QStringLiteral("xyButton"));
    auto *bottomRow = window.findChild<QWidget *>(QStringLiteral("bottomRow"));
    require(button && button->isCheckable() && bottomRow && bottomRow->isAncestorOf(button),
            "the X-Y button sits in the measurement row");
    require(!window.findChild<QWidget *>(QStringLiteral("xyDialog")),
            "the X-Y window opens only when asked");
    std::puts("PASS: the X-Y window draws CH1 against CH2");
}

static void checkBenchReport()
{
    BenchReport report;
    report.plot = QImage(640, 400, QImage::Format_RGB32);
    report.plot.fill(QColor(0x0b, 0x11, 0x20));
    report.model = QStringLiteral("ZT703S");
    report.firmware = QStringLiteral("VIRTUAL 1.0");
    report.appVersion = QStringLiteral("1.28");
    report.mode = QStringLiteral("SCOP");
    report.port = QStringLiteral("virtual");
    report.settings << QStringLiteral("Tijd/div: 500 us")
                    << QStringLiteral("CH1: 0.500 V/div, offset 0.000 V, 600 punten");
    report.measurements << QStringLiteral("CH1 Vpp  2.00 V");

    const QString path = QDir(QStandardPaths::writableLocation(QStandardPaths::TempLocation))
                             .filePath(QStringLiteral("dgscope-report-test.pdf"));
    QString error;
    require(writeBenchReport(path, report, &error),
            "the bench report writes a PDF: " + error.toUtf8());
    QFile file(path);
    require(file.open(QIODevice::ReadOnly), "the report file opens");
    const QByteArray body = file.readAll();
    file.close();
    require(body.startsWith("%PDF"), "the report starts with the PDF header");
    require(body.count("/Count 2") == 1, "the report has two pages");
    require(body.size() > 2000, "the report has content");
    QFile::remove(path);
    std::puts("PASS: the bench report is a two-page PDF");
}

// The server has no password: a network bind answers with no header at all.
static void checkOpenServer()
{
    ScreenshotCache shots;
    shots.set(QByteArrayLiteral("VIEW-PNG"), QByteArrayLiteral("WINDOW-PNG"));
    RemoteServer server;
    server.setScreenshots(&shots);
    require(server.listen(QHostAddress(QHostAddress::Any), 0),
            "the server binds to the network");
    require(!server.address().isLoopback(), "a network bind is not loopback");

    QNetworkAccessManager manager;
    QNetworkRequest request(
        QUrl(QStringLiteral("http://127.0.0.1:%1/api/v1/screenshot.png").arg(server.port())));
    QNetworkReply *reply = manager.get(request);
    QEventLoop loop;
    QObject::connect(reply, &QNetworkReply::finished, &loop, &QEventLoop::quit);
    loop.exec();
    require(reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt() == 200,
            "a network bind needs no token");
    reply->deleteLater();
    std::puts("PASS: the server answers on the network without a token");
}

int main(int argc, char **argv)
{
    QApplication app(argc, argv);
    const QTemporaryDir settings;
    require(settings.isValid(), "create isolated application settings");
    app.setQuitOnLastWindowClosed(false);
    app.setOrganizationName(QStringLiteral("DGscopeTests"));
    app.setApplicationName(QStringLiteral("DGscopeRegression"));
    QSettings::setDefaultFormat(QSettings::IniFormat);
    QSettings::setPath(QSettings::IniFormat, QSettings::UserScope, settings.path());
    app.setStyle(QStringLiteral("Fusion"));
    app.setFont(theme::sansFont());
    app.setStyleSheet(theme::stylesheet());

    if (app.arguments().contains(QStringLiteral("--soak"))) {
        bool ok = false;
        int seconds = app.arguments().value(app.arguments().indexOf("--soak") + 1, "1800").toInt(&ok);
        require(ok && seconds >= 0, "nonnegative soak duration in seconds");
        soakSimulator(seconds);
        return 0;
    }
    if (app.arguments().contains(QStringLiteral("--startup"))) {
        // Isolated settings, no physical instrument and no visible test window.
        QElapsedTimer clock;
        clock.start();
        MainWindow window(QStringLiteral("DGscope-absent-test-port"), false, nullptr, true);
        window.setAttribute(Qt::WA_DontShowOnScreen);
        window.show();
        QApplication::processEvents();
        require(!window.grab().isNull(), "first window render");
        std::printf("STARTUP: %lld ms, %lld widgets\n", static_cast<long long>(clock.elapsed()),
                    static_cast<long long>(window.findChildren<QWidget *>().size()));
        return 0;
    }
    if (app.arguments().contains(QStringLiteral("--benchmark"))) {
        benchmarkScopeRendering(100);
        return 0;
    }
    checkPortRecovery();
    checkIdleScope();
    benchmarkScopeRendering(5);
    checkPanelDetails();
    checkStartupSplash();
    checkVersionIdentity();
    checkSharedThemes();
    checkWaterfall();
    checkWaveStatus();
    checkMask();
    checkEye();
    checkAudio();
    checkUpdateVersions();
    checkFirmwareRelease();
    checkDiagnosticReport();
    checkLinkDiagnostics();
    checkConnectionCheckDialog();
    checkConnectionEntry();
    checkConnectionCheckEmptyPort();
    checkConnectionCheckOnline();
    checkCaptureIsolation();
    checkScopeCsv();
    checkAutoscale();
    checkTriggerDropout();
    checkTraceGlow();
    checkRipple();
    checkLogicLevels();
    checkSettle();
    checkOverviewDrag();
    checkMeterSave();
    checkResizableAnalysis();
    checkVirtualMeter();
    checkVirtualMeterModes();
    checkVirtualMeterLink();
    checkRemoteHub();
    checkMcpServer();
    checkPhoneApi();
    checkOpenServer();
    checkLinkMark();
    checkGeneratorSet();
    checkLinkMarkInStatusBar();
    checkLissajous();
    checkXyDialog();
    checkBenchReport();
    checkUsbTools();
    checkLogicAnalyzer();
    checkServerPage();
    checkVirtualGeneratorCoupling();
    checkVirtualGeneratorDialog();
    checkHardwarePriority();
    checkMathAndReference();
    checkMathAutoScale();
    checkSchematicSymbols();
    checkToolset();
    checkComposite();
    checkInteractiveReadouts();
    checkPcDecoder();
    checkScopeControlsGrip();
    checkMeasurementStats();
    checkMeasurementLog();
    checkMeasurementOptions();
    checkMeterThemeWrite();
    checkMeasurementHelp(QStringLiteral("> Ondergrens."), QStringLiteral("? Onzekere waarde."));
    checkFunctionPanels();
    language::EnglishTranslator english;
    require(app.installTranslator(&english), "load the English translations");
    require(english.translate("MainWindow", "Probleem melden") == QStringLiteral("Report a problem"),
            "the English feedback button is translated");
    require(english.translate("FeedbackDialog", "Kopieer rapport") == QStringLiteral("Copy report"),
            "the English feedback actions are translated");
    checkMeasurementHelp(QStringLiteral("> Lower bound."), QStringLiteral("? Uncertain value."));
    checkConnectionCheckEnglish();
    require(english.translate("MeterThemeEditor", "Thema naar de meter geschreven. Werp de schijf veilig uit en start de meter opnieuw.")
                == QStringLiteral("Theme written to the instrument. Safely eject the drive and restart the instrument."),
            "the theme editor reports a written theme in English");
    std::puts("PASS: clipping tooltips in Dutch and English");
    std::puts("PASS: right-hand function heading in Dutch and English");
}
