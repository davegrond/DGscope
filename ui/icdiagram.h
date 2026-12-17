#pragma once
#include "core/icprofile.h"
#include <QRectF>
class QPainter;

namespace icdiagram {
void draw(QPainter &p, const component::Profile &profile, const QStringList &pins,
          const QRectF &body, int top, int pitch, int selected);
}
