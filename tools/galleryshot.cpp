// Renders every screenshot the GitHub front page embeds, in one language:
// the scope, its collapsed controls, the light/navy/dark themes, the spectrum
// view, the instrument theme editor, the generator (plain and waveform
// editor) and the multimeter. It runs the real MainWindow offscreen with a
// simulated meter, so the images match the app without touching the sources:
//
//   make screenshots
//   build/win/galleryshot.exe --out docs/beta --lang en
//
// The tool needs the window's private members to drive the modes and panels
// the way the pump does; this is a build-time helper, never shipped.

#include <QAction>
#include <QApplication>
#include <QComboBox>
#include <QCommandLineOption>
#include <QCommandLineParser>
#include <QDateTime>
#include <QDir>
#include <QFileInfo>
#include <QLocale>
#include <QMenu>
#include <QPushButton>
#include <QSettings>
#include <QStatusBar>
#include <QTemporaryDir>
#include <QTimer>
#include <QtEndian>
#include <QtPlugin>

#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <random>

#include "core/desktopanalysis.h"
#include "core/devicestate.h"
#include "core/framepump.h"
#include "core/measure.h"
#include "ui/analysispanel.h"
#include "ui/controldock.h"
#define private public
#include "ui/genpanel.h"
#undef private
#include "ui/language.h"
#define private public
#include "ui/mainwindow.h"
#undef private
#include "ui/measbar.h"
#include "ui/theme.h"
#include "ui/waveview.h"

#if defined(_WIN32)
Q_IMPORT_PLUGIN(QWindowsIntegrationPlugin)
#endif

namespace {

void require(bool ok, const char *what)
{
    if (ok)
        return;
    std::fprintf(stderr, "galleryshot: %s\n", what);
    std::exit(1);
}

double volts(double frac, bool triangle)
{
    const double phase = 4 * frac;
    if (triangle)
        return 0.24 * std::abs(2.0 * (phase - std::floor(phase)) - 1.0) - 0.12;
    return 0.12 * std::sin(2 * 3.141592653589793 * phase);
}

WaveFrame makeWave(bool peak, bool triangle, int count, bool running)
{
    WaveFrame frame;
    frame.running = running;
    frame.full = !running;
    frame.scal = 0.0005;
    frame.recT0 = -0.0025;
    frame.recT1 = 0.0025;
    frame.recN = 64000;
    auto &ch = frame.ch[0];
    ch.valid = true;
    ch.count = count;
    ch.xorig = frame.recT0;
    ch.xinc = (frame.recT1 - frame.recT0) / (count - 1);
    ch.yinc = 0.00375;
    ch.vdiv = 0.1;
    ch.stride = peak ? 16 : 1;
    std::mt19937 generator(42);
    std::normal_distribution<double> noise(0, 0.006);
    for (int i = 0; i < count; ++i) {
        const double value = volts(double(i) / (count - 1), triangle) + noise(generator);
        ch.v.append(value - (peak ? 0.012 : 0.0));
        if (peak)
            ch.vHi.append(value + 0.012);
    }
    return frame;
}

} // namespace

