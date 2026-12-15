#include "toolschematics.h"

#include <QCoreApplication>

void ToolSchematicPainter::drawKirchhoff()
{
    battery(Pt(60, 215));
    wire({Pt(60, 120), Pt(60, 185)});
    wire({Pt(60, 245), Pt(60, 310), Pt(230, 310)});
    wire({Pt(60, 120), Pt(120, 120)});
    resistor(Pt(120, 120), Pt(195, 120));
    wire({Pt(195, 120), Pt(230, 120), Pt(230, 140)});
    resistor(Pt(230, 140), Pt(230, 230));
    wire({Pt(230, 230), Pt(230, 310)});
    text(60, 78, QStringLiteral("U"), amber, 14);
    text(157, 92, QStringLiteral("R₁"), ink, 12);
    text(256, 185, QStringLiteral("R₂"), ink, 12);
    arrow(Pt(115, 225), Pt(170, 225), amber);
    text(142, 248, QStringLiteral("I"), amber, 12);
    text(145, 350, QStringLiteral("KVL"), accent, 13);

    softLine(Pt(280, 70), Pt(280, 360));

    terminal(Pt(410, 55));
    wire({Pt(410, 55), Pt(410, 130)});
    dot(Pt(410, 130));
    wire({Pt(410, 130), Pt(330, 130), Pt(330, 165)});
    resistor(Pt(330, 165), Pt(330, 235));
    wire({Pt(330, 235), Pt(330, 320)});
    wire({Pt(410, 130), Pt(410, 165)});
    resistor(Pt(410, 165), Pt(410, 235));
    wire({Pt(410, 235), Pt(410, 320)});
    wire({Pt(410, 130), Pt(490, 130), Pt(490, 165)});
    resistor(Pt(490, 165), Pt(490, 235));
    wire({Pt(490, 235), Pt(490, 320)});
    wire({Pt(330, 320), Pt(490, 320)});
    ground(Pt(410, 320));
    text(465, 55, QStringLiteral("Itot"), amber, 11);
    text(300, 195, QStringLiteral("R₁"), ink, 11);
    text(445, 195, QStringLiteral("R₂"), ink, 11);
    text(525, 195, QStringLiteral("R₃"), ink, 11);
    text(410, 350, QStringLiteral("KCL"), accent, 13);
}

void ToolSchematicPainter::drawCapacitor()
{
    battery(Pt(100, 230));
    wire({Pt(100, 130), Pt(100, 200)});
    wire({Pt(100, 260), Pt(100, 330), Pt(300, 330)});
    wire({Pt(100, 130), Pt(150, 130)});
    resistor(Pt(150, 130), Pt(250, 130));
    wire({Pt(250, 130), Pt(300, 130), Pt(300, 207)});
    capacitor(Pt(300, 210), true);
    wire({Pt(300, 213), Pt(300, 330)});
    ground(Pt(300, 330));
    dimensionV(170, 255, 350, amber);
    text(392, 212, QStringLiteral("Uc"), amber, 12);
    text(58, 230, QStringLiteral("U"), amber, 14);
    text(78, 202, QStringLiteral("+"), amber, 12);
    text(78, 258, QStringLiteral("−"), amber, 12);
    text(200, 98, QStringLiteral("R"), ink, 13);
    text(260, 210, QStringLiteral("C"), ink, 13);
}

void ToolSchematicPainter::drawInductor()
{
    terminal(Pt(65, 210));
    wire({Pt(65, 210), Pt(140, 210)});
    coilHorizontal(140, 210, 6, 40, 24);
    wire({Pt(380, 210), Pt(495, 210)});
    terminal(Pt(495, 210));
    softLine(Pt(65, 210), Pt(495, 210));
    dimension(140, 380, 285, amber);
    text(260, 310, QStringLiteral("l"), amber, 13);
    text(260, 120, QStringLiteral("N windingen"), ink, 13);
    text(260, 370, QCoreApplication::translate("Toolset", "Luchtspoel"), dim, 11, false);
}

