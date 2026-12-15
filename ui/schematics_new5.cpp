#include "toolschematics.h"

#include <QCoreApplication>

void ToolSchematicPainter::drawImpedancePhase()
{
    acSource(Pt(90, 225));
    wire({Pt(90, 130), Pt(90, 191)});
    wire({Pt(90, 259), Pt(90, 330), Pt(440, 330), Pt(440, 213)});
    wire({Pt(90, 130), Pt(125, 130)});
    resistor(Pt(125, 130), Pt(285, 130));
    wire({Pt(285, 130), Pt(440, 130), Pt(440, 207)});
    capacitor(Pt(440, 210), true);
    text(205, 96, QStringLiteral("R"), ink, 14);
    text(480, 210, QStringLiteral("C"), ink, 14);
    text(280, 232, QStringLiteral("Z"), amber, 18);
    text(345, 232, QStringLiteral("φ"), accent, 16);
    text(140, 365, QStringLiteral("R + jX"), dim, 12, false);
}

void ToolSchematicPainter::drawRcCharge()
{
    battery(Pt(95, 230));
    wire({Pt(95, 140), Pt(95, 196)});
    wire({Pt(95, 260), Pt(95, 335), Pt(430, 335)});
    wire({Pt(95, 140), Pt(140, 140)});
    resistor(Pt(140, 140), Pt(280, 140));
    wire({Pt(280, 140), Pt(430, 140), Pt(430, 207)});
    capacitor(Pt(430, 210), true);
    wire({Pt(430, 213), Pt(430, 335)});
    ground(Pt(280, 335));
    text(205, 100, QStringLiteral("R"), ink, 14);
    text(472, 210, QStringLiteral("C"), ink, 14);
    text(350, 145, QStringLiteral("Uc"), amber, 13);
    text(280, 380, QStringLiteral("τ = R × C"), accent, 12);
}

void ToolSchematicPainter::drawLcCircuit()
{
    acSource(Pt(85, 225));
    wire({Pt(85, 130), Pt(85, 191)});
    wire({Pt(85, 259), Pt(85, 335), Pt(460, 335)});
    wire({Pt(85, 130), Pt(135, 130)});
    coilHorizontal(135, 130, 5, 38, 22);
    wire({Pt(325, 130), Pt(460, 130), Pt(460, 207)});
    capacitor(Pt(460, 210), true);
    wire({Pt(460, 213), Pt(460, 335)});
    ground(Pt(280, 335));
    text(230, 96, QStringLiteral("L"), ink, 14);
    text(505, 210, QStringLiteral("C"), ink, 14);
    text(280, 380, QStringLiteral("fr · Q · BW"), accent, 12);
}

void ToolSchematicPainter::drawRmsCrest()
{
    text(280, 36, QStringLiteral("Vrms · Vpk · k"), accent, 13);
    p.setPen(QPen(soft, 1.4));
    for (qreal y : {105.0, 215.0, 325.0})
        p.drawLine(Pt(70, y), Pt(490, y));

    QPainterPath sine;
    sine.moveTo(95, 105);
    for (int i = 0; i < 4; ++i) {
        const qreal x0 = 95 + i * 95;
        const qreal x1 = x0 + 95;
        const qreal up = (i % 2 == 0) ? -45 : 45;
        sine.cubicTo(x0 + 32, 105 + up, x1 - 32, 105 + up, x1, 105);
    }
    p.setPen(QPen(accent, 2.4));
    p.setBrush(Qt::NoBrush);
    p.drawPath(sine);

    p.setPen(QPen(amber, 2.4));
    p.drawPolyline(QPolygonF({Pt(95, 215), Pt(95, 175), Pt(175, 175), Pt(175, 255),
        Pt(255, 255), Pt(255, 175), Pt(335, 175), Pt(335, 255), Pt(415, 255), Pt(415, 175),
        Pt(490, 175)}));

    p.setPen(QPen(ink, 2.4));
    p.drawPolyline(QPolygonF({Pt(95, 325), Pt(130, 285), Pt(165, 365), Pt(200, 285),
        Pt(235, 365), Pt(270, 285), Pt(305, 365), Pt(340, 285), Pt(375, 365), Pt(410, 285),
        Pt(445, 365), Pt(490, 325)}));
}

