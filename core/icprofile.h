#pragma once
#include "componentcheck.h"
#include <QJsonArray>

namespace component {
enum class Drawing { Ports, Gates, Amplifiers, Timer, Register, Optical, FlipFlop, Isolation, Current, SerialMemory, Linear, MultiGate, Routing, Bus485, PicGpio, VoltageReference, Blocks, Darlington, BufferBank, SwitchBank };

enum class BaseInput { Resistor, ZenerResistor, Direct };
struct Profile {
    BaseInput baseInput = BaseInput::Resistor;
    bool multi() const { return drawing==Drawing::MultiGate; }
    bool live() const { return drawing==Drawing::Gates || (multi() && units.first().size()<=5); }
    bool retro=false;
    QString family;
    QString function;
    Drawing drawing = Drawing::Ports;
    QVector<QVector<int>> units;
    QStringList stages;
    QVector<GatePins> amplifiers; // non-inverting input, inverting input, output
};

bool isolatedPair(QString a, QString b);
Profile profile(const QJsonArray &row);
QString terminalRole(const QString &label, const QString &family);
}
