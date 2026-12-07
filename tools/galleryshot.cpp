// Renders the documentation pages that appshot does not: the collapsed
// controls, the spectrum view, the instrument theme editor, the generator
// (plain and waveform editor) and the multimeter, in one language:
//
//   make screenshots
//   build/win/galleryshot.exe --out docs/beta --lang en
//
// It runs the real MainWindow offscreen with a simulated meter and drives it
// through the same slots and buttons a user does, so the sources stay
// untouched.

#include <QApplication>
#include <QComboBox>
#include <QCommandLineOption>
#include <QCommandLineParser>
#include <QDateTime>
#include <QDir>
#include <QHash>
#include <QLabel>
#include <QLocale>
#include <QPushButton>
#include <QSettings>
#include <QStatusBar>
#include <QTemporaryDir>
#include <QtEndian>
#include <QtPlugin>

#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <random>

#include "core/desktopanalysis.h"
#include "core/devicestate.h"
#include "core/measure.h"
#include "ui/analysispanel.h"
#include "ui/controldock.h"
#include "ui/genpanel.h"
#include "ui/language.h"
#include "ui/mainwindow.h"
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

// The meter's SYST:MODE? reply (tag 3), the same path a real link takes.
void replyMode(MainWindow &window, const char *mode)
{
    QMetaObject::invokeMethod(&window, "onPumpReply", Q_ARG(int, 3),
                              Q_ARG(QString, QString::fromLatin1(mode)),
                              Q_ARG(QByteArray, QByteArray()));
}

