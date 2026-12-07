#include "metertheme.h"

#include "firmwaredrive.h"

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonDocument>
#include <QJsonObject>
#include <QSaveFile>

namespace meterTheme {
namespace {

constexpr qint64 kMaxSettingsBytes = 64 * 1024;
constexpr qint64 kMaxSnapshotBytes = 4 * 1024;
constexpr int kMaxThemeBytes = 10240;

bool readFile(const QString &path, qint64 limit, QByteArray *bytes)
{
    const QFileInfo info(path);
    if (info.isSymLink() || !info.isFile() || info.size() > limit)
        return false;
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly))
        return false;
    *bytes = file.read(limit + 1);
    return file.error() == QFileDevice::NoError && bytes->size() <= limit;
}

bool writeFile(const QString &path, const QByteArray &bytes, QString *detail)
{
    QSaveFile file(path);
    if (!file.open(QIODevice::WriteOnly) || file.write(bytes) != bytes.size() || !file.commit()) {
        if (detail)
            *detail = file.errorString();
        return false;
    }
    return true;
}

// settings.json is the firmware's whole configuration. Only the display
// object is touched, but the file is refused as a whole when its shape is not
// one OpenOSC understands.
bool readSettings(const QByteArray &input, QJsonObject *root, QJsonObject *display)
{
    const auto document = QJsonDocument::fromJson(input);
    if (!document.isObject())
        return false;
    auto object = document.object();
    if (object.value(QStringLiteral("schema")).toDouble() != 1.0)
        return false;
    const auto displayValue = object.value(QStringLiteral("display"));
    if (!displayValue.isUndefined() && !displayValue.isObject())
        return false;
    auto displayObject = displayValue.toObject();
    const auto theme = displayObject.value(QStringLiteral("theme"));
    if (!theme.isUndefined()
        && (!theme.isString()
            || (theme.toString() != QLatin1String("custom")
                && theme.toString() != QLatin1String("builtin"))))
        return false;
    const auto remember = displayObject.value(QStringLiteral("remember_plot"));
    if (!remember.isUndefined() && !remember.isBool())
        return false;
    *root = object;
    *display = displayObject;
    return true;
}

// The firmware writes display.theme as "builtin" or "custom" and only keeps
// remember_plot with the builtin variants. Anything else makes OpenOSC refuse
// the whole settings file, so a damaged file is never patched.
bool patchSettings(const QByteArray &input, QByteArray *output)
{
    QJsonObject root;
    QJsonObject display;
    if (!readSettings(input, &root, &display))
        return false;
    display.insert(QStringLiteral("theme"), QStringLiteral("custom"));
    display.remove(QStringLiteral("remember_plot"));
    root.insert(QStringLiteral("display"), display);
    *output = QJsonDocument(root).toJson(QJsonDocument::Indented);
    return true;
}

bool validTheme(const QByteArray &theme)
{
    const auto document = QJsonDocument::fromJson(theme);
    return theme.size() <= kMaxThemeBytes && document.isObject()
        && document.object().value(QStringLiteral("schema")).toDouble() == 1.0;
}

QByteArray snapshotBytes(const QJsonObject &display)
{
    QJsonObject saved;
    if (display.contains(QStringLiteral("theme")))
        saved.insert(QStringLiteral("theme"), display.value(QStringLiteral("theme")));
    if (display.contains(QStringLiteral("remember_plot")))
        saved.insert(QStringLiteral("remember_plot"), display.value(QStringLiteral("remember_plot")));
    QJsonObject root;
    root.insert(QStringLiteral("schema"), 1);
    root.insert(QStringLiteral("display"), saved);
    return QJsonDocument(root).toJson(QJsonDocument::Indented);
}

bool readSnapshot(const QByteArray &input, QJsonObject *display)
{
    const auto document = QJsonDocument::fromJson(input);
    if (!document.isObject())
        return false;
    const auto root = document.object();
    if (root.value(QStringLiteral("schema")).toDouble() != 1.0)
        return false;
    const auto value = root.value(QStringLiteral("display"));
    if (!value.isUndefined() && !value.isObject())
        return false;
    auto object = value.toObject();
    const auto theme = object.value(QStringLiteral("theme"));
    if (!theme.isUndefined()
        && (!theme.isString()
            || (theme.toString() != QLatin1String("custom")
                && theme.toString() != QLatin1String("builtin"))))
        return false;
    const auto remember = object.value(QStringLiteral("remember_plot"));
    if (!remember.isUndefined() && !remember.isBool())
        return false;
    *display = object;
    return true;
}

bool restoreFile(const QString &path, const QByteArray &bytes, bool existed)
{
    if (!existed)
        return !QFileInfo::exists(path) || QFile::remove(path);
    return writeFile(path, bytes, nullptr);
}

