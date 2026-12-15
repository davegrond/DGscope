#include "toolschematics.h"

#include <QCoreApplication>

void ToolSchematicPainter::drawCurrentLimit()
{
    npn(Pt(346, 235));
    terminal(Pt(80, 40));
    wire({Pt(80, 40), Pt(80, 60), Pt(360, 60)});
    wire({Pt(360, 60), Pt(360, 80)});
    resistor(Pt(360, 80), Pt(360, 160));
    wire({Pt(360, 160), Pt(360, 199)});
    wire({Pt(360, 271), Pt(360, 290)});
    resistor(Pt(360, 290), Pt(360, 360));
    wire({Pt(360, 360), Pt(360, 380)});
    ground(Pt(360, 380));
    wire({Pt(120, 60), Pt(120, 80)});
    dot(Pt(120, 60));
    resistor(Pt(120, 80), Pt(120, 150));
    wire({Pt(120, 150), Pt(120, 170)});
    dot(Pt(120, 170));
    wire({Pt(120, 170), Pt(240, 170), Pt(240, 235), Pt(312, 235)});
    wire({Pt(120, 170), Pt(120, 245)});
    diodeUp(Pt(111, 263), false, true);
    wire({Pt(120, 263), Pt(120, 380)});
    wire({Pt(120, 380), Pt(360, 380)});
    ground(Pt(250, 380));
    arrow(Pt(405, 90), Pt(405, 150), amber);
    text(80, 22, QStringLiteral("Vin"), amber, 12);
    text(170, 116, QStringLiteral("Rbias"), ink, 11);
    text(80, 268, QStringLiteral("Dz"), ink, 11);
    text(405, 122, QStringLiteral("I"), amber, 12);
    text(410, 165, QStringLiteral("Rlast"), ink, 11);
    text(315, 325, QStringLiteral("Re"), ink, 11);
}

void ToolSchematicPainter::drawTransistorRegulator()
{
    npn(Pt(300, 190));
    terminal(Pt(80, 40));
    wire({Pt(80, 40), Pt(80, 60), Pt(314, 60)});
    wire({Pt(314, 60), Pt(314, 154)});
    wire({Pt(314, 226), Pt(314, 270), Pt(500, 270)});
    terminal(Pt(500, 270));
    wire({Pt(180, 60), Pt(180, 75)});
    dot(Pt(180, 60));
    resistor(Pt(180, 75), Pt(180, 145));
    wire({Pt(180, 145), Pt(180, 190)});
    dot(Pt(180, 190));
    wire({Pt(180, 190), Pt(266, 190)});
    wire({Pt(180, 190), Pt(180, 245)});
    diodeUp(Pt(171, 263), false, true);
    wire({Pt(180, 263), Pt(180, 330)});
    terminal(Pt(80, 330));
    terminal(Pt(500, 330));
    wire({Pt(80, 330), Pt(500, 330)});
    ground(Pt(280, 330));
    dot(Pt(420, 270));
    wire({Pt(420, 270), Pt(420, 287)});
    capacitor(Pt(420, 290), true);
    wire({Pt(420, 293), Pt(420, 330)});
    text(80, 22, QStringLiteral("Vin"), amber, 12);
    text(500, 242, QStringLiteral("Uuit"), amber, 12);
    text(222, 112, QStringLiteral("Rbias"), ink, 11);
    text(80, 268, QStringLiteral("Dz"), ink, 11);
    text(460, 290, QStringLiteral("C"), ink, 12);
}

