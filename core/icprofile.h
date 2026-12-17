#pragma once
#include "componentcheck.h"
#include <QJsonArray>

namespace component {
enum class Drawing { Ports, Gates, Amplifiers, Timer, Register, Optical, FlipFlop, Isolation, Current, SerialMemory, Linear, MultiGate, Routing };

struct Profile {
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