bool readSnapshotOrFallback(const QString &settingsPath, QJsonObject *display, bool *found)
{
    const auto snapshotPath = settingsPath + QStringLiteral(".dgscope");
    *found = false;
    if (QFileInfo::exists(snapshotPath)) {
        QByteArray bytes;
        if (!readFile(snapshotPath, kMaxSnapshotBytes, &bytes) || !readSnapshot(bytes, display))
            return false;
        *found = true;
        return true;
    }

    // Before the snapshot existed, a .bak made by the previous version may
    // still describe a builtin state. It is only used when it is unambiguous.
    QByteArray backup;
    if (!readFile(settingsPath + QStringLiteral(".bak"), kMaxSettingsBytes, &backup))
        return true;
    QJsonObject root;
    QJsonObject backupDisplay;
    if (!readSettings(backup, &root, &backupDisplay))
        return true;
    if (backupDisplay.value(QStringLiteral("theme")).toString() == QLatin1String("builtin")) {
        *display = backupDisplay;
        *found = true;
    }
    return true;
}

} // namespace

Result write(const QString &root, const QByteArray &theme, QString *detail)
{
    const auto settingsFolder = firmwareDrive::checkedFolder(
        root, {QStringLiteral("openosc"), QStringLiteral("SETTINGS")});
    const auto themeFolder = firmwareDrive::checkedFolder(
        root, {QStringLiteral("openosc"), QStringLiteral("UI")});
    if (settingsFolder.isEmpty() || themeFolder.isEmpty()) {
        if (detail)
            *detail = root;
        return Result::MissingFolders;
    }

    const auto settingsPath = QDir(settingsFolder).filePath(QStringLiteral("settings.json"));
    const auto themePath = QDir(themeFolder).filePath(QStringLiteral("theme.json"));

    if (!validTheme(theme)) {
        if (detail)
            *detail = themePath;
        return Result::InvalidTheme;
    }

    QByteArray previousSettings;
    if (!readFile(settingsPath, kMaxSettingsBytes, &previousSettings)) {
        if (detail)
            *detail = settingsPath;
        return Result::MissingSettings;
    }
    QByteArray patched;
    if (!patchSettings(previousSettings, &patched)) {
        if (detail)
            *detail = settingsPath;
        return Result::InvalidSettings;
    }

    const auto snapshotPath = settingsPath + QStringLiteral(".dgscope");
    if (QFileInfo::exists(snapshotPath)) {
        QByteArray snapshot;
        if (!readFile(snapshotPath, kMaxSnapshotBytes, &snapshot)) {
            if (detail)
                *detail = snapshotPath;
            return Result::InvalidBackup;
        }
        QJsonObject ignored;
        if (!readSnapshot(snapshot, &ignored)) {
            if (detail)
                *detail = snapshotPath;
            return Result::InvalidBackup;
        }
    } else {
        QJsonObject settingsRoot;
        QJsonObject display;
        if (!readSettings(previousSettings, &settingsRoot, &display)) {
            if (detail)
                *detail = settingsPath;
            return Result::InvalidSettings;
        }
        if (!writeFile(snapshotPath, snapshotBytes(display), detail))
            return Result::WriteFailed;
    }

    const bool hadTheme = QFileInfo(themePath).isFile();
    QByteArray previousTheme;
    if (hadTheme && !readFile(themePath, kMaxThemeBytes, &previousTheme)) {
        if (detail)
            *detail = themePath;
        return Result::WriteFailed;
    }

    // Keep the state before this write next to the files. The meter keeps
    // SETCOPY/settings.json and its own *.previous.json, but a .bak travels
    // with the drive and is easy to find.
    if (!writeFile(settingsPath + QStringLiteral(".bak"), previousSettings, detail)
        || (hadTheme && !writeFile(themePath + QStringLiteral(".bak"), previousTheme, detail)))
        return Result::WriteFailed;

    const auto rollback = [&] {
        bool ok = restoreFile(settingsPath, previousSettings, true);
        ok = restoreFile(themePath, previousTheme, hadTheme) && ok;
        return ok;
    };

    if (!writeFile(themePath, theme, detail) || !writeFile(settingsPath, patched, detail)) {
        if (!rollback())
            return Result::RestoreFailed;
        return Result::WriteFailed;
    }

    QByteArray readBackTheme, readBackSettings;
    if (!readFile(themePath, kMaxThemeBytes, &readBackTheme) || readBackTheme != theme
        || !readFile(settingsPath, kMaxSettingsBytes, &readBackSettings)
        || QJsonDocument::fromJson(readBackSettings) != QJsonDocument::fromJson(patched)) {
        if (detail)
            *detail = settingsPath;
        if (!rollback())
            return Result::RestoreFailed;
        return Result::VerifyFailed;
    }

    return Result::Saved;
}

