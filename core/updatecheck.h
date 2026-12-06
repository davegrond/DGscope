#pragma once

#include <QString>

// Version handling for the daily "new beta" notice. Free of widgets and
// network code so the regression tests can cover it directly.
namespace updatecheck {

// "beta-1.27-windows" -> "1.27"; any other tag -> empty.
QString versionFromTag(const QString &tag);

// True when candidate is a later major.minor than current.
bool isNewer(const QString &candidate, const QString &current);

} // namespace updatecheck
