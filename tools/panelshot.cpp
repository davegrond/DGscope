// Renders the scope control dock with a simulated meter state to a PNG, so the
// panel screenshots in docs/beta can be regenerated instead of posed by hand:
//
//   make panel-shot
//   build/win/panelshot.exe --out docs/beta/channel-off-lcds.png --off 1
//
// It paints the real ControlDock (same widgets, theme and fonts as the app)
// with Qt's WA_DontShowOnScreen, so nothing appears on the desktop.

#include <QApplication>
#include <QCommandLineOption>
#include <QCommandLineParser>
#include <QDir>
#include <QFileInfo>
#include <QHash>
#include <QWidget>
#include <QtPlugin>

#include <cstdio>

#include "ui/controldock.h"
#include "ui/theme.h"

#if defined(_WIN32)
Q_IMPORT_PLUGIN(QWindowsIntegrationPlugin)
#endif

namespace {

const QHash<QString, theme::Mode> &themeNames()
{
    static const QHash<QString, theme::Mode> names = {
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
    return names;
}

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

// What a running meter reports: every field the dock shows is marked known so
// the panel renders filled, and the switched-off channels keep their last
// values (the dock decides whether to show them).
DeviceState simulatedState(const QStringList &off)
{
    DeviceState state;
    const int known = (1 << DeviceState::Disp) | (1 << DeviceState::Scal) | (1 << DeviceState::Offs)
                    | (1 << DeviceState::Coup) | (1 << DeviceState::Prob);
    const double scale[2] = {0.5, 1.0};   // V/div
    const double offset[2] = {0.1, -0.2}; // V
    const double probe[2] = {10.0, 1.0};
    for (int c = 0; c < 2; ++c) {
        state.ch[c].disp = !off.contains(QString::number(c + 1));
        state.ch[c].scal = scale[c];
        state.ch[c].offs = offset[c];
        state.ch[c].prob = probe[c];
        state.ch[c].ac = false;
        state.ch[c].known = known;
    }
    state.trig.source = 1;
    state.trig.level = 0.4;
    state.trig.rising = true;
    state.trig.sweep = 0;
    state.trig.known = (1 << DeviceState::TSour) | (1 << DeviceState::TSlop) | (1 << DeviceState::TLev)
                     | (1 << DeviceState::TSwe) | (1 << DeviceState::TNrej);
    return state;
}


} // namespace

int main(int argc, char **argv)
{
    QApplication app(argc, argv);
    QCoreApplication::setApplicationName(QStringLiteral("panelshot"));
    QCommandLineParser parser;
    parser.setApplicationDescription(QStringLiteral("Render the scope control panel with a simulated meter state."));
    parser.addHelpOption();
    const QCommandLineOption out({QStringLiteral("o"), QStringLiteral("out")},
                                 QStringLiteral("PNG to write (missing directories are created)."),
                                 QStringLiteral("file"), QStringLiteral("docs/beta/channel-off-lcds.png"));
    const QCommandLineOption off({QStringLiteral("f"), QStringLiteral("off")},
                                 QStringLiteral("Channels to switch off: 1, 2, 1,2 or none."),
                                 QStringLiteral("channels"), QStringLiteral("1"));
    const QCommandLineOption themeOption({QStringLiteral("t"), QStringLiteral("theme")},
                                         QStringLiteral("Theme name: standard, black, white, navy, darkgray, forest, purple, warmlight or darkmode."),
                                         QStringLiteral("name"));
    const QCommandLineOption widthOption({QStringLiteral("w"), QStringLiteral("width")},
                                         QStringLiteral("Panel width in pixels."),
                                         QStringLiteral("px"), QStringLiteral("340"));
    parser.addOptions({out, off, themeOption, widthOption});
    parser.process(app);

    const QString themeName = parser.value(themeOption).toLower();
    theme::apply(themeNames().value(themeName, theme::saved()));

    ControlDock dock;
    // This channel preview runs without MainWindow and its trigger controls.
    dock.setTriggerCardVisible(false);
    dock.setObjectName(QStringLiteral("controlDock"));
    dock.setProperty("frontPanel", true);
    dock.setAttribute(Qt::WA_DontShowOnScreen, true);
    dock.setOnline(true);
    dock.setState(simulatedState(channelsToSwitchOff(parser.value(off))));
    dock.resize(qMax(470, parser.value(widthOption).toInt()), 100);
    dock.show();
    QCoreApplication::processEvents();
    dock.adjustSize();
    dock.resize(qMax(470, parser.value(widthOption).toInt()), dock.height());
    QCoreApplication::processEvents();

    const QString file = parser.value(out);
    QDir().mkpath(QFileInfo(file).absolutePath());
    if (!dock.grab().save(file, "PNG")) {
        std::fprintf(stderr, "panelshot: cannot write %s\n", qPrintable(file));
        return 2;
    }
    std::printf("panelshot: wrote %s (%dx%d)\n", qPrintable(file), dock.width(), dock.height());
    return 0;
}
