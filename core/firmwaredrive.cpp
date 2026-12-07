#include "firmwaredrive.h"

#include <QDir>
#include <QFileInfo>
#include <QRegularExpression>
#include <QSaveFile>
#include <QStorageInfo>
#include <QTemporaryFile>

#ifdef Q_OS_WIN
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <winioctl.h>
#include <ntddstor.h>
#include <cstddef>
#include <cstring>
#endif

namespace firmwareDrive {

QString checkedFolder(const QString &root, const QStringList &components)
{
    QString current = root;
    for (const auto &component : components) {
        const QFileInfo next(QDir(current).filePath(component));
        if (!next.isDir() || next.isSymLink() || next.canonicalFilePath().isEmpty()
            || QFileInfo(next.canonicalFilePath()).absolutePath().compare(current, Qt::CaseInsensitive) != 0)
            return {};
        current = next.canonicalFilePath();
    }
    return current;
}

namespace {

QString targetFolder(const QString &root, Mode mode)
{
    return mode == Mode::Factory ? checkedFolder(root, {QStringLiteral("firmware")})
        : checkedFolder(root, {QStringLiteral("openosc"), QStringLiteral("UPDATE")});
}

#ifdef Q_OS_WIN
struct UsbIdentity {
    bool usb = false;
    bool recovery = false;
};

HANDLE openDevice(const QString &name)
{
    return CreateFileW(reinterpret_cast<LPCWSTR>(name.utf16()), 0,
                       FILE_SHARE_READ | FILE_SHARE_WRITE, nullptr, OPEN_EXISTING, 0, nullptr);
}

UsbIdentity queryIdentity(HANDLE handle)
{
    if (handle == INVALID_HANDLE_VALUE)
        return {};
    STORAGE_PROPERTY_QUERY query{};
    query.PropertyId = StorageDeviceProperty;
    query.QueryType = PropertyStandardQuery;
    alignas(STORAGE_DEVICE_DESCRIPTOR) char output[4096]{};
    DWORD length = 0;
    if (!DeviceIoControl(handle, IOCTL_STORAGE_QUERY_PROPERTY, &query, sizeof query,
                         output, sizeof output, &length, nullptr)
        || length < offsetof(STORAGE_DEVICE_DESCRIPTOR, RawDeviceProperties))
        return {};
    const auto *descriptor = reinterpret_cast<const STORAGE_DEVICE_DESCRIPTOR *>(output);
    const auto text = [&output, length](DWORD offset) -> QByteArray {
        if (!offset || offset >= length)
            return {};
        const auto *first = output + offset;
        const auto *end = static_cast<const char *>(std::memchr(first, 0, length - offset));
        return end ? QByteArray(first, int(end - first)).trimmed() : QByteArray();
    };
    const auto product = (text(descriptor->VendorIdOffset) + ' ' + text(descriptor->ProductIdOffset)).simplified();
    return {descriptor->BusType == BusTypeUsb, product.toLower() == "openosc recovery flash"};
}

UsbIdentity diskIdentity(const QString &root)
{
    if (root.size() != 3 || root.at(1) != QLatin1Char(':'))
        return {};
    const auto handle = openDevice(QStringLiteral("\\\\.\\") + root.left(2));
    if (handle == INVALID_HANDLE_VALUE)
        return {};
    auto identity = queryIdentity(handle);
    if (!identity.usb) {
        STORAGE_DEVICE_NUMBER number{};
        DWORD length = 0;
        if (DeviceIoControl(handle, IOCTL_STORAGE_GET_DEVICE_NUMBER, nullptr, 0,
                            &number, sizeof number, &length, nullptr) && length == sizeof number
            && number.DeviceType == FILE_DEVICE_DISK) {
            const auto disk = openDevice(QStringLiteral("\\\\.\\PhysicalDrive%1").arg(number.DeviceNumber));
            if (disk != INVALID_HANDLE_VALUE) {
                identity = queryIdentity(disk);
                CloseHandle(disk);
            }
        }
    }
    CloseHandle(handle);
    return identity;
}
#endif

}

QList<Volume> mountedVolumes()
{
    QList<Volume> found;
#ifdef Q_OS_WIN
    for (const auto &storage : QStorageInfo::mountedVolumes()) {
        if (!storage.isReady() || !storage.isValid() || storage.isReadOnly())
            continue;
        const auto root = QFileInfo(storage.rootPath()).canonicalFilePath();
        if (root.isEmpty())
            continue;
        const bool flash = storage.name().compare(QLatin1String("FLASH"), Qt::CaseInsensitive) == 0;
        const QString recoveryFolder = targetFolder(root, Mode::Recovery);
        if (!flash && recoveryFolder.isEmpty())
            continue;
        const auto disk = diskIdentity(root);
        if (!disk.usb)
            continue;
        const auto mode = disk.recovery ? Mode::Recovery : Mode::Factory;
        const auto folder = disk.recovery ? recoveryFolder : flash ? targetFolder(root, mode) : QString();
        if (!folder.isEmpty())
            found.append(Volume{mode, root, folder, root.toUpper() + QString::fromLocal8Bit(storage.device())});
    }
#endif
    return found;
}

CopyResult copy(const Volume &volume, const QString &name, const QByteArray &data)
{
    const auto folder = targetFolder(volume.root, volume.mode);
    if (folder.isEmpty() || folder != volume.folder || data.isEmpty() || QFileInfo(name).fileName() != name)
        return CopyResult::Failed;
    const QDir directory(folder);
    const auto path = directory.filePath(name);
    if (volume.mode == Mode::Factory) {
        for (const auto &item : directory.entryInfoList(QDir::Files | QDir::Hidden)) {
            if (item.suffix().compare(QLatin1String("ZTK"), Qt::CaseInsensitive) == 0
                && item.fileName().compare(name, Qt::CaseInsensitive) != 0)
                return CopyResult::Conflict;
        }
    }
    const QFileInfo existing(path);
    if (existing.isSymLink())
        return CopyResult::Conflict;
    if (existing.exists()) {
        QFile file(path);
        if (file.open(QIODevice::ReadOnly) && file.size() == data.size() && file.readAll() == data)
            return CopyResult::AlreadyPresent;
        return CopyResult::Conflict;
    }
    QSaveFile file(path);
    if (!file.open(QIODevice::WriteOnly) || file.write(data) != data.size() || !file.commit())
        return CopyResult::Failed;
    return CopyResult::Saved;
}

QString saveScreenshot(const Volume &volume, const QString &sourceBaseName, const QByteArray &png)
{
    if (volume.mode != Mode::Recovery || png.isEmpty() || volume.folder.isEmpty()
        || targetFolder(volume.root, Mode::Recovery) != volume.folder)
        return {};

    const QString openosc = checkedFolder(volume.root, {QStringLiteral("openosc")});
    if (openosc.isEmpty())
        return {};
    const auto screenshots = QStringLiteral("SCREENSHOTS");
    const QFileInfo target(QDir(openosc).filePath(screenshots));
    if (!target.exists() && !target.isSymLink())
        QDir(openosc).mkdir(screenshots);
    const auto folder = checkedFolder(openosc, {screenshots});
    if (folder.isEmpty())
        return {};

    static const QRegularExpression unsupported(QStringLiteral("[^A-Za-z0-9_-]+"));
    QString baseName = sourceBaseName.left(120).replace(unsupported, QStringLiteral("-"));
    if (baseName.isEmpty())
        baseName = QStringLiteral("image");
    baseName += QStringLiteral("-openosc");

    const QDir directory(folder);
    QTemporaryFile pending(directory.filePath(QStringLiteral(".dgscope-XXXXXX.tmp")));
    bool staged = false;
    for (int attempt = 1; attempt <= 100; ++attempt) {
        const auto suffix = attempt == 1 ? QString() : QStringLiteral("-%1").arg(attempt);
        const auto name = baseName + suffix + QStringLiteral(".png");
        const auto path = directory.filePath(name);
        const QFileInfo existing(path);
        if (existing.isSymLink())
            continue;
        if (existing.exists()) {
            QFile file(path);
            if (existing.isFile() && file.open(QIODevice::ReadOnly) && file.size() == png.size()
                && file.readAll() == png)
                return name;
            continue;
        }
        if (!staged) {
            if (!pending.open() || pending.write(png) != png.size() || !pending.flush())
                return {};
            pending.close();
            staged = true;
        }
        // QTemporaryFile renames on the same volume without replacing an existing file.
        if (pending.rename(path)) {
            pending.setAutoRemove(false);
            return name;
        }
        const QFileInfo afterRename(path);
        if (!afterRename.exists() && !afterRename.isSymLink())
            return {};
    }
    return {};
}

}