void ToolSchematicPainter::drawTransformerVa()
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
    arrow(Pt(340, 95), Pt(400, 95), amber);
    text(128, 190, QStringLiteral("Up"), amber, 12);
    text(128, 348, QStringLiteral("S = VA"), accent, 11);
    text(345, 190, QStringLiteral("Us"), amber, 12);
    text(370, 78, QStringLiteral("Is"), amber, 11);
    text(468, 210, QStringLiteral("R"), ink, 13);
}

void ToolSchematicPainter::drawLedHv()
{
    acSource(Pt(70, 210));
    wire({Pt(70, 130), Pt(70, 176)});
    wire({Pt(70, 130), Pt(137, 130)});
    capacitor(Pt(140, 130), false);
    wire({Pt(143, 130), Pt(220, 130)});
    resistor(Pt(220, 130), Pt(330, 130));
    wire({Pt(330, 130), Pt(380, 130)});
    dot(Pt(380, 130));
    wire({Pt(380, 130), Pt(380, 165)});
    diodeDown(Pt(371, 165), true);
    wire({Pt(380, 183), Pt(380, 320)});
    wire({Pt(380, 130), Pt(480, 130), Pt(480, 185)});
    diodeUp(Pt(471, 203), false, false);
    wire({Pt(480, 203), Pt(480, 320)});
    wire({Pt(70, 244), Pt(70, 320), Pt(480, 320)});
    dot(Pt(380, 320));
    ground(Pt(250, 320));
    text(70, 358, QStringLiteral("Vac"), amber, 12);
    text(140, 95, QStringLiteral("C₁"), ink, 12);
    text(275, 95, QStringLiteral("R₁"), ink, 12);
    text(330, 190, QStringLiteral("LED"), amber, 11);
    text(515, 188, QStringLiteral("D₁"), accent, 11);
}

void ToolSchematicPainter::drawChargeHv()
{
    acSource(Pt(70, 210));
    wire({Pt(70, 130), Pt(70, 176)});
    wire({Pt(70, 130), Pt(127, 130)});
    capacitor(Pt(130, 130), false);
    wire({Pt(133, 130), Pt(160, 130), Pt(160, 190), Pt(200, 190)});
    wire({Pt(70, 244), Pt(70, 320), Pt(160, 320), Pt(160, 250), Pt(200, 250)});
    chip(QRectF(200, 165, 90, 110), QStringLiteral("BRUG"), 11);
    wire({Pt(290, 190), Pt(450, 190)});
    wire({Pt(290, 250), Pt(450, 250)});
    dot(Pt(350, 190));
    wire({Pt(350, 190), Pt(350, 217)});
    capacitor(Pt(350, 220), true);
    wire({Pt(350, 223), Pt(350, 250)});
    dot(Pt(350, 250));
    battery(Pt(450, 220));
    text(305, 176, QStringLiteral("+"), amber, 12);
    text(305, 264, QStringLiteral("−"), amber, 12);
    text(130, 95, QStringLiteral("C₁"), ink, 12);
    text(350, 292, QStringLiteral("C₂"), ink, 12);
    text(505, 220, QCoreApplication::translate("Toolset", "Accu"), amber, 12);
    text(70, 358, QStringLiteral("Vac"), amber, 12);
}

void ToolSchematicPainter::drawTransformerless()
{
    acSource(Pt(70, 210));
    wire({Pt(70, 130), Pt(70, 176)});
    wire({Pt(70, 130), Pt(137, 130)});
    capacitor(Pt(140, 130), false);
    wire({Pt(143, 130), Pt(170, 130), Pt(170, 190), Pt(190, 190)});
    wire({Pt(70, 244), Pt(70, 310), Pt(170, 310), Pt(170, 240), Pt(190, 240)});
    chip(QRectF(190, 160, 80, 110), QStringLiteral("BRUG"), 11);
    wire({Pt(270, 190), Pt(310, 190)});
    resistor(Pt(310, 190), Pt(400, 190));
    wire({Pt(400, 190), Pt(520, 190)});
    dot(Pt(420, 190));
    dot(Pt(470, 190));
    wire({Pt(420, 190), Pt(420, 230)});
    diodeUp(Pt(411, 248), false, true);
    wire({Pt(420, 248), Pt(420, 250)});
    wire({Pt(270, 250), Pt(520, 250)});
    wire({Pt(470, 190), Pt(470, 217)});
    capacitor(Pt(470, 220), true);
    wire({Pt(470, 223), Pt(470, 250)});
    ground(Pt(330, 250));
    terminal(Pt(520, 190));
    terminal(Pt(520, 250));
    text(70, 358, QStringLiteral("Vac"), amber, 12);
    text(140, 95, QStringLiteral("C₁"), ink, 12);
    text(355, 160, QStringLiteral("R₁"), ink, 12);
    text(420, 292, QStringLiteral("D₁"), ink, 11);
    text(470, 292, QStringLiteral("C₂"), ink, 12);
    text(520, 160, QStringLiteral("Uuit"), amber, 12);
}

