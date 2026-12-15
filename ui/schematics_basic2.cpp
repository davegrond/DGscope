#include "toolschematics.h"

void ToolSchematicPainter::drawESeries()
{
    text(280, 120, QStringLiteral("E12 · Ω"), accent, 16);
    const QList<double> values = {1.0, 1.2, 1.5, 1.8, 2.2, 2.7, 3.3, 3.9, 4.7, 5.6, 6.8, 8.2};
    const qreal x0 = 55, x1 = 505, y = 220;
    p.setPen(QPen(ink, 2.2, Qt::SolidLine, Qt::RoundCap));
    p.drawLine(Pt(x0, y), Pt(x1, y));
    for (double value : values) {
        const qreal t = std::log(value / values.first()) / std::log(values.last() / values.first());
        const qreal x = x0 + t * (x1 - x0);
        const bool picked = qFuzzyCompare(value, 4.7);
        p.setPen(QPen(picked ? amber : ink, picked ? 3.2 : 2.0, Qt::SolidLine, Qt::RoundCap));
        p.drawLine(Pt(x, y - 22), Pt(x, y + 22));
        if (picked) {
            p.setPen(QPen(amber, 1.6));
            p.setBrush(Qt::NoBrush);
            p.drawEllipse(Pt(x, y), 24, 24);
        }
        text(x, y + 62, QString::number(value, 'f', 1), picked ? amber : ink, 11, picked);
    }
    text(280, 330, QCoreApplication::translate("Toolset", "Kies een reeks en een waarde"), dim, 11, false);
}

void ToolSchematicPainter::drawReactance()
{
    acSource(Pt(90, 220));
    wire({Pt(90, 130), Pt(90, 186)});
    wire({Pt(90, 254), Pt(90, 320), Pt(250, 320), Pt(250, 130), Pt(193, 130)});
    wire({Pt(90, 130), Pt(187, 130)});
    capacitor(Pt(190, 130), false);
    text(190, 92, QStringLiteral("C"), ink, 14);
    text(190, 360, QStringLiteral("Xc"), amber, 14);

    softLine(Pt(280, 70), Pt(280, 360));

    acSource(Pt(340, 220));
    wire({Pt(340, 130), Pt(340, 186)});
    wire({Pt(340, 254), Pt(340, 320), Pt(495, 320), Pt(495, 130), Pt(469, 130)});
    wire({Pt(340, 130), Pt(385, 130)});
    coilHorizontal(385, 130, 4, 21, 16);
    text(427, 92, QStringLiteral("L"), ink, 14);
    text(427, 360, QStringLiteral("Xl"), amber, 14);
}

void ToolSchematicPainter::drawTransformer()
{
    acSource(Pt(85, 210));
    wire({Pt(85, 110), Pt(85, 176)});
    wire({Pt(85, 244), Pt(85, 320), Pt(175, 320), Pt(175, 280)});
    wire({Pt(85, 110), Pt(175, 110), Pt(175, 120)});
    coilVertical(175, 120, 5, 32, 14, -1);
    p.setPen(QPen(ink, 2.0));
    p.drawLine(Pt(215, 95), Pt(215, 325));
    p.drawLine(Pt(230, 95), Pt(230, 325));
    coilVertical(275, 140, 4, 32, 14, 1);
    wire({Pt(275, 140), Pt(275, 110), Pt(430, 110), Pt(430, 150)});
    resistor(Pt(430, 150), Pt(430, 270));
    wire({Pt(430, 270), Pt(430, 310), Pt(275, 310), Pt(275, 268)});
    text(128, 190, QStringLiteral("Up"), amber, 12);
    text(128, 345, QStringLiteral("Np"), ink, 12);
    text(345, 190, QStringLiteral("Us"), amber, 12);
    text(345, 345, QStringLiteral("Ns"), ink, 12);
    text(468, 210, QStringLiteral("R"), ink, 13);
}

