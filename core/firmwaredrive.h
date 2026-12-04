#pragma once

#include <QByteArray>
#include <QList>
#include <QString>

namespace firmwareDrive {

enum class Mode { Factory, Recovery };

struct Volume {
    Mode mode;
    QString root;
    QString folder;
    QString identity;
};

enum class CopyResult { Saved, AlreadyPresent, Conflict, Failed };

QList<Volume> mountedVolumes();
CopyResult copy(const Volume &volume, const QString &name, const QByteArray &data);
QString saveScreenshot(const Volume &volume, const QString &sourceBaseName, const QByteArray &png);

}
