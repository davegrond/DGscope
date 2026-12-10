#pragma once

#include <QImage>
#include <QString>

// A QR code for `text`, dark on white with a quiet zone, at about pixelSize
// pixels wide. The phone app scans it to learn where the server listens.
// Uses qrcodegen by Project Nayuki (MIT); see core/qrcodegen.h.
QImage qrImage(const QString &text, int pixelSize);