void ToolSchematicPainter::drawFlipflop()
{
    auto nandGate = [&](qreal x, qreal y) {
        QPainterPath path;
        path.moveTo(x, y);
        path.lineTo(x + 55, y);
        path.cubicTo(x + 112, y, x + 112, y + 70, x + 55, y + 70);
        path.lineTo(x, y + 70);
        path.closeSubpath();
        QLinearGradient shade(x, y, x + 90, y + 70);
        shade.setColorAt(0, body.lighter(120));
        shade.setColorAt(1, body.darker(110));
        p.setPen(QPen(ink, 2.0, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
        p.setBrush(shade);
        p.drawPath(path);
        p.setBrush(Qt::NoBrush);
        p.drawEllipse(Pt(x + 99, y + 35), 4, 4);
    };
    nandGate(170, 90);
    nandGate(170, 230);
    terminal(Pt(55, 145));
    wire({Pt(55, 145), Pt(170, 145)});
    terminal(Pt(55, 245));
    wire({Pt(55, 245), Pt(170, 245)});
    wire({Pt(273, 125), Pt(500, 125)});
    terminal(Pt(500, 125));
    wire({Pt(273, 265), Pt(500, 265)});
    terminal(Pt(500, 265));
    dot(Pt(340, 125));
    wire({Pt(340, 125), Pt(340, 375), Pt(130, 375), Pt(130, 280), Pt(170, 280)});
    dot(Pt(310, 265));
    wire({Pt(310, 265), Pt(310, 45), Pt(130, 45), Pt(130, 105), Pt(170, 105)});
    text(55, 118, QStringLiteral("S"), amber, 13);
    text(55, 218, QStringLiteral("R"), amber, 13);
    text(522, 125, QStringLiteral("Q"), amber, 13);
    text(522, 265, QStringLiteral("Q̄"), amber, 13);
    text(420, 365, QCoreApplication::translate("Toolset", "Flipflop"), accent, 13);
}

void ToolSchematicPainter::drawTl431()
{
    terminal(Pt(55, 150));
    terminal(Pt(500, 150));
    terminal(Pt(55, 330));
    terminal(Pt(500, 330));
    wire({Pt(55, 150), Pt(110, 150)});
    resistor(Pt(110, 150), Pt(210, 150));
    wire({Pt(210, 150), Pt(500, 150)});
    dot(Pt(250, 150));
    dot(Pt(370, 150));
    wire({Pt(250, 150), Pt(250, 165)});
    resistor(Pt(250, 165), Pt(250, 230));
    wire({Pt(250, 230), Pt(250, 242)});
    dot(Pt(250, 242));
    wire({Pt(250, 242), Pt(250, 256)});
    resistor(Pt(250, 256), Pt(250, 320));
    wire({Pt(250, 320), Pt(250, 330)});
    chip(QRectF(330, 215, 80, 55), QStringLiteral("TL431"), 12);
    wire({Pt(370, 150), Pt(370, 215)});
    wire({Pt(370, 270), Pt(370, 330)});
    wire({Pt(250, 242), Pt(330, 242)});
    wire({Pt(55, 330), Pt(500, 330)});
    ground(Pt(420, 330));
    text(55, 120, QStringLiteral("Uin"), amber, 12);
    text(500, 120, QStringLiteral("Uuit"), amber, 12);
    text(160, 118, QStringLiteral("R"), ink, 13);
    text(205, 195, QStringLiteral("R₁"), ink, 12);
    text(205, 296, QStringLiteral("R₂"), ink, 12);
    text(300, 266, QStringLiteral("REF"), accent, 10);
}
