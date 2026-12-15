#include "toolschematics.h"

void ToolSchematicPainter::drawBench(ToolDiagramKind kind)
{
    using K = ToolDiagramKind;
    const auto ports = [&] {
        for (int x : {60, 500})
            for (int y : {135, 305})
                terminal(Pt(x, y));
    };
    const auto axes = [&] {
        arrow(Pt(65, 330), Pt(510, 330), dim);
        arrow(Pt(65, 330), Pt(65, 65), dim);
    };
    const auto sine = [&](qreal y, qreal amplitude, qreal cycles, qreal offset, QColor color) {
        QPainterPath path;
        for (int i = 0; i <= 400; ++i) {
            const Pt pt(80 + i, y - amplitude * std::sin(2 * std::acos(-1.) * (cycles * i / 400 - offset)));
            if (i == 0) path.moveTo(pt);
            else path.lineTo(pt);
        }
        p.setPen(QPen(color, 2.5));
        p.setBrush(Qt::NoBrush);
        p.drawPath(path);
    };
    switch (kind) {
    case K::TPad:
    case K::PiPad: {
        const bool tee = kind == K::TPad;
        wire({Pt(60, 305), Pt(500, 305)});
        if (tee) {
            wire({Pt(60, 135), Pt(100, 135)});
            resistor(Pt(100, 135), Pt(280, 135));
            resistor(Pt(280, 135), Pt(460, 135));
            wire({Pt(460, 135), Pt(500, 135)});
            for (int x : {190, 370}) text(x, 100, "Rs", ink, 15);
        } else {
            wire({Pt(60, 135), Pt(180, 135)});
            resistor(Pt(180, 135), Pt(380, 135));
            wire({Pt(380, 135), Pt(500, 135)});
            text(280, 100, "Rs", ink, 15);
        }
        for (int x : {150, 280, 410}) {
            if ((x == 280) != tee) continue;
            resistor(Pt(x, 135), Pt(x, 305));
            text(x + 36, 220, "Rp", ink, 15);
            dot(Pt(x, 135));
            dot(Pt(x, 305));
        }
        ports();
        for (int x : {60, 500}) text(x, 220, "Z₀", amber, 16);
        break;
    }
    case K::StandingWave:
    case K::QuarterWave:
    case K::RfPower:
    case K::Johnson: {
        const bool match = kind == K::QuarterWave;
        const bool source = kind == K::RfPower || kind == K::Johnson;
        for (int y : {135, 305}) {
            if (kind == K::Johnson && y == 135) {
                wire({Pt(100, 135), Pt(175, 135)});
                resistor(Pt(175, 135), Pt(375, 135));
                wire({Pt(375, 135), Pt(440, 135)});
                text(275, 100, "R", ink, 15);
            } else {
                wire({Pt(100, y), Pt(440, y)});
            }
            if (!source) terminal(Pt(100, y));
        }
        if (source) {
            acSource(Pt(100, 220));
            wire({Pt(100, 135), Pt(100, 186)});
            wire({Pt(100, 254), Pt(100, 305)});
            text(100, 102, kind == K::Johnson ? "Un" : "Urms", amber, 16);
        } else {
            text(100, 220, "Z₀", amber, 16);
        }
        resistor(Pt(440, 135), Pt(440, 305));
        text(478, 220, source ? "R" : "RL", ink, 16);
        if (match) {
            softLine(Pt(175, 110), Pt(175, 325));
            softLine(Pt(385, 110), Pt(385, 325));
            dimension(175, 385, 85, amber);
            text(280, 60, "λ/4", amber, 15);
            text(280, 220, "Zt", ink, 18);
        } else {
            arrow(Pt(180, 180), Pt(365, 180), amber);
            text(272, 210, kind == K::Johnson ? "k T B" : "P", amber, 16);
            if (!source) {
                arrow(Pt(365, 265), Pt(180, 265), accent);
                text(272, 245, "|Γ|² P", accent, 15);
            }
        }
        break;
    }
    case K::CoaxLine: {
        const Pt c(280, 210);
        p.setBrush(body);
        p.setPen(QPen(copperEdge, 8));
        p.drawEllipse(c, 129, 129);
        p.setBrush(copper);
        p.setPen(Qt::NoPen);
        p.drawEllipse(c, 35, 35);
        p.setBrush(Qt::NoBrush);
        for (int x : {155, 405}) softLine(Pt(x, 210), Pt(x, 365));
        dimension(155, 405, 365, amber);
        text(280, 390, "D", amber, 16);
        for (int x : {245, 315}) softLine(Pt(x, 210), Pt(x, 125));
        dimension(245, 315, 125, ink);
        text(280, 103, "d", ink, 16);
        text(280, 285, "εr", ink, 17);
        break;
    }
    case K::CapPair:
    case K::CoilPair: {
        const auto component = [&](int x, int y, int index) {
            if (kind == K::CapPair) {
                wire({Pt(x - 40, y), Pt(x - 3, y)});
                capacitor(Pt(x, y), false);
                wire({Pt(x + 3, y), Pt(x + 40, y)});
            } else {
                coilHorizontal(x - 40, y, 4, 20, 15);
            }
            text(x, y - 36, (kind == K::CapPair ? "C" : "L") + QString::number(index), ink, 15);
        };
        wire({Pt(35, 210), Pt(65, 210)});
        component(105, 210, 1);
        wire({Pt(145, 210), Pt(155, 210)});
        component(195, 210, 2);
        wire({Pt(235, 210), Pt(265, 210)});
        wire({Pt(295, 210), Pt(340, 210)});
        wire({Pt(480, 210), Pt(525, 210)});
        for (int y : {150, 270}) {
            wire({Pt(340, 210), Pt(340, y), Pt(370, y)});
            component(410, y, y == 150 ? 1 : 2);
            wire({Pt(450, y), Pt(480, y), Pt(480, 210)});
        }
        for (int x : {35, 265, 295, 525}) terminal(Pt(x, 210));
        for (int x : {340, 480}) dot(Pt(x, 210));
        text(150, 340, QCoreApplication::translate("Toolset", "Serie"), accent, 15);
        text(410, 340, "Parallel", accent, 15);
        break;
    }
    case K::StarDelta:
    case K::DeltaStar: {
        const bool forward = kind == K::StarDelta;
        for (int x : {140, 420}) {
            const Pt a(x, 95), b(x - 85, 290), c(x + 85, 290), n(x, 215);
            if ((x == 140) == forward) {
                for (Pt end : {a, b, c}) resistor(n, end);
                dot(n);
                text(x + 32, 155, "RA", ink);
                text(x - 65, 230, "RB", ink);
                text(x + 65, 230, "RC", ink);
            } else {
                resistor(a, b);
                resistor(b, c);
                resistor(c, a);
                text(x - 80, 182, "RAB", ink);
                text(x, 322, "RBC", ink);
                text(x + 80, 182, "RCA", ink);
            }
            for (Pt at : {a, b, c}) terminal(at);
            text(x, 66, "A", amber, 15);
            text(x - 85, 320, "B", amber, 15);
            text(x + 85, 320, "C", amber, 15);
        }
        arrow(Pt(252, 215), Pt(308, 215), amber);
        break;
    }
    case K::Drift:
        axes();
        wire({Pt(65, 170), Pt(470, 95)});
        wire({Pt(65, 220), Pt(470, 295)});
        softLine(Pt(65, 195), Pt(470, 195));
        text(470, 68, "Rmax", ink);
        text(470, 270, "Rmin", ink);
        text(105, 194, "R", amber);
        text(495, 360, "|ΔT|", amber);
        break;
    case K::Enob:
    case K::FftBins: {
        axes();
        const bool adc = kind == K::Enob;
        for (int i = 0; i < 32; ++i) {
            const int x = 82 + i * 13;
            const int h = i == 8 ? 220 : (adc && i == 16 ? 69 : 13 + (i * 17) % 21);
            p.setPen(QPen(i == 8 ? amber : accent, 4));
            p.drawLine(Pt(x, 330), Pt(x, 330 - h));
        }
        text(186, 85, adc ? "f₀" : "k", amber, 16);
        text(510, 355, "f", ink);
        if (adc) {
            dimensionV(110, 295, 340, ink);
            text(390, 202, "SINAD", ink);
        } else {
            for (int x : {186, 199}) softLine(Pt(x, 330), Pt(x, 370));
            arrow(Pt(145, 360), Pt(186, 360), amber);
            arrow(Pt(240, 360), Pt(199, 360), amber);
            text(270, 360, "Δf", amber, 16);
        }
        break;
    }
    case K::Jitter:
    case K::PhaseDelay:
    case K::Aliasing:
    case K::Capture: {
        softLine(Pt(60, 210), Pt(500, 210));
        const bool alias = kind == K::Aliasing;
        sine(210, 80, alias ? 6 : 2, 0, accent);
        if (kind == K::PhaseDelay) {
            sine(210, 80, 2, 0.25, amber);
            dimension(280, 330, 90, ink);
            for (int x : {280, 330}) softLine(Pt(x, 90), Pt(x, 210));
            text(305, 62, "Δt", ink, 15);
            text(130, 330, "CH 1", accent);
            text(180, 355, "CH 2", amber);
        } else if (kind == K::Jitter) {
            for (int x : {180, 280, 380}) {
                softLine(Pt(x, 100), Pt(x, 325));
                for (int d : {-9, 9}) {
                    p.setPen(QPen(amber, 1.5, Qt::DashLine));
                    p.drawLine(Pt(x+d, 115), Pt(x+d, 305));
                }
            }
            dimension(271, 289, 90, amber);
            text(280, 65, "2 σt", amber, 15);
        } else {
            const int n = alias ? 8 : 32;
            if (alias) sine(210, 80, -2, 0, amber);
            for (int i = 0; i <= n; ++i) {
                const qreal x = 80 + 400.*i/n;
                const qreal y = 210 - 80*std::sin(2*std::acos(-1.)*(alias ? 6 : 2)*i/n);
                p.setPen(Qt::NoPen);
                p.setBrush(ink);
                p.drawEllipse(Pt(x, y), 3.5, 3.5);
            }
            p.setBrush(Qt::NoBrush);
            if (alias) {
                text(170, 335, "f", accent, 16);
                text(390, 335, "fa", amber, 16);
            } else {
                dimension(80, 480, 340, amber);
                text(280, 366, "N / fs", amber, 16);
            }
        }
        break;
    }
    case K::Pwm:
        wire({Pt(55, 295), Pt(90, 295), Pt(90, 140), Pt(170, 140), Pt(170, 295),
              Pt(410, 295), Pt(410, 140), Pt(490, 140), Pt(490, 295), Pt(520, 295)});
        dimension(90, 170, 95, amber);
        dimension(170, 410, 95, ink);
        text(130, 70, "Ton", amber, 15);
        text(290, 70, "Toff", ink, 15);
        dimension(90, 410, 340, ink);
        text(250, 370, "T", ink, 15);
        text(60, 140, "U", amber, 16);
        break;
    case K::Timer:
    case K::Uart: {
        const bool timer = kind == K::Timer;
        chip(QRectF(120, 115, 115, 70), timer ? "PSC + 1" : "16");
        chip(QRectF(305, 115, 125, 70), timer ? "ARR + 1" : "UBRR + 1");
        arrow(Pt(45, 150), Pt(120, 150), accent);
        arrow(Pt(235, 150), Pt(305, 150), accent);
        arrow(Pt(430, 150), Pt(515, 150), accent);
        text(70, 120, "fclk", ink);
        text(480, 120, timer ? "f_out" : "baud", amber);
        for (int x : {80, 180, 280, 380}) {
            if (timer)
                wire({Pt(x, 320), Pt(x+100, 235), Pt(x+100, 320)});
            else
                wire({Pt(x, 320), Pt(x, 235), Pt(x+50, 235), Pt(x+50, 320), Pt(x+100, 320)});
        }
        dimension(180, 280, 350, amber);
        text(230, 375, "T", amber);
        break;
    }
    case K::MagneticEnergy:
        axes();
        wire({Pt(65, 110), Pt(145, 110), Pt(410, 330)});
        softLine(Pt(145, 110), Pt(145, 330));
        dimension(145, 410, 360, amber);
        text(278, 386, "Δt", amber, 15);
        text(42, 110, "I", ink, 16);
        text(510, 355, "t", ink);
        coilHorizontal(310, 120, 5, 22, 18);
        text(365, 150, "L", ink, 16);
        break;
    case K::RlStep:
    case K::Esr: {
        const bool esr = kind == K::Esr;
        if (esr) acSource(Pt(95, 220));
        else battery(Pt(95, 220));
        wire({Pt(95, esr ? 186 : 190), Pt(95, 135), Pt(150, 135)});
        wire({Pt(95, esr ? 254 : 250), Pt(95, 305), Pt(455, 305), Pt(455, 135), Pt(390, 135)});
        resistor(Pt(150, 135), Pt(250, 135));
        text(200, 100, esr ? "ESR" : "R", ink, 16);
        if (esr) {
            wire({Pt(250, 135), Pt(317, 135)});
            capacitor(Pt(320, 135), false);
            wire({Pt(323, 135), Pt(390, 135)});
        } else {
            wire({Pt(250, 135), Pt(270, 135)});
            coilHorizontal(270, 135, 5, 20, 15);
            wire({Pt(370, 135), Pt(390, 135)});
        }
        text(320, 90, esr ? "C" : "L", ink, 16);
        arrow(Pt(215, 210), Pt(335, 210), amber);
        text(275, 240, esr ? "Irms" : "I(t)", amber, 16);
        break;
    }
    default:
        Q_UNREACHABLE();
    }
}
