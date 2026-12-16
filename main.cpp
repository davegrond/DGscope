// DGscope desktop app for the ZOYI ZT703S and ZT706S.
// Scaffolding + dark window. link toolbar, SCPI console, *IDN?.

#include "core/version.h"
#include "ui/language.h"

#include <QAbstractButton>
#include <QApplication>
#include <QIcon>
#include <QDataStream>
#include <QDateTime>
#include <QDir>
#include <QFile>
#include <QKeyEvent>
#include <QMouseEvent>
#include <QMutex>
#include <QMutexLocker>
#include <QPalette>
#include <QStyleFactory>
#include <QtPlugin>

#include <cmath>
#include <cstdio>
#include <cstdlib>

#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <dbghelp.h>
#include <mmsystem.h>
#endif

#include "ui/mainwindow.h"
#include "ui/startupsplash.h"
#include <memory>
#include "ui/theme.h"

// Static Qt: pull the Windows platform plugin in. It is linked first in the
// Makefile link line; this reference is what loads it out of the archive.
// The Qt 5 build for Windows 7 links the shared official Qt instead.
#if defined(_WIN32) && !defined(ZOYI_SHARED_QT)
Q_IMPORT_PLUGIN(QWindowsIntegrationPlugin)
#endif

namespace {

#ifdef _WIN32
QByteArray makeTone(int durationMs, int frequency, double decay)
{
    constexpr int sampleRate = 16000;
    const int samples = sampleRate * durationMs / 1000;
    const int bytes = samples * sizeof(qint16);
    QByteArray sound;
    QDataStream wave(&sound, QIODevice::WriteOnly);
    wave.setByteOrder(QDataStream::LittleEndian);
    wave.writeRawData("RIFF", 4);
    wave << quint32(36 + bytes);
    wave.writeRawData("WAVEfmt ", 8);
    wave << quint32(16) << quint16(1) << quint16(1) << quint32(sampleRate)
         << quint32(sampleRate * sizeof(qint16)) << quint16(sizeof(qint16)) << quint16(16);
    wave.writeRawData("data", 4);
    wave << quint32(bytes);
    for (int i = 0; i < samples; ++i) {
        const double t = double(i) / sampleRate;
        const double tone = std::sin(2 * 3.141592653589793 * frequency * t);
        wave << qint16(5200 * tone * std::exp(-decay * t));
    }
    return sound;
}
#endif

class ButtonFeedback : public QObject {
public:
#ifdef _WIN32
    ~ButtonFeedback() override { PlaySoundA(nullptr, nullptr, 0); }
#endif

    void setContinuity(bool closed)
    {
        if (closed == m_continuity)
            return;
        m_continuity = closed;
#ifdef _WIN32
        if (closed)
            PlaySoundA(m_buzzer.constData(), nullptr, SND_MEMORY | SND_ASYNC | SND_LOOP | SND_NODEFAULT);
        else
            PlaySoundA(nullptr, nullptr, 0);
#else
        if (closed)
            QApplication::beep();
#endif
    }

protected:
    bool eventFilter(QObject *target, QEvent *event) override
    {
        const auto type = event->type();
        if (m_continuity || (type != QEvent::MouseButtonPress && type != QEvent::MouseButtonDblClick
            && type != QEvent::KeyPress))
            return false;
        const auto *button = qobject_cast<QAbstractButton *>(target);
        if (!button || !button->isEnabled())
            return false;

        if (type == QEvent::KeyPress) {
            const auto *key = static_cast<QKeyEvent *>(event);
            if (key->key() != Qt::Key_Space || key->isAutoRepeat())
                return false;
        } else if (static_cast<QMouseEvent *>(event)->button() != Qt::LeftButton) {
            return false;
        }

#ifdef _WIN32
        PlaySoundA(m_click.constData(), nullptr, SND_MEMORY | SND_ASYNC | SND_NODEFAULT);
#else
        QApplication::beep();
#endif
        return false;
    }

private:
    bool m_continuity = false;
#ifdef _WIN32
    const QByteArray m_click = makeTone(32, 1250, 170);
    const QByteArray m_buzzer = makeTone(100, 2000, 0);
#endif
};

} // namespace

