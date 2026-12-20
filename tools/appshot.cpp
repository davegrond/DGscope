#include "ui/pcdecoderpanel.h"
#include "ui/icbrowser.h"
#include "tests/uartcapture.h"
#include <QTableView>
#include <QTabWidget>
#include <QTabBar>
// Renders the complete DGscope main window with a simulated meter state to a
// PNG, so the screenshots on the GitHub front page (and in the release notes)
// show the whole app instead of only a strip of the control dock:
//
//   make screenshots
//   build/win/appshot.exe --out docs/beta/oscilloscope.png --lang en
//
// It runs the real MainWindow, ControlDock, WaveView and MeasBar offscreen and
// feeds them the same kind of frames the pump would deliver. Nothing appears
// on the desktop; the app sources stay untouched.

#include <QApplication>
#include <QComboBox>
#include <QLineEdit>
#include <QDial>
#include <QCommandLineOption>
#include <QCommandLineParser>
#include <QDir>
#include <QEventLoop>
#include <QFileInfo>
#include <QLabel>
#include <QPushButton>
#include <QDialog>
#include "ui/usbtools.h"
#include <QPainter>
#include <QSettings>
#include <QSignalBlocker>
#include <QStatusBar>
#include <QTemporaryDir>
#include <QTimer>
#include <QtPlugin>

#include <cmath>
#include <cstdio>

#include "core/framepump.h"
#include "ui/controldock.h"
#include "ui/language.h"
#include "ui/mainwindow.h"
#include "ui/startupsplash.h"
#include "ui/measbar.h"
#include "ui/scopedial.h"
#include "ui/theme.h"
#include "ui/waveview.h"
#include "ui/analysispanel.h"

#if defined(_WIN32)
Q_IMPORT_PLUGIN(QWindowsIntegrationPlugin)
#endif

namespace {

constexpr double kPi = 3.14159265358979323846;

// "none", "1", "2" or "1,2" (CH1/CH2 work too); everything else is ignored.
QStringList channelsToSwitchOff(const QString &argument)
{
    QStringList off;
    for (const QString &part : argument.split(QLatin1Char(','), Qt::SkipEmptyParts)) {
        QString name = part.trimmed().toUpper();
        if (name == QLatin1String("NONE"))
            return {};
        if (name.startsWith(QLatin1String("CH")))
            name = name.mid(2);
        if (name == QLatin1String("1") || name == QLatin1String("2"))
            off.append(name);
    }
    return off;
}

// The settings the dock would have read back from the meter. The defaults
// match makeFrame(); the logic and ripple shots pass their own scale and
// offset so the dock agrees with the frame it shows.
DeviceState simulatedState(const QStringList &off, double scal = 0.1, double offs = 0.0,
                           bool ac = false)
{
    DeviceState state;
    const int known = (1 << DeviceState::Disp) | (1 << DeviceState::Scal) | (1 << DeviceState::Offs)
                    | (1 << DeviceState::Coup) | (1 << DeviceState::Prob);
    for (int c = 0; c < 2; ++c) {
        state.ch[c].disp = !off.contains(QString::number(c + 1));
        state.ch[c].scal = scal;
        state.ch[c].offs = offs;
        state.ch[c].prob = 1.0;
        state.ch[c].ac = ac;
        state.ch[c].known = known;
    }
    state.trig.source = 1;
    state.trig.level = 0.0;
    state.trig.rising = true;
    state.trig.sweep = 0;
    state.trig.known = (1 << DeviceState::TSour) | (1 << DeviceState::TSlop) | (1 << DeviceState::TLev)
                     | (1 << DeviceState::TSwe) | (1 << DeviceState::TNrej);
    return state;
}

// Rebuild the ADC origin the pump derives from the device's PRE reply, so the
// measurement bar decodes a simulated frame exactly as it decodes a real one.
void setVerticalOrigin(ChannelFrame &channel)
{
    channel.yorg = channel.yinc > 0.0 ? channel.offs / channel.yinc : 0.0;
    channel.yref = 128.0;
}

// One SNAP lease: a 1 kHz sine on CH1 and a 1 kHz square on CH2, 100 mV/div.
WaveFrame makeFrame(double span, int count, qint64 stampMs, int seq, bool spectrum = false)
{
    WaveFrame frame;
    frame.stampMs = stampMs;
    frame.seq = seq;
    frame.running = true;
    frame.settled = true;
    frame.scal = span / 10.0;
    frame.pos = 50.0;
    frame.recT0 = -0.010;
    frame.recT1 = 0.010;
    frame.recN = 65536;
    frame.baseInt = (frame.recT1 - frame.recT0) / frame.recN;
    for (int c = 0; c < 2; ++c) {
        ChannelFrame &channel = frame.ch[c];
        channel.valid = true;
        channel.count = count;
        channel.xorig = -span / 2.0;
        channel.xinc = span / qMax(1, spectrum ? count : count - 1);
        channel.vdiv = spectrum ? 0.5 : 0.1;
        channel.offs = 0.0;
        channel.yinc = channel.vdiv / (spectrum ? 32.0 : 80.0 / 3.0);
        setVerticalOrigin(channel);
        channel.v.resize(count);
        for (int i = 0; i < count; ++i) {
            const double t = channel.xorig + i * channel.xinc;
            const double phase = 2.0 * kPi * 1000.0 * t;
            if (spectrum) {
                channel.v[i] = c == 0 ? (std::sin(phase + 1e-9) >= 0.0 ? 1.f : -1.f)
                                      : float(0.5 * std::sin(phase / 2));
                continue;
            }
            channel.v[i] = c == 0 ? float(0.125 * std::sin(phase))
                                  : float(std::sin(phase) >= 0.0 ? 0.06 : -0.06);
        }
    }
    return frame;
}

void waitMs(int ms)
{
    QEventLoop loop;
    QTimer::singleShot(ms, &loop, &QEventLoop::quit);
    loop.exec();
}

} // namespace

