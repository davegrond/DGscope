#include "updatecheck.h"

#include <QRegularExpression>
#include <QStringList>

namespace updatecheck {

QString versionFromTag(const QString &tag)
{
    static const QRegularExpression pattern(QStringLiteral("\\Abeta-(\\d+)\\.(\\d+)-windows\\z"));
    const auto match = pattern.match(tag);
    if (!match.hasMatch())
        return {};
    return match.captured(1) + QLatin1Char('.') + match.captured(2);
}

bool isNewer(const QString &candidate, const QString &current)
{
    const QStringList next = candidate.split(QLatin1Char('.'));
    const QStringList known = current.split(QLatin1Char('.'));
    if (next.size() != 2 || known.size() != 2)
        return false;
    bool nextOk = false;
    bool knownOk = false;
    const int nextMajor = next[0].toInt(&nextOk);
    const int nextMinor = next[1].toInt(&nextOk);
    const int knownMajor = known[0].toInt(&knownOk);
    const int knownMinor = known[1].toInt(&knownOk);
    if (!nextOk || !knownOk)
        return false;
    return nextMajor != knownMajor ? nextMajor > knownMajor : nextMinor > knownMinor;
}

} // namespace updatecheck
