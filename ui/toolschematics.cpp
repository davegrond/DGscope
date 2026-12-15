#include "toolschematics.h"

namespace {
constexpr qreal kPi = 3.14159265358979323846;
}

ToolSchematicPainter::ToolSchematicPainter(QPainter &painter, const QPalette &palette)
    : p(painter)
{
    ink = palette.color(QPalette::WindowText);
    accent = palette.color(QPalette::Link);
    amber = theme::color(QStringLiteral("#facc15"));
    panel = palette.color(QPalette::Base);
    body = palette.color(QPalette::AlternateBase).lighter(135);
    soft = QColor(ink.red(), ink.green(), ink.blue(), 75);
    copper = QColor(QStringLiteral("#d08a4e"));
    copperEdge = QColor(QStringLiteral("#f2bd8b"));
    dim = QColor(ink.red(), ink.green(), ink.blue(), 190);
    pen = QPen(ink, 2.2, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin);
}

void ToolSchematicPainter::paint(ToolDiagramKind kind, int segments)
{
    switch (kind) {
    case ToolDiagramKind::Ohm: drawOhm(); break;
    case ToolDiagramKind::Divider: drawDivider(); break;
    case ToolDiagramKind::LedResistor: drawLedResistor(); break;
    case ToolDiagramKind::RcFilter: drawRcFilter(); break;
    case ToolDiagramKind::Resistors: drawResistors(); break;
    case ToolDiagramKind::Lm317: drawLm317(); break;
    case ToolDiagramKind::Astable555: drawAstable555(); break;
    case ToolDiagramKind::Monostable555: drawMonostable555(); break;
    case ToolDiagramKind::Zener: drawZener(); break;
    case ToolDiagramKind::Regulator78xx: drawRegulator78xx(); break;
    case ToolDiagramKind::Transistor: drawTransistor(); break;
    case ToolDiagramKind::CapacitorCode: drawCapacitorCode(); break;
    case ToolDiagramKind::SmdCode: drawSmdCode(); break;
    case ToolDiagramKind::ColourCode: drawColourCode(); break;
    case ToolDiagramKind::ESeries: drawESeries(); break;
    case ToolDiagramKind::Reactance: drawReactance(); break;
    case ToolDiagramKind::Transformer: drawTransformer(); break;
    case ToolDiagramKind::Antenna: drawAntenna(); break;
    case ToolDiagramKind::Decibel: drawDecibel(); break;
    case ToolDiagramKind::Battery: drawBattery(); break;
    case ToolDiagramKind::LedsSeries: drawLedsSeries(); break;
    case ToolDiagramKind::Wheatstone: drawWheatstone(); break;
    case ToolDiagramKind::Opamp: drawOpamp(); break;
    case ToolDiagramKind::TraceWidth: drawTraceWidth(); break;
    case ToolDiagramKind::CableLoss: drawCableLoss(); break;
    case ToolDiagramKind::Kirchhoff: drawKirchhoff(); break;
    case ToolDiagramKind::Capacitor: drawCapacitor(); break;
    case ToolDiagramKind::Inductor: drawInductor(); break;
    case ToolDiagramKind::TransformerVa: drawTransformerVa(); break;
    case ToolDiagramKind::LedHv: drawLedHv(); break;
    case ToolDiagramKind::ChargeHv: drawChargeHv(); break;
    case ToolDiagramKind::Transformerless: drawTransformerless(); break;
    case ToolDiagramKind::Flipflop: drawFlipflop(); break;
    case ToolDiagramKind::Tl431: drawTl431(); break;
    case ToolDiagramKind::CurrentLimit: drawCurrentLimit(); break;
    case ToolDiagramKind::TransistorRegulator: drawTransistorRegulator(); break;
    case ToolDiagramKind::CurrentMirror: drawCurrentMirror(); break;
    case ToolDiagramKind::BatteryCharger: drawBatteryCharger(); break;
    case ToolDiagramKind::Lm3xxCharger: drawLm3xxCharger(); break;
    case ToolDiagramKind::BjtSaturation: drawBjtSaturation(); break;
    case ToolDiagramKind::Mosfet: drawMosfet(); break;
    case ToolDiagramKind::HighLowPass: drawHighLowPass(); break;
    case ToolDiagramKind::SchmittTrigger: drawSchmittTrigger(); break;
    case ToolDiagramKind::SignalGenerator: drawSignalGenerator(); break;
    case ToolDiagramKind::Darlington: drawDarlington(); break;
    case ToolDiagramKind::LadderDac: drawLadderDac(); break;
    case ToolDiagramKind::LongTailPair: drawLongTailPair(); break;
    case ToolDiagramKind::BuckBoost: drawBuckBoost(); break;
    case ToolDiagramKind::LogicGates: drawLogicGates(); break;
    case ToolDiagramKind::Units: drawUnits(); break;
    case ToolDiagramKind::CableDiameter: drawCableDiameter(); break;
    case ToolDiagramKind::ElectronicFilter: drawElectronicFilter(); break;
    case ToolDiagramKind::SevenSegment: drawSevenSegment(segments); break;
    case ToolDiagramKind::ToroidCore: drawToroidCore(); break;
    case ToolDiagramKind::Heatsink: drawHeatsink(); break;
    case ToolDiagramKind::ImpedancePhase: drawImpedancePhase(); break;
    case ToolDiagramKind::RcCharge: drawRcCharge(); break;
    case ToolDiagramKind::LcCircuit: drawLcCircuit(); break;
    case ToolDiagramKind::RmsCrest: drawRmsCrest(); break;
    case ToolDiagramKind::RiseTime: drawRiseTime(); break;
    case ToolDiagramKind::ReactiveNetwork: drawReactiveNetwork(); break;
    case ToolDiagramKind::ESeriesPair: drawESeriesPair(); break;
    case ToolDiagramKind::LoadedDivider: drawLoadedDivider(); break;
    case ToolDiagramKind::CurrentShunt: drawCurrentShunt(); break;
    case ToolDiagramKind::TemperatureSensor: drawTemperatureSensor(); break;
    case ToolDiagramKind::SallenKey: drawSallenKey(); break;
    case ToolDiagramKind::DifferenceAmp: drawDifferenceAmp(); break;
    case ToolDiagramKind::OpampSpeed: drawOpampSpeed(); break;
    case ToolDiagramKind::I2cPullup: drawI2cPullup(); break;
    case ToolDiagramKind::AdcInput: drawAdcInput(); break;
    case ToolDiagramKind::BuckConverter: drawBuckConverter(); break;
    case ToolDiagramKind::BoostConverter: drawBoostConverter(); break;
    case ToolDiagramKind::RectifierSmoothing: drawRectifierSmoothing(); break;
    case ToolDiagramKind::MosfetGate: drawMosfetGate(); break;
    case ToolDiagramKind::InductorSaturation: drawInductorSaturation(); break;
    case ToolDiagramKind::RcSnubber: drawRcSnubber(); break;
    case ToolDiagramKind::TvsProtection: drawTvsProtection(); break;
    case ToolDiagramKind::Inrush: drawInrush(); break;
    case ToolDiagramKind::BatteryRuntime: drawBatteryRuntime(); break;
    case ToolDiagramKind::AcPower: drawAcPower(); break;
    case ToolDiagramKind::TransformerEfficiency: drawTransformerEfficiency(); break;
    case ToolDiagramKind::WireAwg: drawWireAwg(); break;
    case ToolDiagramKind::TraceImpedance: drawTraceImpedance(); break;
    case ToolDiagramKind::TraceResistance: drawTraceResistance(); break;
    case ToolDiagramKind::CrystalLoad: drawCrystalLoad(); break;
    }
}