int main(int argc, char **argv)
{
    // Logical pixels, like the existing 1600x1050 screenshots on the front page.
    qputenv("QT_ENABLE_HIGHDPI_SCALING", "0");
    qputenv("QT_SCALE_FACTOR", "1");

    QApplication app(argc, argv);
    QCoreApplication::setApplicationName(QStringLiteral("appshot"));
    const QTemporaryDir settings;
    QSettings::setDefaultFormat(QSettings::IniFormat);
    QSettings::setPath(QSettings::IniFormat, QSettings::UserScope, settings.path());
    app.setOrganizationName(QStringLiteral("DGscopeShot"));
    app.setApplicationName(QStringLiteral("DGscopeShot"));

    QCommandLineParser parser;
    parser.setApplicationDescription(QStringLiteral("Render the complete DGscope window with a simulated meter state."));
    parser.addHelpOption();
    const QCommandLineOption out({QStringLiteral("o"), QStringLiteral("out")},
                                 QStringLiteral("PNG to write (missing directories are created)."),
                                 QStringLiteral("file"), QStringLiteral("docs/beta/oscilloscope.png"));
    const QCommandLineOption virtualOption({QStringLiteral("virtual")},
        QStringLiteral("Run the internal virtual meter instead of injected frames."));
    const QCommandLineOption off({QStringLiteral("f"), QStringLiteral("off")},
                                 QStringLiteral("Channels to switch off: 1, 2, 1,2 or none."),
                                 QStringLiteral("channels"), QStringLiteral("none"));
    const QCommandLineOption themeOption({QStringLiteral("t"), QStringLiteral("theme")},
                                         QStringLiteral("Theme ID from dgscope-palettes.json."),
                                         QStringLiteral("name"), QStringLiteral("standard"));
    const QCommandLineOption languageOption({QStringLiteral("l"), QStringLiteral("lang")},
                                            QStringLiteral("Interface language: en or nl."),
                                            QStringLiteral("code"), QStringLiteral("en"));
    const QCommandLineOption widthOption({QStringLiteral("w"), QStringLiteral("width")},
                                         QStringLiteral("Window width in pixels."),
                                         QStringLiteral("px"), QStringLiteral("1600"));
    const QCommandLineOption heightOption({QStringLiteral("H"), QStringLiteral("height")},
                                          QStringLiteral("Window height in pixels."),
                                          QStringLiteral("px"), QStringLiteral("1050"));
    const QCommandLineOption lineOption(QStringLiteral("video-line"));
    const QCommandLineOption labOption(QStringLiteral("monitors"));
    const QCommandLineOption splashOption(QStringLiteral("splash"));
    const QCommandLineOption logoOption(QStringLiteral("splash-logo"));
    const QCommandLineOption pointOption("points", "Show reference measurements in the board plan");
    const QCommandLineOption boardOption("board", "Select an IC family and display the test plan", "family");
    const QCommandLineOption chipOption("chip", "Select an IC for the diagram", "part");
    const QCommandLineOption gateOption(QStringLiteral("gates"));
    const QCommandLineOption databaseOption(QStringLiteral("database"));
    const QCommandLineOption usbOption(QStringLiteral("usb-connect"));
    const QCommandLineOption analyzerOption(QStringLiteral("logic-analyzer"));
    const QCommandLineOption terminalOption(QStringLiteral("terminal"));
    const QCommandLineOption tilesOption(QStringLiteral("tiles"));
    const QCommandLineOption decoderOption(QStringLiteral("decoder"));
    const QCommandLineOption toolsetOption(QStringLiteral("toolset"), QStringLiteral("Tool index"), QStringLiteral("index"));
    const QCommandLineOption videoOption(QStringLiteral("video"));
    const QCommandLineOption ntscOption(QStringLiteral("ntsc"));
    const QCommandLineOption spectrumOption({QStringLiteral("spectrum")},
        QStringLiteral("Show a 1 kHz square and 500 Hz sine with the spectrum panel."));
    const QCommandLineOption cardsOption({QStringLiteral("cards")},
        QStringLiteral("Capture just the time base and trigger cards."));
    const QCommandLineOption triggerOption({QStringLiteral("trigger-settings")},
        QStringLiteral("Show the advanced trigger controls."));
    const QCommandLineOption logicOption({QStringLiteral("logic")},
        QStringLiteral("Show the logic-level badges: a 3.3 V square on CH1 and a 1.8 V square on CH2, at different frequencies."));
    const QCommandLineOption rippleOption({QStringLiteral("ripple")},
        QStringLiteral("Show the ripple overlay: a 100 mV ripple on a 5 V rail with its Vpp badge."));
    parser.addOptions({out, off, themeOption, languageOption, widthOption, heightOption, virtualOption,
                       logicOption, rippleOption, triggerOption, cardsOption, spectrumOption, videoOption, ntscOption, labOption, lineOption, toolsetOption, decoderOption, terminalOption, pointOption, boardOption, chipOption, gateOption, databaseOption, usbOption, analyzerOption, splashOption, logoOption, tilesOption});
    parser.process(app);

    language::EnglishTranslator english;
    const bool wantEnglish = parser.value(languageOption).toLower() != QLatin1String("nl");
    const QString file = parser.value(out);
    QDir().mkpath(QFileInfo(file).absolutePath());
    if (parser.isSet(splashOption) || parser.isSet(logoOption)) {
        const auto pixmap = parser.isSet(logoOption) ? StartupSplash::logo(4)
                                                    : StartupSplash::artwork(wantEnglish, 2);
        return pixmap.save(file, "PNG") ? 0 : 2;
    }
    if (wantEnglish)
        app.installTranslator(&english);

    app.setStyle(QStringLiteral("Fusion"));
    theme::apply(theme::fromId(parser.value(themeOption).toLower(), theme::Mode::Standard));
    app.setFont(theme::sansFont());
    app.setStyleSheet(theme::stylesheet());

    const bool spectrum = parser.isSet(spectrumOption);
    if (spectrum)
        QSettings().setValue(QStringLiteral("analysis/waterfall"), false);
    const bool virtualMode = parser.isSet(virtualOption);
    if (virtualMode && parser.isSet(videoOption)) {
        const bool ntsc = parser.isSet(ntscOption);
        QSettings().setValue(ntsc ? "virtual/ch2/waveform" : "virtual/ch1/waveform",
                             int(ntsc ? VirtualSource::VideoNtsc : VirtualSource::VideoPal));
    }
    MainWindow window(QString(), false, nullptr, false);
    // No meter is attached: keep the UI's outgoing requests out of the client
    // thread so the simulated online state cannot flip back to offline. The
    // virtual meter needs that wiring, so it is left intact.
    if (!virtualMode)
        QObject::disconnect(&window, nullptr, nullptr, nullptr);
    window.setAttribute(Qt::WA_DontShowOnScreen, true);
    window.resize(parser.value(widthOption).toInt(), parser.value(heightOption).toInt());
    window.show();
    QCoreApplication::processEvents();
    window.resize(parser.value(widthOption).toInt(), parser.value(heightOption).toInt());
    QCoreApplication::processEvents();

    if (virtualMode) {
        QMetaObject::invokeMethod(&window, "startVirtualMeter");
        waitMs(1200);
    } else {
        QMetaObject::invokeMethod(&window, "onOpened", Q_ARG(QString, QStringLiteral("COM6")));
        QMetaObject::invokeMethod(&window, "onPumpReply", Q_ARG(int, 3),
                                  Q_ARG(QString, QStringLiteral("SCOP")), Q_ARG(QByteArray, QByteArray()));
        QCoreApplication::processEvents();
    }

    // The live virtual meter fills the widgets itself; only the injected
    // frames below need the manual simulated state.
    if (!virtualMode) {
    const QStringList offChannels = channelsToSwitchOff(parser.value(off));
    auto *view = window.findChild<WaveView *>();
    auto *bar = window.findChild<MeasBar *>();
    auto *dock = window.findChild<ControlDock *>();
    auto *horiz = window.findChild<HorizBar *>();
    if (!view || !bar || !dock || !horiz) {
        std::fprintf(stderr, "appshot: the main window is missing a scope widget\n");
        return 2;
    }

    WaveFrame shown = makeFrame(spectrum ? 0.002 : 0.005, 4000, 1000, 41, spectrum);
    WaveFrame record = makeFrame(0.020, 20000, 1000, 41, spectrum);
    record.full = true;
    if (parser.isSet(decoderOption))
        shown = record = uartCapture();
    for (int c = 0; c < 2; ++c) {
        if (offChannels.contains(QString::number(c + 1))) {
            record.ch[c].valid = false;
            shown.ch[c].valid = false;
        }
    }
    view->setRecord(record);
    view->setFrame(shown);
    view->setTrigger(1, 0.0, true);
    double dockScal = shown.ch[0].vdiv, dockOffs = 0.0;

    if (parser.isSet(logicOption)) {
        // Different periods so the per-pulse labels of the two channels do not
        // line up and hide each other in the documentation screenshot.
        for (int i = 0; i < shown.ch[0].v.size(); ++i) {
            shown.ch[0].v[i] = (i % 800) < 400 ? 3.3f : 0.0f; // 1 kHz
            shown.ch[1].v[i] = (i % 500) < 250 ? 1.8f : 0.0f; // 1.6 kHz
        }
        for (int c = 0; c < 2; ++c) {
            shown.ch[c].vdiv = 0.5;
            shown.ch[c].offs = -1.65;
            shown.ch[c].yinc = 0.5 / (80.0 / 3.0);
            setVerticalOrigin(shown.ch[c]);
        }
        dockScal = 0.5;
        dockOffs = -1.65;
        view->setFrame(shown);
        view->setTrigger(1, 1.65, true);
        if (auto *logicButton = window.findChild<QPushButton *>(QStringLiteral("logicLevelsButton"))) {
            logicButton->setChecked(true);
            logicButton->style()->unpolish(logicButton);
            logicButton->style()->polish(logicButton);
            logicButton->update();
        }
    }

    const bool rippleShot = parser.isSet(rippleOption);
    if (rippleShot) {
        shown = makeFrame(0.005, 4000, 1000, 42);
        for (int i = 0; i < shown.ch[0].v.size(); ++i) {
            const double t = shown.ch[0].xorig + i * shown.ch[0].xinc;
            const double phase = 2.0 * kPi * 1000.0 * t;
            // A 5 V rail has no room for a 100 mV ripple at 100 mV/div with a
            // DC offset, so the shot shows the usual AC-coupled measurement.
            shown.ch[0].v[i] = float(0.05 * std::sin(phase));
        }
        shown.ch[1].valid = false;
        for (int c = 0; c < 2; ++c) {
            shown.ch[c].vdiv = 0.1;
            shown.ch[c].offs = 0.0;
            shown.ch[c].yinc = 0.1 / (80.0 / 3.0);
            setVerticalOrigin(shown.ch[c]);
        }
        dockScal = 0.1;
        dockOffs = 0.0;
        view->setFrame(shown);
        view->setTrigger(1, 5.0, true);
        if (auto *rippleButton = window.findChild<QPushButton *>(QStringLiteral("rippleButton"))) {
            rippleButton->setChecked(true);
            rippleButton->style()->unpolish(rippleButton);
            rippleButton->style()->polish(rippleButton);
            rippleButton->update();
        }
    }

    bar->setOnline(true);
    // A longer acquisition gives the frequency counter several complete periods.
    bar->setFrame(spectrum ? makeFrame(0.020, 20000, 1000, 41, true) : shown);
    bar->setCounter(shown.ch[0].valid, 1000.0, 0, 1);

    dock->setOnline(true);
    dock->setState(simulatedState(rippleShot ? QStringList{QStringLiteral("2")} : offChannels,
                                 dockScal, dockOffs, rippleShot));
    if (parser.isSet(triggerOption)) {
        auto *config = window.findChild<QPushButton *>(QStringLiteral("triggerTypeButton"));
        if (!config)
            return 2;
        config->click();
    }
    horiz->setOnline(true);
    horiz->setHoriz(shown.scal, shown.pos);
    horiz->setRecordDepth(65536, 2);
    horiz->setRoll(true, false);

    for (const char *name : {"scopeLevelDial", "scopeTimeDial"}) {
        auto *dial = window.findChild<QDial *>(QString::fromLatin1(name));
        if (!dial)
            continue;
        dial->setEnabled(true);
        const QSignalBlocker block(dial);
        dial->setValue(30);
    }

    QMetaObject::invokeMethod(&window, "onAcqStatus", Q_ARG(QString, QStringLiteral("TD")));

    if (spectrum) {
        auto *key = window.findChild<QPushButton *>(QStringLiteral("spectrumButton"));
        auto *panel = window.findChild<AnalysisPanel *>();
        if (!key || !panel)
            return 2;
        key->click();
        panel->setFrame(shown);
        // Keep both demo signals periodic across the FFT window.
        auto fftRecord = makeFrame(0.128, 16384, 1000, 41, true);
        fftRecord.full = true;
        panel->setSpectrumRecord(fftRecord);
    }

    // The status bar's extra readouts come from the pump on a real link.
    const auto labels = window.statusBar()->findChildren<QLabel *>(QString(), Qt::FindDirectChildrenOnly);
    if (labels.size() >= 4) {
        labels[2]->setText(QStringLiteral("25.0 MS/s, 64K points"));
        labels[3]->setText(QStringLiteral("clock 200 MHz"));
    }
    if (auto *port = window.findChild<QComboBox *>(QStringLiteral("portCombo"))) {
        port->clear();
        port->addItem(QStringLiteral("COM6"));
        port->setCurrentText(QStringLiteral("COM6"));
        port->setEnabled(false);
    }
    if (auto *depth = window.findChild<RecordDepthBox *>(QStringLiteral("bufferCombo"))) {
        depth->setOnline(true);
        depth->setDepth(65536, 2);
    }
    // The bottom summary is normally filled by the pump's device state.
    for (auto *label : window.findChildren<QLabel *>()) {
        if (!label->property("scopeSummary").toBool())
            continue;
        if (label->text().startsWith(QStringLiteral("Opname"))
            || label->text().startsWith(QStringLiteral("Capture")))
            label->setText(parser.isSet(decoderOption) ? QStringLiteral("1.152 MS/s · 64K") : QStringLiteral("25 MS/s · 64K"));
        else if (label->text().startsWith(QStringLiteral("Trigger")))
            label->setText(QStringLiteral("Trigger CH1 ↗"));
    }
    if (auto *link = window.findChild<QLabel *>(QStringLiteral("linkChip"))) {
        theme::setRichText(link, QStringLiteral("<span style=\"color:#4ade80\">&#9679;</span>  COM6 — OpenOSC 0.23.3"));
    }
    if (parser.isSet(decoderOption)) {
        const auto uart = uartCapture();
        auto *pc = window.findChild<PcDecoderPanel *>();
        auto *tabs = window.findChild<QTabWidget *>("decoderTabs");
        auto *table = window.findChild<QTableView *>("pcEvents");
        auto *key = window.findChild<QPushButton *>("decoderButton");
        if (!pc || !tabs || !table || !key)
            return 2;
        key->click();
        tabs->setCurrentWidget(pc);
        view->resetCapture();
        view->setRecord(uart);
        view->setTrigger(1, 1.65, true);

        bar->setFrame(uart);
        bar->setCounter(false, 0, 0, 1);
        horiz->setHoriz(uart.scal, uart.pos);
        QMetaObject::invokeMethod(&window, "onAcqStatus", Q_ARG(QString, QStringLiteral("STOP")));
        auto state = simulatedState({"2"}, 1.0, -1.65, false);
        state.tele.mdep = uart.recN;
        dock->setState(state);
        pc->setState(state);
        pc->setRecord(uart);
        for (int i = 0; i < 500 && table->model()->rowCount() != 600; ++i)
            waitMs(10);
        if (table->model()->rowCount() != 600)
            return 2;
        QApplication::processEvents();
        table->selectRow(300);
        table->scrollTo(table->currentIndex(), QAbstractItemView::PositionAtCenter);
        if (labels.size() >= 4)
            labels[2]->setText(QStringLiteral("1.152 MS/s · 64K"));
    }
    }

    waitMs(400);

    if (parser.isSet(toolsetOption)) {
        auto *key = window.findChild<QPushButton *>(QStringLiteral("toolsetButton"));
        if (!key)
            return 2;
        key->click();
        const QString toolName = parser.value(toolsetOption);
        if (toolName != QLatin1String("menu")) {
            auto *tool = window.findChild<QPushButton *>(QStringLiteral("toolKey") + toolName);
            if (!tool)
                return 2;
            tool->click();
        }
        waitMs(150);
    }
    if (parser.isSet(videoOption)) {
        window.findChild<QPushButton *>(QStringLiteral("videoButton"))->click();
        if (virtualMode) {
            auto *status = window.findChild<QLabel *>(QStringLiteral("videoStatus"));
            for (int i = 0; i < 100 && !status->text().contains("LOCK"); ++i) waitMs(100);
            std::fprintf(stderr, "Video probe %s\n", qPrintable(status->text()));
            if (!status->text().contains("LOCK")) return 3;
        } else if (parser.isSet(ntscOption))
            window.findChild<QComboBox *>(QStringLiteral("videoFormat"))->setCurrentIndex(2);
        if (parser.isSet(lineOption)) {
            auto *line = window.findChild<QPushButton *>(QStringLiteral("videoLine"));
            if (!line) return 5;
            line->setChecked(true);
        }
        if (parser.isSet(tilesOption))
            window.findChild<QPushButton *>("videoTiles")->click();
        if (parser.isSet(labOption)) {
            for (int i=0; i<3; ++i)
                window.findChild<QPushButton *>("videoMonitor"+QString::number(i))->click();
        }
        waitMs(200);
    }
    // Injected frames bypass the pump's live clock. Label them as a demo
    // instead of showing the timer's disconnected warning beside COM6. Do
    // this after the option waits, which can let the pump overwrite the mark.
    if (!virtualMode) {
        if (auto *mark = window.findChild<QLabel *>(QStringLiteral("linkMark")))
            mark->setText(QStringLiteral("DEMO"));
    }
    QRect capture = window.rect();
    if (parser.isSet(cardsOption)) {
        auto *time = window.findChild<HorizBar *>();
        auto *trigger = window.findChild<QWidget *>(QStringLiteral("frontTriggerCard"));
        if (!time || !trigger)
            return 2;
        const auto bounds = [&window](QWidget *card) {
            return QRect(card->mapTo(&window, QPoint()), card->size());
        };
        capture = bounds(time).united(bounds(trigger)).adjusted(-6, -4, 6, 4);
    }
    QImage image = window.grab(capture).toImage();
    if (parser.isSet(databaseOption) || parser.isSet(gateOption)) {
        auto *key = window.findChild<QPushButton *>("databaseButton");
        if (!key) return 4;
        key->click();
        waitMs(150);
        auto *dialog = window.findChild<QDialog *>("icBrowser");
        if (!dialog) return 4;
        if (parser.isSet(gateOption)) {
            auto *view = dialog->findChild<QTabBar *>("icView");
            if (!view) return 4;
            if (parser.isSet(boardOption)) {
                auto *category=dialog->findChild<QComboBox *>("icCategory");
                if (!category) return 4;
                category->setCurrentIndex(1); // Retro computers
                auto *family=dialog->findChild<QComboBox *>("icFamily");
                if (!family || family->findText(parser.value(boardOption))<0) return 4;
                family->setCurrentIndex(family->findText(parser.value(boardOption)));
            }
            if (parser.isSet(chipOption)) {
                auto *search = dialog->findChild<QLineEdit *>("icSearch");
                if (!search) return 4;
                search->setText(parser.value(chipOption));
            }
            if (!view->isTabEnabled(1)) return 4;
            auto *functions=window.findChild<QComboBox *>("icFunction");
            const bool mapped=functions && !functions->isHidden();
            view->setCurrentIndex(mapped ? 0 : 1);
            if (mapped && parser.isSet(pointOption)) {
                auto *details=dialog->findChild<QTabWidget *>("icDetails");
                if (!details || !details->isTabVisible(4)) return 4;
                details->setCurrentIndex(4);
            }
            if (parser.isSet(boardOption)) {
                auto *details=dialog->findChild<QTabWidget *>("icDetails");
                if (!details || !details->isTabVisible(3)) return 4;
                details->setCurrentIndex(3);
                if (parser.isSet(pointOption)) {
                    auto *compare=dialog->findChild<QPushButton *>("icCompare");
                    if (!compare) return 4;
                    // Feed the reference view a synthetic clock through the normal measurement engine.
                    auto *db=static_cast<IcBrowser *>(dialog);
                    db->source=[] {return QStringLiteral("Simulator");};
                    db->scopeGuard=[](int,bool) {return QString();};
                    db->scopePreset={};
                    db->scope=[](int) {
                        int8_t samples[300];
                        for (int i=0;i<300;++i) samples[i]=(i%60<30 ? -45 : 45);
                        return meas::screenBasis(samples,300,59.1e6,0.,.05);
                    };
                    compare->click();
                }
            }
            waitMs(100);
        }
        image = dialog->grab().toImage();
    }
    if (parser.isSet(usbOption)) {
        // Use the real dialog without touching the workstation's USB devices.
        UsbTools tools(&window, {{}, [](UsbTools::Device) { return UsbTools::Missing; }, {}});
        tools.open(UsbTools::Analyzer);
        for (int i = 0; i < 500 && !window.findChild<QDialog *>("usbConnect"); ++i)
            waitMs(10);
        auto *dialog = window.findChild<QDialog *>("usbConnect");
        if (!dialog) return 4;
        QApplication::processEvents();
        image = dialog->grab().toImage();
        dialog->reject();
    }
    if (parser.isSet(analyzerOption)) {
        window.showLogicAnalyzer(true);
        auto *dialog = window.findChild<QDialog *>("logicAnalyzer");
        if (!dialog)
            return 4;
        auto *table = dialog->findChild<QTableView *>("pcEvents");
        if (!table)
            return 4;
        QApplication::processEvents();
        for (int i = 0; i < 500 && table->model()->rowCount() < 3; ++i)
            waitMs(10);
        if (table->model()->rowCount() < 3)
            return 4;
        table->selectRow(2);
        QApplication::processEvents();
        image = dialog->grab().toImage();
    }
    if (parser.isSet(terminalOption)) {
        auto *pc = window.findChild<PcDecoderPanel *>();
        pc->simulated = true;
        pc->openTerminal();
        QApplication::processEvents();
        auto *dialog = pc->findChild<QDialog *>("uartTerminal");
        if (!dialog || !dialog->isVisible()) return 4;
        image = dialog->grab().toImage();
    }
    // QWidget::grab excludes the floating windows. Include their actual renders.
    if (parser.isSet(videoOption) && parser.isSet(labOption)) {
        QPainter painter(&image);
        for (int i=0; i<3; ++i) {
            auto *plot = window.findChild<QDialog *>("videoPlot"+QString::number(i));
            if (!plot || !plot->isVisible()) return 4;
            // The off-screen host can have a negative desktop origin or a
            // smaller work area than the requested screenshot.
            const int slot = (window.height()-56)/3;
            painter.drawPixmap(window.width()-plot->width()-11,42+i*slot,plot->grab());
        }
    }
    if (!image.save(file, "PNG")) {
        std::fprintf(stderr, "appshot: cannot write %s\n", qPrintable(file));
        return 2;
    }
    std::printf("appshot: wrote %s (%dx%d)\n", qPrintable(file), image.width(), image.height());
    return 0;
}
