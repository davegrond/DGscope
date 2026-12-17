#pragma once

class QTabWidget;

#include <QElapsedTimer>
#include <QMainWindow>
#include <QPointer>
#include <QSet>
#include <QStringList>

#include <memory>
#include <optional>

#include "core/audiotracer.h"
#include "core/devicestate.h"
#include "core/logiclevel.h"
#include "core/ripple.h"
#include "core/scopeports.h"
#include "core/screenshotcache.h"
#include "core/virtualmeter.h"

class QFutureWatcherBase;
class VideoPanel;
class QComboBox;
class QNetworkAccessManager;
class RecordDepthBox;
class QBoxLayout;
class QPushButton;
class QPlainTextEdit;
class QLineEdit;
class QLabel;
class QThread;
class QTimer;
class QStackedWidget;
class ScopePanelSplitter;
class ScpiClient;
class FramePump;
class WaveView;
class ControlDock;
class HorizBar;
struct DeviceCaps;
struct WaveFrame;
class ConnectionCheckDialog;
class VirtualDialog;
class InstrumentLed;
class McpServer;
class RemoteApi;
class RemoteHub;
class RemoteServer;
class ServerDialog;
class InstrumentDialog;
namespace linkdiagnostics { class Session; }

// Main window: link toolbar (port picker, connect, status chip, IDN),
// central waveform view (frame pump + plot), and a bottom SCPI console
// dock that echoes client traffic and sends manual commands.
class MainWindow : public QMainWindow {
    Q_OBJECT
public:
    explicit MainWindow(const QString &autoPort = QString(),
                        bool verbose = false,
                        QWidget *parent = nullptr,
                        bool connectOnStartup = true);
    ~MainWindow() override;

public slots:
    // No hardware: the internal meter answers the real client and pump.
    void startVirtualMeter();

public:
    // The MCP button's right-click menu opens the server panel.
    void showServerDialog();

signals:
    void wantVideoRecord(bool on);
    void closeAccepted();
    void languageChangeRequested(bool english, const QString &reconnectPort);
    void continuityChanged(bool closed);
    void wantOpen(const QString &port);
    void wantClose();
    void wantLeave(const QString &cmd); // ScpiClient::leaveThenClose
    void wantModeSwitch(const QString &cmd); // ScpiClient::commandThenClose
    void wantCommand(const QString &cmd, qint64 cookie);
    void wantQuery(const QString &cmd, qint64 cookie);
    void wantRunStop(bool run);
    void wantArm();
    void wantRequest(int tag, const QString &cmd, bool raw); // FramePump::request
    void wantLatestRequest(int tag, const QString &cmd, bool raw, const QString &key); // ... requestLatest
    void wantFirmwareQuery(int tag, const QString &cmd);
    void wantFirmwareWrite(const QString &cmd, const QByteArray &data);
    void wantSet(const QString &cmd);                       // FramePump::sendCommand
    void wantPumpStart(); // 5: the scope pump runs only in SCOP mode
    void wantPumpStop();  // the meter left SCOP mode on the same link
    void wantOpenVirtual(); // ScpiClient::openVirtual
    void wantVirtualSource(int channel, const VirtualSource &source);
    void wantChannelSet(int ch, int field, double value); // FramePump::setChannelValue

protected:
    void closeEvent(QCloseEvent *event) override; // QSettings
    void showEvent(QShowEvent *event) override;
    void changeEvent(QEvent *event) override;
    void paintEvent(QPaintEvent *event) override;
    bool eventFilter(QObject *watched, QEvent *event) override;
#ifdef Q_OS_WIN
#if QT_VERSION >= QT_VERSION_CHECK(6, 0, 0)
    bool nativeEvent(const QByteArray &eventType, void *message, qintptr *result) override;
#else
    bool nativeEvent(const QByteArray &eventType, void *message, long *result) override;
#endif
#endif

private slots:
    void onPumpReply(int tag, const QString &text, const QByteArray &raw);
    void onAcqStatus(const QString &stat); // TRIG:STAT? -> chip + Run button
    void refreshPorts();
    void toggleConnect();
    void onOpened(const QString &port);
    void onClosed();
    void onFailed(const QString &what);
    void onTraffic(const QString &line);
    void onResponse(qint64 cookie, const QString &cmd, const QString &answer);
    void onScpiError(const QString &err);
    void sendManual();
    void onCaps(const DeviceCaps &caps); // SYST:CAP?: Analysis dock
    void showVirtualDialog();

private:
    void checkForUpdates();
    void showUpdateChip(const QString &version, const QString &url);
    void checkFirmwareUpdates();
    void showFirmwareUpdateChip(const QString &model, const QString &version);
    QNetworkAccessManager *m_updateNetwork = nullptr;
    QPushButton *m_updateChip = nullptr;
    QNetworkAccessManager *m_firmwareUpdateNetwork = nullptr;
    QPushButton *m_firmwareUpdateChip = nullptr;
    QString m_firmwareUpdateModel;
    QString m_firmwareUpdateVersion;
    bool m_firmwareUpdateFetching = false;
    bool hasRoundedCase() const;
    void updateCaseMargins();
    void lockMinimumWindowSize();
    bool m_windowSizeLocked = false;
    bool m_adjustRestoredHeight = false;
    void toggleFullScreen();
    void setChipState(const QString &cls, const QString &text);
    void setLinkChip(const QString &ledColor, const QString &text);

