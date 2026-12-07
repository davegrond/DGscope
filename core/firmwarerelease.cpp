#include "firmwarerelease.h"

#include <QCryptographicHash>
#include <QDateTime>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QRegularExpression>
#include <QStringList>
#include <QtPlugin>

#if defined(_WIN32) && !defined(ZOYI_SHARED_QT)
Q_IMPORT_PLUGIN(QSchannelBackend)
#endif

namespace firmwareRelease {

namespace {

bool parseVersion(const QString &input, QVector<int> *numbers, QString *prerelease)
{
    QString value = input.trimmed();
    if (value.startsWith(QLatin1String("OpenOSC"), Qt::CaseInsensitive))
        value = value.mid(7).trimmed();
    if (value.startsWith(QLatin1Char('v'), Qt::CaseInsensitive))
        value.remove(0, 1);
    const int build = value.indexOf(QLatin1Char('+'));
    if (build >= 0)
        value.truncate(build);
    const int dash = value.indexOf(QLatin1Char('-'));
    const QString core = dash < 0 ? value : value.left(dash);
    *prerelease = dash < 0 ? QString() : value.mid(dash + 1);
    if (core.isEmpty() || (dash >= 0 && prerelease->isEmpty()))
        return false;
    static const QRegularExpression allowed(QStringLiteral("^[A-Za-z0-9.-]+$"));
    if (!prerelease->isEmpty() && !allowed.match(*prerelease).hasMatch())
        return false;

    const auto parts = core.split(QLatin1Char('.'));
    if (parts.size() < 2 || parts.size() > 4)
        return false;
    numbers->clear();
    for (const auto &part : parts) {
        bool ok = false;
        const int number = part.toInt(&ok);
        if (!ok || number < 0 || part.isEmpty())
            return false;
        numbers->append(number);
    }
    return true;
}

int comparePrerelease(const QString &candidate, const QString &current)
{
    if (candidate == current)
        return 0;
    const auto a = candidate.split(QLatin1Char('.'));
    const auto b = current.split(QLatin1Char('.'));
    const int count = qMin(a.size(), b.size());
    for (int i = 0; i < count; ++i) {
        bool aNumber = false;
        bool bNumber = false;
        const int aValue = a.at(i).toInt(&aNumber);
        const int bValue = b.at(i).toInt(&bNumber);
        if (aNumber && bNumber) {
            if (aValue != bValue)
                return aValue < bValue ? -1 : 1;
        } else if (aNumber != bNumber) {
            return aNumber ? -1 : 1;
        } else {
            const int order = QString::compare(a.at(i), b.at(i), Qt::CaseSensitive);
            if (order != 0)
                return order < 0 ? -1 : 1;
        }
    }
    if (a.size() == b.size())
        return 0;
    return a.size() < b.size() ? -1 : 1;
}

} // namespace

bool allowedHost(const QUrl &url)
{
    if (url.scheme() != QLatin1String("https") || !url.userInfo().isEmpty() || url.port(443) != 443)
        return false;
    const auto host = url.host();
    return host == QLatin1String("api.github.com") || host == QLatin1String("github.com")
        || host == QLatin1String("release-assets.githubusercontent.com") || host == QLatin1String("objects.githubusercontent.com");
}

bool Asset::matches(const QByteArray &data) const
{
    return size > 0 && data.size() == size
        && QCryptographicHash::hash(data, QCryptographicHash::Sha256).toHex() == sha256;
}

bool isNewerVersion(const QString &candidate, const QString &current)
{
    QVector<int> candidateNumbers;
    QVector<int> currentNumbers;
    QString candidatePre;
    QString currentPre;
    if (!parseVersion(candidate, &candidateNumbers, &candidatePre)
        || !parseVersion(current, &currentNumbers, &currentPre))
        return false;

    const int count = qMax(candidateNumbers.size(), currentNumbers.size());
    for (int i = 0; i < count; ++i) {
        const int a = candidateNumbers.value(i, 0);
        const int b = currentNumbers.value(i, 0);
        if (a != b)
            return a > b;
    }
    if (candidatePre.isEmpty() || currentPre.isEmpty())
        return candidatePre.isEmpty() && !currentPre.isEmpty();
    return comparePrerelease(candidatePre, currentPre) > 0;
}

Release latestFirmware(const QByteArray &response, const QString &model, bool stableOnly)
{
    if (model != QLatin1String("ZT703S") && model != QLatin1String("ZT706S"))
        return {};
    const auto items = QJsonDocument::fromJson(response).array();
    static const QRegularExpression tag(QStringLiteral("^v([0-9]+\\.[0-9]+\\.[0-9]+(?:-[A-Za-z0-9.-]+)?)$"));
    Release result;
    QDateTime newest;
    for (const auto &item : items) {
        const auto release = item.toObject();
        if (release.value(QStringLiteral("draft")).toBool())
            continue;
        const bool prerelease = release.value(QStringLiteral("prerelease")).toBool();
        if (stableOnly && prerelease)
            continue;
        const auto timestamp = QDateTime::fromString(release.value(QStringLiteral("published_at")).toString(), Qt::ISODate);
        const auto releaseTag = release.value(QStringLiteral("tag_name")).toString();
        const auto version = tag.match(releaseTag);
        if (!version.hasMatch() || !timestamp.isValid() || (newest.isValid() && timestamp <= newest))
            continue;

        const auto firmwareName = QStringLiteral("OpenOSC-Firmware-%1-%2.OSC").arg(model, releaseTag);
        for (const auto &value : release.value(QStringLiteral("assets")).toArray()) {
            const auto asset = value.toObject();
            if (asset.value(QStringLiteral("name")).toString() != firmwareName)
                continue;
            const QUrl url(asset.value(QStringLiteral("browser_download_url")).toString());
            const auto path = QStringLiteral("/bve/OpenOSC/releases/download/%1/%2").arg(releaseTag, firmwareName);
            const int bytes = asset.value(QStringLiteral("size")).toInt();
            if (!allowedHost(url) || url.host() != QLatin1String("github.com")
                || url.path() != path || url.hasQuery() || url.hasFragment()
                || bytes <= 0 || bytes > 8 * 1024 * 1024)
                continue;
            result.version = version.captured(1);
            result.prerelease = prerelease;
            result.firmware = {firmwareName, url, {}, bytes};
            newest = timestamp;
            break;
        }
    }
    return result;
}

Release latestPair(const QByteArray &response, const QString &model)
{
    if (model != QLatin1String("ZT703S") && model != QLatin1String("ZT706S"))
        return {};
    const auto items = QJsonDocument::fromJson(response).array();
    static const QRegularExpression tag(QStringLiteral("^v([0-9]+\\.[0-9]+\\.[0-9]+(?:-[A-Za-z0-9.-]+)?)$"));
    static const QRegularExpression digest(QStringLiteral("^sha256:([a-fA-F0-9]{64})$"));
    Release result;
    QDateTime newest;
    for (const auto &item : items) {
        const auto release = item.toObject();
        if (release.value(QStringLiteral("draft")).toBool())
            continue;
        const auto timestamp = QDateTime::fromString(release.value(QStringLiteral("published_at")).toString(), Qt::ISODate);
        const auto releaseTag = release.value(QStringLiteral("tag_name")).toString();
        const auto version = tag.match(releaseTag);
        if (!version.hasMatch() || !timestamp.isValid() || (newest.isValid() && timestamp <= newest))
            continue;

        Release candidate;
        candidate.version = version.captured(1);
        candidate.prerelease = release.value(QStringLiteral("prerelease")).toBool();
        const auto recoveryName = QStringLiteral("OpenOSC-Recovery-%1-%2.ZTK").arg(model, releaseTag);
        const auto firmwareName = QStringLiteral("OpenOSC-Firmware-%1-%2.OSC").arg(model, releaseTag);
        for (const auto &value : release.value(QStringLiteral("assets")).toArray()) {
            const auto asset = value.toObject();
            const auto name = asset.value(QStringLiteral("name")).toString();
            if (name != recoveryName && name != firmwareName)
                continue;
            const auto hash = digest.match(asset.value(QStringLiteral("digest")).toString());
            const QUrl url(asset.value(QStringLiteral("browser_download_url")).toString());
            const auto path = QStringLiteral("/bve/OpenOSC/releases/download/%1/%2").arg(releaseTag, name);
            const int bytes = asset.value(QStringLiteral("size")).toInt();
            if (!hash.hasMatch() || !allowedHost(url) || url.host() != QLatin1String("github.com")
                || url.path() != path || url.hasQuery() || url.hasFragment() || bytes <= 0 || bytes > 8 * 1024 * 1024)
                continue;
            auto &target = name == recoveryName ? candidate.recovery : candidate.firmware;
            target = {name, url, hash.captured(1).toLatin1().toLower(), bytes};
        }
        if (candidate.recovery.size && candidate.firmware.size) {
            newest = timestamp;
            result = std::move(candidate);
        }
    }
    return result;
}

}
