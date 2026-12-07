#pragma once

#include <QByteArray>
#include <QList>
#include <QString>
#include <QStringList>

namespace firmwareDrive {

enum class Mode { Factory, Recovery };

struct Volume {
    Mode mode;
    QString root;
    QString folder;
    QString identity;
};

enum class CopyResult { Saved, AlreadyPresent, Conflict, Failed };

// The canonical folder under root after following each component, or empty
// when one is missing, a symlink, or resolves outside its parent.
QString checkedFolder(const QString &root, const QStringList &components);
QList<Volume> mountedVolumes();
CopyResult copy(const Volume &volume, const QString &name, const QByteArray &data);
QString saveScreenshot(const Volume &volume, const QString &sourceBaseName, const QByteArray &png);

}
