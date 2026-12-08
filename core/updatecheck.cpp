#include "updatecheck.h"

#include <QRegularExpression>

namespace updatecheck {

QString versionFromTag(const QString &tag)
{
    static const QRegularExpression pattern(
        QStringLiteral("\\A(\\d+)\\.(\\d+)-windows\\z"));
    const auto match = pattern.match(tag);
    if (!match.hasMatch())
        return {};
    return match.captured(1) + QLatin1Char('.') + match.captured(2);
}

bool isNewerVersion(const QString &candidate, const QString &current)
{
    static const QRegularExpression pattern(
        QStringLiteral("\\A(\\d+)\\.(\\d+)\\z"));
    const auto a = pattern.match(candidate);
    const auto b = pattern.match(current);
    if (!a.hasMatch() || !b.hasMatch())
        return false;
    const int candidateMajor = a.captured(1).toInt();
    const int candidateMinor = a.captured(2).toInt();
    const int currentMajor = b.captured(1).toInt();
    const int currentMinor = b.captured(2).toInt();
    if (candidateMajor != currentMajor)
        return candidateMajor > currentMajor;
    return candidateMinor > currentMinor;
}

} // namespace updatecheck
