#pragma once

#include "theme.h"

#include <QCoreApplication>
#include <QFont>
#include <QPainter>
#include <QPainterPath>
#include <QPalette>
#include <QPolygonF>
#include <QWidget>
#include <cmath>

// A large, clean schematic panel for the Toolset. The drawings use a fixed
// 800 x 600 canvas so every page has the same proportions, and standard
// symbols instead of the small rounded shapes of the first version.
enum class ToolDiagramKind {
    Ohm, Divider, LedResistor, RcFilter, Resistors, Lm317, Astable555, Monostable555,
    Zener, Regulator78xx, Transistor, ComponentCode, ESeries, Reactance, Transformer,
    Antenna, Decibel, Battery, LedsSeries, Wheatstone, Opamp, TraceWidth, CableLoss
};

class ToolDiagram final : public QWidget {
public:
    explicit ToolDiagram(ToolDiagramKind kind, QWidget *parent = nullptr)
        : QWidget(parent), m_kind(kind)
    {
        setObjectName(QStringLiteral("toolDiagram"));
        setProperty("toolDiagram", true);
        setMinimumHeight(280);
        setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
        setAttribute(Qt::WA_TransparentForMouseEvents, true);
    }

    ToolDiagramKind kind() const { return m_kind; }

protected:
    void paintEvent(QPaintEvent *) override;

private:
    ToolDiagramKind m_kind;
};

class ToolSchematicPainter {
public:
    ToolSchematicPainter(QPainter &painter, const QPalette &palette) : p(painter)
    {
        ink = palette.color(QPalette::WindowText);
        accent = palette.color(QPalette::Link);
        amber = theme::color(QStringLiteral("#facc15"));
        panel = palette.color(QPalette::Base);
        body = palette.color(QPalette::AlternateBase).lighter(145);
        soft = QColor(ink.red(), ink.green(), ink.blue(), 70);
        copper = QColor(QStringLiteral("#d08a4e"));
        copperEdge = QColor(QStringLiteral("#f2bd8b"));
        pen = QPen(ink, 2.2, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin);
    }

    void paint(ToolDiagramKind kind)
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
        case ToolDiagramKind::ComponentCode: drawComponentCode(); break;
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
        }
    }

