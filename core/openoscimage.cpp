#include "openoscimage.h"

#include <QImageReader>
#include <QPainter>
#include <QtEndian>
#include <QtPlugin>

#include <cstring>
#include <zlib.h>

#if defined(_WIN32) && !defined(ZOYI_SHARED_QT)
Q_IMPORT_PLUGIN(QJpegPlugin)
#endif

namespace openoscImage {
namespace {

void appendWord(QByteArray &bytes, quint32 value)
{
    const quint32 bigEndian = qToBigEndian(value);
    bytes.append(reinterpret_cast<const char *>(&bigEndian), sizeof bigEndian);
}

void appendChunk(QByteArray &png, const char *type, const QByteArray &data)
{
    appendWord(png, quint32(data.size()));
    const auto start = png.size();
    png.append(type, 4);
    png.append(data);
    appendWord(png, quint32(crc32(0, reinterpret_cast<const Bytef *>(png.constData() + start),
                                 uInt(4 + data.size()))));
}

} // namespace

QImage load(const QString &path)
{
    QImageReader reader(path);
    reader.setAutoTransform(true);
    const QSize size = reader.size();
    // Bound the decoded allocation on both Qt 5 and Qt 6.
    if (size.isEmpty() || qint64(size.width()) * size.height() > 32LL * 1024 * 1024)
        return {};
    QImage source = reader.read();
    if (source.isNull())
        return {};

    const QSize target(Width, Height);
    if (source.width() > Width || source.height() > Height) {
        const QSize scaled = source.size().scaled(target, Qt::KeepAspectRatio).expandedTo(QSize(1, 1));
        source = source.scaled(scaled, Qt::IgnoreAspectRatio, Qt::SmoothTransformation);
    }
    if (source.isNull())
        return {};
    QImage canvas(target, QImage::Format_RGB888);
    canvas.fill(Qt::black);
    QPainter painter(&canvas);
    painter.drawImage((Width - source.width()) / 2, (Height - source.height()) / 2, source);
    painter.end();
    return canvas;
}

QByteArray encodePng(const QImage &canvas)
{
    if (canvas.size() != QSize(Width, Height) || canvas.format() != QImage::Format_RGB888)
        return {};
    constexpr int rowBytes = Width * 3;
    constexpr int scanlineBytes = rowBytes + 1;
    QByteArray scanlines(Height * scanlineBytes, '\0');
    for (int row = 0; row < Height; ++row)
        std::memcpy(scanlines.data() + row * scanlineBytes + 1, canvas.constScanLine(row), rowBytes);

    // OpenOSC's PNG reader has a 2 KiB zlib window.
    z_stream stream{};
    if (deflateInit2(&stream, Z_DEFAULT_COMPRESSION, Z_DEFLATED, 11, 8, Z_DEFAULT_STRATEGY) != Z_OK)
        return {};
    QByteArray compressed(int(deflateBound(&stream, uLong(scanlines.size()))), '\0');
    stream.next_in = reinterpret_cast<Bytef *>(scanlines.data());
    stream.avail_in = uInt(scanlines.size());
    stream.next_out = reinterpret_cast<Bytef *>(compressed.data());
    stream.avail_out = uInt(compressed.size());
    const int result = deflate(&stream, Z_FINISH);
    const int written = int(stream.total_out);
    deflateEnd(&stream);
    if (result != Z_STREAM_END)
        return {};
    compressed.resize(written);

    QByteArray header;
    appendWord(header, Width);
    appendWord(header, Height);
    header.append("\x08\x02\x00\x00\x00", 5); // RGB8, non-interlaced.
    QByteArray png("\x89PNG\r\n\x1a\n", 8);
    appendChunk(png, "IHDR", header);
    appendChunk(png, "IDAT", compressed);
    appendChunk(png, "IEND", {});
    return png;
}

} // namespace openoscImage
