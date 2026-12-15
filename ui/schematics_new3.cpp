#include "toolschematics.h"

#include <QCoreApplication>

void ToolSchematicPainter::drawDarlington()
{
    npn(Pt(200, 210));
    npn(Pt(340, 250));
    terminal(Pt(100, 50));
    wire({Pt(100, 50), Pt(100, 70), Pt(420, 70)});
    wire({Pt(280, 70), Pt(280, 80)});
    dot(Pt(280, 70));
    resistor(Pt(280, 80), Pt(280, 150));
    wire({Pt(280, 150), Pt(280, 174)});
    dot(Pt(280, 174));
    wire({Pt(214, 174), Pt(280, 174)});
    wire({Pt(354, 214), Pt(354, 174), Pt(280, 174)});
    wire({Pt(214, 246), Pt(214, 270), Pt(280, 270), Pt(280, 250), Pt(306, 250)});
    terminal(Pt(60, 210));
    wire({Pt(60, 210), Pt(95, 210)});
    resistor(Pt(95, 210), Pt(150, 210));
    wire({Pt(150, 210), Pt(166, 210)});
    terminal(Pt(60, 350));
    wire({Pt(60, 350), Pt(354, 350)});
    wire({Pt(354, 286), Pt(354, 350)});
    ground(Pt(250, 350));
    text(100, 32, QStringLiteral("Vcc"), amber, 12);
    text(325, 112, QStringLiteral("Rlast"), ink, 11);
    text(120, 178, QStringLiteral("Rb"), ink, 12);
    text(60, 178, QStringLiteral("Uin"), amber, 12);
    text(165, 275, QStringLiteral("Q₁"), accent, 11);
    text(390, 275, QStringLiteral("Q₂"), accent, 11);
    text(280, 392, QStringLiteral("Darlington"), accent, 12);
}

void ToolSchematicPainter::drawLadderDac()
{
    text(200, 42, QStringLiteral("R-2R · 4 bit"), accent, 12);
    const qreal x = 200;
    const qreal ys[4] = {88, 156, 224, 292};
    for (int i = 0; i < 4; ++i) {
        const qreal y = ys[i];
        terminal(Pt(50, y));
        wire({Pt(50, y), Pt(85, y)});
        resistor(Pt(85, y), Pt(165, y));
        wire({Pt(165, y), Pt(x, y)});
        dot(Pt(x, y));
        text(108, y - 20, QStringLiteral("2R"), dim, 10, false);
        const QString bit = i == 0 ? QStringLiteral("b₃") : i == 1 ? QStringLiteral("b₂")
                          : i == 2 ? QStringLiteral("b₁") : QStringLiteral("b₀");
        text(50, y - 20, bit, amber, 11);
    }
    for (int i = 0; i < 3; ++i) {
        const qreal top = ys[i] + 4;
        const qreal bottom = ys[i + 1] - 4;
        wire({Pt(x, ys[i]), Pt(x, top)});
        resistor(Pt(x, top), Pt(x, bottom));
        wire({Pt(x, bottom), Pt(x, ys[i + 1])});
        text(255, (ys[i] + ys[i + 1]) / 2, QStringLiteral("R"), dim, 10, false);
    }
    wire({Pt(x, 292), Pt(x, 302)});
    resistor(Pt(x, 302), Pt(x, 358));
    wire({Pt(x, 358), Pt(x, 370)});
    ground(Pt(x, 370));
    wire({Pt(x, 88), Pt(480, 88)});
    terminal(Pt(480, 88));
    text(255, 336, QStringLiteral("2R"), dim, 10, false);
    text(480, 58, QStringLiteral("Uuit"), amber, 12);
}

void ToolSchematicPainter::drawLongTailPair()
{
    npn(Pt(190, 205));
    npn(Pt(370, 205));
    terminal(Pt(280, 40));
    wire({Pt(280, 40), Pt(280, 65)});
    wire({Pt(100, 65), Pt(460, 65)});
    wire({Pt(204, 65), Pt(204, 80)});
    dot(Pt(204, 65));
    resistor(Pt(204, 80), Pt(204, 145));
    wire({Pt(204, 145), Pt(204, 169)});
    dot(Pt(384, 65));
    wire({Pt(384, 65), Pt(384, 80)});
    resistor(Pt(384, 80), Pt(384, 145));
    wire({Pt(384, 145), Pt(384, 169)});
    wire({Pt(204, 241), Pt(204, 275)});
    wire({Pt(384, 241), Pt(384, 275)});
    wire({Pt(204, 275), Pt(384, 275)});
    dot(Pt(294, 275));
    wire({Pt(294, 275), Pt(294, 285)});
    resistor(Pt(294, 285), Pt(294, 350));
    wire({Pt(294, 350), Pt(294, 365)});
    ground(Pt(294, 365));
    terminal(Pt(90, 205));
    wire({Pt(90, 205), Pt(156, 205)});
    terminal(Pt(260, 205));
    wire({Pt(260, 205), Pt(336, 205)});
    text(90, 173, QStringLiteral("Uin+"), amber, 11);
    text(260, 173, QStringLiteral("Uin−"), amber, 11);
    text(155, 112, QStringLiteral("Rc₁"), ink, 11);
    text(430, 112, QStringLiteral("Rc₂"), ink, 11);
    text(330, 322, QStringLiteral("Re"), ink, 11);
    text(435, 195, QStringLiteral("Uuit"), amber, 11);
    text(280, 398, QStringLiteral("Long-tailed pair"), accent, 11);
}

void ToolSchematicPainter::drawBuckBoost()
{
    terminal(Pt(100, 40));
    wire({Pt(100, 40), Pt(100, 70), Pt(227, 70)});
    wire({Pt(227, 70), Pt(227, 92)});
    chip(QRectF(195, 92, 64, 48), QStringLiteral("Q"), 13);
    wire({Pt(227, 140), Pt(227, 170)});
    dot(Pt(227, 170));
    wire({Pt(227, 170), Pt(227, 190)});
    coilVertical(227, 190, 4, 18, 14, 1);
    wire({Pt(227, 262), Pt(227, 335)});
    wire({Pt(227, 170), Pt(280, 170)});
    diodeRight(Pt(280, 161));
    wire({Pt(298, 170), Pt(470, 170)});
    dot(Pt(420, 170));
    wire({Pt(420, 170), Pt(420, 207)});
    capacitor(Pt(420, 210), true);
    wire({Pt(420, 213), Pt(420, 335)});
    wire({Pt(470, 170), Pt(470, 185)});
    resistor(Pt(470, 185), Pt(470, 300));
    wire({Pt(470, 300), Pt(470, 335)});
    wire({Pt(227, 335), Pt(470, 335)});
    ground(Pt(335, 335));
    text(100, 22, QStringLiteral("Vin"), amber, 12);
    text(270, 222, QStringLiteral("L"), ink, 13);
    text(289, 130, QStringLiteral("D₁"), ink, 12);
    text(380, 210, QStringLiteral("C"), ink, 12);
    text(505, 235, QStringLiteral("Rlast"), ink, 11);
    text(400, 130, QStringLiteral("Uuit"), amber, 12);
}
