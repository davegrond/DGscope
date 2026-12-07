#pragma once

#include <QByteArray>
#include <QString>

// Writes a theme to the meter over its OpenOSC Recovery drive. The firmware
// keeps the active appearance in settings.json: display.theme is "custom" or
// "builtin", and remember_plot only belongs to the builtin variants. Writing
// therefore updates both openosc/UI/theme.json and openosc/SETTINGS/settings.json,
// keeps a .bak of each file and reads both back before reporting success.
namespace meterTheme {

enum class Result {
    Saved,
    InvalidTheme,
    MissingFolders,
    MissingSettings,
    InvalidSettings,
    WriteFailed,
    VerifyFailed,
    RestoreFailed,
};

// root is the mounted Recovery volume. detail receives a path or Qt error
// string for the caller to show next to its own message.
Result write(const QString &root, const QByteArray &theme, QString *detail = nullptr);

} // namespace meterTheme