    QComboBox *m_ports = nullptr;
    QPushButton *m_connect = nullptr;
    QPushButton *m_run = nullptr;    // Run / Stopped toggle (RUN / STOP)
    QPushButton *m_arm = nullptr;    // SING
    QPushButton *m_center = nullptr; // TIM:OFFS 0
    bool m_acqRunning = true;        // last TRIG:STAT? != STOP
    // Force, Autoscale, Screenshot, Remote, auto reconnect.
    QPushButton *m_force = nullptr;
    QPushButton *m_autoscale = nullptr;
    class QAction *m_shotAct = nullptr;
    class QAction *m_remoteAct = nullptr;
    class QAction *m_saveViewAct = nullptr;
    class QAction *m_saveRecordAct = nullptr;
    class QAction *m_copyWaveAct = nullptr;
    class QAction *m_reportAct = nullptr;
    class QAction *m_deviceAct = nullptr;
    class QAction *m_autoReAct = nullptr;
    class QAction *m_parAct = nullptr; // SYST:PAR ON: mode changes keep the link (OpenOSC 0.22.10+)
    bool m_parallel = false;  // SYST:PAR? answered 1 on this link
    bool m_parTried = false;  // SYST:PAR ON sent on this link
    bool m_parOurs = false;   // ours (kept over auto-reconnects): only then does Disconnect turn it off
    int m_parZeros = 0;       // 0 replies since our ON (the first may predate it)
    int m_parTick = 0;        // poll ticks: SYST:PAR? re-read every 5th while following
    bool m_parKnown = false;  // SYST:PAR? answered (0, 1 or not served) on this link
    int m_parAsks = 0;        // SYST:PAR? sent on this link (retried by the 2 s poll)
    bool leaveParallel();     // SYST:PAR OFF then close, if this app may have turned it on
    std::optional<bool> m_languageSwitch;
    QString m_languagePort;
    bool m_quitting = false;  // window close waits for leaveParallel's close
    bool m_leaving = false;   // SYST:PAR OFF queued, port not closed yet
    bool m_forceQuit = false; // quit's 4 s fallback ran out
    void updateInstrumentButtons();
    void requestMeterMode(const QString &mode);
    void showInstrumentPanel();
    QString m_modeWant;       // requested mode, including across a USB reconnect
    QElapsedTimer m_modeWantClock;
    QElapsedTimer m_frameClock; // since the last scope frame, for the link mark
    class QTimer *m_liveTimer = nullptr; // 500 ms: feed the link mark
    QTimer *m_reTimer = nullptr;
    QTimer *m_probeTimer = nullptr; // first contact: drop a port that stays silent
    bool m_userClose = false;  // Disconnect pressed: no auto reconnect
    QString m_lastPort;        // port of the last good link
    QString m_portWant;        // port picked while online: opened after the old link closes
    QString m_goodPort;        // requested startup port or last port that answered
    QSet<QString> m_deadPorts; // opened, but the meter never answered on them
    bool m_linkAnswered = false; // the meter answered a query on this link
    QString m_openPort;          // port handed to the client for opening
    scopeports::List m_portList;
    QString m_goodSerial;
    QFutureWatcherBase *m_portScan = nullptr;
    void scanPorts(bool startup, const QString &requested = {});
    void applyPorts(const scopeports::List &ports);
    bool shouldRetry() const;
    void saveScreenshot(const QByteArray &bmp);
    // CSV save of the shown frame (whole = false) or the whole record.
    void saveCsv(bool whole);
    // Copy the plot, with grid and markers, to the clipboard as a PNG image.
    void copyWaveform();
    void saveBenchReport();
    // Device information in the scope settings panel.
    void showDeviceInfo();
    void showPopover(InstrumentDialog *popover, QWidget *anchor);
    InstrumentDialog *m_savePopover = nullptr;
    InstrumentDialog *m_systemPopover = nullptr;
    InstrumentDialog *m_viewPopover = nullptr;
    InstrumentDialog *m_mathPopover = nullptr;
    InstrumentDialog *m_infoPopover = nullptr;
    void refreshDeviceInfo();
    void showFeedback();
    void showConnectionCheck();
    void startConnectionCheck();
    // Server page: MCP on loopback and the phone page/API on the network.
    void startServer(bool lan, quint16 port);
    void stopServer();
    void updateServerDialog();
    void refreshServerScreenshot();
    QString serverPageUrl() const;
    void sendConnectionQueries();
    void updateConnectionCheck();
    void stopConnectionCheck();
    QWidget *m_info = nullptr;
    QList<QLineEdit *> m_infoVals;
    // 5/6: meter mode (SYST:MODE?) picks the page: scope, DMM or generator.
    void setMeterMode(const QString &mode, bool refresh = false);
    // Show only the settings page that belongs to the meter's mode.
    void updateMeterSettingsTabs();
    QLabel *m_scopeNotice = nullptr;
    ScopePanelSplitter *m_scopeSplitter = nullptr;
    QWidget *m_lowerPane = nullptr;
    VideoPanel *m_video = nullptr;
    QStackedWidget *m_scopeStack = nullptr;
    QWidget *m_toolset = nullptr;
    QWidget *m_beforeToolset = nullptr;
    QWidget *m_generatorScreen = nullptr;
    QWidget *m_multimeterScreen = nullptr;
    QWidget *m_meterSettingsScreen = nullptr;
    QWidget *m_meterThemeScreen = nullptr;
    class ScopeSettingsPanel *m_meterControls = nullptr;
    class ScopeSettingsPanel *m_meterDmmControls = nullptr;
    class DeviceSettingsPanel *m_meterDeviceControls = nullptr;
    class FirmwareDialog *m_firmwareDialog = nullptr;
    QString m_firmwareModel, m_firmwareVersion;
    class MeterFilesPanel *m_meterFiles = nullptr;
    class QTabBar *m_meterTabs = nullptr;
    QPushButton *m_meterSettingsButton = nullptr;
    QPushButton *m_meterThemeButton = nullptr;
    QLabel *m_meterSettingsNotice = nullptr;
    bool m_meterSettingsOpen = false;
    bool m_meterThemeOpen = false;
    bool m_meterMenus = false;
    bool m_meterPaths = false;
    QPushButton *m_generatorClose = nullptr;
    QPushButton *m_multimeterClose = nullptr;
    class DmmPanel *m_dmm = nullptr;
    class GenPanel *m_gen = nullptr;
    class AnalysisPanel *m_analysis = nullptr;
    bool m_closeAfterSweep = false;
    bool m_disconnectAfterSweep = false;
    class QAction *m_spectrumAct = nullptr;
    class QAction *m_bodeAct = nullptr;
    class QAction *m_eyeAct = nullptr;
    class DecoderPanel *m_decoder = nullptr;
    class PcDecoderPanel *m_pcDecoder = nullptr;
    QTabWidget *m_decoderTabs = nullptr;
    class QAction *m_decoderAct = nullptr;
    QString m_capsShown;          // model + firmware announced this link
    void updateLowerPanels();
    QPushButton *m_generatorButton = nullptr;
    QPushButton *m_multimeterButton = nullptr;
    QString m_meterMode;  // "SCOP" / "DMM" / "GEN", empty = not known yet
    QTimer *m_modeTimer = nullptr; // 2.5 s SYST:MODE? fallback
    QTimer *m_capTimer = nullptr;  // SYST:CAP? retry until it answers
    QTimer *m_modePoll = nullptr;  // SYST:MODE? every 2 s: a change on the meter keeps the link
    int m_capTries = 0;
    bool m_modeSwitching = false;  // non-parallel SYST:MODE sent, link not yet closed
    bool m_controlsCollapsed = false;
    bool m_clean = false;          // Clean view active
    QByteArray m_normalState;      // dock layout saved before Clean/DMM/GEN hide
    class QDockWidget *m_leftDock = nullptr;
    QLabel *m_chip = nullptr;
    QLabel *m_link = nullptr;
    // Status bar: trigger state, acquisition, core clock.
    QLabel *m_statLed = nullptr;
    QLabel *m_statTrig = nullptr;
    QLabel *m_statAcq = nullptr;
    QLabel *m_statCore = nullptr;
    QLabel *m_statLink = nullptr; // LIVE / OLD / NO LINK, after the clock
    void setStatusTele(double srat, int mdep, double coreHz, int known);
    QPlainTextEdit *m_console = nullptr;
    QLineEdit *m_input = nullptr;
    WaveView *m_view = nullptr;
    QPushButton *m_logicLevels = nullptr;
    logiclevel::State m_logicShown[2] = {logiclevel::State::Unknown, logiclevel::State::Unknown};
    logiclevel::State m_logicCandidate[2] = {logiclevel::State::Unknown, logiclevel::State::Unknown};
    int m_logicFrames[2] = {0, 0};
    void updateLogicLevels(const WaveFrame &frame);
    void clearLogicLevels();
    QPushButton *m_ripple = nullptr;
    QPushButton *m_decoderButton = nullptr;
    QPushButton *m_xyButton = nullptr;
    QPushButton *m_eyeButton = nullptr;
    QPushButton *m_bodeButton = nullptr;
    class XyDialog *m_xy = nullptr;
    ripple::Result m_rippleShown[2];
    ripple::Status m_rippleCandidate[2] = {ripple::Status::Unknown, ripple::Status::Unknown};
    int m_rippleFrames[2] = {0, 0};
    QElapsedTimer m_rippleClock;
    void updateRipple(const WaveFrame &frame);
    void clearRipple();
    QLabel *m_screenSource = nullptr;
    QLabel *m_screenRun = nullptr;
    ControlDock *m_controls = nullptr;
    HorizBar *m_horiz = nullptr;
    class MeasBar *m_meas = nullptr;
    ScpiClient *m_client = nullptr;
    FramePump *m_pump = nullptr;
    // Shared remote layer. The hub lives with the pump; MCP and the phone API
    // live in that thread too and reach the meter through it.
    RemoteHub *m_hub = nullptr;
    McpServer *m_mcp = nullptr;
    RemoteApi *m_api = nullptr;
    RemoteServer *m_server = nullptr;
    ServerDialog *m_serverDialog = nullptr;
    QTimer *m_serverShot = nullptr;
    QTimer *m_serverUi = nullptr;
    ScreenshotCache m_shots;
    QStringList m_serverClients;
    audio::Output m_audio;
    QThread *m_thread = nullptr;
    void loadVirtualSources();
    void applyVirtualSource(int channel, const VirtualSource &source);
    VirtualDialog *m_virtualDialog = nullptr;
    QPushButton *m_simulatorKey = nullptr;
    class LogicAnalyzer *m_logicAnalyzer = nullptr;
    QPushButton *m_virtualButton = nullptr;
    InstrumentLed *m_virtualLed = nullptr;
    // MCP server on/off in the toolbar: the same switch as the Server page.
    QPushButton *m_connectionButton = nullptr;
    QPushButton *m_serverToggle = nullptr;
    InstrumentLed *m_serverLed = nullptr;
    void updateServerToggle();
    VirtualSource m_virtualSource[2];
    DeviceState m_lastState;
    bool m_virtual = false;        // the link is the internal meter
    bool m_virtualPending = false; // open requested, reply not in yet
    bool m_verbose = false;
    bool m_online = false;
    QString m_port;
    qint64 m_cookie = 0;
    QPointer<ConnectionCheckDialog> m_connectionDialog;
    std::unique_ptr<linkdiagnostics::Session> m_connectionSession;
    QTimer *m_connectionFrameTimer = nullptr;
    QTimer *m_connectionQueryTimer = nullptr;
    bool m_connectionOpening = false;
};
