#pragma once

#include <QString>

// Version handling for the daily "new release" notice. Free of widgets and
// network code so the regression tests can cover it directly.
namespace updatecheck {

// "1.0-windows" -> "1.0"; a beta or unrelated tag -> empty.
QString versionFromTag(const QString &tag);

// True when candidate is a later stable X.Y version than current.
bool isNewerVersion(const QString &candidate, const QString &current);

} // namespace updatecheck
