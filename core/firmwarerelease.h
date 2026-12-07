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
// The newest release that offers a firmware asset for model. This is the
// cheap check used by the background notice: it does not require a Recovery
// asset or a SHA-256 digest, because nothing is downloaded. latestPair stays
// strict for the actual update.
Release latestFirmware(const QByteArray &response, const QString &model, bool stableOnly = true);
// Compare OpenOSC versions such as "0.23.3" and "0.24.0-rc1". A leading v or
// "OpenOSC" is ignored, as is build metadata after '+'. A stable release is
// newer than a pre-release with the same numeric version.
bool isNewerVersion(const QString &candidate, const QString &current);
bool allowedHost(const QUrl &url);

}
