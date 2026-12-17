#pragma once
#include "logiccapture.h"
#include <cmath>
#include <QStringList>
#include <QVector>

namespace component {
enum class Gate { None, And, Nand, Or, Nor, Xor, Invert };
inline Gate gate(QString name)
{
    if (!name.startsWith("74")) return Gate::None;
    name.remove(0, 2);
    for (const auto &family : {"HCT","HC","LS"})
        if (name.startsWith(family)) { name.remove(0, int(qstrlen(family))); break; }
    if (name=="00") return Gate::Nand;
    if (name=="08") return Gate::And;
    if (name=="02") return Gate::Nor;
    if (name=="32") return Gate::Or;
    if (name=="86") return Gate::Xor;
    if (name=="04" || name=="14") return Gate::Invert;
    return Gate::None;
}
inline bool expected(Gate g, bool a, bool b)
{
    switch (g) {
    case Gate::And: return a && b;
    case Gate::Nand: return !(a && b);
    case Gate::Or: return a || b;
    case Gate::Nor: return !(a || b);
    case Gate::Xor: return a != b;
    case Gate::Invert: return !a;
    default: return false;
    }
}
struct GatePins {
    int a, b, y; // one-based physical pins, b is zero for a single input
    bool contains(int pin) const { return pin > 0 && (pin == a || pin == b || pin == y); }
};
struct Circuit {
    Gate type = Gate::None;
    bool schmitt = false;
    QVector<GatePins> gates;
    QString supply; // Recommended operating range, not a measured voltage

    int indexForPin(int pin) const
    {
        for (int i = 0; i < gates.size(); ++i)
            if (gates[i].contains(pin)) return i;
        return -1;
    }
};

// Only draw complete, unambiguous groups on a known two-row package.
// NOR parts have their output before the inputs. Resolve roles by name.
inline Circuit circuit(const QString &name, const QStringList &pins)
{
    const Gate type = gate(name);
    if (type == Gate::None || pins.size() != 14 || pins[6] != "GND" || pins[13].toUpper() != "VCC")
        return {};
    // TI SN74 commercial parts. HCT is not rated for the full HC range.
    Circuit result{type, name.endsWith("14"), {},
                   name.startsWith("74HCT") ? QStringLiteral("4.5–5.5 V") :
                   name.startsWith("74HC") ? QStringLiteral("2–6 V") : QStringLiteral("4.75–5.25 V")};
    const bool single = type == Gate::Invert;
    for (int n = 1; n <= (single ? 6 : 4); ++n) {
        const auto prefix = QString::number(n);
        GatePins p{int(pins.indexOf(prefix+"A"))+1, single ? 0 : int(pins.indexOf(prefix+"B"))+1,
                   int(pins.indexOf(prefix+"Y"))+1};
        if (!p.a || !p.y || (!single && !p.b)) return {};
        const int first = n <= (single ? 3 : 2) ? 1 : 2;
        const int start = first + (n-1)*(single ? 2 : 3);
        for (int pin = start; pin <= start+(single ? 1 : 2); ++pin)
            if (!p.contains(pin)) return {};
        result.gates.append(p);
    }
    return result;
}

struct Observations {
    int good[4]{}, bad[4]{};
};
// Skip the settling interval after each input change. Counts are stable
// sample observations, not a certification of timing or of the whole IC.
inline Observations check(const logic::Capture &block, Gate g, int a, int b, int y, int settle)
{
    Observations o;
    if (!block.valid() || g == Gate::None || a<0 || a>7 || b<0 || b>7 || y<0 || y>7
        || a==y || (g!=Gate::Invert && (a==b || b==y))) return o;
    int previous=-1, age=0;
    for (unsigned char byte : block.data) {
        const bool av = byte & (1<<a), bv = g!=Gate::Invert && (byte & (1<<b));
        const int row = av + 2*bv;
        if (previous!=row) { previous=row; age=0; }
        if (age++ < settle) continue;
        if (bool(byte & (1<<y)) == expected(g,av,bv)) ++o.good[row];
        else ++o.bad[row];
    }
    return o;
}
// Series reference R, DUT to ground. CH1 across both, CH2 across DUT.
// Ideal single-frequency divider with negligible load and source impedance.
inline double estimate(int mode, double r, double vin, double vout, double hz)
{
    if (!(vin>vout && vout>0 && r>0) || (mode && !(hz>0))) return 0;
    if (!mode) return r*vout/(vin-vout);
    const double x = r / std::sqrt((vin/vout)*(vin/vout)-1);
    const double w = 2*std::acos(-1.)*hz;
    return mode==1 ? 1/(w*x) : x/w;
}
}
