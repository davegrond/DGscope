#include "qrimage.h"

#include "qrcodegen.h"

#include <QColor>
#include <QPainter>

QImage qrImage(const QString &text, int pixelSize)
{
    if (text.isEmpty() || pixelSize <= 0)
        return {};
    const QByteArray bytes = text.toUtf8();
    const qrcodegen::QrCode code =
        qrcodegen::QrCode::encodeText(bytes.constData(),
                                      qrcodegen::QrCode::Ecc::MEDIUM);
    const int modules = code.getSize();
    const int quiet = 4; // the standard margin a scanner needs
    const int side = modules + quiet * 2;
    QImage image(side, side, QImage::Format_RGB32);
    image.fill(Qt::white);
    QPainter painter(&image);
    painter.setPen(Qt::NoPen);
    painter.setBrush(QColor(0x10, 0x18, 0x20));
    for (int y = 0; y < modules; ++y) {
        for (int x = 0; x < modules; ++x) {
            if (code.getModule(x, y))
                painter.drawRect(x + quiet, y + quiet, 1, 1);
        }
    }
    painter.end();
    // Fast transformation keeps the module edges hard, so a camera sees a
    // clean code instead of a soft one.
    return image.scaled(pixelSize, pixelSize, Qt::KeepAspectRatio,
                        Qt::FastTransformation);
}