int main(int argc, char **argv)
{
    std::setvbuf(stdout, nullptr, _IONBF, 0);
    // Logical pixels, like the 1440x960 screenshots on the front page.
    qputenv("QT_ENABLE_HIGHDPI_SCALING", "0");
    qputenv("QT_SCALE_FACTOR", "1");

    QApplication app(argc, argv);

    QCommandLineParser parser;
    parser.setApplicationDescription(QStringLiteral("Render every DGscope documentation screenshot."));
    parser.addHelpOption();
    const QCommandLineOption outOption({QStringLiteral("o"), QStringLiteral("out")},
                                       QStringLiteral("Directory for the PNGs (created when missing)."),
                                       QStringLiteral("dir"), QStringLiteral("docs/beta"));
    const QCommandLineOption languageOption({QStringLiteral("l"), QStringLiteral("lang")},
                                            QStringLiteral("Interface language: en or nl."),
                                            QStringLiteral("code"), QStringLiteral("en"));
    parser.addOptions({outOption, languageOption});
    parser.process(app);

    const bool english = parser.value(languageOption).toLower() != QLatin1String("nl");
    const QString outDir = parser.value(outOption);
    require(QDir().mkpath(outDir), "cannot create the output directory");

    QTemporaryDir preferences;
    QCoreApplication::setOrganizationName(QStringLiteral("DGscopeScreenshot"));
    QCoreApplication::setApplicationName(QStringLiteral("DGscopeScreenshot"));
    QSettings::setDefaultFormat(QSettings::IniFormat);
    QSettings::setPath(QSettings::IniFormat, QSettings::UserScope, preferences.path());
    QLocale::setDefault(english ? QLocale(QLocale::English, QLocale::UnitedStates)
                                : QLocale(QLocale::Dutch, QLocale::Netherlands));
    require(preferences.isValid(), "isolated settings are available");

    app.setQuitOnLastWindowClosed(false);
    QSettings().setValue(QStringLiteral("appearance/language"),
                         english ? QStringLiteral("en") : QStringLiteral("nl"));

    language::EnglishTranslator translator;
    if (english)
        app.installTranslator(&translator);

    MainWindow gallery;
    gallery.setAttribute(Qt::WA_DontShowOnScreen);
    gallery.resize(1440, 960);
    gallery.show();
    gallery.onOpened(QStringLiteral("COM6"));
    gallery.setMeterMode(QStringLiteral("SCOP"));
    const QString port = QStringLiteral("COM6");
    if (gallery.m_ports->findData(port) < 0)
        gallery.m_ports->addItem(port, port);
    gallery.m_ports->setCurrentIndex(gallery.m_ports->findData(port));
    gallery.setLinkChip(QStringLiteral("#4ade80"), QStringLiteral("COM6 - OpenOSC 0.23.3"));

    const auto capture = [&](const char *name) {
        gallery.statusBar()->clearMessage();
        QApplication::processEvents();
        const QString file = QDir(outDir).filePath(QString::fromLatin1(name) + QStringLiteral(".png"));
        require(gallery.grab().save(file), name);
        std::printf("galleryshot: wrote %s\n", qPrintable(file));
    };

    auto *cycle = gallery.findChild<QPushButton *>(QStringLiteral("nextThemeButton"));
    require(cycle, "theme cycle button exists");
    const auto palettes = cycle->findChild<QMenu *>()->actions();
    palettes.at(int(theme::Mode::Standard))->trigger();

    auto demo = makeWave(false, false, 4096, true);
    auto &channel = demo.ch[0];
    channel.xinc = 0.005 / channel.count;
    demo.baseInt = channel.xinc;
    demo.recN = channel.count;
    demo.seq = 1;
    demo.stampMs = demo.snapMs = QDateTime::currentMSecsSinceEpoch();
    for (int i = 0; i < channel.count; ++i)
        channel.v[i] = float(0.125 * std::sin(i * 2 * desktopAnalysis::pi * 1000 * channel.xinc));

    DeviceState meter;
    meter.ch[0] = {true, 0.1, 0.0, false, 1.0, (1 << DeviceState::FieldCount) - 1};
    meter.ch[1] = {false, 0.1, 0.0, false, 1.0, (1 << DeviceState::FieldCount) - 1};
    meter.trig.known = (1 << DeviceState::TrigFieldCount) - 1;
    meter.tele = {25e6, 65536, 200e6, true, 1000, 0, (1 << DeviceState::TeleFieldCount) - 1};
    gallery.m_pump->stateChanged(meter);
    gallery.onAcqStatus(QStringLiteral("TD"));
    gallery.m_pump->frame(demo);
    gallery.m_pump->record(demo);
    gallery.m_view->autoPlaceCursors();
    capture("oscilloscope");

    auto *controlsGrip = gallery.findChild<QPushButton *>(QStringLiteral("scopeControlsGrip"));
    require(controlsGrip && controlsGrip->isVisible(), "scope controls grip is visible");
    controlsGrip->click();
    capture("oscilloscope-collapsed");
    controlsGrip->click();
    controlsGrip->clearFocus();

    const std::pair<theme::Mode, const char *> examples[] = {
        {theme::Mode::White, "theme-light"},
        {theme::Mode::Navy, "theme-navy"},
        {theme::Mode::DarkMode, "theme-dark-mode"},
    };
    for (const auto &example : examples) {
        palettes.at(int(example.first))->trigger();
        capture(example.second);
    }
    palettes.at(int(theme::Mode::Standard))->trigger();

    gallery.m_spectrumAct->setEnabled(true);
    gallery.m_spectrumAct->setChecked(true);
    gallery.updateLowerPanels();
    gallery.m_analysis->setFrame(demo);
    auto longCapture = demo;
    auto &longChannel = longCapture.ch[0];
    longChannel.count = 16384;
    longChannel.xinc = 0.1 / longChannel.count;
    longChannel.v.resize(longChannel.count);
    for (int i = 0; i < longChannel.count; ++i)
        longChannel.v[i] = float(0.125 * std::sin(i * 2 * desktopAnalysis::pi * 1000 * longChannel.xinc));
    gallery.m_analysis->setSpectrumRecord(longCapture);
    QApplication::processEvents();
    gallery.m_view->setScopeReadout(0, meas::Vpp, QStringLiteral("250 mV"));
    gallery.m_view->setScopeReadout(0, meas::Rms, QStringLiteral("88.4 mV"));
    gallery.m_view->refreshTheme();
    capture("spectrum-analyzer");

    auto *glow = gallery.findChild<QPushButton *>(QStringLiteral("traceGlowButton"));
    require(glow, "glow button shown in the gallery");
    glow->setChecked(false);
    QApplication::processEvents();
    glow->setChecked(true);

    gallery.m_spectrumAct->setChecked(false);
    gallery.updateLowerPanels();
    auto *edit = gallery.findChild<QPushButton *>(QStringLiteral("editMeterThemeButton"));
    require(edit, "instrument theme button exists");
    edit->click();
    auto *fetch = gallery.findChild<QPushButton *>(QStringLiteral("meterThemeFetch"));
    require(fetch && fetch->isVisible()
                && (!english || fetch->text() == QStringLiteral("Get current instrument theme")),
            "instrument theme editor is visible");
    capture("instrument-theme-editor");
    edit->click();

    gallery.setMeterMode(QStringLiteral("GEN"));
    auto *gen = gallery.m_gen;
    gen->setMeterModel(QStringLiteral("ZT703S"));
    gen->onReply(40, QStringLiteral("SIN"));
    gen->onReply(41, QStringLiteral("1000"));
    gen->onReply(48, QStringLiteral("0"));
    gen->onReply(50, QStringLiteral("0"));
    auto *shapes = gen->findChild<QComboBox *>(QStringLiteral("generatorShape"));
    require(shapes, "generator shape picker exists");
    shapes->setCurrentIndex(shapes->findText(english ? QStringLiteral("Square wave")
                                                     : QStringLiteral("Blokgolf")));
    capture("signal-generator");

    QByteArray table;
    for (int i = 0; i < 128; ++i) {
        const double amp = 240.0 + 300.0 * (i / 26);
        const auto code = quint16(2048 + qRound(amp * std::sin(i * 2 * desktopAnalysis::pi / 16)));
        const quint16 little = qToLittleEndian(code);
        table.append(reinterpret_cast<const char *>(&little), sizeof little);
    }
    gen->selectDraftWave(table, english ? QStringLiteral("Stepped sine")
                                        : QStringLiteral("Getrapte sinus"));
    auto *sketch = gen->findChild<QPushButton *>(QStringLiteral("generatorSketchToggle"));
    require(sketch, "waveform editor button exists");
    sketch->click();
    auto *canvas = gallery.findChild<QWidget *>(QStringLiteral("generatorSketchCanvas"));
    require(canvas && canvas->isVisible(), "waveform editor is visible");
    capture("wave-sketch");

    gallery.setMeterMode(QStringLiteral("DMM"));
    for (int i = 1; i <= 25; ++i) {
        const double reading = 6.05 + 0.145 * std::sin(i * desktopAnalysis::pi / 10);
        gallery.onPumpReply(20, QStringLiteral("0,%1,0,NAN,0,2,1,0,0,%2,%3")
                                    .arg(reading, 0, 'f', 4).arg(i).arg(i * 250),
                            {});
    }
    capture("multimeter");
    gallery.hide();
    return 0;
}
