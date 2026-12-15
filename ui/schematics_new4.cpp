#include "toolschematics.h"

#include <QCoreApplication>

void ToolSchematicPainter::drawLogicGates()
{
    // IEC 60617-12: the operator belongs inside the functional block.
    auto gate = [&](qreal x, qreal y, const QString &name, const QString &op, bool invert = false) {
        const QRectF block(x - 48, y - 36, 96, 72);
        auto input = [&](qreal pin, const QString &label) {
            wire({Pt(x - 88, pin), Pt(block.left(), pin)});
            terminal(Pt(x - 88, pin));
            text(x - 105, pin, label, amber, 14);
        };
        if (invert) {
            input(y, QStringLiteral("A"));
        } else {
            input(y - 18, QStringLiteral("A"));
            input(y + 18, QStringLiteral("B"));
        }
        wire({Pt(block.right(), y), Pt(x + 88, y)});
        terminal(Pt(x + 88, y));
        text(x + 105, y, QStringLiteral("Y"), amber, 14);
        p.setPen(QPen(ink, 2.4, Qt::SolidLine, Qt::FlatCap, Qt::MiterJoin));
        p.setBrush(panel);
        p.drawRect(block);
        if (invert)
            p.drawEllipse(Pt(block.right() + 5, y), 5, 5);
        p.setBrush(Qt::NoBrush);
        text(x, y, op, ink, 20);
        text(x, y + 60, name, accent, 15);
    };
    gate(150, 112, QStringLiteral("AND"), QStringLiteral("&"));
    gate(410, 112, QStringLiteral("OR"), QStringLiteral("≥1"));
    gate(150, 292, QStringLiteral("XOR"), QStringLiteral("=1"));
    gate(410, 292, QStringLiteral("NOT"), QStringLiteral("1"), true);
}

