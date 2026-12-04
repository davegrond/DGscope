#pragma once

#include <QImage>

namespace openoscImage {

inline constexpr int Width = 320;
inline constexpr int Height = 240;

QImage load(const QString &path);
QByteArray encodePng(const QImage &canvas);

} // namespace openoscImage
