#pragma once
#include "core/icprofile.h"
#include <QPainterPath>
class QPainter;

namespace icdiagram {
struct Hit { QPainterPath area; int pin; };
using Hits = QVector<Hit>;
void draw(QPainter &p, const component::Profile &profile, const QStringList &pins,
          const QRectF &body, int top, int pitch, int selected, Hits &hits);
}