void ToolSchematicPainter::drawCurrentMirror()
{
    npn(Pt(200, 230));
    npn(Pt(370, 230));
    terminal(Pt(80, 40));
    wire({Pt(80, 40), Pt(80, 60), Pt(460, 60)});
    wire({Pt(214, 60), Pt(214, 80)});
    dot(Pt(214, 60));
    resistor(Pt(214, 80), Pt(214, 150));
    wire({Pt(214, 150), Pt(214, 194)});
    dot(Pt(214, 170));
    wire({Pt(214, 170), Pt(120, 170)});
    dot(Pt(120, 170));
    wire({Pt(120, 100), Pt(120, 230)});
    dot(Pt(120, 230));
    wire({Pt(120, 230), Pt(166, 230)});
    p.setPen(pen);
    p.drawLine(Pt(120, 100), Pt(206, 100));
    p.drawArc(QRectF(206, 94, 16, 12), 0, 180 * 16);
    p.drawLine(Pt(222, 100), Pt(300, 100));
    wire({Pt(300, 100), Pt(300, 230), Pt(336, 230)});
    wire({Pt(384, 194), Pt(384, 150), Pt(480, 150)});
    terminal(Pt(480, 150));
    wire({Pt(214, 266), Pt(214, 330)});
    wire({Pt(384, 266), Pt(384, 330)});
    wire({Pt(140, 330), Pt(460, 330)});
    ground(Pt(290, 330));
    text(80, 24, QStringLiteral("Vcc"), amber, 12);
    text(165, 135, QStringLiteral("Rbias"), ink, 11);
    text(255, 196, QStringLiteral("Iref"), amber, 11);
    text(455, 122, QStringLiteral("Iout"), amber, 12);
    text(145, 266, QStringLiteral("Q₁"), accent, 11);
    text(425, 266, QStringLiteral("Q₂"), accent, 11);
}

void ToolSchematicPainter::drawBatteryCharger()
{
    battery(Pt(90, 230));
    wire({Pt(90, 130), Pt(90, 200)});
    wire({Pt(90, 260), Pt(90, 330), Pt(440, 330)});
    wire({Pt(90, 130), Pt(140, 130)});
    resistor(Pt(140, 130), Pt(260, 130));
    wire({Pt(260, 130), Pt(300, 130)});
    dot(Pt(300, 130));
    wire({Pt(300, 130), Pt(440, 130), Pt(440, 195)});
    battery(Pt(440, 225));
    wire({Pt(440, 255), Pt(440, 330)});
    wire({Pt(300, 130), Pt(300, 170)});
    resistor(Pt(300, 170), Pt(300, 230));
    wire({Pt(300, 230), Pt(300, 250)});
    diodeDown(Pt(291, 250), true);
    wire({Pt(300, 268), Pt(300, 330)});
    dot(Pt(300, 330));
    ground(Pt(200, 330));
    text(90, 365, QStringLiteral("Vs"), amber, 12);
    text(200, 98, QStringLiteral("R₁"), ink, 12);
    text(255, 196, QStringLiteral("R₂"), ink, 11);
    text(336, 258, QStringLiteral("D"), amber, 11);
    text(495, 225, QCoreApplication::translate("Toolset", "Accu"), amber, 12);
}

void ToolSchematicPainter::drawLm3xxCharger()
{
    terminal(Pt(55, 150));
    terminal(Pt(55, 330));
    chip(QRectF(180, 122, 130, 56), QStringLiteral("LM317"), 15);
    wire({Pt(55, 150), Pt(180, 150)});
    dot(Pt(125, 150));
    wire({Pt(125, 150), Pt(125, 237)});
    capacitor(Pt(125, 244), true);
    wire({Pt(125, 247), Pt(125, 330)});
    wire({Pt(310, 150), Pt(325, 150)});
    resistor(Pt(325, 150), Pt(395, 150));
    wire({Pt(395, 150), Pt(500, 150), Pt(500, 195)});
    battery(Pt(500, 225));
    wire({Pt(500, 255), Pt(500, 330)});
    dot(Pt(430, 150));
    wire({Pt(430, 150), Pt(430, 160)});
    resistor(Pt(430, 160), Pt(430, 230));
    wire({Pt(430, 230), Pt(430, 246)});
    dot(Pt(430, 246));
    wire({Pt(430, 246), Pt(430, 260)});
    resistor(Pt(430, 260), Pt(430, 320));
    wire({Pt(430, 320), Pt(430, 330)});
    wire({Pt(245, 178), Pt(245, 246), Pt(430, 246)});
    wire({Pt(55, 330), Pt(500, 330)});
    ground(Pt(280, 330));
    text(55, 120, QStringLiteral("Vin"), amber, 12);
    text(360, 118, QStringLiteral("Rs"), ink, 12);
    text(468, 195, QStringLiteral("R₁"), ink, 12);
    text(468, 296, QStringLiteral("R₂"), ink, 12);
    text(270, 225, QStringLiteral("ADJ"), accent, 10);
    text(500, 360, QCoreApplication::translate("Toolset", "Accu"), amber, 12);
}