void ToolSchematicPainter::wire(std::initializer_list<Pt> points)
{
    QPolygonF line;
    for (const Pt &point : points)
        line << point;
    p.setPen(QPen(accent, 2.2, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
    p.setBrush(Qt::NoBrush);
    p.drawPolyline(line);
}

void ToolSchematicPainter::softLine(Pt a, Pt b)
{
    p.setPen(QPen(soft, 1.3));
    p.drawLine(a, b);
}

void ToolSchematicPainter::terminal(Pt at)
{
    p.setPen(QPen(amber, 2.5));
    p.setBrush(panel);
    p.drawEllipse(at, 4.0, 4.0);
    p.setBrush(Qt::NoBrush);
}

void ToolSchematicPainter::dot(Pt at)
{
    p.setPen(Qt::NoPen);
    p.setBrush(accent);
    p.drawEllipse(at, 4.0, 4.0);
    p.setBrush(Qt::NoBrush);
}

void ToolSchematicPainter::text(qreal x, qreal y, const QString &value, const QColor &color,
                                int pixels, bool bold)
{
    QFont f = theme::monoFont();
    f.setPixelSize(qMax(12, pixels));
    f.setWeight(bold ? QFont::DemiBold : QFont::Normal);
    p.setFont(f);
    p.setPen(color);
    p.drawText(QRectF(x - 100, y - 11, 200, 22), Qt::AlignCenter, value);
}

void ToolSchematicPainter::textLeft(qreal x, qreal y, const QString &value, const QColor &color,
                                    int pixels, bool bold)
{
    QFont f = theme::monoFont();
    f.setPixelSize(qMax(12, pixels));
    f.setWeight(bold ? QFont::DemiBold : QFont::Normal);
    p.setFont(f);
    p.setPen(color);
    p.drawText(QRectF(x, y - 11, 240, 22), Qt::AlignLeft | Qt::AlignVCenter, value);
}

void ToolSchematicPainter::resistor(Pt a, Pt b)
{
    const Pt d = b - a;
    const qreal length = std::hypot(d.x(), d.y());
    if (length < 1.0)
        return;
    const qreal angle = std::atan2(d.y(), d.x()) * 180.0 / kPi;
    const Pt middle = (a + b) / 2.0;
    const qreal bodyLength = qMin<qreal>(68.0, length * 0.72);
    const qreal amplitude = 10.0;
    p.save();
    p.translate(middle);
    p.rotate(angle);
    p.setPen(QPen(accent, 2.2, Qt::SolidLine, Qt::RoundCap));
    p.setBrush(Qt::NoBrush);
    p.drawLine(Pt(-length / 2.0, 0), Pt(-bodyLength / 2.0, 0));
    p.drawLine(Pt(bodyLength / 2.0, 0), Pt(length / 2.0, 0));
    QPainterPath zigzag;
    zigzag.moveTo(-bodyLength / 2.0, 0);
    constexpr int peaks = 6;
    const qreal step = bodyLength / peaks;
    for (int i = 0; i < peaks; ++i) {
        const qreal x = -bodyLength / 2.0 + (i + 0.5) * step;
        zigzag.lineTo(x, (i % 2 == 0) ? -amplitude : amplitude);
    }
    zigzag.lineTo(bodyLength / 2.0, 0);
    p.setPen(QPen(amber, 2.6, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
    p.drawPath(zigzag);
    p.restore();
}

void ToolSchematicPainter::capacitor(Pt center, bool vertical)
{
    p.setPen(QPen(amber, 3, Qt::SolidLine, Qt::FlatCap));
    p.setBrush(Qt::NoBrush);
    if (vertical) {
        p.drawLine(Pt(center.x() - 12, center.y() - 3), Pt(center.x() + 12, center.y() - 3));
        p.drawLine(Pt(center.x() - 12, center.y() + 3), Pt(center.x() + 12, center.y() + 3));
    } else {
        p.drawLine(Pt(center.x() - 3, center.y() - 12), Pt(center.x() - 3, center.y() + 12));
        p.drawLine(Pt(center.x() + 3, center.y() - 12), Pt(center.x() + 3, center.y() + 12));
    }
}

void ToolSchematicPainter::coilHorizontal(qreal startX, qreal y, int turns, qreal width, qreal bulge)
{
    QPainterPath path;
    path.moveTo(startX, y);
    for (int i = 0; i < turns; ++i) {
        const qreal x0 = startX + i * width;
        const qreal x1 = x0 + width;
        path.cubicTo(x0, y - bulge * 1.33, x1, y - bulge * 1.33, x1, y);
    }
    p.setPen(QPen(copperEdge, 2.7, Qt::SolidLine, Qt::RoundCap));
    p.setBrush(Qt::NoBrush);
    p.drawPath(path);
}

void ToolSchematicPainter::coilVertical(qreal x, qreal startY, int turns, qreal step, qreal bulge, int direction)
{
    QPainterPath path;
    path.moveTo(x, startY);
    for (int i = 0; i < turns; ++i) {
        const qreal y0 = startY + i * step;
        const qreal y1 = y0 + step;
        path.cubicTo(x + direction * bulge * 1.33, y0, x + direction * bulge * 1.33, y1, x, y1);
    }
    p.setPen(QPen(copperEdge, 2.7, Qt::SolidLine, Qt::RoundCap));
    p.setBrush(Qt::NoBrush);
    p.drawPath(path);
}

void ToolSchematicPainter::diodeRight(Pt topLeft, bool led, bool zener)
{
    const qreal x = topLeft.x();
    const qreal y = topLeft.y();
    QPolygonF triangle;
    triangle << Pt(x, y) << Pt(x, y + 18) << Pt(x + 18, y + 9);
    p.setPen(QPen(ink, 2.0, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
    p.setBrush(led ? QColor(accent.red(), accent.green(), accent.blue(), 55) : Qt::NoBrush);
    p.drawPolygon(triangle);
    p.setBrush(Qt::NoBrush);
    p.setPen(QPen(ink, 2.4, Qt::SolidLine, Qt::RoundCap));
    if (zener) {
        QPainterPath cathode;
        cathode.moveTo(x + 22, y);
        cathode.lineTo(x + 18, y + 4);
        cathode.lineTo(x + 18, y + 14);
        cathode.lineTo(x + 14, y + 18);
        p.drawPath(cathode);
    } else {
        p.drawLine(Pt(x + 18, y), Pt(x + 18, y + 18));
    }
    if (led) {
        ray(Pt(x + 8, y - 5), Pt(x + 16, y - 16));
        ray(Pt(x + 15, y - 3), Pt(x + 23, y - 14));
    }
}

void ToolSchematicPainter::diodeDown(Pt topLeft, bool led, bool zener)
{
    const qreal x = topLeft.x();
    const qreal y = topLeft.y();
    QPolygonF triangle;
    triangle << Pt(x, y) << Pt(x + 18, y) << Pt(x + 9, y + 18);
    p.setPen(QPen(ink, 2.0, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
    p.setBrush(led ? QColor(accent.red(), accent.green(), accent.blue(), 55) : Qt::NoBrush);
    p.drawPolygon(triangle);
    p.setBrush(Qt::NoBrush);
    p.setPen(QPen(ink, 2.4, Qt::SolidLine, Qt::RoundCap));
    if (zener) {
        QPainterPath cathode;
        cathode.moveTo(x, y + 14);
        cathode.lineTo(x + 4, y + 18);
        cathode.lineTo(x + 14, y + 18);
        cathode.lineTo(x + 18, y + 22);
        p.drawPath(cathode);
    } else {
        p.drawLine(Pt(x, y + 18), Pt(x + 18, y + 18));
    }
    if (led) {
        ray(Pt(x + 23, y + 5), Pt(x + 34, y - 3));
        ray(Pt(x + 25, y + 12), Pt(x + 36, y + 4));
    }
}

void ToolSchematicPainter::diodeUp(Pt bottomLeft, bool led, bool zener)
{
    const qreal x = bottomLeft.x();
    const qreal y = bottomLeft.y();
    QPolygonF triangle;
    triangle << Pt(x, y) << Pt(x + 18, y) << Pt(x + 9, y - 18);
    p.setPen(QPen(ink, 2.0, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
    p.setBrush(led ? QColor(accent.red(), accent.green(), accent.blue(), 55) : Qt::NoBrush);
    p.drawPolygon(triangle);
    p.setBrush(Qt::NoBrush);
    p.setPen(QPen(ink, 2.4, Qt::SolidLine, Qt::RoundCap));
    if (zener) {
        QPainterPath cathode;
        cathode.moveTo(x + 4, y - 22);
        cathode.lineTo(x + 4, y - 18);
        cathode.lineTo(x + 14, y - 18);
        cathode.lineTo(x + 18, y - 14);
        p.drawPath(cathode);
    } else {
        p.drawLine(Pt(x, y - 18), Pt(x + 18, y - 18));
    }
    if (led) {
        ray(Pt(x + 23, y - 5), Pt(x + 34, y - 13));
        ray(Pt(x + 25, y - 12), Pt(x + 36, y - 20));
    }
}

void ToolSchematicPainter::npn(Pt center)
{
    const qreal x = center.x();
    const qreal y = center.y();
    p.setPen(pen);
    p.setBrush(Qt::NoBrush);
    p.drawEllipse(center, 28, 28);
    p.setPen(QPen(ink, 3.0, Qt::SolidLine, Qt::RoundCap));
    p.drawLine(Pt(x - 10, y - 14), Pt(x - 10, y + 14));
    p.setPen(pen);
    p.drawLine(Pt(x - 34, y), Pt(x - 10, y));
    p.drawLine(Pt(x - 10, y - 8), Pt(x + 14, y - 22));
    p.drawLine(Pt(x + 14, y - 22), Pt(x + 14, y - 36));
    p.drawLine(Pt(x - 10, y + 8), Pt(x + 14, y + 22));
    p.drawLine(Pt(x + 14, y + 22), Pt(x + 14, y + 36));
    head(Pt(x + 14, y + 22), Pt(x - 10, y + 8), ink, 8);
}

void ToolSchematicPainter::mosfet(Pt center)
{
    const qreal x = center.x();
    const qreal y = center.y();
    p.setPen(pen);
    p.setBrush(Qt::NoBrush);
    p.drawLine(Pt(x - 34, y), Pt(x - 12, y));
    p.drawLine(Pt(x - 12, y - 16), Pt(x - 12, y + 16));
    p.setPen(QPen(ink, 3.0, Qt::SolidLine, Qt::RoundCap));
    p.drawLine(Pt(x - 2, y - 18), Pt(x - 2, y - 8));
    p.drawLine(Pt(x - 2, y - 5), Pt(x - 2, y + 5));
    p.drawLine(Pt(x - 2, y + 8), Pt(x - 2, y + 18));
    p.setPen(pen);
    p.drawLine(Pt(x - 2, y - 13), Pt(x + 14, y - 13));
    p.drawLine(Pt(x + 14, y - 13), Pt(x + 14, y - 36));
    p.drawLine(Pt(x - 2, y + 13), Pt(x + 14, y + 13));
    p.drawLine(Pt(x + 14, y + 13), Pt(x + 14, y + 36));
    p.drawLine(Pt(x - 2, y), Pt(x + 14, y));
    head(Pt(x - 2, y), Pt(x + 6, y), ink, 7);
}

void ToolSchematicPainter::opamp(QRectF rect)
{
    QPolygonF triangle;
    triangle << rect.topLeft() << rect.bottomLeft() << Pt(rect.right(), rect.center().y());
    QLinearGradient shade(rect.topLeft(), rect.bottomLeft());
    shade.setColorAt(0, body.lighter(120));
    shade.setColorAt(1, body.darker(110));
    p.setPen(QPen(ink, 2.2, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
    p.setBrush(shade);
    p.drawPolygon(triangle);
    p.setBrush(Qt::NoBrush);
    p.setPen(pen);
    const qreal topPin = rect.top() + rect.height() * 0.28;
    const qreal bottomPin = rect.top() + rect.height() * 0.72;
    p.drawLine(Pt(rect.left() - 20, topPin), Pt(rect.left(), topPin));
    p.drawLine(Pt(rect.left() - 20, bottomPin), Pt(rect.left(), bottomPin));
    p.drawLine(Pt(rect.right(), rect.center().y()), Pt(rect.right() + 20, rect.center().y()));
    text(rect.left() + 18, topPin, QStringLiteral("−"), ink, 17, true);
    text(rect.left() + 18, bottomPin, QStringLiteral("+"), ink, 17, true);
}

void ToolSchematicPainter::ground(Pt at, bool sideways)
{
    p.setPen(pen);
    p.setBrush(Qt::NoBrush);
    if (!sideways) {
        p.drawLine(Pt(at.x() - 15, at.y()), Pt(at.x() + 15, at.y()));
        p.drawLine(Pt(at.x() - 10, at.y() + 5), Pt(at.x() + 10, at.y() + 5));
        p.drawLine(Pt(at.x() - 5, at.y() + 10), Pt(at.x() + 5, at.y() + 10));
    } else {
        p.drawLine(Pt(at.x(), at.y() - 15), Pt(at.x(), at.y() + 15));
        p.drawLine(Pt(at.x() + 5, at.y() - 10), Pt(at.x() + 5, at.y() + 10));
        p.drawLine(Pt(at.x() + 10, at.y() - 5), Pt(at.x() + 10, at.y() + 5));
    }
}

void ToolSchematicPainter::head(Pt tip, Pt from, const QColor &color, qreal size)
{
    const Pt d = tip - from;
    const qreal length = std::hypot(d.x(), d.y());
    if (length < 0.01)
        return;
    const Pt unit = d / length;
    const Pt side(-unit.y(), unit.x());
    QPolygonF triangle;
    triangle << tip << tip - unit * size + side * size * 0.45
             << tip - unit * size - side * size * 0.45;
    p.setPen(Qt::NoPen);
    p.setBrush(color);
    p.drawPolygon(triangle);
    p.setBrush(Qt::NoBrush);
}

void ToolSchematicPainter::arrow(Pt a, Pt b, const QColor &color)
{
    const Pt d = b - a;
    const qreal length = std::hypot(d.x(), d.y());
    if (length < 0.01)
        return;
    const Pt unit = d / length;
    p.setPen(QPen(color, 2.0, Qt::SolidLine, Qt::RoundCap));
    p.drawLine(a, b - unit * 7);
    head(b, a, color, 8);
}

void ToolSchematicPainter::ray(Pt a, Pt b)
{
    const Pt d = b - a;
    const qreal length = std::hypot(d.x(), d.y());
    if (length < 0.01)
        return;
    const Pt unit = d / length;
    p.setPen(QPen(accent, 1.5, Qt::SolidLine, Qt::RoundCap));
    p.drawLine(a, b - unit * 3);
    head(b, a, accent, 5);
}

void ToolSchematicPainter::acSource(Pt center)
{
    const qreal x = center.x();
    const qreal y = center.y();
    p.setPen(pen);
    p.setBrush(panel);
    p.drawEllipse(center, 14, 14);
    p.setBrush(Qt::NoBrush);
    QPainterPath wave;
    wave.moveTo(x - 8, y);
    wave.cubicTo(x - 4, y - 10, x, y - 10, x, y);
    wave.cubicTo(x, y + 10, x + 4, y + 10, x + 8, y);
    p.drawPath(wave);
    p.drawLine(Pt(x, y - 14), Pt(x, y - 34));
    p.drawLine(Pt(x, y + 14), Pt(x, y + 34));
}

void ToolSchematicPainter::battery(Pt center, bool vertical)
{
    const qreal x = center.x();
    const qreal y = center.y();
    p.setPen(QPen(amber, 3, Qt::SolidLine, Qt::FlatCap));
    p.setBrush(Qt::NoBrush);
    if (vertical) {
        p.drawLine(Pt(x - 11, y - 4), Pt(x + 11, y - 4));
        p.drawLine(Pt(x - 6, y + 4), Pt(x + 6, y + 4));
        p.setPen(pen);
        p.drawLine(Pt(x, y - 30), Pt(x, y - 4));
        p.drawLine(Pt(x, y + 4), Pt(x, y + 30));
    } else {
        p.drawLine(Pt(x - 4, y - 11), Pt(x - 4, y + 11));
        p.drawLine(Pt(x + 4, y - 6), Pt(x + 4, y + 6));
        p.setPen(pen);
        p.drawLine(Pt(x - 30, y), Pt(x - 4, y));
        p.drawLine(Pt(x + 4, y), Pt(x + 30, y));
    }
}

void ToolSchematicPainter::chip(QRectF rect, const QString &title, int pixels)
{
    QLinearGradient shade(rect.topLeft(), rect.bottomLeft());
    shade.setColorAt(0, body.lighter(125));
    shade.setColorAt(0.5, body);
    shade.setColorAt(1, body.darker(115));
    p.setPen(QPen(ink, 2.0, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
    p.setBrush(shade);
    p.drawRoundedRect(rect, 6, 6);
    p.setPen(QPen(soft, 1));
    p.drawRoundedRect(rect.adjusted(4, 4, -4, -4), 3, 3);
    if (rect.height() >= 58 && rect.width() >= 52) {
        p.setBrush(panel);
        p.drawEllipse(rect.topLeft() + Pt(12, 12), 3, 3);
    }
    p.setBrush(Qt::NoBrush);
    QFont f = theme::monoFont();
    f.setPixelSize(pixels);
    f.setWeight(QFont::Bold);
    p.setFont(f);
    p.setPen(ink);
    p.drawText(rect, Qt::AlignCenter, title);
}

void ToolSchematicPainter::dimension(qreal x1, qreal x2, qreal y, const QColor &color)
{
    p.setPen(QPen(color, 1.6, Qt::SolidLine, Qt::RoundCap));
    p.drawLine(Pt(x1, y), Pt(x2, y));
    p.drawLine(Pt(x1, y - 6), Pt(x1, y + 6));
    p.drawLine(Pt(x2, y - 6), Pt(x2, y + 6));
    head(Pt(x1, y), Pt(x1 + 10, y), color, 7);
    head(Pt(x2, y), Pt(x2 - 10, y), color, 7);
}

void ToolSchematicPainter::dimensionV(qreal y1, qreal y2, qreal x, const QColor &color)
{
    p.setPen(QPen(color, 1.6, Qt::SolidLine, Qt::RoundCap));
    p.drawLine(Pt(x, y1), Pt(x, y2));
    p.drawLine(Pt(x - 6, y1), Pt(x + 6, y1));
    p.drawLine(Pt(x - 6, y2), Pt(x + 6, y2));
    head(Pt(x, y1), Pt(x, y1 + 10), color, 7);
    head(Pt(x, y2), Pt(x, y2 - 10), color, 7);
}

void ToolDiagram::paintEvent(QPaintEvent *)
{
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing, true);
    painter.setRenderHint(QPainter::TextAntialiasing, true);
    const QPalette pal = palette();
    const QColor panel = pal.color(QPalette::Base);
    const QRectF canvas = QRectF(rect()).adjusted(0.5, 0.5, -0.5, -0.5);
    QRadialGradient surface(canvas.center(), canvas.width() * 0.7);
    surface.setColorAt(0, panel.lighter(145));
    surface.setColorAt(1, panel);
    QColor grid = pal.color(QPalette::Link);
    grid.setAlpha(45);
    painter.setBrush(surface);
    painter.setPen(QPen(grid, 1));
    painter.drawRoundedRect(canvas, 7, 7);
    painter.setBrush(Qt::NoBrush);
    const qreal fit = qMin(width() / 560., height() / 420.);
    if (fit <= 0)
        return;
    painter.translate(canvas.center());
    painter.scale(fit, fit);
    painter.setPen(QPen(grid, 1.8, Qt::SolidLine, Qt::RoundCap));
    const int columns = int((width() / 2. - 6) / (20 * fit));
    const int rows = int((height() / 2. - 6) / (20 * fit));
    for (int x = -columns; x <= columns; ++x)
        for (int y = -rows; y <= rows; ++y)
            painter.drawPoint(QPointF(20 * x, 20 * y));
    painter.translate(-280, -210);
    ToolSchematicPainter sketch(painter, pal);
    sketch.paint(m_kind, m_segments);
}