void ToolSchematicPainter::drawRiseTime()
{
    p.setPen(QPen(soft, 1.4));
    p.drawLine(Pt(70, 325), Pt(490, 325));
    p.drawLine(Pt(70, 100), Pt(70, 325));
    p.setPen(QPen(ink, 1.4, Qt::DashLine));
    p.drawLine(Pt(120, 303), Pt(430, 303));
    p.drawLine(Pt(120, 158), Pt(430, 158));
    p.setPen(QPen(amber, 2.6, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
    p.drawPolyline(QPolygonF({Pt(100, 325), Pt(155, 325), Pt(225, 330), Pt(225, 140),
        Pt(365, 140), Pt(430, 325), Pt(480, 325)}));
    dimension(155, 225, 360, accent);
    text(190, 390, QStringLiteral("tr"), accent, 13);
    text(310, 80, QStringLiteral("BW = 0,35 / tr"), ink, 12);
    text(440, 303, QStringLiteral("10%"), dim, 10, false);
    text(440, 158, QStringLiteral("90%"), dim, 10, false);
}

void ToolSchematicPainter::drawReactiveNetwork()
{
    terminal(Pt(45, 110));
    wire({Pt(45, 110), Pt(60, 110)});
    dot(Pt(60, 110));
    wire({Pt(60, 110), Pt(60, 270), Pt(45, 270)});
    terminal(Pt(45, 270));
    for (int i = 0; i < 3; ++i) {
        const qreal x = 110 + i * 75;
        wire({Pt(60, 110), Pt(x, 110), Pt(x, 193)});
        capacitor(Pt(x, 196), true);
        wire({Pt(x, 199), Pt(x, 270), Pt(60, 270)});
        text(x, 150, QStringLiteral("C%1").arg(i + 1), ink, 11);
    }
    wire({Pt(60, 110), Pt(285, 110)});
    wire({Pt(60, 270), Pt(285, 270)});
    terminal(Pt(285, 110));
    terminal(Pt(285, 270));
    text(170, 345, QStringLiteral("C"), accent, 16);

    terminal(Pt(315, 110));
    wire({Pt(315, 110), Pt(330, 110)});
    dot(Pt(330, 110));
    wire({Pt(330, 110), Pt(330, 285), Pt(315, 285)});
    terminal(Pt(315, 285));
    for (int i = 0; i < 3; ++i) {
        const qreal x = 385 + i * 60;
        wire({Pt(330, 110), Pt(x, 110), Pt(x, 150)});
        coilVertical(x, 150, 3, 25, 12, 1);
        wire({Pt(x, 225), Pt(x, 285), Pt(330, 285)});
        text(x, 325, QStringLiteral("L%1").arg(i + 1), ink, 11);
    }
    wire({Pt(330, 110), Pt(540 - 25, 110)});
    wire({Pt(330, 285), Pt(540 - 25, 285)});
    terminal(Pt(540 - 25, 110));
    terminal(Pt(540 - 25, 285));
    text(420, 370, QStringLiteral("L"), accent, 16);
}

void ToolSchematicPainter::drawESeriesPair()
{
    terminal(Pt(45, 120));
    wire({Pt(45, 120), Pt(75, 120)});
    resistor(Pt(75, 120), Pt(160, 120));
    wire({Pt(160, 120), Pt(180, 120)});
    resistor(Pt(180, 120), Pt(265, 120));
    wire({Pt(265, 120), Pt(305, 120)});
    terminal(Pt(305, 120));
    text(117, 84, QStringLiteral("Ra"), ink, 12);
    text(222, 84, QStringLiteral("Rb"), ink, 12);
    text(165, 165, QCoreApplication::translate("Toolset", "Serie"), accent, 13);

    terminal(Pt(45, 285));
    wire({Pt(45, 285), Pt(95, 285)});
    dot(Pt(95, 285));
    wire({Pt(95, 285), Pt(95, 225), Pt(115, 225)});
    resistor(Pt(115, 225), Pt(225, 225));
    wire({Pt(225, 225), Pt(255, 225), Pt(255, 285)});
    dot(Pt(255, 285));
    wire({Pt(95, 285), Pt(95, 345), Pt(115, 345)});
    resistor(Pt(115, 345), Pt(225, 345));
    wire({Pt(225, 345), Pt(255, 345), Pt(255, 285)});
    wire({Pt(255, 285), Pt(305, 285)});
    terminal(Pt(305, 285));
    text(170, 200, QStringLiteral("Ra"), ink, 12);
    text(170, 380, QStringLiteral("Rb"), ink, 12);
    text(175, 285, QCoreApplication::translate("Toolset", "Parallel"), accent, 12);

    text(420, 190, QStringLiteral("Rs · Rp"), amber, 14);
    text(420, 225, QStringLiteral("→ doel"), dim, 12, false);
}

void ToolSchematicPainter::drawLoadedDivider()
{
    battery(Pt(95, 230));
    wire({Pt(95, 130), Pt(95, 196)});
    wire({Pt(95, 260), Pt(95, 335), Pt(290, 335)});
    wire({Pt(95, 130), Pt(280, 130), Pt(280, 150)});
    resistor(Pt(280, 150), Pt(280, 230));
    dot(Pt(280, 240));
    wire({Pt(280, 230), Pt(280, 240)});
    wire({Pt(280, 240), Pt(445, 240)});
    terminal(Pt(445, 240));
    wire({Pt(280, 240), Pt(280, 252)});
    resistor(Pt(280, 252), Pt(280, 322));
    wire({Pt(280, 322), Pt(280, 335)});
    dot(Pt(375, 240));
    wire({Pt(375, 240), Pt(375, 252)});
    resistor(Pt(375, 252), Pt(375, 322));
    wire({Pt(375, 322), Pt(375, 335), Pt(280, 335)});
    ground(Pt(325, 335));
    text(318, 195, QStringLiteral("R₁"), ink, 13);
    text(318, 292, QStringLiteral("R₂"), ink, 13);
    text(415, 292, QStringLiteral("Rlast"), ink, 12);
    text(485, 212, QStringLiteral("Uuit"), amber, 12);
}

void ToolSchematicPainter::drawCurrentShunt()
{
    terminal(Pt(55, 130));
    wire({Pt(55, 130), Pt(85, 130)});
    resistor(Pt(85, 130), Pt(225, 130));
    wire({Pt(225, 130), Pt(395, 130), Pt(395, 150)});
    resistor(Pt(395, 150), Pt(395, 300));
    wire({Pt(395, 300), Pt(395, 335), Pt(55, 335)});
    terminal(Pt(55, 335));
    ground(Pt(250, 335));
    arrow(Pt(250, 165), Pt(330, 165), amber);
    text(290, 192, QStringLiteral("I"), amber, 13);
    text(155, 95, QStringLiteral("Rsh"), ink, 13);
    text(440, 225, QStringLiteral("Rlast"), ink, 12);
    dimensionV(110, 150, 260, accent);
    text(295, 112, QStringLiteral("Vsh"), accent, 12);
}

void ToolSchematicPainter::drawTemperatureSensor()
{
    battery(Pt(90, 235));
    wire({Pt(90, 145), Pt(90, 200)});
    wire({Pt(90, 270), Pt(90, 335), Pt(400, 335)});
    wire({Pt(90, 145), Pt(150, 145)});
    resistor(Pt(150, 145), Pt(315, 145));
    wire({Pt(315, 145), Pt(400, 145), Pt(400, 190)});
    chip(QRectF(345, 190, 110, 52), QStringLiteral("T °C"), 15);
    wire({Pt(400, 242), Pt(400, 335)});
    ground(Pt(270, 335));
    text(232, 105, QStringLiteral("PT100 · NTC"), ink, 12);
    text(232, 185, QStringLiteral("R(T)"), amber, 12);
}

void ToolSchematicPainter::drawSallenKey()
{
    // Equal-component low-pass with non-inverting gain K = 1 + Rf/Rg.
    opamp(QRectF(330, 150, 120, 100));
    wire({Pt(40, 222), Pt(60, 222)});
    terminal(Pt(40, 222));
    resistor(Pt(60, 222), Pt(150, 222));
    wire({Pt(150, 222), Pt(180, 222)});
    resistor(Pt(180, 222), Pt(270, 222));
    wire({Pt(270, 222), Pt(310, 222)});
    wire({Pt(160, 222), Pt(160, 360), Pt(217, 360)});
    capacitor(Pt(220, 360), false);
    wire({Pt(223, 360), Pt(490, 360), Pt(490, 200)});
    wire({Pt(285, 222), Pt(285, 277)});
    capacitor(Pt(285, 280), true);
    wire({Pt(285, 283), Pt(285, 320)});
    ground(Pt(285, 320));
    wire({Pt(470, 200), Pt(520, 200)});
    terminal(Pt(520, 200));
    wire({Pt(490, 200), Pt(490, 85), Pt(440, 85)});
    resistor(Pt(440, 85), Pt(340, 85));
    wire({Pt(340, 85), Pt(280, 85), Pt(280, 178), Pt(310, 178)});
    resistor(Pt(280, 85), Pt(180, 85));
    wire({Pt(180, 85), Pt(130, 85), Pt(130, 125)});
    ground(Pt(130, 125));
    for (Pt node : {Pt(160, 222), Pt(285, 222), Pt(280, 85), Pt(490, 200)})
        dot(node);
    text(105, 192, QStringLiteral("R₁"), ink, 14);
    text(225, 192, QStringLiteral("R₂"), ink, 14);
    text(230, 55, QStringLiteral("Rg"), ink, 14);
    text(390, 55, QStringLiteral("Rf"), ink, 14);
    text(220, 390, QStringLiteral("C₁"), ink, 14);
    text(320, 280, QStringLiteral("C₂"), ink, 14);
}

void ToolSchematicPainter::drawDifferenceAmp()
{
    opamp(QRectF(290, 150, 120, 100));
    for (int y : {178, 222}) {
        wire({Pt(50, y), Pt(85, y)});
        terminal(Pt(50, y));
        resistor(Pt(85, y), Pt(185, y));
        wire({Pt(185, y), Pt(270, y)});
        dot(Pt(230, y));
    }
    wire({Pt(230, 222), Pt(230, 255)});
    resistor(Pt(230, 255), Pt(230, 345));
    wire({Pt(230, 345), Pt(230, 365)});
    ground(Pt(230, 365));
    wire({Pt(430, 200), Pt(505, 200)});
    terminal(Pt(505, 200));
    wire({Pt(465, 200), Pt(465, 80), Pt(405, 80)});
    resistor(Pt(305, 80), Pt(405, 80));
    wire({Pt(305, 80), Pt(230, 80), Pt(230, 178)});
    dot(Pt(465, 200));
    text(135, 148, QStringLiteral("Rin"), ink, 14);
    text(135, 252, QStringLiteral("Rin"), ink, 14);
    text(355, 50, QStringLiteral("Rf"), ink, 14);
    text(265, 300, QStringLiteral("Rf"), ink, 14);
    text(50, 148, QStringLiteral("U₁"), amber, 14);
    text(50, 252, QStringLiteral("U₂"), amber, 14);
    text(505, 170, QStringLiteral("Uuit"), amber, 14);
}

void ToolSchematicPainter::drawOpampSpeed()
{
    opamp(QRectF(150, 135, 130, 110));
    terminal(Pt(45, 175));
    wire({Pt(45, 175), Pt(130, 175), Pt(130, 166), Pt(150, 166)});
    terminal(Pt(45, 225));
    wire({Pt(45, 225), Pt(130, 225), Pt(130, 215), Pt(150, 215)});
    wire({Pt(280, 190), Pt(500, 190)});
    terminal(Pt(500, 190));
    text(350, 75, QStringLiteral("GBW · SR"), accent, 14);
    p.setPen(QPen(soft, 1.4));
    p.drawLine(Pt(80, 355), Pt(480, 355));
    p.drawLine(Pt(280, 285), Pt(280, 390));
    p.setPen(QPen(amber, 2.4));
    p.drawPolyline(QPolygonF({Pt(100, 355), Pt(165, 300), Pt(230, 355), Pt(295, 410),
        Pt(295, 355), Pt(360, 300), Pt(425, 355), Pt(490, 355)}));
    text(280, 405, QStringLiteral("fmax"), dim, 11, false);
}

void ToolSchematicPainter::drawI2cPullup()
{
    terminal(Pt(260, 35));
    wire({Pt(260, 35), Pt(260, 70)});
    dot(Pt(260, 70));
    wire({Pt(150, 70), Pt(430, 70)});
    dot(Pt(200, 70));
    wire({Pt(200, 70), Pt(200, 95)});
    resistor(Pt(200, 95), Pt(200, 165));
    dot(Pt(360, 70));
    wire({Pt(360, 70), Pt(360, 95)});
    resistor(Pt(360, 95), Pt(360, 165));
    wire({Pt(200, 165), Pt(200, 205)});
    wire({Pt(60, 205), Pt(500, 205)});
    terminal(Pt(60, 205));
    terminal(Pt(500, 205));
    wire({Pt(360, 165), Pt(360, 290)});
    wire({Pt(60, 290), Pt(500, 290)});
    terminal(Pt(60, 290));
    terminal(Pt(500, 290));
    dot(Pt(290, 205));
    wire({Pt(290, 205), Pt(290, 230)});
    capacitor(Pt(290, 233), true);
    wire({Pt(290, 236), Pt(290, 350)});
    ground(Pt(290, 350));
    text(230, 135, QStringLiteral("Rp"), ink, 12);
    text(390, 135, QStringLiteral("Rp"), ink, 12);
    text(530, 205, QStringLiteral("SDA"), amber, 11);
    text(530, 290, QStringLiteral("SCL"), amber, 11);
    text(335, 245, QStringLiteral("Cbus"), ink, 12);
    text(100, 35, QStringLiteral("Vdd"), amber, 12);
}

void ToolSchematicPainter::drawAdcInput()
{
    terminal(Pt(50, 145));
    wire({Pt(50, 145), Pt(85, 145)});
    resistor(Pt(85, 145), Pt(210, 145));
    wire({Pt(210, 145), Pt(330, 145)});
    dot(Pt(235, 145));
    wire({Pt(235, 145), Pt(235, 180)});
    resistor(Pt(235, 180), Pt(235, 285));
    wire({Pt(235, 285), Pt(235, 320)});
    ground(Pt(235, 320));
    dot(Pt(295, 145));
    wire({Pt(295, 145), Pt(295, 205)});
    capacitor(Pt(295, 208), true);
    wire({Pt(295, 211), Pt(295, 320)});
    wire({Pt(235, 320), Pt(295, 320)});
    chip(QRectF(330, 105, 130, 80), QStringLiteral("ADC"), 16);
    wire({Pt(460, 145), Pt(505, 145)});
    terminal(Pt(505, 145));
    text(145, 110, QStringLiteral("R₁"), ink, 12);
    text(205, 240, QStringLiteral("R₂"), ink, 12);
    text(325, 208, QStringLiteral("C"), ink, 12);
    text(390, 230, QStringLiteral("bits · LSB"), dim, 11, false);
    text(85, 350, QStringLiteral("Vin"), amber, 12);
}

void ToolSchematicPainter::drawBuckConverter()
{
    terminal(Pt(70, 85));
    wire({Pt(70, 85), Pt(70, 120), Pt(210, 120)});
    chip(QRectF(210, 95, 70, 50), QStringLiteral("Q"), 14);
    wire({Pt(245, 145), Pt(245, 200)});
    dot(Pt(245, 200));
    wire({Pt(245, 200), Pt(245, 220)});
    diodeDown(Pt(236, 220));
    wire({Pt(245, 238), Pt(245, 330)});
    wire({Pt(245, 200), Pt(300, 200)});
    coilHorizontal(300, 200, 5, 32, 18);
    wire({Pt(460, 200), Pt(520, 200)});
    terminal(Pt(520, 200));
    dot(Pt(490, 200));
    wire({Pt(490, 200), Pt(490, 235)});
    capacitor(Pt(490, 238), true);
    wire({Pt(490, 241), Pt(490, 330)});
    wire({Pt(245, 330), Pt(490, 330)});
    ground(Pt(370, 330));
    text(120, 80, QStringLiteral("Vin"), amber, 12);
    text(355, 160, QStringLiteral("L"), ink, 13);
    text(530, 238, QStringLiteral("C"), ink, 13);
    text(520, 165, QStringLiteral("Vout"), amber, 11);
    text(195, 235, QStringLiteral("D"), ink, 12);
}

void ToolSchematicPainter::drawBoostConverter()
{
    terminal(Pt(55, 160));
    wire({Pt(55, 160), Pt(100, 160)});
    coilHorizontal(100, 160, 5, 30, 19);
    wire({Pt(250, 160), Pt(350, 160)});
    dot(Pt(300, 160));
    wire({Pt(300, 160), Pt(300, 195)});
    chip(QRectF(270, 195, 60, 50), QStringLiteral("Q"), 14);
    wire({Pt(300, 245), Pt(300, 325)});
    diodeRight(Pt(350, 151));
    wire({Pt(368, 160), Pt(490, 160)});
    terminal(Pt(530, 160));
    dot(Pt(470, 160));
    wire({Pt(470, 160), Pt(470, 230)});
    capacitor(Pt(470, 233), true);
    wire({Pt(470, 236), Pt(470, 325)});
    wire({Pt(300, 325), Pt(470, 325)});
    ground(Pt(385, 325));
    text(80, 125, QStringLiteral("Vin"), amber, 12);
    text(175, 122, QStringLiteral("L"), ink, 13);
    text(415, 122, QStringLiteral("D"), ink, 13);
    text(510, 230, QStringLiteral("C"), ink, 13);
    text(530, 120, QStringLiteral("Vout"), amber, 11);
}

void ToolSchematicPainter::drawRectifierSmoothing()
{
    acSource(Pt(80, 215));
    wire({Pt(80, 115), Pt(80, 181)});
    wire({Pt(80, 249), Pt(80, 330), Pt(180, 330), Pt(180, 265)});
    wire({Pt(80, 115), Pt(190, 115), Pt(190, 170)});
    chip(QRectF(190, 150, 130, 115), QStringLiteral("~ + −"), 16);
    wire({Pt(320, 185), Pt(500, 185)});
    terminal(Pt(540, 185));
    dot(Pt(395, 185));
    wire({Pt(395, 185), Pt(395, 232)});
    capacitor(Pt(395, 235), true);
    wire({Pt(395, 238), Pt(395, 330)});
    dot(Pt(470, 185));
    wire({Pt(470, 185), Pt(470, 220)});
    resistor(Pt(470, 220), Pt(470, 300));
    wire({Pt(470, 300), Pt(470, 330)});
    wire({Pt(320, 250), Pt(340, 250), Pt(340, 330), Pt(500, 330)});
    ground(Pt(420, 330));
    text(45, 385, QStringLiteral("Uac"), amber, 12);
    text(535, 145, QStringLiteral("Udc"), amber, 12);
    text(440, 235, QStringLiteral("C"), ink, 12);
    text(500, 260, QStringLiteral("R"), ink, 12);
    text(140, 70, QStringLiteral("ΔU"), dim, 12, false);
}

void ToolSchematicPainter::drawMosfetGate()
{
    mosfet(Pt(310, 235));
    terminal(Pt(55, 110));
    wire({Pt(55, 110), Pt(90, 110)});
    resistor(Pt(90, 110), Pt(215, 110));
    wire({Pt(215, 110), Pt(245, 110), Pt(245, 235), Pt(276, 235)});
    terminal(Pt(480, 65));
    wire({Pt(480, 65), Pt(324, 65), Pt(324, 75)});
    resistor(Pt(324, 75), Pt(324, 140));
    wire({Pt(324, 140), Pt(324, 199)});
    wire({Pt(324, 271), Pt(324, 325)});
    wire({Pt(150, 325), Pt(324, 325)});
    ground(Pt(230, 325));
    terminal(Pt(55, 325));
    wire({Pt(55, 325), Pt(150, 325)});
    text(120, 80, QStringLiteral("Vdrv"), amber, 11);
    text(460, 95, QStringLiteral("Vdd"), amber, 12);
    text(155, 150, QStringLiteral("Rg"), ink, 12);
    text(375, 190, QStringLiteral("Qg"), accent, 11);
    text(210, 265, QStringLiteral("Ciss"), dim, 11, false);
    text(410, 235, QStringLiteral("Vgs"), amber, 11);
}

void ToolSchematicPainter::drawInductorSaturation()
{
    terminal(Pt(50, 170));
    wire({Pt(50, 170), Pt(130, 170)});
    coilHorizontal(130, 170, 6, 42, 24);
    wire({Pt(382, 170), Pt(500, 170)});
    terminal(Pt(500, 170));
    p.setPen(QPen(ink, 2.0));
    p.drawLine(Pt(110, 192), Pt(405, 192));
    p.drawLine(Pt(110, 202), Pt(405, 202));
    text(280, 85, QStringLiteral("L · N · Ae · Bsat"), accent, 13);
    QPainterPath curve;
    curve.moveTo(90, 350);
    curve.cubicTo(180, 340, 240, 300, 270, 275);
    curve.cubicTo(300, 300, 360, 340, 450, 350);
    p.setPen(QPen(soft, 1.4));
    p.drawLine(Pt(90, 350), Pt(460, 350));
    p.drawLine(Pt(270, 245), Pt(270, 395));
    p.setPen(QPen(amber, 2.4));
    p.drawPath(curve);
    text(420, 325, QStringLiteral("B(H)"), dim, 11, false);
}

void ToolSchematicPainter::drawRcSnubber()
{
    terminal(Pt(55, 110));
    wire({Pt(55, 110), Pt(470, 110)});
    dot(Pt(200, 110));
    wire({Pt(200, 110), Pt(200, 150)});
    diodeDown(Pt(191, 150));
    wire({Pt(200, 168), Pt(200, 330)});
    dot(Pt(355, 110));
    wire({Pt(355, 110), Pt(355, 135)});
    resistor(Pt(355, 135), Pt(355, 215));
    wire({Pt(355, 215), Pt(355, 240)});
    capacitor(Pt(355, 243), true);
    wire({Pt(355, 246), Pt(355, 330)});
    wire({Pt(100, 330), Pt(470, 330)});
    ground(Pt(270, 330));
    text(200, 100, QStringLiteral("D"), ink, 12);
    text(410, 175, QStringLiteral("R"), ink, 13);
    text(410, 245, QStringLiteral("Csnub"), ink, 12);
    text(280, 65, QStringLiteral("L · C"), accent, 12);
}

void ToolSchematicPainter::drawTvsProtection()
{
    terminal(Pt(55, 140));
    wire({Pt(55, 140), Pt(415, 140)});
    dot(Pt(240, 140));
    wire({Pt(240, 140), Pt(240, 175)});
    diodeDown(Pt(231, 175), false, true);
    wire({Pt(240, 193), Pt(240, 315)});
    dot(Pt(390, 140));
    wire({Pt(390, 140), Pt(390, 180)});
    resistor(Pt(390, 180), Pt(390, 290));
    wire({Pt(390, 290), Pt(390, 315)});
    wire({Pt(100, 315), Pt(430, 315)});
    ground(Pt(300, 315));
    text(240, 340, QStringLiteral("TVS"), accent, 12);
    text(385, 110, QStringLiteral("Vwm · Vc"), amber, 11);
    text(315, 205, QStringLiteral("Ipp"), amber, 11);
}

void ToolSchematicPainter::drawInrush()
{
    battery(Pt(90, 235));
    wire({Pt(90, 145), Pt(90, 201)});
    wire({Pt(90, 265), Pt(90, 335), Pt(430, 335)});
    wire({Pt(90, 145), Pt(140, 145)});
    resistor(Pt(140, 145), Pt(280, 145));
    wire({Pt(280, 145), Pt(430, 145), Pt(430, 207)});
    capacitor(Pt(430, 210), true);
    wire({Pt(430, 213), Pt(430, 335)});
    ground(Pt(280, 335));
    arrow(Pt(315, 195), Pt(395, 195), amber);
    text(355, 222, QStringLiteral("Ipk"), amber, 12);
    text(205, 105, QStringLiteral("Rcold"), ink, 12);
    text(475, 210, QStringLiteral("C"), ink, 13);
    text(280, 380, QStringLiteral("I²t · E = ½CU²"), accent, 12);
}

void ToolSchematicPainter::drawBatteryRuntime()
{
    battery(Pt(105, 230));
    wire({Pt(105, 140), Pt(105, 196)});
    wire({Pt(105, 260), Pt(105, 335), Pt(420, 335)});
    wire({Pt(105, 140), Pt(160, 140)});
    chip(QRectF(160, 110, 100, 60), QStringLiteral("LOAD"), 12);
    wire({Pt(260, 140), Pt(410, 140), Pt(410, 165)});
    resistor(Pt(410, 165), Pt(410, 295));
    wire({Pt(410, 295), Pt(410, 335)});
    ground(Pt(280, 335));
    arrow(Pt(290, 225), Pt(365, 225), amber);
    text(330, 252, QStringLiteral("I"), amber, 12);
    text(280, 380, QStringLiteral("C · I · t · Wh"), accent, 12);
}

void ToolSchematicPainter::drawAcPower()
{
    acSource(Pt(90, 225));
    wire({Pt(90, 130), Pt(90, 191)});
    wire({Pt(90, 259), Pt(90, 330), Pt(460, 330)});
    wire({Pt(90, 130), Pt(145, 130)});
    resistor(Pt(145, 130), Pt(335, 130));
    wire({Pt(335, 130), Pt(460, 130), Pt(460, 330)});
    ground(Pt(280, 330));
    text(240, 95, QStringLiteral("R"), ink, 13);
    text(280, 215, QStringLiteral("P · Q · S"), accent, 15);
    text(280, 255, QStringLiteral("cosφ"), amber, 13);
    arrow(Pt(210, 190), Pt(320, 190), amber);
    text(265, 170, QStringLiteral("φ"), amber, 13);
}

void ToolSchematicPainter::drawTransformerEfficiency()
{
    acSource(Pt(80, 215));
    wire({Pt(80, 115), Pt(80, 181)});
    wire({Pt(80, 249), Pt(80, 325), Pt(170, 325), Pt(170, 285)});
    wire({Pt(80, 115), Pt(175, 115), Pt(175, 125)});
    coilVertical(175, 125, 5, 32, 14, -1);
    p.setPen(QPen(ink, 2.0));
    p.drawLine(Pt(215, 100), Pt(215, 325));
    p.drawLine(Pt(230, 100), Pt(230, 325));
    coilVertical(275, 145, 4, 32, 14, 1);
    wire({Pt(275, 145), Pt(275, 115), Pt(430, 115), Pt(430, 160)});
    resistor(Pt(430, 160), Pt(430, 280));
    wire({Pt(430, 280), Pt(430, 325), Pt(275, 325), Pt(275, 273)});
    arrow(Pt(130, 70), Pt(215, 70), amber);
    text(170, 42, QStringLiteral("Pin"), amber, 12);
    arrow(Pt(370, 70), Pt(455, 70), accent);
    text(415, 42, QStringLiteral("Pout"), accent, 12);
    text(350, 200, QStringLiteral("η"), accent, 16);
    text(120, 370, QStringLiteral("Unl · Ufl"), ink, 11);
}

static QLinearGradient copperFinish(qreal top, qreal bottom)
{
    QLinearGradient metal(0, top, 0, bottom);
    metal.setColorAt(0, QColor("#97502b"));
    metal.setColorAt(0.23, QColor("#ffd3a0"));
    metal.setColorAt(0.55, QColor("#d08a4e"));
    metal.setColorAt(1, QColor("#91411f"));
    return metal;
}

void ToolSchematicPainter::drawWireAwg()
{
    p.setPen(QPen(copperFinish(195, 215), 20, Qt::SolidLine, Qt::RoundCap));
    p.drawLine(Pt(90, 205), Pt(470, 205));
    p.setPen(QPen(copperEdge, 2.0, Qt::SolidLine, Qt::RoundCap));
    p.drawLine(Pt(90, 198), Pt(470, 198));
    terminal(Pt(55, 205));
    wire({Pt(55, 205), Pt(90, 205)});
    terminal(Pt(505, 205));
    wire({Pt(470, 205), Pt(505, 205)});
    dimension(90, 470, 285, amber);
    text(280, 320, QStringLiteral("l"), amber, 12);
    dimensionV(185, 225, 530, accent);
    text(510, 160, QStringLiteral("d"), accent, 12);
    text(280, 95, QStringLiteral("AWG · d · mm² · Ω/m"), accent, 13);
}

void ToolSchematicPainter::drawTraceImpedance()
{
    p.setPen(QPen(ink, 1.8));
    p.setBrush(body.darker(108));
    p.drawRect(QRectF(90, 160, 380, 150));
    p.setBrush(copperFinish(300, 318));
    p.drawRect(QRectF(90, 300, 380, 18));
    p.setBrush(copperFinish(142, 160));
    p.drawRect(QRectF(215, 142, 130, 18));
    p.setBrush(Qt::NoBrush);
    dimension(215, 345, 112, amber);
    text(280, 82, QStringLiteral("W"), amber, 12);
    dimensionV(160, 300, 455, accent);
    text(495, 230, QStringLiteral("H"), accent, 12);
    text(145, 385, QStringLiteral("εr"), ink, 13);
    text(280, 385, QStringLiteral("Zo"), accent, 14);
    text(280, 240, QStringLiteral("FR-4"), dim, 12, false);
}

void ToolSchematicPainter::drawTraceResistance()
{
    p.setPen(QPen(copperEdge, 2.0));
    p.setBrush(copperFinish(165, 213));
    p.drawRect(QRectF(95, 165, 350, 48));
    p.setBrush(Qt::NoBrush);
    terminal(Pt(55, 189));
    wire({Pt(55, 189), Pt(95, 189)});
    terminal(Pt(485, 189));
    wire({Pt(445, 189), Pt(485, 189)});
    arrow(Pt(175, 189), Pt(365, 189), ink);
    text(270, 225, QStringLiteral("I"), ink, 12);
    dimension(95, 445, 285, amber);
    text(270, 320, QStringLiteral("l"), amber, 12);
    dimensionV(165, 213, 505, accent);
    text(530, 145, QStringLiteral("w"), accent, 12);
    text(280, 95, QStringLiteral("R · ΔU · P · I_fuse"), accent, 13);
}

void ToolSchematicPainter::drawCrystalLoad()
{
    terminal(Pt(55, 160));
    wire({Pt(55, 160), Pt(255, 160)});
    p.setPen(QPen(ink, 2.4));
    p.setBrush(Qt::NoBrush);
    p.drawLine(Pt(255, 118), Pt(255, 202));
    p.drawLine(Pt(305, 118), Pt(305, 202));
    p.drawRect(QRectF(265, 132, 30, 56));
    wire({Pt(305, 160), Pt(505, 160)});
    terminal(Pt(505, 160));
    dot(Pt(155, 160));
    wire({Pt(155, 160), Pt(155, 240)});
    capacitor(Pt(155, 243), true);
    wire({Pt(155, 246), Pt(155, 325)});
    dot(Pt(405, 160));
    wire({Pt(405, 160), Pt(405, 240)});
    capacitor(Pt(405, 243), true);
    wire({Pt(405, 246), Pt(405, 325)});
    wire({Pt(155, 325), Pt(405, 325)});
    ground(Pt(280, 325));
    text(280, 90, QStringLiteral("XTAL"), accent, 13);
    text(110, 275, QStringLiteral("C₁"), ink, 12);
    text(450, 275, QStringLiteral("C₂"), ink, 12);
    text(280, 375, QStringLiteral("CL · ppm"), amber, 12);
}
