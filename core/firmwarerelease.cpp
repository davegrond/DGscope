#include "firmwarerelease.h"

#include <QCryptographicHash>
#include <QDateTime>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QRegularExpression>
#include <QtPlugin>

#if defined(_WIN32) && !defined(ZOYI_SHARED_QT)
Q_IMPORT_PLUGIN(QSchannelBackend)
#endif

namespace firmwareRelease {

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