Result restoreBuiltin(const QString &root, QString *detail)
{
    const auto settingsFolder = firmwareDrive::checkedFolder(
        root, {QStringLiteral("openosc"), QStringLiteral("SETTINGS")});
    const auto themeFolder = firmwareDrive::checkedFolder(
        root, {QStringLiteral("openosc"), QStringLiteral("UI")});
    if (settingsFolder.isEmpty() || themeFolder.isEmpty()) {
        if (detail)
            *detail = root;
        return Result::MissingFolders;
    }

    const auto settingsPath = QDir(settingsFolder).filePath(QStringLiteral("settings.json"));
    QByteArray current;
    if (!readFile(settingsPath, kMaxSettingsBytes, &current)) {
        if (detail)
            *detail = settingsPath;
        return Result::MissingSettings;
    }
    QJsonObject settingsRoot;
    QJsonObject display;
    if (!readSettings(current, &settingsRoot, &display)) {
        if (detail)
            *detail = settingsPath;
        return Result::InvalidSettings;
    }

    QJsonObject saved;
    bool found = false;
    if (!readSnapshotOrFallback(settingsPath, &saved, &found)) {
        if (detail)
            *detail = settingsPath + QStringLiteral(".dgscope");
        return Result::InvalidBackup;
    }
    display.insert(QStringLiteral("theme"), QStringLiteral("builtin"));
    if (found && saved.contains(QStringLiteral("remember_plot")))
        display.insert(QStringLiteral("remember_plot"), saved.value(QStringLiteral("remember_plot")));
    else
        display.remove(QStringLiteral("remember_plot"));
    settingsRoot.insert(QStringLiteral("display"), display);
    const auto patched = QJsonDocument(settingsRoot).toJson(QJsonDocument::Indented);

    if (!writeFile(settingsPath + QStringLiteral(".bak"), current, detail))
        return Result::WriteFailed;
    if (!writeFile(settingsPath, patched, detail)) {
        if (!restoreFile(settingsPath, current, true))
            return Result::RestoreFailed;
        return Result::WriteFailed;
    }

    QByteArray readBack;
    if (!readFile(settingsPath, kMaxSettingsBytes, &readBack)
        || QJsonDocument::fromJson(readBack) != QJsonDocument::fromJson(patched)) {
        if (detail)
            *detail = settingsPath;
        if (!restoreFile(settingsPath, current, true))
            return Result::RestoreFailed;
        return Result::VerifyFailed;
    }
    return Result::Saved;
}

Result restorePrevious(const QString &root, QString *detail)
{
    const auto settingsFolder = firmwareDrive::checkedFolder(
        root, {QStringLiteral("openosc"), QStringLiteral("SETTINGS")});
    const auto themeFolder = firmwareDrive::checkedFolder(
        root, {QStringLiteral("openosc"), QStringLiteral("UI")});
    if (settingsFolder.isEmpty() || themeFolder.isEmpty()) {
        if (detail)
            *detail = root;
        return Result::MissingFolders;
    }

    const auto settingsPath = QDir(settingsFolder).filePath(QStringLiteral("settings.json"));
    const auto themePath = QDir(themeFolder).filePath(QStringLiteral("theme.json"));
    const auto settingsBackupPath = settingsPath + QStringLiteral(".bak");
    const auto themeBackupPath = themePath + QStringLiteral(".bak");

    QByteArray currentSettings;
    if (!readFile(settingsPath, kMaxSettingsBytes, &currentSettings)) {
        if (detail)
            *detail = settingsPath;
        return Result::MissingSettings;
    }
    QByteArray backupSettings;
    if (!readFile(settingsBackupPath, kMaxSettingsBytes, &backupSettings)) {
        if (detail)
            *detail = settingsBackupPath;
        return Result::NoBackup;
    }
    QJsonObject backupRoot;
    QJsonObject backupDisplay;
    if (!readSettings(backupSettings, &backupRoot, &backupDisplay)) {
        if (detail)
            *detail = settingsBackupPath;
        return Result::InvalidBackup;
    }

    const bool hadTheme = QFileInfo(themePath).isFile();
    QByteArray currentTheme;
    if (hadTheme && !readFile(themePath, kMaxThemeBytes, &currentTheme)) {
        if (detail)
            *detail = themePath;
        return Result::WriteFailed;
    }
    const bool hasThemeBackup = QFileInfo(themeBackupPath).isFile();
    QByteArray backupTheme;
    if (hasThemeBackup
        && (!readFile(themeBackupPath, kMaxThemeBytes, &backupTheme) || !validTheme(backupTheme))) {
        if (detail)
            *detail = themeBackupPath;
        return Result::InvalidBackup;
    }

    const auto rollback = [&] {
        bool ok = restoreFile(settingsPath, currentSettings, true);
        ok = restoreFile(themePath, currentTheme, hadTheme) && ok;
        return ok;
    };

    if (!writeFile(settingsPath, backupSettings, detail)
        || (hasThemeBackup && !writeFile(themePath, backupTheme, detail))) {
        if (!rollback())
            return Result::RestoreFailed;
        return Result::WriteFailed;
    }

    QByteArray readBackSettings, readBackTheme;
    if (!readFile(settingsPath, kMaxSettingsBytes, &readBackSettings)
        || QJsonDocument::fromJson(readBackSettings) != QJsonDocument::fromJson(backupSettings)
        || (hasThemeBackup
            && (!readFile(themePath, kMaxThemeBytes, &readBackTheme) || readBackTheme != backupTheme))) {
        if (detail)
            *detail = settingsPath;
        if (!rollback())
            return Result::RestoreFailed;
        return Result::VerifyFailed;
    }
    return Result::Saved;
}

} // namespace meterTheme