void ToolSchematicPainter::drawAntenna()
{
    p.setPen(QPen(accent, 3.0, Qt::SolidLine, Qt::RoundCap));
    p.drawLine(Pt(120, 160), Pt(270, 160));
    p.drawLine(Pt(290, 160), Pt(440, 160));
    wire({Pt(270, 160), Pt(270, 260)});
    terminal(Pt(270, 260));
    wire({Pt(290, 160), Pt(290, 260)});
    terminal(Pt(290, 260));
    dimension(120, 440, 85, amber);
    text(280, 60, QStringLiteral("λ/2"), amber, 15);
    dimension(120, 270, 320, amber);
    text(195, 350, QStringLiteral("λ/4"), amber, 13);
    dimension(290, 440, 320, amber);
    text(365, 350, QStringLiteral("λ/4"), amber, 13);
    text(280, 390, QCoreApplication::translate("Toolset", "Dipool"), accent, 13);
}

void ToolSchematicPainter::drawDecibel()
{
    terminal(Pt(60, 200));
    terminal(Pt(500, 200));
    terminal(Pt(60, 320));
    terminal(Pt(500, 320));
    wire({Pt(60, 200), Pt(220, 200)});
    QPolygonF amplifier;
    amplifier << Pt(220, 140) << Pt(220, 260) << Pt(380, 200);
    QLinearGradient shade(220, 140, 380, 260);
    shade.setColorAt(0, body.lighter(120));
    shade.setColorAt(1, body.darker(115));
    p.setPen(QPen(ink, 2.2, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
    p.setBrush(shade);
    p.drawPolygon(amplifier);
    p.setBrush(Qt::NoBrush);
    wire({Pt(380, 200), Pt(500, 200)});
    wire({Pt(60, 320), Pt(500, 320)});
    ground(Pt(280, 320));
    text(300, 200, QStringLiteral("A"), accent, 20);
    text(130, 168, QStringLiteral("U₁"), amber, 14);
    text(450, 168, QStringLiteral("U₂"), amber, 14);
    text(300, 295, QStringLiteral("dB"), amber, 15);
}

void ToolSchematicPainter::drawBattery()
{
    battery(Pt(130, 220));
    wire({Pt(130, 130), Pt(130, 190)});
    wire({Pt(130, 250), Pt(130, 320), Pt(410, 320)});
    wire({Pt(130, 130), Pt(410, 130)});
    resistor(Pt(410, 130), Pt(410, 240));
    wire({Pt(410, 240), Pt(410, 320)});
    ground(Pt(280, 320));
    arrow(Pt(250, 168), Pt(330, 168), amber);
    text(290, 195, QStringLiteral("I"), amber, 13);
    text(85, 220, QStringLiteral("C"), ink, 14);
    text(105, 192, QStringLiteral("+"), amber, 13);
    text(105, 252, QStringLiteral("−"), amber, 13);
    text(450, 190, QStringLiteral("R"), ink, 13);
    text(280, 355, QStringLiteral("η"), amber, 14);
}

void ToolSchematicPainter::drawLedsSeries()
{
    battery(Pt(110, 230));
    wire({Pt(110, 130), Pt(110, 200)});
    wire({Pt(110, 260), Pt(110, 330), Pt(470, 330)});
    wire({Pt(110, 130), Pt(150, 130)});
    resistor(Pt(150, 130), Pt(250, 130));
    wire({Pt(250, 130), Pt(285, 130)});
    diodeRight(Pt(285, 121), true);
    wire({Pt(303, 130), Pt(335, 130)});
    diodeRight(Pt(335, 121), true);
    wire({Pt(353, 130), Pt(385, 130)});
    diodeRight(Pt(385, 121), true);
    wire({Pt(403, 130), Pt(470, 130), Pt(470, 330)});
    ground(Pt(350, 330));
    text(60, 230, QStringLiteral("U"), amber, 14);
    text(200, 98, QStringLiteral("R"), ink, 13);
    text(345, 172, QStringLiteral("3 × Vf"), amber, 12);
    arrow(Pt(170, 190), Pt(230, 190), amber);
    text(200, 215, QStringLiteral("I"), amber, 13);
}

void ToolSchematicPainter::drawWheatstone()
{
    const Pt top(280, 90), right(400, 210), bottom(280, 330), left(160, 210);
    battery(Pt(75, 210));
    wire({Pt(280, 90), Pt(75, 90), Pt(75, 180)});
    wire({Pt(75, 240), Pt(75, 330), Pt(280, 330)});
    resistor(top, left);
    resistor(top, right);
    resistor(left, bottom);
    resistor(right, bottom);
    dot(top);
    dot(right);
    dot(bottom);
    dot(left);
    wire({left, Pt(256, 210)});
    wire({Pt(304, 210), right});
    p.setPen(QPen(accent, 2.2));
    p.setBrush(panel);
    p.drawEllipse(Pt(280, 210), 24, 24);
    p.setBrush(Qt::NoBrush);
    text(280, 210, QStringLiteral("V"), accent, 15);
    text(190, 130, QStringLiteral("R₁"), ink, 13);
    text(370, 130, QStringLiteral("R₂"), ink, 13);
    text(190, 290, QStringLiteral("R₃"), ink, 13);
    text(370, 290, QStringLiteral("Rx"), amber, 13);
    text(42, 210, QStringLiteral("U"), amber, 14);
    text(54, 188, QStringLiteral("+"), amber, 12);
    text(54, 236, QStringLiteral("−"), amber, 12);
}

void ToolSchematicPainter::drawOpamp()
{
    terminal(Pt(60, 167));
    terminal(Pt(500, 200));
    wire({Pt(60, 167), Pt(95, 167)});
    resistor(Pt(95, 167), Pt(205, 167));
    wire({Pt(205, 167), Pt(280, 167)});
    dot(Pt(245, 167));
    opamp(QRectF(300, 125, 130, 150));
    wire({Pt(280, 233), Pt(280, 290)});
    ground(Pt(280, 290));
    wire({Pt(450, 200), Pt(500, 200)});
    dot(Pt(465, 200));
    wire({Pt(465, 200), Pt(465, 80), Pt(360, 80)});
    resistor(Pt(360, 80), Pt(260, 80));
    wire({Pt(260, 80), Pt(260, 167)});
    text(60, 137, QStringLiteral("Uin"), amber, 12);
    text(150, 137, QStringLiteral("Rin"), ink, 12);
    text(310, 48, QStringLiteral("Rf"), ink, 12);
    text(500, 170, QStringLiteral("Uuit"), amber, 12);
}

void ToolSchematicPainter::drawTraceWidth()
{
    p.setPen(QPen(ink, 1.8));
    p.setBrush(body);
    p.drawRect(QRectF(100, 174, 360, 126));
    p.setPen(QPen(copperEdge, 1.6));
    p.setBrush(copper);
    p.drawRect(QRectF(200, 150, 160, 24));
    p.setBrush(Qt::NoBrush);
    dimension(200, 360, 350, amber);
    text(280, 382, QStringLiteral("W"), amber, 15);
    dimensionV(150, 174, 390, amber);
    text(450, 162, QCoreApplication::translate("Toolset", "koper"), amber, 11);
    arrow(Pt(230, 112), Pt(330, 112), amber);
    text(355, 112, QStringLiteral("I"), amber, 14);
    for (qreal x : {425.0, 443.0, 461.0}) {
        QPainterPath heat;
        heat.moveTo(x, 285);
        heat.cubicTo(x - 8, 265, x + 8, 245, x, 225);
        p.setPen(QPen(accent, 1.8, Qt::SolidLine, Qt::RoundCap));
        p.setBrush(Qt::NoBrush);
        p.drawPath(heat);
    }
    text(443, 320, QStringLiteral("ΔT"), amber, 13);
}

void ToolSchematicPainter::drawCableLoss()
{
    p.setPen(QPen(ink, 2.0, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
    p.setBrush(body);
    p.drawRoundedRect(QRectF(50, 150, 80, 100), 5, 5);
    p.setBrush(Qt::NoBrush);
    text(90, 200, QStringLiteral("U"), amber, 16);
    wire({Pt(130, 170), Pt(450, 170)});
    wire({Pt(130, 230), Pt(450, 230)});
    resistor(Pt(450, 170), Pt(450, 230));
    dot(Pt(130, 170));
    dot(Pt(130, 230));
    dimension(130, 450, 105, amber);
    text(290, 78, QStringLiteral("L"), amber, 15);
    arrow(Pt(240, 200), Pt(340, 200), amber);
    text(290, 218, QStringLiteral("I"), amber, 12);
    text(492, 200, QStringLiteral("R"), ink, 13);
    ground(Pt(390, 230));
}