void replyPump(MainWindow &window, int tag, const QString &text)
{
    QMetaObject::invokeMethod(&window, "onPumpReply", Q_ARG(int, tag), Q_ARG(QString, text),
                              Q_ARG(QByteArray, QByteArray()));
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
    parser.setApplicationDescription(QStringLiteral("Render the remaining DGscope documentation screenshots."));
    parser.addHelpOption();
    const QCommandLineOption outOption({QStringLiteral("o"), QStringLiteral("out")},
                                       QStringLiteral("Directory for the PNGs (created when missing)."),
                                       QStringLiteral("dir"), QStringLiteral("docs/beta"));
    const QCommandLineOption languageOption({QStringLiteral("l"), QStringLiteral("lang")},
                                            QStringLiteral("Interface language: en or nl."),
                                            QStringLiteral("code"), QStringLiteral("en"));
    const QCommandLineOption themeOption(
        {QStringLiteral("t"), QStringLiteral("theme")},
        QStringLiteral("Colour theme: standard, black, white, navy, darkgray, forest, purple, "
                       "warmlight or darkmode."),
        QStringLiteral("name"), QStringLiteral("standard"));
    const QCommandLineOption onlyOption({QStringLiteral("only")},
                                        QStringLiteral("Render only this page, by file name."),
                                        QStringLiteral("page"));
    const QCommandLineOption suffixOption({QStringLiteral("suffix")},
                                          QStringLiteral("Text between the page name and .png."),
                                          QStringLiteral("text"));
    parser.addOptions({outOption, languageOption, themeOption, onlyOption, suffixOption});
    parser.process(app);

    const bool english = parser.value(languageOption).toLower() != QLatin1String("nl");
    const QString outDir = parser.value(outOption);
    const QString only = parser.value(onlyOption);
    const QString suffix = parser.value(suffixOption);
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

    app.setStyle(QStringLiteral("Fusion"));
    static const QHash<QString, theme::Mode> themeNames = {
        {QStringLiteral("standard"), theme::Mode::Standard},
        {QStringLiteral("black"), theme::Mode::Black},
        {QStringLiteral("white"), theme::Mode::White},
        {QStringLiteral("navy"), theme::Mode::Navy},
        {QStringLiteral("darkgray"), theme::Mode::DarkGray},
        {QStringLiteral("forest"), theme::Mode::Forest},
        {QStringLiteral("purple"), theme::Mode::Purple},
        {QStringLiteral("warmlight"), theme::Mode::WarmLight},
        {QStringLiteral("darkmode"), theme::Mode::DarkMode},
    };
    theme::apply(themeNames.value(parser.value(themeOption).toLower(), theme::Mode::Standard));
    app.setFont(theme::sansFont());
    app.setStyleSheet(theme::stylesheet());

    MainWindow gallery;
    gallery.setAttribute(Qt::WA_DontShowOnScreen);
    gallery.resize(1440, 960);
    gallery.show();
    QMetaObject::invokeMethod(&gallery, "onOpened", Q_ARG(QString, QStringLiteral("COM6")));
    replyMode(gallery, "SCOP");

    auto *ports = gallery.findChild<QComboBox *>(QStringLiteral("portCombo"));
    auto *view = gallery.findChild<WaveView *>();
    auto *bar = gallery.findChild<MeasBar *>();
    auto *dock = gallery.findChild<ControlDock *>();
    auto *horiz = gallery.findChild<HorizBar *>();
    auto *gen = gallery.findChild<GenPanel *>();
    auto *analysis = gallery.findChild<AnalysisPanel *>();
    auto *spectrum = gallery.findChild<QPushButton *>(QStringLiteral("spectrumButton"));
    auto *link = gallery.findChild<QLabel *>(QStringLiteral("linkChip"));
    require(ports && view && bar && dock && horiz && gen && analysis && spectrum && link,
            "the main window has the expected widgets");

    const QString port = QStringLiteral("COM6");
    if (ports->findData(port) < 0)
        ports->addItem(port, port);
    ports->setCurrentIndex(ports->findData(port));
    theme::setRichText(link, QStringLiteral(
        "<span style=\"color:#4ade80\">&#9679;</span>  COM6 - OpenOSC 0.23.3"));

    const auto capture = [&](const char *name) {
        const QString page = QString::fromLatin1(name);
        if (!only.isEmpty() && page != only)
            return;
        gallery.statusBar()->clearMessage();
        QApplication::processEvents();
        const QString file = QDir(outDir).filePath(page + suffix + QStringLiteral(".png"));
        require(gallery.grab().save(file), name);
        std::printf("galleryshot: wrote %s\n", qPrintable(file));
    };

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
    view->setRecord(demo);
    view->setFrame(demo);
    view->setTrigger(1, 0.0, true);
    bar->setOnline(true);
    bar->setFrame(demo);
    bar->setCounter(true, 1000.0, 0, 1);
    dock->setOnline(true);
    dock->setState(meter);
    horiz->setOnline(true);
    horiz->setHoriz(0.0005, 0.0);
    horiz->setRecordDepth(65536, 2);
    horiz->setRoll(true, false);
    QMetaObject::invokeMethod(&gallery, "onAcqStatus", Q_ARG(QString, QStringLiteral("TD")));
    view->autoPlaceCursors();

    // The status-bar readouts and the bottom summary normally come from the pump.
    const auto statusLabels = gallery.statusBar()->findChildren<QLabel *>(QString(),
                                                                           Qt::FindDirectChildrenOnly);
    if (statusLabels.size() >= 4) {
        statusLabels[2]->setText(QStringLiteral("25.0 MS/s, 64K points"));
        statusLabels[3]->setText(QStringLiteral("clock 200 MHz"));
    }
    for (auto *label : gallery.findChildren<QLabel *>()) {
        if (!label->property("scopeSummary").toBool())
            continue;
        if (label->text().startsWith(QStringLiteral("Opname"))
            || label->text().startsWith(QStringLiteral("Capture")))
            label->setText(QStringLiteral("25 MS/s · 64K"));
        else if (label->text().startsWith(QStringLiteral("Trigger")))
            label->setText(QStringLiteral("Trigger CH1 ↗"));
    }

    auto *controlsGrip = gallery.findChild<QPushButton *>(QStringLiteral("scopeControlsGrip"));
    require(controlsGrip && controlsGrip->isVisible(), "scope controls grip is visible");
    controlsGrip->click();
    capture("oscilloscope-collapsed");
    controlsGrip->click();
    controlsGrip->clearFocus();

    spectrum->setChecked(true);
    analysis->setFrame(demo);
    auto longCapture = demo;
    auto &longChannel = longCapture.ch[0];
    longChannel.count = 16384;
    longChannel.xinc = 0.1 / longChannel.count;
    longChannel.v.resize(longChannel.count);
    for (int i = 0; i < longChannel.count; ++i)
        longChannel.v[i] = float(0.125 * std::sin(i * 2 * desktopAnalysis::pi * 1000 * longChannel.xinc));
    analysis->setSpectrumRecord(longCapture);
    QApplication::processEvents();
    view->setScopeReadout(0, meas::Vpp, QStringLiteral("250 mV"));
    view->setScopeReadout(0, meas::Rms, QStringLiteral("88.4 mV"));
    view->refreshTheme();
    capture("spectrum-analyzer");

    spectrum->setChecked(false);
    auto *edit = gallery.findChild<QPushButton *>(QStringLiteral("editMeterThemeButton"));
    require(edit, "instrument theme button exists");
    edit->click();
    auto *fetch = gallery.findChild<QPushButton *>(QStringLiteral("meterThemeFetch"));
    require(fetch && fetch->isVisible()
                && (!english || fetch->text() == QStringLiteral("Get current instrument theme")),
            "instrument theme editor is visible");
    capture("instrument-theme-editor");
    edit->click();

    replyMode(gallery, "GEN");
    gen->setMeterModel(QStringLiteral("ZT703S"));
    gen->onReply(40, QStringLiteral("SIN"));
    gen->onReply(41, QStringLiteral("1000"));
    gen->onReply(48, QStringLiteral("0"));
    gen->onReply(50, QStringLiteral("0"));
    auto *shapes = gen->findChild<QComboBox *>(QStringLiteral("generatorShape"));
    require(shapes, "generator shape picker exists");
    // Pick the square wave by shape id: its label is translated, so a text
    // lookup silently fails when the English name changes.
    shapes->setCurrentIndex(shapes->findData(QStringLiteral("SQU")));
    require(shapes->currentIndex() >= 0, "generator square wave selected");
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

    replyMode(gallery, "DMM");
    for (int i = 1; i <= 25; ++i) {
        const double reading = 6.05 + 0.145 * std::sin(i * desktopAnalysis::pi / 10);
        replyPump(gallery, 20, QStringLiteral("0,%1,0,NAN,0,2,1,0,0,%2,%3")
                                   .arg(reading, 0, 'f', 4).arg(i).arg(i * 250));
    }
    capture("multimeter");
    gallery.hide();
    return 0;
}
