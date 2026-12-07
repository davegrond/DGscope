#pragma once

#include <QByteArray>
#include <QString>

// Writes a theme to the meter over its OpenOSC Recovery drive. The firmware
// keeps the active appearance in settings.json: display.theme is "custom" or
// "builtin", and remember_plot only belongs to the builtin variants. Writing
// therefore updates both openosc/UI/theme.json and openosc/SETTINGS/settings.json,
// keeps a .bak of each file and reads both back before reporting success.
// The first write also records the pre-custom display settings in a small
// settings.json.dgscope snapshot, so the built-in appearance can be restored
// after any number of custom writes. The snapshot is a plain JSON object and
// is never rewritten once it exists.
namespace meterTheme {

enum class Result {
    Saved,
    InvalidTheme,
    InvalidBackup,
    NoBackup,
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

// Restore display.theme to "builtin" and put back the remember_plot value
// recorded before the first custom write. theme.json is left in place.
Result restoreBuiltin(const QString &root, QString *detail = nullptr);

// Restore the state from settings.json.bak and, when present, theme.json.bak.
// This is a one-step undo: the backups are not consumed.
Result restorePrevious(const QString &root, QString *detail = nullptr);

} // namespace meterTheme
