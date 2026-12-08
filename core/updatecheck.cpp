#include "updatecheck.h"

#include <QRegularExpression>

namespace updatecheck {

QString versionFromTag(const QString &tag)
{
    static const QRegularExpression pattern(
        QStringLiteral("\\A(?:beta-)?(\\d+)\\.(\\d+)-windows\\z"));
    const auto match = pattern.match(tag);
    if (!match.hasMatch())
        return {};
    return match.captured(1) + QLatin1Char('.') + match.captured(2);
}

int buildFromBody(const QString &body)
{
    static const QRegularExpression line(QStringLiteral("Build: `([^`]+)`"));
    const auto match = line.match(body);
    if (!match.hasMatch())
        return 0;
    static const QRegularExpression digits(QStringLiteral("(\\d+)\\z"));
    const auto number = digits.match(match.captured(1));
    if (!number.hasMatch())
        return 0;
    bool ok = false;
    const int build = number.captured(1).toInt(&ok);
    return ok ? build : 0;
}

bool isNewerBuild(int candidate, int current)
{
    return candidate > current;
}

} // namespace updatecheck
