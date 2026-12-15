#include "toolschematics.h"

void ToolSchematicPainter::drawOhm()
{
    battery(Pt(130, 235));
    wire({Pt(130, 140), Pt(130, 205)});
    wire({Pt(130, 265), Pt(130, 330), Pt(430, 330), Pt(430, 140), Pt(354, 140)});
    wire({Pt(130, 140), Pt(206, 140)});
    resistor(Pt(206, 140), Pt(354, 140));
    text(82, 235, QStringLiteral("U"), amber, 17);
    text(280, 102, QStringLiteral("R"), ink, 15);
    text(100, 204, QStringLiteral("+"), amber, 14);
    text(100, 266, QStringLiteral("−"), amber, 14);
    arrow(Pt(352, 184), Pt(412, 184), amber);
    text(382, 209, QStringLiteral("I"), amber, 15);
}

void ToolSchematicPainter::drawDivider()
{
    battery(Pt(140, 235));
    wire({Pt(140, 110), Pt(140, 205)});
    wire({Pt(140, 265), Pt(140, 360), Pt(280, 360)});
    wire({Pt(140, 110), Pt(280, 110), Pt(280, 132)});
    resistor(Pt(280, 132), Pt(280, 218));
    wire({Pt(280, 218), Pt(280, 230)});
    dot(Pt(280, 230));
    wire({Pt(280, 230), Pt(430, 230)});
    terminal(Pt(430, 230));
    wire({Pt(280, 230), Pt(280, 248)});
    resistor(Pt(280, 248), Pt(280, 334));
    wire({Pt(280, 334), Pt(280, 360)});
    ground(Pt(280, 360));
    text(92, 235, QStringLiteral("U"), amber, 16);
    text(108, 204, QStringLiteral("+"), amber, 13);
    text(108, 266, QStringLiteral("−"), amber, 13);
    text(334, 175, QStringLiteral("R₁"), ink, 14);
    text(334, 291, QStringLiteral("R₂"), ink, 14);
    text(470, 205, QStringLiteral("U₂"), amber, 15);
}

void ToolSchematicPainter::drawLedResistor()
{
    battery(Pt(140, 235));
    wire({Pt(140, 130), Pt(140, 205)});
    wire({Pt(140, 265), Pt(140, 340), Pt(430, 340)});
    wire({Pt(140, 130), Pt(200, 130)});
    resistor(Pt(200, 130), Pt(320, 130));
    wire({Pt(320, 130), Pt(430, 130), Pt(430, 170)});
    diodeDown(Pt(421, 170), true);
    wire({Pt(430, 188), Pt(430, 340)});
    ground(Pt(285, 340));
    text(88, 235, QStringLiteral("U"), amber, 16);
    text(108, 204, QStringLiteral("+"), amber, 13);
    text(108, 266, QStringLiteral("−"), amber, 13);
    text(260, 98, QStringLiteral("R"), ink, 14);
    text(480, 188, QStringLiteral("Vf"), amber, 13);
    arrow(Pt(340, 178), Pt(402, 178), amber);
    text(371, 203, QStringLiteral("I"), amber, 14);
}

void ToolSchematicPainter::drawRcFilter()
{
    terminal(Pt(60, 150));
    terminal(Pt(500, 150));
    terminal(Pt(60, 330));
    terminal(Pt(500, 330));
    wire({Pt(60, 150), Pt(130, 150)});
    resistor(Pt(130, 150), Pt(250, 150));
    wire({Pt(250, 150), Pt(300, 150)});
    dot(Pt(300, 150));
    wire({Pt(300, 150), Pt(500, 150)});
    wire({Pt(300, 150), Pt(300, 207)});
    capacitor(Pt(300, 210), true);
    wire({Pt(300, 213), Pt(300, 330)});
    wire({Pt(60, 330), Pt(500, 330)});
    ground(Pt(180, 330));
    text(60, 120, QStringLiteral("Uin"), amber, 13);
    text(500, 120, QStringLiteral("Uuit"), amber, 13);
    text(190, 114, QStringLiteral("R"), ink, 14);
    text(340, 210, QStringLiteral("C"), ink, 14);
}

