#pragma once

#include <QByteArray>
#include <QString>
#include <QUrl>

namespace firmwareRelease {

struct Asset {
    QString name;
    QUrl url;
    QByteArray sha256;
    int size = 0;
    bool matches(const QByteArray &data) const;
};

struct Release {
    QString version;
    bool prerelease = false;
    Asset recovery, firmware;
};

Release latestPair(const QByteArray &response, const QString &model);
bool allowedHost(const QUrl &url);

}
