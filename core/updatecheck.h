#pragma once

#include <QString>

// Version handling for the daily "new release" notice. Free of widgets and
// network code so the regression tests can cover it directly.
namespace updatecheck {

// "1.0-windows" or "beta-1.27-windows" -> "1.0" / "1.27"; any other tag -> empty.
QString versionFromTag(const QString &tag);

// Build number from a release body's "Build: `1.0.0+release.161`" line, or 0.
int buildFromBody(const QString &body);

// True when candidate is a later build than current.
bool isNewerBuild(int candidate, int current);

} // namespace updatecheck