void ToolSchematicPainter::drawUnits()
{
    text(280, 55, QCoreApplication::translate("Toolset", "SI-voorvoegsels"), accent, 13);
    auto tile = [&](const QRectF &r, const QString &line1, const QString &line2) {
        QLinearGradient shade(r.topLeft(), r.bottomLeft());
        shade.setColorAt(0, body.lighter(118));
        shade.setColorAt(1, body.darker(112));
        p.setPen(QPen(ink, 1.8, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
        p.setBrush(shade);
        p.drawRoundedRect(r, 6, 6);
        p.setBrush(Qt::NoBrush);
        text(r.center().x(), r.center().y() - 8, line1, amber, 14);
        text(r.center().x(), r.center().y() + 14, line2, ink, 11);
    };
    tile(QRectF(70, 95, 150, 52), QStringLiteral("1 kΩ"), QStringLiteral("1000 Ω"));
    arrow(Pt(238, 121), Pt(310, 121), accent);
    text(274, 92, QStringLiteral("×1000"), accent, 11);
    tile(QRectF(330, 95, 160, 52), QStringLiteral("1000 Ω"), QStringLiteral("basis"));
    tile(QRectF(70, 180, 150, 52), QStringLiteral("1 µF"), QStringLiteral("1000 nF"));
    arrow(Pt(238, 206), Pt(310, 206), accent);
    text(274, 177, QStringLiteral("×1000"), accent, 11);
    tile(QRectF(330, 180, 160, 52), QStringLiteral("1000 nF"), QStringLiteral("basis"));

    const QStringList names = {QStringLiteral("G"), QStringLiteral("M"), QStringLiteral("k"),
        QStringLiteral("1"), QStringLiteral("m"), QStringLiteral("µ"), QStringLiteral("n"),
        QStringLiteral("p")};
    const QStringList powers = {QStringLiteral("10⁹"), QStringLiteral("10⁶"), QStringLiteral("10³"),
        QCoreApplication::translate("Toolset", "basis"), QStringLiteral("10⁻³"), QStringLiteral("10⁻⁶"),
        QStringLiteral("10⁻⁹"), QStringLiteral("10⁻¹²")};
    for (int i = 0; i < names.size(); ++i) {
        const QRectF r(20 + i * 66, 300, 58, 52);
        QLinearGradient shade(r.topLeft(), r.bottomLeft());
        shade.setColorAt(0, body.lighter(115));
        shade.setColorAt(1, body.darker(110));
        p.setPen(QPen(i == 3 ? accent : ink, 1.6, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
        p.setBrush(shade);
        p.drawRoundedRect(r, 6, 6);
        p.setBrush(Qt::NoBrush);
        text(r.center().x(), r.center().y() - 9, names[i], amber, 14);
        text(r.center().x(), r.center().y() + 12, powers[i], ink, 9);
    }
}

void ToolSchematicPainter::drawCableDiameter()
{
    const Pt center(165, 215);
    QRadialGradient sheath(center - Pt(22, 22), 100);
    sheath.setColorAt(0, body.lighter(130));
    sheath.setColorAt(1, body.darker(125));
    p.setPen(QPen(ink, 2.4));
    p.setBrush(sheath);
    p.drawEllipse(center, 72, 72);
    QRadialGradient core(center - Pt(14, 14), 65);
    core.setColorAt(0, copperEdge);
    core.setColorAt(1, copper);
    p.setPen(QPen(copperEdge, 2.0));
    p.setBrush(core);
    p.drawEllipse(center, 46, 46);
    p.setPen(QPen(ink, 1.4));
    p.setBrush(Qt::NoBrush);
    p.drawEllipse(center, 11, 11);
    for (int i = 0; i < 6; ++i) {
        const qreal a = i * 60 * 3.14159265358979323846 / 180.0;
        p.drawEllipse(Pt(center.x() + std::cos(a) * 27, center.y() + std::sin(a) * 27), 11, 11);
    }
    dimension(93, 237, 320, amber);
    text(165, 345, QStringLiteral("d"), amber, 13);

    arrow(Pt(350, 160), Pt(205, 190), amber);
    text(425, 135, QStringLiteral("A  mm²"), accent, 13);
    chip(QRectF(350, 248, 140, 52), QCoreApplication::translate("Toolset", "zekering"), 14);
    wire({Pt(330, 274), Pt(350, 274)});
    wire({Pt(490, 274), Pt(512, 274)});
    terminal(Pt(330, 274));
    terminal(Pt(512, 274));
    text(420, 332, QStringLiteral("I ≥ 1,25 × I"), amber, 11);
}

void ToolSchematicPainter::drawElectronicFilter()
{
    acSource(Pt(75, 220));
    wire({Pt(75, 140), Pt(75, 186)});
    wire({Pt(75, 254), Pt(75, 330), Pt(520, 330)});
    wire({Pt(75, 140), Pt(120, 140)});
    resistor(Pt(120, 140), Pt(220, 140));
    wire({Pt(220, 140), Pt(260, 140)});
    coilHorizontal(260, 140, 4, 30, 20);
    wire({Pt(380, 140), Pt(440, 140)});
    dot(Pt(440, 140));
    wire({Pt(440, 140), Pt(520, 140)});
    terminal(Pt(520, 140));
    terminal(Pt(520, 330));
    wire({Pt(440, 140), Pt(440, 197)});
    capacitor(Pt(440, 200), true);
    wire({Pt(440, 203), Pt(440, 330)});
    ground(Pt(250, 330));
    text(75, 360, QStringLiteral("Uin"), amber, 12);
    text(520, 108, QStringLiteral("Uuit"), amber, 12);
    text(170, 110, QStringLiteral("R"), ink, 13);
    text(320, 92, QStringLiteral("L"), ink, 13);
    text(395, 232, QStringLiteral("C"), ink, 12);
    text(300, 380, QStringLiteral("Z₀ = √(L/C)"), accent, 11);
}

void ToolSchematicPainter::drawSevenSegment(int mask)
{
    text(245, 48, QStringLiteral("7-segment"), accent, 13);
    auto seg = [&](const QPolygonF &poly, bool lit) {
        QColor fill = lit ? accent.lighter(125) : QColor(ink.red(), ink.green(), ink.blue(), 34);
        p.setPen(QPen(lit ? accent.lighter(150) : QColor(ink.red(), ink.green(), ink.blue(), 65),
                      lit ? 1.4 : 1.0, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
        p.setBrush(fill);
        p.drawPolygon(poly);
        p.setBrush(Qt::NoBrush);
    };
    auto hseg = [](qreal x1, qreal x2, qreal y) {
        QPolygonF poly;
        poly << QPointF(x1, y) << QPointF(x1 + 8, y - 9) << QPointF(x2 - 8, y - 9)
             << QPointF(x2, y) << QPointF(x2 - 8, y + 9) << QPointF(x1 + 8, y + 9);
        return poly;
    };
    auto vseg = [](qreal x, qreal y1, qreal y2) {
        QPolygonF poly;
        poly << QPointF(x, y1) << QPointF(x + 9, y1 + 8) << QPointF(x + 9, y2 - 8)
             << QPointF(x, y2) << QPointF(x - 9, y2 - 8) << QPointF(x - 9, y1 + 8);
        return poly;
    };
    seg(hseg(175, 305, 112), mask & 0x01);
    seg(vseg(312, 128, 210), mask & 0x02);
    seg(vseg(312, 226, 308), mask & 0x04);
    seg(hseg(175, 305, 318), mask & 0x08);
    seg(vseg(148, 226, 308), mask & 0x10);
    seg(vseg(148, 128, 210), mask & 0x20);
    seg(hseg(175, 305, 215), mask & 0x40);
    const bool dp = mask & 0x80;
    p.setPen(QPen(dp ? accent.lighter(150) : QColor(ink.red(), ink.green(), ink.blue(), 65), 1.2));
    p.setBrush(dp ? accent.lighter(125) : QColor(ink.red(), ink.green(), ink.blue(), 34));
    p.drawEllipse(Pt(342, 310), 10, 10);
    p.setBrush(Qt::NoBrush);

    const QStringList bits = {QStringLiteral("a"), QStringLiteral("b"), QStringLiteral("c"),
        QStringLiteral("d"), QStringLiteral("e"), QStringLiteral("f"), QStringLiteral("g"),
        QStringLiteral("dp")};
    for (int i = 0; i < bits.size(); ++i) {
        const qreal y = 100 + i * 29;
        const bool lit = (mask >> i) & 1;
        p.setPen(QPen(lit ? accent : QColor(ink.red(), ink.green(), ink.blue(), 70), 1.4));
        p.setBrush(lit ? accent : QColor(ink.red(), ink.green(), ink.blue(), 30));
        p.drawRoundedRect(QRectF(405, y - 7, 22, 13), 3, 3);
        p.setBrush(Qt::NoBrush);
        textLeft(440, y, QStringLiteral("%1  ·  bit %2").arg(bits[i]).arg(i), lit ? ink : dim, 10, false);
    }
}

void ToolSchematicPainter::drawToroidCore()
{
    const Pt center(220, 240);
    const qreal outer = 105, inner = 55;
    QPainterPath ring;
    ring.setFillRule(Qt::OddEvenFill);
    ring.addEllipse(center, outer, outer);
    ring.addEllipse(center, inner, inner);
    QRadialGradient shade(center - Pt(30, 30), outer * 1.6);
    shade.setColorAt(0, body.lighter(125));
    shade.setColorAt(0.65, body);
    shade.setColorAt(1, body.darker(130));
    p.setPen(Qt::NoPen);
    p.setBrush(shade);
    p.drawPath(ring);
    p.setBrush(Qt::NoBrush);
    p.setPen(QPen(ink, 2.6));
    p.drawEllipse(center, outer, outer);
    p.drawEllipse(center, inner, inner);

    auto radial = [&](qreal deg, qreal radius) {
        const qreal a = deg * 3.14159265358979323846 / 180.0;
        return Pt(center.x() + std::cos(a) * radius, center.y() + std::sin(a) * radius);
    };
    p.setPen(QPen(copper, 2.8, Qt::SolidLine, Qt::RoundCap));
    for (int deg = -40; deg <= 220; deg += 20) {
        p.drawLine(radial(deg, inner + 3), radial(deg + 8, outer - 3));
    }
    p.setPen(QPen(copper, 2.6, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
    const Pt r1 = radial(-42, outer - 2), r2 = radial(222, outer - 2);
    p.drawPolyline(QPolygonF({r1, Pt(310, 110), Pt(400, 110)}));
    p.drawPolyline(QPolygonF({r2, Pt(130, 110), Pt(45, 110)}));
    terminal(Pt(400, 110));
    terminal(Pt(45, 110));
    text(220, 382, QStringLiteral("N = 32"), accent, 13);
    text(455, 155, QStringLiteral("AL"), amber, 12);
    text(455, 195, QStringLiteral("Ae · le"), dim, 11, false);
    text(455, 230, QStringLiteral("OD · ID · H"), dim, 11, false);
}

void ToolSchematicPainter::drawHeatsink()
{
    chip(QRectF(210, 100, 140, 74), QStringLiteral("TO-220"), 14);
    QLinearGradient base(0, 250, 0, 268);
    base.setColorAt(0, body.lighter(130));
    base.setColorAt(1, body.darker(130));
    p.setPen(QPen(ink, 2.0, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
    p.setBrush(base);
    p.drawRoundedRect(QRectF(140, 250, 280, 18), 3, 3);
    for (int i = 0; i < 7; ++i) {
        const qreal x = 150 + i * 38;
        QLinearGradient fin(x, 268, x + 14, 268);
        fin.setColorAt(0, body.lighter(125));
        fin.setColorAt(1, body.darker(135));
        p.setPen(QPen(ink, 1.8, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
        p.setBrush(fin);
        p.drawRoundedRect(QRectF(x, 268, 14, 92), 2, 2);
    }
    for (qreal x : {255.0, 285.0, 315.0}) {
        arrow(Pt(x, 190), Pt(x, 240), amber);
    }
    text(280, 390, QCoreApplication::translate("Toolset", "Koellichaam"), accent, 12);
    text(455, 145, QStringLiteral("Tj"), amber, 12);
    text(455, 205, QStringLiteral("P"), amber, 13);
    text(455, 270, QStringLiteral("Rth"), accent, 13);
    text(455, 298, QStringLiteral("°C/W"), dim, 11, false);
    text(480, 345, QStringLiteral("Ta"), amber, 12);
}