void ToolSchematicPainter::drawResistors()
{
    terminal(Pt(40, 150));
    wire({Pt(40, 150), Pt(80, 150)});
    resistor(Pt(80, 150), Pt(170, 150));
    wire({Pt(170, 150), Pt(190, 150)});
    resistor(Pt(190, 150), Pt(280, 150));
    wire({Pt(280, 150), Pt(305, 150)});
    terminal(Pt(305, 150));
    text(125, 112, QStringLiteral("R₁"), ink, 13);
    text(235, 112, QStringLiteral("R₂"), ink, 13);
    text(172, 208, QCoreApplication::translate("Toolset", "Serie"), accent, 14);

    softLine(Pt(315, 60), Pt(315, 360));

    terminal(Pt(340, 200));
    wire({Pt(340, 200), Pt(390, 200)});
    dot(Pt(390, 200));
    wire({Pt(390, 200), Pt(390, 125), Pt(410, 125)});
    resistor(Pt(410, 125), Pt(490, 125));
    wire({Pt(490, 125), Pt(515, 125), Pt(515, 200)});
    dot(Pt(515, 200));
    wire({Pt(390, 200), Pt(390, 275), Pt(410, 275)});
    resistor(Pt(410, 275), Pt(490, 275));
    wire({Pt(490, 275), Pt(515, 275), Pt(515, 200)});
    wire({Pt(515, 200), Pt(535, 200)});
    terminal(Pt(535, 200));
    text(450, 95, QStringLiteral("R₁"), ink, 13);
    text(450, 305, QStringLiteral("R₂"), ink, 13);
    text(452, 350, QCoreApplication::translate("Toolset", "Parallel"), accent, 14);
}

void ToolSchematicPainter::drawLm317()
{
    terminal(Pt(55, 160));
    chip(QRectF(185, 130, 130, 60), QStringLiteral("LM317"), 15);
    wire({Pt(55, 160), Pt(185, 160)});
    dot(Pt(130, 160));
    wire({Pt(130, 160), Pt(130, 237)});
    capacitor(Pt(130, 244), true);
    wire({Pt(130, 247), Pt(130, 330)});
    wire({Pt(315, 160), Pt(495, 160)});
    terminal(Pt(495, 160));
    dot(Pt(380, 160));
    dot(Pt(440, 160));
    wire({Pt(440, 160), Pt(440, 237)});
    capacitor(Pt(440, 244), true);
    wire({Pt(440, 247), Pt(440, 330)});
    wire({Pt(380, 160), Pt(380, 166)});
    resistor(Pt(380, 166), Pt(380, 236));
    wire({Pt(380, 236), Pt(380, 248)});
    dot(Pt(380, 248));
    wire({Pt(380, 248), Pt(380, 262)});
    resistor(Pt(380, 262), Pt(380, 330));
    wire({Pt(250, 190), Pt(250, 248), Pt(380, 248)});
    wire({Pt(130, 330), Pt(440, 330)});
    ground(Pt(280, 330));
    text(55, 130, QStringLiteral("Uin"), amber, 13);
    text(495, 130, QStringLiteral("Uuit"), amber, 13);
    text(418, 200, QStringLiteral("R₁"), ink, 13);
    text(418, 296, QStringLiteral("R₂"), ink, 13);
    text(100, 244, QStringLiteral("C₁"), ink, 12);
    text(470, 244, QStringLiteral("C₂"), ink, 12);
    text(280, 228, QStringLiteral("ADJ"), accent, 10);
}

