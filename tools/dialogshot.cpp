// Renders the Virtual meter dialog offscreen for the documentation
// screenshots (make dialog-shot), in the requested language and theme.

#include <QApplication>
#include <QCommandLineOption>
#include <QCommandLineParser>
#include <QDir>
#include <QFileInfo>
#include <QHash>
#include <QSettings>
#include <QTemporaryDir>
#include <QtPlugin>

#include <cstdio>

#include "core/devicestate.h"
#include "core/virtualmeter.h"
#include "ui/language.h"
#include "ui/theme.h"
#include "ui/virtualdialog.h"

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

} // namespace

int main(int argc, char **argv)
{
    qputenv("QT_ENABLE_HIGHDPI_SCALING", "0");
    qputenv("QT_SCALE_FACTOR", "1");

    QApplication app(argc, argv);
    QCoreApplication::setApplicationName(QStringLiteral("dialogshot"));
    const QTemporaryDir settings;
    QSettings::setDefaultFormat(QSettings::IniFormat);
    QSettings::setPath(QSettings::IniFormat, QSettings::UserScope, settings.path());
    app.setOrganizationName(QStringLiteral("DGscopeShot"));

    QCommandLineParser parser;
    parser.setApplicationDescription(QStringLiteral("Render the Virtual meter dialog."));
    parser.addHelpOption();
    const QCommandLineOption out({QStringLiteral("o"), QStringLiteral("out")},
                                 QStringLiteral("PNG to write."), QStringLiteral("file"),
                                 QStringLiteral("dialog.png"));
    const QCommandLineOption themeOption({QStringLiteral("t"), QStringLiteral("theme")},
                                         QStringLiteral("Theme name."), QStringLiteral("name"),
                                         QStringLiteral("standard"));
    const QCommandLineOption languageOption({QStringLiteral("l"), QStringLiteral("lang")},
                                            QStringLiteral("Interface language: en or nl."),
                                            QStringLiteral("code"), QStringLiteral("en"));
    parser.addOptions({out, themeOption, languageOption});
    parser.process(app);

    language::EnglishTranslator english;
    const bool wantEnglish = parser.value(languageOption).toLower() != QLatin1String("nl");
    if (wantEnglish)
        app.installTranslator(&english);

    app.setStyle(QStringLiteral("Fusion"));
    theme::apply(themeNames().value(parser.value(themeOption).toLower(), theme::Mode::Standard));
    app.setFont(theme::sansFont());
    app.setStyleSheet(theme::stylesheet());

    VirtualDialog dialog;
    VirtualSource ch1;
    ch1.enabled = true;
    ch1.waveform = VirtualSource::Triangle;
    ch1.amplitude = 2.0;
    ch1.frequency = 1000.0;
    ch1.dc = 0.0;
    ch1.phase = 0.0;
    VirtualSource ch2;
    ch2.enabled = true;
    ch2.waveform = VirtualSource::Square;
    ch2.amplitude = 1.0;
    ch2.frequency = 500.0;
    ch2.dc = 0.25;
    ch2.phase = 90.0;
    dialog.setSources(ch1, ch2);
    DeviceState state;
    state.ch[0].ac = false;
    state.ch[1].ac = true;
    dialog.setState(state);
    dialog.setLinkState(true, false);

    dialog.setAttribute(Qt::WA_DontShowOnScreen, true);
    dialog.resize(dialog.sizeHint());
    dialog.show();
    QCoreApplication::processEvents();
    QCoreApplication::processEvents();

    const QString file = parser.value(out);
    QDir().mkpath(QFileInfo(file).absolutePath());
    const QImage image = dialog.grab().toImage();
    if (!image.save(file, "PNG")) {
        std::fprintf(stderr, "dialogshot: cannot write %s\n", qPrintable(file));
        return 2;
    }
    std::printf("dialogshot: wrote %s (%dx%d)\n", qPrintable(file), image.width(), image.height());
    return 0;
}