void ToolSchematicPainter::drawBjtSaturation()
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
    arrow(Pt(405, 200), Pt(405, 262), amber);
    text(340, 22, QStringLiteral("Vcc"), amber, 13);
    text(382, 125, QStringLiteral("Rc"), ink, 12);
    text(445, 233, QStringLiteral("Vce"), amber, 12);
    text(165, 198, QStringLiteral("Rb"), ink, 13);
    text(65, 200, QStringLiteral("Uin"), amber, 13);
}

void ToolSchematicPainter::drawMosfet()
{
    mosfet(Pt(350, 240));
    terminal(Pt(80, 40));
    wire({Pt(80, 40), Pt(80, 60), Pt(364, 60)});
    wire({Pt(364, 60), Pt(364, 80)});
    resistor(Pt(364, 80), Pt(364, 160));
    wire({Pt(364, 160), Pt(364, 204)});
    wire({Pt(364, 276), Pt(364, 350)});
    terminal(Pt(65, 240));
    wire({Pt(65, 240), Pt(110, 240)});
    resistor(Pt(110, 240), Pt(210, 240));
    wire({Pt(210, 240), Pt(316, 240)});
    dot(Pt(240, 240));
    wire({Pt(240, 240), Pt(240, 265)});
    resistor(Pt(240, 265), Pt(240, 340));
    wire({Pt(240, 340), Pt(240, 350)});
    terminal(Pt(65, 350));
    wire({Pt(65, 350), Pt(430, 350)});
    ground(Pt(310, 350));
    arrow(Pt(455, 90), Pt(455, 150), amber);
    text(80, 24, QStringLiteral("Vdd"), amber, 12);
    text(420, 120, QStringLiteral("Rlast"), ink, 11);
    text(490, 122, QStringLiteral("Id"), amber, 12);
    text(160, 208, QStringLiteral("Rg"), ink, 12);
    text(195, 305, QStringLiteral("Rpull"), ink, 11);
    text(350, 305, QStringLiteral("Q₁"), accent, 11);
}

void ToolSchematicPainter::drawHighLowPass()
{
    terminal(Pt(40, 160));
    terminal(Pt(260, 160));
    terminal(Pt(40, 320));
    terminal(Pt(260, 320));
    wire({Pt(40, 160), Pt(80, 160)});
    resistor(Pt(80, 160), Pt(170, 160));
    wire({Pt(170, 160), Pt(220, 160)});
    dot(Pt(220, 160));
    wire({Pt(220, 160), Pt(260, 160)});
    wire({Pt(220, 160), Pt(220, 207)});
    capacitor(Pt(220, 210), true);
    wire({Pt(220, 213), Pt(220, 320)});
    wire({Pt(40, 320), Pt(260, 320)});
    ground(Pt(130, 320));
    text(40, 128, QStringLiteral("Uin"), amber, 11);
    text(260, 128, QStringLiteral("Uuit"), amber, 11);
    text(125, 126, QStringLiteral("R"), ink, 12);
    text(185, 210, QStringLiteral("C"), ink, 12);
    text(150, 365, QCoreApplication::translate("Toolset", "Laagdoorlaat"), accent, 12);

    softLine(Pt(280, 70), Pt(280, 360));

    terminal(Pt(320, 160));
    terminal(Pt(540, 160));
    terminal(Pt(320, 320));
    terminal(Pt(540, 320));
    wire({Pt(320, 160), Pt(347, 160)});
    capacitor(Pt(350, 160), false);
    wire({Pt(353, 160), Pt(540, 160)});
    dot(Pt(430, 160));
    wire({Pt(430, 160), Pt(430, 185)});
    resistor(Pt(430, 185), Pt(430, 290));
    wire({Pt(430, 290), Pt(430, 320)});
    wire({Pt(320, 320), Pt(540, 320)});
    ground(Pt(390, 320));
    text(320, 128, QStringLiteral("Uin"), amber, 11);
    text(540, 128, QStringLiteral("Uuit"), amber, 11);
    text(350, 120, QStringLiteral("C"), ink, 12);
    text(468, 235, QStringLiteral("R"), ink, 12);
    text(430, 365, QCoreApplication::translate("Toolset", "Hoogdoorlaat"), accent, 12);
}