private:
    using Pt = QPointF;
    QPainter &p;
    QColor ink, accent, amber, panel, body, soft, copper, copperEdge;
    QPen pen;

    void wire(std::initializer_list<Pt> points)
    {
        QPolygonF line;
        for (const Pt &point : points)
            line << point;
        p.setPen(pen);
        p.setBrush(Qt::NoBrush);
        p.drawPolyline(line);
    }

    void softLine(Pt a, Pt b)
    {
        p.setPen(QPen(soft, 1.4));
        p.drawLine(a, b);
    }

    void terminal(Pt at)
    {
        p.setPen(QPen(accent, 2.2));
        p.setBrush(panel);
        p.drawEllipse(at, 5.0, 5.0);
        p.setBrush(Qt::NoBrush);
    }

    void dot(Pt at)
    {
        p.setPen(Qt::NoPen);
        p.setBrush(ink);
        p.drawEllipse(at, 4.0, 4.0);
        p.setBrush(Qt::NoBrush);
    }

    void text(qreal x, qreal y, const QString &value, const QColor &color,
              bool bold = true, int pixels = 14)
    {
        QFont f = theme::monoFont();
        f.setPixelSize(pixels);
        f.setWeight(bold ? QFont::DemiBold : QFont::Normal);
        p.setFont(f);
        p.setPen(color);
        p.drawText(QRectF(x - 100, y - 13, 200, 26), Qt::AlignCenter, value);
    }

    void textLeft(qreal x, qreal y, const QString &value, const QColor &color,
                  bool bold = true, int pixels = 14)
    {
        QFont f = theme::monoFont();
        f.setPixelSize(pixels);
        f.setWeight(bold ? QFont::DemiBold : QFont::Normal);
        p.setFont(f);
        p.setPen(color);
        p.drawText(QRectF(x, y - 13, 260, 26), Qt::AlignLeft | Qt::AlignVCenter, value);
    }

    void resistor(Pt a, Pt b)
    {
        const Pt d = b - a;
        const qreal length = std::hypot(d.x(), d.y());
        if (length < 1.0)
            return;
        const qreal angle = std::atan2(d.y(), d.x()) * 180.0 / 3.14159265358979323846;
        const Pt middle = (a + b) / 2.0;
        const qreal bodyLength = qMin<qreal>(86.0, length * 0.74);
        const qreal amplitude = 13.0;
        p.save();
        p.translate(middle);
        p.rotate(angle);
        p.setPen(pen);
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
        p.drawPath(zigzag);
        p.restore();
    }

    void capacitor(Pt center, bool vertical)
    {
        p.setPen(QPen(ink, 3.0, Qt::SolidLine, Qt::FlatCap));
        p.setBrush(Qt::NoBrush);
        if (vertical) {
            p.drawLine(Pt(center.x() - 24, center.y() - 6), Pt(center.x() + 24, center.y() - 6));
            p.drawLine(Pt(center.x() - 24, center.y() + 6), Pt(center.x() + 24, center.y() + 6));
        } else {
            p.drawLine(Pt(center.x() - 6, center.y() - 24), Pt(center.x() - 6, center.y() + 24));
            p.drawLine(Pt(center.x() + 6, center.y() - 24), Pt(center.x() + 6, center.y() + 24));
        }
    }

    void coilHorizontal(qreal startX, qreal y, int turns, qreal width, qreal bulge)
    {
        QPainterPath path;
        path.moveTo(startX, y);
        for (int i = 0; i < turns; ++i) {
            const qreal x0 = startX + i * width;
            const qreal x1 = x0 + width;
            path.cubicTo(x0, y - bulge * 1.33, x1, y - bulge * 1.33, x1, y);
        }
        p.setPen(pen);
        p.setBrush(Qt::NoBrush);
        p.drawPath(path);
    }

    void coilVertical(qreal x, qreal startY, int turns, qreal step, qreal bulge, int direction)
    {
        QPainterPath path;
        path.moveTo(x, startY);
        for (int i = 0; i < turns; ++i) {
            const qreal y0 = startY + i * step;
            const qreal y1 = y0 + step;
            path.cubicTo(x + direction * bulge * 1.33, y0, x + direction * bulge * 1.33, y1, x, y1);
        }
        p.setPen(pen);
        p.setBrush(Qt::NoBrush);
        p.drawPath(path);
    }

    void diodeRight(Pt start, bool led = false, bool zener = false)
    {
        const qreal x = start.x();
        const qreal y = start.y();
        QPolygonF triangle;
        triangle << Pt(x, y) << Pt(x, y + 30) << Pt(x + 30, y + 15);
        p.setPen(QPen(ink, 2.2, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
        p.setBrush(led ? QColor(accent.red(), accent.green(), accent.blue(), 55) : Qt::NoBrush);
        p.drawPolygon(triangle);
        p.setBrush(Qt::NoBrush);
        p.setPen(QPen(ink, 2.8, Qt::SolidLine, Qt::RoundCap));
        if (zener) {
            QPainterPath cathode;
            cathode.moveTo(x + 24, y);
            cathode.lineTo(x + 30, y + 5);
            cathode.lineTo(x + 30, y + 25);
            cathode.lineTo(x + 36, y + 30);
            p.drawPath(cathode);
        } else {
            p.drawLine(Pt(x + 30, y), Pt(x + 30, y + 30));
        }
        if (led) {
            ray(Pt(x + 12, y - 8), Pt(x + 22, y - 24));
            ray(Pt(x + 22, y - 4), Pt(x + 32, y - 20));
        }
    }

    void diodeDown(Pt top, bool led = false, bool zener = false)
    {
        const qreal x = top.x();
        const qreal y = top.y();
        QPolygonF triangle;
        triangle << Pt(x, y) << Pt(x + 30, y) << Pt(x + 15, y + 30);
        p.setPen(QPen(ink, 2.2, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
        p.setBrush(led ? QColor(accent.red(), accent.green(), accent.blue(), 55) : Qt::NoBrush);
        p.drawPolygon(triangle);
        p.setBrush(Qt::NoBrush);
        p.setPen(QPen(ink, 2.8, Qt::SolidLine, Qt::RoundCap));
        if (zener) {
            QPainterPath cathode;
            cathode.moveTo(x, y + 24);
            cathode.lineTo(x + 5, y + 30);
            cathode.lineTo(x + 25, y + 30);
            cathode.lineTo(x + 30, y + 36);
            p.drawPath(cathode);
        } else {
            p.drawLine(Pt(x, y + 30), Pt(x + 30, y + 30));
        }
        if (led) {
            ray(Pt(x + 38, y + 8), Pt(x + 54, y - 2));
            ray(Pt(x + 42, y + 20), Pt(x + 58, y + 10));
        }
    }

    void transistor(Pt center)
    {
        const qreal x = center.x();
        const qreal y = center.y();
        p.setPen(pen);
        p.setBrush(Qt::NoBrush);
        p.drawEllipse(center, 48, 48);
        p.setPen(QPen(ink, 3.0, Qt::SolidLine, Qt::RoundCap));
        p.drawLine(Pt(x - 14, y - 30), Pt(x - 14, y + 30));
        p.setPen(pen);
        p.drawLine(Pt(x - 48, y), Pt(x - 14, y));
        p.drawLine(Pt(x - 14, y - 12), Pt(x + 24, y - 38));
        p.drawLine(Pt(x + 24, y - 38), Pt(x + 24, y - 62));
        p.drawLine(Pt(x - 14, y + 12), Pt(x + 24, y + 38));
        p.drawLine(Pt(x + 24, y + 38), Pt(x + 24, y + 62));
        head(Pt(x + 24, y + 38), Pt(x - 14, y + 12), ink, 10);
    }

    void opamp(QRectF rect)
    {
        QPolygonF triangle;
        triangle << rect.topLeft() << rect.bottomLeft()
                 << Pt(rect.right(), rect.center().y());
        QLinearGradient shade(rect.topLeft(), rect.bottomLeft());
        shade.setColorAt(0, body.lighter(120));
        shade.setColorAt(1, body.darker(110));
        p.setPen(QPen(ink, 2.4, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
        p.setBrush(shade);
        p.drawPolygon(triangle);
        p.setBrush(Qt::NoBrush);
        p.setPen(pen);
        p.drawLine(Pt(rect.left() - 34, rect.top() + rect.height() * 0.30),
                   Pt(rect.left(), rect.top() + rect.height() * 0.30));
        p.drawLine(Pt(rect.left() - 34, rect.top() + rect.height() * 0.70),
                   Pt(rect.left(), rect.top() + rect.height() * 0.70));
        p.drawLine(Pt(rect.right(), rect.center().y()), Pt(rect.right() + 34, rect.center().y()));
        text(rect.left() + 24, rect.top() + rect.height() * 0.30, QStringLiteral("−"), ink, true, 20);
        text(rect.left() + 24, rect.top() + rect.height() * 0.70, QStringLiteral("+"), ink, true, 20);
    }

    void ground(Pt at, bool sideways = false)
    {
        p.setPen(pen);
        p.setBrush(Qt::NoBrush);
        if (!sideways) {
            p.drawLine(Pt(at.x() - 18, at.y()), Pt(at.x() + 18, at.y()));
            p.drawLine(Pt(at.x() - 12, at.y() + 6), Pt(at.x() + 12, at.y() + 6));
            p.drawLine(Pt(at.x() - 6, at.y() + 12), Pt(at.x() + 6, at.y() + 12));
        } else {
            p.drawLine(Pt(at.x(), at.y() - 18), Pt(at.x(), at.y() + 18));
            p.drawLine(Pt(at.x() + 6, at.y() - 12), Pt(at.x() + 6, at.y() + 12));
            p.drawLine(Pt(at.x() + 12, at.y() - 6), Pt(at.x() + 12, at.y() + 6));
        }
    }

    void head(Pt tip, Pt from, const QColor &color, qreal size = 10)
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

    void arrow(Pt a, Pt b, const QColor &color)
    {
        const Pt d = b - a;
        const qreal length = std::hypot(d.x(), d.y());
        if (length < 0.01)
            return;
        const Pt unit = d / length;
        p.setPen(QPen(color, 2.2, Qt::SolidLine, Qt::RoundCap));
        p.drawLine(a, b - unit * 9);
        head(b, a, color, 10);
    }

    void ray(Pt a, Pt b)
    {
        const Pt d = b - a;
        const qreal length = std::hypot(d.x(), d.y());
        if (length < 0.01)
            return;
        const Pt unit = d / length;
        p.setPen(QPen(accent, 1.6, Qt::SolidLine, Qt::RoundCap));
        p.drawLine(a, b - unit * 4);
        head(b, a, accent, 6);
    }

    void dimension(qreal x1, qreal x2, qreal y, const QColor &color)
    {
        p.setPen(QPen(color, 1.8, Qt::SolidLine, Qt::RoundCap));
        p.drawLine(Pt(x1, y), Pt(x2, y));
        p.drawLine(Pt(x1, y - 8), Pt(x1, y + 8));
        p.drawLine(Pt(x2, y - 8), Pt(x2, y + 8));
        head(Pt(x1, y), Pt(x1 + 14, y), color, 9);
        head(Pt(x2, y), Pt(x2 - 14, y), color, 9);
    }

    void dimensionV(qreal y1, qreal y2, qreal x, const QColor &color)
    {
        p.setPen(QPen(color, 1.8, Qt::SolidLine, Qt::RoundCap));
        p.drawLine(Pt(x, y1), Pt(x, y2));
        p.drawLine(Pt(x - 8, y1), Pt(x + 8, y1));
        p.drawLine(Pt(x - 8, y2), Pt(x + 8, y2));
        head(Pt(x, y1), Pt(x, y1 + 14), color, 9);
        head(Pt(x, y2), Pt(x, y2 - 14), color, 9);
    }

    void chip(QRectF rect, const QString &title, int pixels = 18)
    {
        QLinearGradient shade(rect.topLeft(), rect.bottomLeft());
        shade.setColorAt(0, body.lighter(125));
        shade.setColorAt(0.5, body);
        shade.setColorAt(1, body.darker(115));
        p.setPen(QPen(ink, 2.2, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
        p.setBrush(shade);
        p.drawRoundedRect(rect, 4, 4);
        p.setBrush(Qt::NoBrush);
        QFont f = theme::monoFont();
        f.setPixelSize(pixels);
        f.setWeight(QFont::Bold);
        p.setFont(f);
        p.setPen(ink);
        p.drawText(rect, Qt::AlignCenter, title);
    }

    void battery(Pt center, bool vertical = true)
    {
        p.setPen(QPen(ink, 3.0, Qt::SolidLine, Qt::FlatCap));
        p.setBrush(Qt::NoBrush);
        if (vertical) {
            p.drawLine(Pt(center.x() - 34, center.y() - 10), Pt(center.x() + 34, center.y() - 10));
            p.drawLine(Pt(center.x() - 18, center.y() + 10), Pt(center.x() + 18, center.y() + 10));
            p.setPen(pen);
            p.drawLine(Pt(center.x(), center.y() - 46), Pt(center.x(), center.y() - 10));
            p.drawLine(Pt(center.x(), center.y() + 10), Pt(center.x(), center.y() + 46));
        } else {
            p.drawLine(Pt(center.x() - 10, center.y() - 34), Pt(center.x() - 10, center.y() + 34));
            p.drawLine(Pt(center.x() + 10, center.y() - 18), Pt(center.x() + 10, center.y() + 18));
            p.setPen(pen);
            p.drawLine(Pt(center.x() - 46, center.y()), Pt(center.x() - 10, center.y()));
            p.drawLine(Pt(center.x() + 10, center.y()), Pt(center.x() + 46, center.y()));
        }
    }

    void drawOhm()
    {
        wire({Pt(180, 140), Pt(300, 140)});
        resistor(Pt(300, 140), Pt(500, 140));
        wire({Pt(500, 140), Pt(620, 140), Pt(620, 460), Pt(180, 460), Pt(180, 346)});
        battery(Pt(180, 300));
        text(120, 300, QStringLiteral("U"), amber, true, 18);
        text(400, 105, QStringLiteral("R"), ink, true, 16);
        arrow(Pt(520, 190), Pt(590, 190), amber);
        text(555, 215, QStringLiteral("I"), amber, true, 16);
        text(140, 270, QStringLiteral("+"), amber, true, 16);
        text(140, 330, QStringLiteral("−"), amber, true, 16);
    }

    void drawDivider()
    {
        terminal(Pt(400, 70));
        text(400, 42, QStringLiteral("U"), amber, true, 18);
        wire({Pt(400, 70), Pt(400, 140)});
        resistor(Pt(400, 140), Pt(400, 280));
        text(455, 210, QStringLiteral("R₁"), ink, true, 16);
        dot(Pt(400, 280));
        wire({Pt(400, 280), Pt(620, 280)});
        terminal(Pt(620, 280));
        text(665, 280, QStringLiteral("U₂"), amber, true, 18);
        resistor(Pt(400, 280), Pt(400, 420));
        text(455, 350, QStringLiteral("R₂"), ink, true, 16);
        wire({Pt(400, 420), Pt(400, 450)});
        ground(Pt(400, 450));
    }

    void drawLedResistor()
    {
        terminal(Pt(140, 180));
        text(140, 150, QStringLiteral("U"), amber, true, 18);
        wire({Pt(140, 180), Pt(240, 180)});
        resistor(Pt(240, 180), Pt(420, 180));
        text(330, 145, QStringLiteral("R"), ink, true, 16);
        wire({Pt(420, 180), Pt(560, 180), Pt(560, 210)});
        diodeDown(Pt(560, 210), true);
        wire({Pt(560, 240), Pt(560, 340)});
        ground(Pt(560, 340));
        text(640, 250, QStringLiteral("Vf"), amber, true, 16);
        arrow(Pt(450, 230), Pt(520, 230), amber);
        text(485, 255, QStringLiteral("I"), amber, true, 16);
    }

    void drawRcFilter()
    {
        terminal(Pt(120, 220));
        text(120, 190, QStringLiteral("Uin"), amber, true, 16);
        wire({Pt(120, 220), Pt(240, 220)});
        resistor(Pt(240, 220), Pt(400, 220));
        text(320, 185, QStringLiteral("R"), ink, true, 16);
        wire({Pt(400, 220), Pt(620, 220)});
        dot(Pt(500, 220));
        terminal(Pt(620, 220));
        text(665, 190, QStringLiteral("Uuit"), amber, true, 16);
        wire({Pt(500, 220), Pt(500, 300)});
        capacitor(Pt(500, 306), true);
        wire({Pt(500, 312), Pt(500, 380)});
        ground(Pt(500, 380));
        text(550, 306, QStringLiteral("C"), ink, true, 16);
    }

    void drawResistors()
    {
        terminal(Pt(70, 220));
        wire({Pt(70, 220), Pt(120, 220)});
        resistor(Pt(120, 220), Pt(230, 220));
        text(175, 185, QStringLiteral("R₁"), ink, true, 16);
        wire({Pt(230, 220), Pt(260, 220)});
        resistor(Pt(260, 220), Pt(370, 220));
        text(315, 185, QStringLiteral("R₂"), ink, true, 16);
        wire({Pt(370, 220), Pt(390, 220)});
        terminal(Pt(390, 220));
        text(230, 320, QCoreApplication::translate("Toolset", "Serie"), accent, true, 16);

        softLine(Pt(410, 100), Pt(410, 500));
        terminal(Pt(440, 220));
        wire({Pt(440, 220), Pt(500, 220)});
        dot(Pt(500, 220));
        wire({Pt(500, 220), Pt(500, 150), Pt(540, 150)});
        resistor(Pt(540, 150), Pt(660, 150));
        wire({Pt(660, 150), Pt(720, 150), Pt(720, 220)});
        dot(Pt(720, 220));
        wire({Pt(500, 220), Pt(500, 290), Pt(540, 290)});
        resistor(Pt(540, 290), Pt(660, 290));
        wire({Pt(660, 290), Pt(720, 290), Pt(720, 220)});
        wire({Pt(720, 220), Pt(760, 220)});
        terminal(Pt(760, 220));
        text(600, 115, QStringLiteral("R₁"), ink, true, 16);
        text(600, 330, QStringLiteral("R₂"), ink, true, 16);
        text(600, 400, QCoreApplication::translate("Toolset", "Parallel"), accent, true, 16);
    }

    void drawLm317()
    {
        terminal(Pt(90, 220));
        text(90, 190, QStringLiteral("Uin"), amber, true, 16);
        wire({Pt(90, 220), Pt(260, 220)});
        chip(QRectF(260, 180, 220, 80), QStringLiteral("LM317"), 20);
        wire({Pt(480, 220), Pt(700, 220)});
        terminal(Pt(700, 220));
        text(745, 190, QStringLiteral("Uuit"), amber, true, 16);
        wire({Pt(370, 260), Pt(370, 340)});
        dot(Pt(370, 340));
        dot(Pt(560, 220));
        resistor(Pt(560, 220), Pt(560, 340));
        wire({Pt(370, 340), Pt(560, 340)});
        dot(Pt(560, 340));
        resistor(Pt(560, 340), Pt(560, 460));
        wire({Pt(560, 460), Pt(560, 480)});
        ground(Pt(560, 480));
        text(610, 280, QStringLiteral("R₁"), ink, true, 16);
        text(610, 400, QStringLiteral("R₂"), ink, true, 16);
        text(400, 315, QStringLiteral("ADJ"), accent, true, 13);
    }

    void drawAstable555()
    {
        terminal(Pt(100, 100));
        text(100, 70, QStringLiteral("Vcc"), amber, true, 16);
        wire({Pt(100, 100), Pt(220, 100)});
        resistor(Pt(220, 100), Pt(340, 100));
        text(280, 65, QStringLiteral("R₁"), ink, true, 16);
        wire({Pt(340, 100), Pt(550, 100)});
        dot(Pt(340, 100));
        wire({Pt(340, 100), Pt(340, 220)});
        resistor(Pt(340, 220), Pt(340, 340));
        text(285, 280, QStringLiteral("R₂"), ink, true, 16);
        dot(Pt(340, 340));
        wire({Pt(340, 340), Pt(340, 380)});
        capacitor(Pt(340, 386), true);
        wire({Pt(340, 392), Pt(340, 470)});
        ground(Pt(340, 470));
        text(395, 386, QStringLiteral("C"), ink, true, 16);
        chip(QRectF(500, 200, 180, 160), QStringLiteral("555"), 22);
        wire({Pt(500, 240), Pt(440, 240), Pt(440, 100), Pt(340, 100)});
        wire({Pt(500, 320), Pt(440, 320), Pt(440, 340), Pt(340, 340)});
        wire({Pt(550, 200), Pt(550, 100)});
        wire({Pt(680, 280), Pt(700, 280)});
        p.setPen(QPen(accent, 2.4, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
        p.setBrush(Qt::NoBrush);
        QPolygonF output;
        output << Pt(700, 280) << Pt(700, 240) << Pt(730, 240) << Pt(730, 280)
               << Pt(760, 280) << Pt(760, 240) << Pt(790, 240);
        p.drawPolyline(output);
        text(730, 320, QCoreApplication::translate("Toolset", "Uitgang"), accent, true, 14);
    }

    void drawMonostable555()
    {
        terminal(Pt(100, 100));
        text(100, 70, QStringLiteral("Vcc"), amber, true, 16);
        wire({Pt(100, 100), Pt(220, 100)});
        resistor(Pt(220, 100), Pt(380, 100));
        text(300, 65, QStringLiteral("R"), ink, true, 16);
        dot(Pt(380, 100));
        wire({Pt(380, 100), Pt(380, 240)});
        capacitor(Pt(380, 246), true);
        wire({Pt(380, 252), Pt(380, 470)});
        ground(Pt(380, 470));
        text(435, 246, QStringLiteral("C"), ink, true, 16);
        chip(QRectF(500, 200, 180, 160), QStringLiteral("555"), 22);
        wire({Pt(500, 240), Pt(380, 240)});
        terminal(Pt(100, 320));
        text(100, 290, QStringLiteral("Trigger"), amber, true, 14);
        wire({Pt(100, 320), Pt(500, 320)});
        wire({Pt(680, 280), Pt(760, 280)});
        p.setPen(QPen(accent, 2.4, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
        p.setBrush(Qt::NoBrush);
        QPolygonF pulse;
        pulse << Pt(700, 280) << Pt(700, 240) << Pt(760, 240) << Pt(760, 280) << Pt(790, 280);
        p.drawPolyline(pulse);
        p.setPen(QPen(amber, 1.8, Qt::SolidLine, Qt::RoundCap));
        p.drawLine(Pt(700, 330), Pt(760, 330));
        p.drawLine(Pt(700, 322), Pt(700, 338));
        p.drawLine(Pt(760, 322), Pt(760, 338));
        text(730, 355, QStringLiteral("t"), amber, true, 15);
    }

    void drawZener()
    {
        terminal(Pt(100, 220));
        text(100, 190, QStringLiteral("Uin"), amber, true, 16);
        wire({Pt(100, 220), Pt(220, 220)});
        resistor(Pt(220, 220), Pt(380, 220));
        text(300, 185, QStringLiteral("R"), ink, true, 16);
        wire({Pt(380, 220), Pt(620, 220)});
        dot(Pt(480, 220));
        dot(Pt(620, 220));
        wire({Pt(480, 220), Pt(480, 250)});
        diodeDown(Pt(480, 250), false, true);
        wire({Pt(480, 280), Pt(480, 380)});
        ground(Pt(480, 380));
        text(535, 300, QStringLiteral("Uz"), amber, true, 16);
        wire({Pt(620, 220), Pt(620, 250)});
        resistor(Pt(620, 250), Pt(620, 380));
        wire({Pt(620, 380), Pt(620, 400)});
        ground(Pt(620, 400));
        arrow(Pt(680, 260), Pt(680, 360), amber);
        text(730, 310, QStringLiteral("Ilast"), amber, true, 15);
    }

    void drawRegulator78xx()
    {
        terminal(Pt(90, 220));
        text(90, 190, QStringLiteral("Uin"), amber, true, 16);
        wire({Pt(90, 220), Pt(220, 220)});
        dot(Pt(220, 220));
        wire({Pt(220, 220), Pt(220, 300)});
        capacitor(Pt(220, 306), true);
        wire({Pt(220, 312), Pt(220, 380)});
        ground(Pt(220, 380));
        text(165, 306, QStringLiteral("C₁"), ink, true, 15);
        wire({Pt(220, 220), Pt(300, 220)});
        chip(QRectF(300, 180, 200, 80), QStringLiteral("78xx"), 20);
        wire({Pt(500, 220), Pt(700, 220)});
        dot(Pt(620, 220));
        wire({Pt(620, 220), Pt(620, 300)});
        capacitor(Pt(620, 306), true);
        wire({Pt(620, 312), Pt(620, 380)});
        ground(Pt(620, 380));
        text(675, 306, QStringLiteral("C₂"), ink, true, 15);
        terminal(Pt(700, 220));
        text(745, 190, QStringLiteral("Uuit"), amber, true, 16);
        wire({Pt(400, 260), Pt(400, 340)});
        ground(Pt(400, 340));
    }

    void drawTransistor()
    {
        terminal(Pt(620, 70));
        text(620, 40, QStringLiteral("Vcc"), amber, true, 16);
        wire({Pt(620, 70), Pt(620, 140)});
        resistor(Pt(620, 140), Pt(620, 260));
        text(675, 200, QStringLiteral("Rc"), ink, true, 16);
        dot(Pt(620, 260));
        transistor(Pt(500, 300));
        wire({Pt(524, 262), Pt(620, 260)});
        wire({Pt(524, 338), Pt(620, 380)});
        ground(Pt(620, 380));
        wire({Pt(452, 300), Pt(360, 300)});
        resistor(Pt(240, 300), Pt(360, 300));
        text(300, 265, QStringLiteral("Rb"), ink, true, 16);
        terminal(Pt(140, 300));
        text(140, 270, QStringLiteral("Uin"), amber, true, 16);
        wire({Pt(140, 300), Pt(240, 300)});
        text(500, 385, QStringLiteral("NPN"), accent, true, 15);
        arrow(Pt(580, 220), Pt(580, 160), amber);
        text(540, 190, QStringLiteral("Ic"), amber, true, 15);
    }

    void drawComponentCode()
    {
        text(250, 100, QCoreApplication::translate("Toolset", "Condensator"), accent, true, 16);
        wire({Pt(250, 170), Pt(250, 250)});
        capacitor(Pt(250, 256), true);
        wire({Pt(250, 262), Pt(250, 380)});
        text(250, 215, QStringLiteral("104"), ink, true, 20);
        text(250, 430, QStringLiteral("100 nF"), amber, true, 18);
        softLine(Pt(400, 120), Pt(400, 500));
        text(600, 100, QCoreApplication::translate("Toolset", "SMD-weerstand"), accent, true, 16);
        QLinearGradient shade(0, 250, 0, 330);
        shade.setColorAt(0, body.lighter(125));
        shade.setColorAt(1, body.darker(115));
        p.setPen(QPen(ink, 2.2));
        p.setBrush(shade);
        p.drawRoundedRect(QRectF(500, 250, 200, 80), 5, 5);
        p.setBrush(ink);
        p.setPen(Qt::NoPen);
        p.drawRect(QRectF(500, 250, 26, 80));
        p.drawRect(QRectF(674, 250, 26, 80));
        p.setBrush(Qt::NoBrush);
        text(600, 290, QStringLiteral("472"), ink, true, 20);
        text(600, 430, QStringLiteral("4.7 kΩ"), amber, true, 18);
    }

    void drawESeries()
    {
        text(400, 160, QStringLiteral("E12 · Ω"), accent, true, 20);
        const QList<double> values = {1.0, 1.2, 1.5, 1.8, 2.2, 2.7, 3.3, 3.9, 4.7, 5.6, 6.8, 8.2};
        const qreal x0 = 100, x1 = 700, y = 320;
        p.setPen(QPen(ink, 2.4, Qt::SolidLine, Qt::RoundCap));
        p.drawLine(Pt(x0, y), Pt(x1, y));
        for (double value : values) {
            const qreal t = std::log(value / values.first()) / std::log(values.last() / values.first());
            const qreal x = x0 + t * (x1 - x0);
            const bool picked = qFuzzyCompare(value, 4.7);
            p.setPen(QPen(picked ? amber : ink, picked ? 3.0 : 2.2, Qt::SolidLine, Qt::RoundCap));
            p.drawLine(Pt(x, y - 18), Pt(x, y + 18));
            text(x, y + 48, QString::number(value, 'f', 1), picked ? amber : ink, picked, 15);
        }
    }

    void drawReactance()
    {
        terminal(Pt(80, 300));
        wire({Pt(80, 300), Pt(190, 300)});
        capacitor(Pt(196, 300), false);
        wire({Pt(202, 300), Pt(340, 300)});
        terminal(Pt(340, 300));
        text(196, 240, QStringLiteral("C"), ink, true, 18);
        text(196, 390, QStringLiteral("Xc"), amber, true, 18);
        softLine(Pt(400, 140), Pt(400, 460));
        terminal(Pt(460, 300));
        wire({Pt(460, 300), Pt(540, 300)});
        coilHorizontal(540, 300, 4, 36, 20);
        wire({Pt(684, 300), Pt(760, 300)});
        terminal(Pt(760, 300));
        text(612, 240, QStringLiteral("L"), ink, true, 18);
        text(612, 390, QStringLiteral("Xl"), amber, true, 18);
    }

    void drawTransformer()
    {
        terminal(Pt(300, 100));
        wire({Pt(300, 100), Pt(300, 160)});
        coilVertical(300, 140, 7, 40, 18, -1);
        wire({Pt(300, 420), Pt(300, 460)});
        terminal(Pt(300, 460));
        text(220, 280, QStringLiteral("Up"), amber, true, 18);
        text(220, 320, QStringLiteral("Np"), ink, true, 16);
        p.setPen(QPen(ink, 2.2));
        p.drawLine(Pt(380, 140), Pt(380, 420));
        p.drawLine(Pt(400, 140), Pt(400, 420));
        coilVertical(480, 180, 3, 60, 18, 1);
        wire({Pt(480, 180), Pt(620, 180), Pt(620, 200)});
        resistor(Pt(620, 200), Pt(620, 340));
        wire({Pt(620, 340), Pt(620, 360), Pt(480, 360)});
        text(540, 260, QStringLiteral("Us"), amber, true, 18);
        text(540, 300, QStringLiteral("Ns"), ink, true, 16);
        text(675, 270, QStringLiteral("R"), ink, true, 16);
    }

    void drawAntenna()
    {
        p.setPen(QPen(accent, 3.2, Qt::SolidLine, Qt::RoundCap));
        p.drawLine(Pt(200, 220), Pt(390, 220));
        p.drawLine(Pt(410, 220), Pt(600, 220));
        wire({Pt(390, 220), Pt(390, 380)});
        terminal(Pt(390, 380));
        wire({Pt(410, 220), Pt(410, 380)});
        terminal(Pt(410, 380));
        dimension(200, 600, 150, amber);
        text(400, 120, QStringLiteral("λ/2"), amber, true, 18);
        dimension(200, 390, 470, amber);
        text(295, 505, QStringLiteral("λ/4"), amber, true, 16);
        dimension(410, 600, 470, amber);
        text(505, 505, QStringLiteral("λ/4"), amber, true, 16);
        text(400, 420, QCoreApplication::translate("Toolset", "Dipool"), accent, true, 15);
    }

    void drawDecibel()
    {
        terminal(Pt(100, 300));
        wire({Pt(100, 300), Pt(260, 300)});
        QPolygonF amplifier;
        amplifier << Pt(260, 200) << Pt(260, 400) << Pt(480, 300);
        QLinearGradient shade(260, 200, 480, 400);
        shade.setColorAt(0, body.lighter(120));
        shade.setColorAt(1, body.darker(115));
        p.setPen(QPen(ink, 2.4, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
        p.setBrush(shade);
        p.drawPolygon(amplifier);
        p.setBrush(Qt::NoBrush);
        wire({Pt(480, 300), Pt(700, 300)});
        terminal(Pt(700, 300));
        text(370, 300, QStringLiteral("A"), accent, true, 24);
        text(160, 260, QStringLiteral("U₁"), amber, true, 18);
        text(640, 260, QStringLiteral("U₂"), amber, true, 18);
        text(400, 430, QStringLiteral("dB"), amber, true, 20);
    }

    void drawBattery()
    {
        battery(Pt(300, 300));
        text(240, 300, QStringLiteral("C"), ink, true, 18);
        text(300, 230, QStringLiteral("+"), amber, true, 18);
        text(300, 370, QStringLiteral("−"), amber, true, 18);
        wire({Pt(300, 254), Pt(300, 180), Pt(620, 180)});
        resistor(Pt(620, 180), Pt(620, 420));
        wire({Pt(620, 420), Pt(300, 420), Pt(300, 346)});
        arrow(Pt(500, 140), Pt(580, 140), amber);
        text(540, 115, QStringLiteral("I"), amber, true, 16);
        text(675, 300, QStringLiteral("R"), ink, true, 16);
        text(400, 500, QStringLiteral("η"), amber, true, 18);
    }

    void drawLedsSeries()
    {
        terminal(Pt(100, 300));
        text(100, 270, QStringLiteral("U"), amber, true, 18);
        wire({Pt(100, 300), Pt(200, 300)});
        resistor(Pt(200, 300), Pt(360, 300));
        text(280, 265, QStringLiteral("R"), ink, true, 16);
        wire({Pt(360, 300), Pt(430, 300)});
        diodeRight(Pt(430, 285), true);
        wire({Pt(460, 300), Pt(520, 300)});
        diodeRight(Pt(520, 285), true);
        wire({Pt(550, 300), Pt(610, 300)});
        diodeRight(Pt(610, 285), true);
        wire({Pt(640, 300), Pt(720, 300)});
        ground(Pt(720, 300), true);
        for (int i = 0; i < 3; ++i) {
            const qreal x = 430 + i * 90;
            text(x + 15, 360, QStringLiteral("Vf"), amber, true, 14);
        }
        arrow(Pt(660, 240), Pt(710, 240), amber);
        text(685, 215, QStringLiteral("I"), amber, true, 16);
    }

    void drawWheatstone()
    {
        const Pt top(400, 100), right(620, 300), bottom(400, 500), left(180, 300);
        terminal(Pt(400, 50));
        wire({Pt(400, 50), top});
        terminal(Pt(400, 550));
        wire({bottom, Pt(400, 550)});
        text(440, 50, QStringLiteral("U"), amber, true, 18);
        resistor(top, left);
        resistor(top, right);
        resistor(left, bottom);
        resistor(right, bottom);
        dot(top);
        dot(right);
        dot(bottom);
        dot(left);
        wire({left, Pt(370, 300)});
        wire({Pt(430, 300), right});
        p.setPen(QPen(accent, 2.4));
        p.setBrush(panel);
        p.drawEllipse(Pt(400, 300), 30, 30);
        p.setBrush(Qt::NoBrush);
        text(400, 300, QStringLiteral("V"), accent, true, 20);
        text(260, 190, QStringLiteral("R₁"), ink, true, 16);
        text(540, 190, QStringLiteral("R₂"), ink, true, 16);
        text(260, 430, QStringLiteral("R₃"), ink, true, 16);
        text(540, 430, QStringLiteral("Rx"), amber, true, 16);
    }

    void drawOpamp()
    {
        terminal(Pt(100, 260));
        wire({Pt(100, 260), Pt(180, 260)});
        resistor(Pt(180, 260), Pt(320, 260));
        text(250, 225, QStringLiteral("Rin"), ink, true, 16);
        wire({Pt(320, 260), Pt(400, 260)});
        dot(Pt(360, 260));
        opamp(QRectF(400, 200, 200, 200));
        wire({Pt(400, 340), Pt(300, 340), Pt(300, 440)});
        ground(Pt(300, 440));
        wire({Pt(600, 300), Pt(700, 300)});
        terminal(Pt(700, 300));
        text(650, 260, QStringLiteral("Uuit"), amber, true, 16);
        dot(Pt(650, 300));
        wire({Pt(650, 300), Pt(650, 160), Pt(500, 160)});
        resistor(Pt(500, 160), Pt(360, 160));
        wire({Pt(360, 160), Pt(360, 260)});
        text(430, 125, QStringLiteral("Rf"), ink, true, 16);
    }

    void drawTraceWidth()
    {
        p.setPen(QPen(ink, 2.0, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
        p.setBrush(body);
        p.drawRect(QRectF(120, 260, 560, 120));
        p.setPen(QPen(copperEdge, 1.8));
        p.setBrush(copper);
        p.drawRect(QRectF(300, 240, 220, 24));
        p.setBrush(Qt::NoBrush);
        dimension(300, 520, 430, amber);
        text(410, 465, QStringLiteral("W"), amber, true, 18);
        dimensionV(240, 264, 560, amber);
        text(610, 252, QCoreApplication::translate("Toolset", "koper"), amber, true, 14);
        arrow(Pt(330, 200), Pt(490, 200), amber);
        text(520, 200, QStringLiteral("I"), amber, true, 16);
        for (qreal x : {720.0, 744.0, 768.0}) {
            QPainterPath heat;
            heat.moveTo(x, 300);
            heat.cubicTo(x - 10, 280, x + 10, 260, x, 240);
            p.setPen(QPen(accent, 2.0, Qt::SolidLine, Qt::RoundCap));
            p.setBrush(Qt::NoBrush);
            p.drawPath(heat);
        }
        text(744, 340, QStringLiteral("ΔT"), amber, true, 16);
    }

    void drawCableLoss()
    {
        p.setPen(QPen(ink, 2.2, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
        p.setBrush(body);
        p.drawRoundedRect(QRectF(90, 240, 110, 120), 5, 5);
        p.setBrush(Qt::NoBrush);
        text(145, 300, QStringLiteral("U"), amber, true, 20);
        wire({Pt(200, 270), Pt(620, 270)});
        wire({Pt(200, 330), Pt(620, 330)});
        resistor(Pt(620, 270), Pt(620, 330));
        text(675, 300, QStringLiteral("R"), ink, true, 16);
        dimension(240, 560, 180, amber);
        text(400, 145, QStringLiteral("L"), amber, true, 18);
        arrow(Pt(400, 220), Pt(500, 220), amber);
        text(530, 220, QStringLiteral("I"), amber, true, 16);
        softLine(Pt(400, 360), Pt(400, 330));
        p.setPen(QPen(copperEdge, 1.8));
        p.setBrush(copper);
        p.drawEllipse(Pt(400, 390), 12, 12);
        p.setBrush(Qt::NoBrush);
        text(450, 390, QStringLiteral("A"), amber, true, 16);
    }
};

inline void ToolDiagram::paintEvent(QPaintEvent *)
{
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing, true);
    painter.setRenderHint(QPainter::TextAntialiasing, true);
    const QPalette pal = palette();
    const QColor ink = pal.color(QPalette::WindowText);
    const QColor panel = pal.color(QPalette::Base);
    QColor edge = ink;
    edge.setAlpha(55);
    constexpr qreal width = 800, height = 600;
    const qreal fit = qMin(this->width() / width, this->height() / height);
    painter.translate((this->width() - width * fit) / 2, (this->height() - height * fit) / 2);
    painter.scale(fit, fit);
    QPainterPath frame;
    frame.addRoundedRect(QRectF(0.5, 0.5, width - 1, height - 1), 8, 8);
    painter.fillPath(frame, panel);
    painter.setPen(QPen(edge, 1));
    painter.drawPath(frame);
    ToolSchematicPainter sketch(painter, pal);
    sketch.paint(m_kind);
}
