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

// The firmware writes display.theme as "builtin" or "custom" and only keeps
// remember_plot with the builtin variants. Anything else makes OpenOSC refuse
// the whole settings file, so a damaged file is never patched.
bool patchSettings(const QByteArray &input, QByteArray *output)
{
    const auto document = QJsonDocument::fromJson(input);
    if (!document.isObject())
        return false;
    auto root = document.object();
    if (root.value(QStringLiteral("schema")).toDouble() != 1.0)
        return false;
    const auto displayValue = root.value(QStringLiteral("display"));
    if (!displayValue.isUndefined() && !displayValue.isObject())
        return false;
    auto display = displayValue.toObject();
    const auto theme = display.value(QStringLiteral("theme"));
    if (!theme.isUndefined()
        && (!theme.isString()
            || (theme.toString() != QLatin1String("custom")
                && theme.toString() != QLatin1String("builtin"))))
        return false;
    display.insert(QStringLiteral("theme"), QStringLiteral("custom"));
    display.remove(QStringLiteral("remember_plot"));
    root.insert(QStringLiteral("display"), display);
    *output = QJsonDocument(root).toJson(QJsonDocument::Indented);
    return true;
}

bool restoreFile(const QString &path, const QByteArray &bytes, bool existed)
{
    if (!existed)
        return !QFileInfo::exists(path) || QFile::remove(path);
    return writeFile(path, bytes, nullptr);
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

    const auto themeDocument = QJsonDocument::fromJson(theme);
    if (theme.size() > kMaxThemeBytes || !themeDocument.isObject()
        || themeDocument.object().value(QStringLiteral("schema")).toDouble() != 1.0) {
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

} // namespace meterTheme