namespace {

// -mwindows swallows Qt's warnings (they go to a nonexistent console), and
// they are exactly the evidence cross-thread and lifecycle bugs print
// ("Timers cannot be started from another thread" et al). Mirror every
// message to stderr and to %TEMP%\DGscope-qt.log.
QMutex g_msgMutex;

void logMessage(QtMsgType type, const QMessageLogContext &, const QString &message)
{
    QMutexLocker lock(&g_msgMutex);
    const char *tag = "msg";
    switch (type) {
    case QtDebugMsg:    tag = "debug"; break;
    case QtInfoMsg:     tag = "info";  break;
    case QtWarningMsg:  tag = "WARN";  break;
    case QtCriticalMsg: tag = "CRIT";  break;
    case QtFatalMsg:    tag = "FATAL"; break;
    }
    const QString line = QStringLiteral("[%1] qt-%2: %3\n")
                             .arg(QDateTime::currentDateTime()
                                      .toString(QStringLiteral("HH:mm:ss.zzz")),
                                  QLatin1String(tag), message);
    QFile f(QDir::tempPath() + QStringLiteral("/DGscope-qt.log"));
    if (f.open(QIODevice::WriteOnly | QIODevice::Append | QIODevice::Text))
        f.write(line.toUtf8());
    std::fputs(line.toLocal8Bit().constData(), stderr);
    if (type == QtFatalMsg)
        std::abort();
}

#ifdef _WIN32
// Crash dump: an unhandled fault writes %TEMP%\DGscope-crash.dmp
// (MiniDumpNormal plus the thread list) and a line on stderr, so a crash
// outside gdb still leaves a stack to read. Open the dump with gdb or
// WinDbg next to build/DGscope.exe (built with -g).
LONG WINAPI writeCrashDump(EXCEPTION_POINTERS *info)
{
    wchar_t dir[MAX_PATH];
    const DWORD len = GetTempPathW(MAX_PATH, dir);
    if (len == 0 || len > MAX_PATH - 20)
        return EXCEPTION_CONTINUE_SEARCH;
    wchar_t path[MAX_PATH];
    lstrcpyW(path, dir);
    lstrcatW(path, L"DGscope-crash.dmp");
    HANDLE file = CreateFileW(path, GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS,
                              FILE_ATTRIBUTE_NORMAL, nullptr);
    if (file != INVALID_HANDLE_VALUE) {
        MINIDUMP_EXCEPTION_INFORMATION mei;
        mei.ThreadId = GetCurrentThreadId();
        mei.ExceptionPointers = info;
        mei.ClientPointers = FALSE;
        MiniDumpWriteDump(GetCurrentProcess(), GetCurrentProcessId(), file,
                          MINIDUMP_TYPE(MiniDumpNormal | MiniDumpWithThreadInfo),
                          &mei, nullptr, nullptr);
        CloseHandle(file);
    }
    std::fprintf(stderr, "! CRASH 0x%08lx at %p, dump in %%TEMP%%\\DGscope-crash.dmp\n",
                 info->ExceptionRecord->ExceptionCode,
                 info->ExceptionRecord->ExceptionAddress);
    return EXCEPTION_CONTINUE_SEARCH;
}
#endif

int runWindows(QApplication &app, QString autoPort, bool verbose, bool connectOnStartup,
               ButtonFeedback &buttonFeedback, std::unique_ptr<StartupSplash> splash)
{
    language::EnglishTranslator english;
    if (language::savedEnglish())
        app.installTranslator(&english);

    int result = 0;
    bool reopen = false;
    do {
        reopen = false;
        bool nextEnglish = false;
        {
            MainWindow win(autoPort, verbose, nullptr, connectOnStartup);
            QObject::connect(&win, &MainWindow::continuityChanged, &buttonFeedback, &ButtonFeedback::setContinuity);
            QObject::connect(&win, &MainWindow::languageChangeRequested, &win,
                             [&](bool useEnglish, const QString &port) {
                nextEnglish = useEnglish;
                autoPort = port;
                connectOnStartup = !port.isEmpty();
                reopen = true;
            });
            QObject::connect(&win, &MainWindow::closeAccepted, &app, [&app] { app.exit(0); });
            win.show();
            if (splash) {
                splash->finish(&win);
                splash.reset();
            }
            result = app.exec();
        }
        if (reopen) {
            buttonFeedback.setContinuity(false);
            if (nextEnglish)
                app.installTranslator(&english);
            else
                app.removeTranslator(&english);
        }
    } while (reopen);
    return result;
}

} // namespace

int main(int argc, char **argv)
{
    // GUI-subsystem stderr is block-buffered when redirected: logs were
    // lost on every crash/kill. Unbuffered from the start.
    std::setvbuf(stderr, nullptr, _IONBF, 0);
#ifdef _WIN32
    SetUnhandledExceptionFilter(writeCrashDump);
#endif
    qInstallMessageHandler(logMessage);

#if QT_VERSION < QT_VERSION_CHECK(6, 0, 0)
    // Qt 6 always scales for high DPI; Qt 5 only when asked.
    QApplication::setAttribute(Qt::AA_EnableHighDpiScaling);
    QApplication::setAttribute(Qt::AA_UseHighDpiPixmaps);
#endif
    QApplication app(argc, argv);
    app.setWindowIcon(QIcon(QStringLiteral(":/displays/app-icon.png")));
    QApplication::setApplicationDisplayName(QLatin1String(DGSCOPE_APP_NAME));
    QApplication::setApplicationName(QStringLiteral("zt703s")); // settings key, kept from the old name
    QApplication::setApplicationVersion(QStringLiteral("%1.0.%2")
                                            .arg(QLatin1String(DGSCOPE_VERSION))
                                            .arg(DGSCOPE_BUILD));
    QApplication::setOrganizationName(QStringLiteral("zoyi"));
    // Paint before font discovery, theme loading, panel construction and USB enumeration.
    auto splash = std::make_unique<StartupSplash>(language::savedEnglish());
    splash->show();
    app.processEvents(QEventLoop::ExcludeUserInputEvents);
    // Fusion renders every QSS rule; the native Windows and macOS styles fight them.
    QApplication::setStyle(QStyleFactory::create(QStringLiteral("Fusion")));
    QApplication::setFont(theme::sansFont());
    theme::apply(theme::saved());
    ButtonFeedback buttonFeedback;
    app.installEventFilter(&buttonFeedback);

    // DGscope [-v] [COMxx]  - -v mirrors console traffic to stderr; a port
    // name auto-connects at startup (test runs and scripted checks).
    QString autoPort;
    bool verbose = false;
    for (int i = 1; i < argc; ++i) {
        const QString arg = QString::fromLocal8Bit(argv[i]);
        if (arg == QLatin1String("-v") || arg == QLatin1String("--verbose"))
            verbose = true;
        else if (!arg.startsWith(QLatin1Char('-')))
            autoPort = arg;
    }

    return runWindows(app, autoPort, verbose, true, buttonFeedback, std::move(splash));
}