void ToolSchematicPainter::drawAstable555()
{
    chip(QRectF(265, 150, 145, 150), QStringLiteral("555"), 18);
    terminal(Pt(60, 40));
    wire({Pt(60, 40), Pt(60, 60), Pt(340, 60)});
    wire({Pt(340, 60), Pt(340, 150)});
    wire({Pt(305, 60), Pt(305, 150)});
    dot(Pt(80, 60));
    wire({Pt(80, 60), Pt(80, 75)});
    resistor(Pt(80, 75), Pt(80, 145));
    wire({Pt(80, 145), Pt(80, 175)});
    dot(Pt(80, 175));
    wire({Pt(80, 175), Pt(80, 185)});
    resistor(Pt(80, 185), Pt(80, 255));
    wire({Pt(80, 255), Pt(80, 275)});
    dot(Pt(80, 275));
    wire({Pt(80, 275), Pt(80, 289)});
    capacitor(Pt(80, 292), true);
    wire({Pt(80, 295), Pt(80, 345)});
    ground(Pt(80, 345));
    wire({Pt(80, 175), Pt(220, 175), Pt(220, 190), Pt(265, 190)});
    wire({Pt(80, 275), Pt(220, 275), Pt(220, 235), Pt(265, 235)});
    wire({Pt(220, 275), Pt(265, 275)});
    wire({Pt(340, 300), Pt(340, 375)});
    ground(Pt(340, 375));
    wire({Pt(410, 225), Pt(495, 225)});
    terminal(Pt(495, 225));
    p.setPen(QPen(accent, 2.2, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
    p.setBrush(Qt::NoBrush);
    p.drawPolyline(QPolygonF({Pt(430, 125), Pt(430, 98), Pt(460, 98), Pt(460, 125),
                              Pt(490, 125), Pt(490, 98), Pt(510, 98)}));
    textLeft(200, 180, QStringLiteral("DISCH"), dim, 9, false);
    textLeft(203, 225, QStringLiteral("THRES"), dim, 9, false);
    textLeft(203, 265, QStringLiteral("TRIG"), dim, 9, false);
    text(60, 22, QStringLiteral("Vcc"), amber, 13);
    text(115, 112, QStringLiteral("R₁"), ink, 13);
    text(115, 222, QStringLiteral("R₂"), ink, 13);
    text(115, 294, QStringLiteral("C"), ink, 13);
    text(495, 255, QCoreApplication::translate("Toolset", "Uitgang"), accent, 11);
}

void ToolSchematicPainter::drawMonostable555()
{
    chip(QRectF(265, 160, 145, 150), QStringLiteral("555"), 18);
    terminal(Pt(60, 50));
    wire({Pt(60, 50), Pt(60, 70), Pt(340, 70)});
    wire({Pt(340, 70), Pt(340, 160)});
    wire({Pt(305, 70), Pt(305, 160)});
    dot(Pt(120, 70));
    wire({Pt(120, 70), Pt(120, 85)});
    resistor(Pt(120, 85), Pt(120, 160));
    wire({Pt(120, 160), Pt(120, 190)});
    dot(Pt(120, 190));
    wire({Pt(120, 190), Pt(120, 207)});
    capacitor(Pt(120, 210), true);
    wire({Pt(120, 213), Pt(120, 305)});
    ground(Pt(120, 305));
    wire({Pt(120, 190), Pt(220, 190), Pt(220, 210), Pt(265, 210)});
    wire({Pt(220, 190), Pt(220, 250), Pt(265, 250)});
    terminal(Pt(55, 330));
    wire({Pt(55, 330), Pt(240, 330), Pt(240, 280), Pt(265, 280)});
    wire({Pt(340, 310), Pt(340, 385)});
    ground(Pt(340, 385));
    wire({Pt(410, 235), Pt(495, 235)});
    terminal(Pt(495, 235));
    p.setPen(QPen(accent, 2.2, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
    p.setBrush(Qt::NoBrush);
    p.drawPolyline(QPolygonF({Pt(435, 175), Pt(435, 140), Pt(485, 140), Pt(485, 175), Pt(515, 175)}));
    textLeft(200, 200, QStringLiteral("DISCH"), dim, 9, false);
    textLeft(203, 240, QStringLiteral("THRES"), dim, 9, false);
    textLeft(208, 270, QStringLiteral("TRIG"), dim, 9, false);
    text(60, 32, QStringLiteral("Vcc"), amber, 13);
    text(70, 300, QStringLiteral("Trig"), amber, 12);
    text(160, 120, QStringLiteral("R"), ink, 13);
    text(160, 214, QStringLiteral("C"), ink, 13);
    text(460, 115, QStringLiteral("t"), amber, 12);
    text(495, 270, QCoreApplication::translate("Toolset", "Uitgang"), accent, 11);
}

void ToolSchematicPainter::drawZener()
{
    terminal(Pt(55, 150));
    terminal(Pt(500, 150));
    terminal(Pt(55, 330));
    terminal(Pt(500, 330));
    wire({Pt(55, 150), Pt(125, 150)});
    resistor(Pt(125, 150), Pt(225, 150));
    wire({Pt(225, 150), Pt(500, 150)});
    dot(Pt(300, 150));
    dot(Pt(410, 150));
    wire({Pt(300, 150), Pt(300, 237)});
    diodeUp(Pt(291, 255), false, true);
    wire({Pt(300, 255), Pt(300, 330)});
    wire({Pt(410, 150), Pt(410, 180)});
    resistor(Pt(410, 180), Pt(410, 290));
    wire({Pt(410, 290), Pt(410, 330)});
    wire({Pt(55, 330), Pt(500, 330)});
    ground(Pt(190, 330));
    arrow(Pt(462, 195), Pt(462, 280), amber);
    text(55, 120, QStringLiteral("Uin"), amber, 13);
    text(500, 120, QStringLiteral("Uuit"), amber, 13);
    text(175, 118, QStringLiteral("R"), ink, 14);
    text(256, 245, QStringLiteral("Uz"), amber, 13);
    text(495, 237, QStringLiteral("Ilast"), amber, 11);
}

void ToolSchematicPainter::drawRegulator78xx()
{
    terminal(Pt(55, 150));
    terminal(Pt(495, 150));
    terminal(Pt(55, 330));
    terminal(Pt(495, 330));
    chip(QRectF(190, 125, 140, 60), QStringLiteral("78xx"), 16);
    wire({Pt(55, 150), Pt(190, 150)});
    dot(Pt(125, 150));
    wire({Pt(125, 150), Pt(125, 237)});
    capacitor(Pt(125, 244), true);
    wire({Pt(125, 247), Pt(125, 330)});
    wire({Pt(330, 150), Pt(495, 150)});
    dot(Pt(410, 150));
    wire({Pt(410, 150), Pt(410, 237)});
    capacitor(Pt(410, 244), true);
    wire({Pt(410, 247), Pt(410, 330)});
    wire({Pt(260, 185), Pt(260, 330)});
    wire({Pt(55, 330), Pt(495, 330)});
    ground(Pt(330, 330));
    text(55, 120, QStringLiteral("Uin"), amber, 13);
    text(495, 120, QStringLiteral("Uuit"), amber, 13);
    text(94, 244, QStringLiteral("C₁"), ink, 12);
    text(440, 244, QStringLiteral("C₂"), ink, 12);
    text(278, 220, QStringLiteral("GND"), accent, 10);
}

void ToolSchematicPainter::drawTransistor()
{
    npn(Pt(326, 230));
    terminal(Pt(340, 40));
    wire({Pt(340, 40), Pt(340, 70)});
    resistor(Pt(340, 70), Pt(340, 160));
    wire({Pt(340, 160), Pt(340, 194)});
    wire({Pt(340, 266), Pt(340, 340)});
    terminal(Pt(65, 230));
    wire({Pt(65, 230), Pt(95, 230)});
    resistor(Pt(95, 230), Pt(215, 230));
    wire({Pt(215, 230), Pt(292, 230)});
    terminal(Pt(65, 340));
    wire({Pt(65, 340), Pt(340, 340)});
    ground(Pt(250, 340));
    arrow(Pt(382, 82), Pt(382, 140), amber);
    text(340, 22, QStringLiteral("Vcc"), amber, 13);
    text(415, 112, QStringLiteral("Ic"), amber, 12);
    text(385, 132, QStringLiteral("Rc"), ink, 13);
    text(165, 198, QStringLiteral("Rb"), ink, 13);
    text(65, 200, QStringLiteral("Uin"), amber, 13);
    text(326, 288, QStringLiteral("NPN"), accent, 11);
}

void ToolSchematicPainter::drawComponentCode()
{
    text(130, 70, QCoreApplication::translate("Toolset", "Condensator"), accent, 14);
    wire({Pt(130, 130), Pt(130, 197)});
    capacitor(Pt(130, 200), true);
    wire({Pt(130, 203), Pt(130, 280)});
    text(210, 160, QStringLiteral("104"), ink, 18);
    text(130, 330, QStringLiteral("100 nF"), amber, 15);
    softLine(Pt(285, 60), Pt(285, 360));
    text(415, 70, QCoreApplication::translate("Toolset", "SMD-weerstand"), accent, 14);
    QLinearGradient shade(0, 165, 0, 235);
    shade.setColorAt(0, body.lighter(125));
    shade.setColorAt(1, body.darker(115));
    p.setPen(QPen(ink, 2.0));
    p.setBrush(shade);
    p.drawRoundedRect(QRectF(325, 165, 180, 70), 6, 6);
    p.setPen(Qt::NoPen);
    p.setBrush(ink);
    p.drawRect(QRectF(325, 165, 24, 70));
    p.drawRect(QRectF(481, 165, 24, 70));
    p.setBrush(Qt::NoBrush);
    text(415, 200, QStringLiteral("472"), ink, 18);
    text(415, 320, QStringLiteral("4.7 kΩ"), amber, 15);
}
