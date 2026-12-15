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
#include <initializer_list>

// Compact standard electronics drawings for the Toolset. All schematics use
// one 560 x 420 canvas with modest component sizes and closed current loops,
// so a drawing fills its quarter-panel without looking stretched.
enum class ToolDiagramKind {
    Ohm, Divider, LedResistor, RcFilter, Resistors, Lm317, Astable555, Monostable555,
    Zener, Regulator78xx, Transistor, CapacitorCode, SmdCode, ColourCode, ESeries, Reactance, Transformer,
    Antenna, Decibel, Battery, LedsSeries, Wheatstone, Opamp, TraceWidth, CableLoss,
    Kirchhoff, Capacitor, Inductor, TransformerVa, LedHv, ChargeHv, Transformerless,
    Flipflop, Tl431, CurrentLimit, TransistorRegulator, CurrentMirror, BatteryCharger,
    Lm3xxCharger, BjtSaturation, Mosfet, HighLowPass, SchmittTrigger, SignalGenerator,
    Darlington, LadderDac, LongTailPair, BuckBoost, LogicGates, Units, CableDiameter,
    ElectronicFilter, SevenSegment, ToroidCore, Heatsink,
    ImpedancePhase, RcCharge, LcCircuit, RmsCrest, RiseTime, ReactiveNetwork,
    ESeriesPair, LoadedDivider, CurrentShunt, TemperatureSensor, SallenKey,
    DifferenceAmp, OpampSpeed, I2cPullup, AdcInput, BuckConverter, BoostConverter,
    RectifierSmoothing, MosfetGate, InductorSaturation, RcSnubber, TvsProtection,
    Inrush, BatteryRuntime, AcPower, TransformerEfficiency, WireAwg,
    TraceImpedance, TraceResistance, CrystalLoad,
    TPad, PiPad, StandingWave, RfPower, QuarterWave, CoaxLine,
    CapPair, CoilPair, StarDelta, DeltaStar, Drift, Johnson,
    Enob, Jitter, Aliasing, Pwm, Timer, Uart,
    Capture, FftBins, PhaseDelay, RlStep, MagneticEnergy, Esr
};

class ToolDiagram final : public QWidget {
public:
    explicit ToolDiagram(ToolDiagramKind kind, QWidget *parent = nullptr)
        : QWidget(parent), m_kind(kind)
    {
        setObjectName(QStringLiteral("toolDiagram"));
        setProperty("toolDiagram", true);
        setMinimumHeight(140);
        setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
        setAttribute(Qt::WA_TransparentForMouseEvents, true);
    }

    QSize sizeHint() const override { return QSize(420, 315); }
    QSize minimumSizeHint() const override { return QSize(280, 210); }

    ToolDiagramKind kind() const { return m_kind; }
    void setSegments(int mask) { if (m_segments != mask) { m_segments = mask; update(); } }
    int segments() const { return m_segments; }
    void setKind(ToolDiagramKind kind) { if (m_kind != kind) { m_kind = kind; update(); } }

protected:
    void paintEvent(QPaintEvent *) override;

private:
    ToolDiagramKind m_kind;
    int m_segments = 0x7F;
};

void drawAxialResistor(QPainter &painter, const QList<QColor> &bands, qreal leadExtent);

class ToolSchematicPainter {
public:
    ToolSchematicPainter(QPainter &painter, const QPalette &palette);
    void paint(ToolDiagramKind kind, int segments = 0x7F);

private:
    using Pt = QPointF;
    QPainter &p;
    QColor ink, accent, amber, panel, body, soft, copper, copperEdge, dim;
    QPen pen;

    void wire(std::initializer_list<Pt> points);
    void softLine(Pt a, Pt b);
    void terminal(Pt at);
    void dot(Pt at);
    void text(qreal x, qreal y, const QString &value, const QColor &color,
              int pixels = 13, bool bold = true);
    void textLeft(qreal x, qreal y, const QString &value, const QColor &color,
                  int pixels = 13, bool bold = false);
    void resistor(Pt a, Pt b);
    void capacitor(Pt center, bool vertical);
    void coilHorizontal(qreal startX, qreal y, int turns, qreal width, qreal bulge);
    void coilVertical(qreal x, qreal startY, int turns, qreal step, qreal bulge, int direction);
    void diodeRight(Pt topLeft, bool led = false, bool zener = false);
    void diodeDown(Pt topLeft, bool led = false, bool zener = false);
    void diodeUp(Pt bottomLeft, bool led = false, bool zener = false);
    void npn(Pt center);
    void mosfet(Pt center);
    void opamp(QRectF rect);
    void ground(Pt at, bool sideways = false);
    void head(Pt tip, Pt from, const QColor &color, qreal size = 8);
    void arrow(Pt a, Pt b, const QColor &color);
    void ray(Pt a, Pt b);
    void acSource(Pt center);
    void battery(Pt center, bool vertical = true);
    void chip(QRectF rect, const QString &title, int pixels = 15);
    void dimension(qreal x1, qreal x2, qreal y, const QColor &color);
    void dimensionV(qreal y1, qreal y2, qreal x, const QColor &color);
    void drawSevenSegment(int mask);

    void drawOhm();
    void drawDivider();
    void drawLedResistor();
    void drawRcFilter();
    void drawResistors();
    void drawLm317();
    void drawAstable555();
    void drawMonostable555();
    void drawZener();
    void drawRegulator78xx();
    void drawTransistor();
    void drawCapacitorCode();
    void drawSmdCode();
    void drawColourCode();
    void drawESeries();
    void drawReactance();
    void drawTransformer();
    void drawAntenna();
    void drawDecibel();
    void drawBattery();
    void drawLedsSeries();
    void drawWheatstone();
    void drawOpamp();
    void drawTraceWidth();
    void drawCableLoss();
    void drawKirchhoff();
    void drawCapacitor();
    void drawInductor();
    void drawTransformerVa();
    void drawLedHv();
    void drawChargeHv();
    void drawTransformerless();
    void drawFlipflop();
    void drawTl431();
    void drawCurrentLimit();
    void drawTransistorRegulator();
    void drawCurrentMirror();
    void drawBatteryCharger();
    void drawLm3xxCharger();
    void drawBjtSaturation();
    void drawMosfet();
    void drawHighLowPass();
    void drawSchmittTrigger();
    void drawSignalGenerator();
    void drawDarlington();
    void drawLadderDac();
    void drawLongTailPair();
    void drawBuckBoost();
    void drawLogicGates();
    void drawUnits();
    void drawCableDiameter();
    void drawElectronicFilter();
    void drawToroidCore();
    void drawHeatsink();
    void drawImpedancePhase();
    void drawRcCharge();
    void drawLcCircuit();
    void drawRmsCrest();
    void drawRiseTime();
    void drawReactiveNetwork();
    void drawESeriesPair();
    void drawLoadedDivider();
    void drawCurrentShunt();
    void drawTemperatureSensor();
    void drawSallenKey();
    void drawDifferenceAmp();
    void drawOpampSpeed();
    void drawI2cPullup();
    void drawAdcInput();
    void drawBuckConverter();
    void drawBoostConverter();
    void drawRectifierSmoothing();
    void drawMosfetGate();
    void drawInductorSaturation();
    void drawRcSnubber();
    void drawTvsProtection();
    void drawInrush();
    void drawBatteryRuntime();
    void drawAcPower();
    void drawTransformerEfficiency();
    void drawWireAwg();
    void drawTraceImpedance();
    void drawTraceResistance();
    void drawCrystalLoad();
    void drawBench(ToolDiagramKind kind);
};