void ToolSchematicPainter::drawSchmittTrigger()
{
    terminal(Pt(60, 167));
    terminal(Pt(500, 200));
    wire({Pt(60, 167), Pt(230, 167)});
    opamp(QRectF(250, 125, 120, 150));
    wire({Pt(390, 200), Pt(500, 200)});
    dot(Pt(440, 200));
    wire({Pt(440, 200), Pt(440, 75), Pt(380, 75)});
    resistor(Pt(380, 75), Pt(280, 75));
    wire({Pt(280, 75), Pt(180, 75), Pt(180, 233)});
    dot(Pt(180, 233));
    wire({Pt(180, 233), Pt(230, 233)});
    wire({Pt(180, 233), Pt(180, 265)});
    resistor(Pt(180, 265), Pt(180, 335));
    ground(Pt(180, 335));
    text(60, 137, QStringLiteral("Uin"), amber, 12);
    text(500, 170, QStringLiteral("Uuit"), amber, 12);
    text(330, 50, QStringLiteral("R₁"), ink, 12);
    text(145, 300, QStringLiteral("R₂"), ink, 12);
    text(310, 365, QCoreApplication::translate("Toolset", "Schmitt-trigger"), accent, 12);
}

void ToolSchematicPainter::drawSignalGenerator()
{
    QLinearGradient shade(160, 115, 380, 275);
    shade.setColorAt(0, body.lighter(120));
    shade.setColorAt(1, body.darker(115));
    p.setPen(QPen(ink, 2.0, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
    p.setBrush(shade);
    p.drawRoundedRect(QRectF(160, 115, 220, 160), 6, 6);
    p.setBrush(Qt::NoBrush);
    text(270, 145, QStringLiteral("FG"), accent, 16);
    p.setPen(QPen(amber, 2.0, Qt::SolidLine, Qt::RoundCap));
    QPainterPath sine;
    sine.moveTo(205, 180);
    for (int i = 1; i <= 24; ++i) {
        const qreal x = 205 + i * (130.0 / 24.0);
        const qreal y = 180 - 9 * std::sin((x - 205) / 130.0 * 4.0 * std::acos(-1.0));
        sine.lineTo(x, y);
    }
    p.drawPath(sine);
    p.drawPolyline(QPolygonF({Pt(205, 220), Pt(205, 208), Pt(237, 208), Pt(237, 220),
                              Pt(270, 220), Pt(270, 208), Pt(302, 208), Pt(302, 220),
                              Pt(335, 220), Pt(335, 208), Pt(350, 208)}));
    p.drawPolyline(QPolygonF({Pt(205, 250), Pt(237, 240), Pt(270, 250), Pt(302, 240),
                              Pt(335, 250)}));
    wire({Pt(380, 200), Pt(500, 200)});
    terminal(Pt(500, 200));
    wire({Pt(270, 275), Pt(270, 330), Pt(500, 330)});
    terminal(Pt(500, 330));
    ground(Pt(390, 330));
    text(270, 90, QStringLiteral("f · Upp"), dim, 11, false);
    text(500, 170, QStringLiteral("Uuit"), amber, 12);
}
