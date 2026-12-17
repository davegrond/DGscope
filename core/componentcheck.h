#pragma once
#include "logiccapture.h"
#include <cmath>
#include <QHash>
#include <QRegularExpression>
#include <QStringList>
#include <QVector>

namespace component {
enum class Gate { None, And, Nand, Or, Nor, Xor, Xnor, Invert, Buffer };
inline bool unary(Gate g) { return g==Gate::Invert || g==Gate::Buffer; }

inline Gate gate(const QString &name)
{
    static const QHash<QString,Gate> extra{
        {"4049",Gate::Invert},{"4050",Gate::Buffer},{"4001",Gate::Nor},{"4011",Gate::Nand},{"4030",Gate::Xor},{"4069",Gate::Invert},
        {"4070",Gate::Xor},{"4071",Gate::Or},{"4077",Gate::Xnor},{"4081",Gate::And},
        {"4093",Gate::Nand},{"HEF4093B",Gate::Nand},{"40106",Gate::Invert},
        {"74LS28",Gate::Nor},{"74LS37",Gate::Nand},{"74LS386",Gate::Xor},
        {"74AHC04",Gate::Invert},{"74AHCT04",Gate::Invert},{"74LV14",Gate::Invert},
        {"74HC7014",Gate::Buffer},{"74LVC3G04",Gate::Invert},{"74LVC3GU04",Gate::Invert},
        {"74LVC3G14",Gate::Invert},{"74LVC3G17",Gate::Buffer},{"74LVC3G34",Gate::Buffer}
    };
    if (extra.contains(name)) return extra.value(name);
    static const QRegularExpression part("^74(?:HCT|HC|LS|(?:AHCT?|AUC|LVC)2G)?(00|08|02|32|86|04|14|132)$");
    const auto code=part.match(name).captured(1);
    if (code=="00" || code=="132") return Gate::Nand;
    if (code=="08") return Gate::And;
    if (code=="02") return Gate::Nor;
    if (code=="32") return Gate::Or;
    if (code=="86") return Gate::Xor;
    if (code=="04" || code=="14") return Gate::Invert;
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
    case Gate::Xnor: return a == b;
    case Gate::Buffer: return a;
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

    int ground = 0, power = 0;

    int indexForPin(int pin) const
    {
        for (int i = 0; i < gates.size(); ++i)
            if (gates[i].contains(pin)) return i;
        return -1;
    }
};

// Only accept complete units. Compact 2G and 3G parts have their outputs
// across the package, unlike the gates along each edge of a DIP-14.
inline Circuit circuit(const QString &name, const QStringList &pins)
{
    const Gate type = gate(name);
    const bool small = pins.size()==8;
    const bool single = unary(type);
    const bool converter = name=="4049" || name=="4050";
    const int ground = converter ? 8 : small ? 4 : 7;
    const int power = converter ? 1 : ground*2;
    if (type==Gate::None || pins.size()!=ground*2 || pins[ground-1]!="GND"
        || pins[power-1].toUpper()!="VCC") return {};
    Circuit result;
    result.type=type;
    result.ground=ground;
    result.power=power;
    result.schmitt=name.endsWith("14") || name.endsWith("132") || name=="40106"
        || name=="4093" || name=="HEF4093B" || name=="74LVC3G17";
    // Only give a numerical reference for an identified supply family.
    if (name.startsWith("74HCT") || name.startsWith("74AHCT")) result.supply="4.5–5.5 V";
    else if (name.startsWith("74AHC")) result.supply="2–5.5 V";
    else if (name=="74LV14") result.supply="1–5.5 V"; // Nexperia 74LV14
    else if (name=="HEF4093B") result.supply="3–15 V";
    else if (name.startsWith("74HC")) result.supply="2–6 V";
    else if (name.startsWith("74LVC")) result.supply="1.65–5.5 V";
    else if (name.startsWith("74AUC")) result.supply="0.8–2.7 V";
    else if (name.startsWith("4")) result.supply="3–18 V"; // TI CD4000B reference
    else if (name.startsWith("74LS") || name.at(2).isDigit()) result.supply="4.75–5.25 V";
    for (int n=1; n<=(small ? (single ? 3 : 2) : (single ? 6 : 4)); ++n) {
        const auto prefix = QString::number(n);
        auto find = [&](QString role, QString alias) {
            int i=pins.indexOf(prefix+role);
            return int(i<0 ? pins.indexOf(alias) : i)+1;
        };
        GatePins p{find("A","IN"+prefix+".1"),single ? 0 : find("B","IN"+prefix+".2"),
                   find("Y","OUT"+prefix+".1")};
        if (!p.a || !p.y || (!single && !p.b)) return {};
        if (converter) {
            static const int input[] = {3,5,7,9,11,14};
            if (p.a!=input[n-1] || p.y!=p.a+(n<=3 ? -1 : 1)) return {};
        } else if (small) {
            const int a=single ? (n==2 ? 6 : n) : (n==1 ? 1 : 5);
            if (p.a!=a || (!single && p.b!=a+1) || p.y!=8-a) return {};
        } else {
            const int start=(n <= (single ? 3 : 2) ? 1 : 2)+(n-1)*(single ? 2 : 3);
            for (int pin=start; pin<=start+(single ? 1 : 2); ++pin)
                if (!p.contains(pin)) return {};
        }
        result.gates.append(p);
    }
    return result;
}
inline bool expectedRow(Gate g, int row, int inputs)
{
    if (inputs<=2) return expected(g,row&1,row&2);
    const bool all=row==(1<<inputs)-1;
    return g==Gate::And ? all : g==Gate::Nand ? !all : g==Gate::Or ? row!=0 : row==0;
}
struct Observations {
    int good[16]{}, bad[16]{};
};
// Skip the settling interval after each input change. Counts are stable
// sample observations, not a certification of timing or of the whole IC.
inline Observations check(const logic::Capture &block, Gate g, const QVector<int> &inputs, int y, int settle)
{
    Observations o;
    if (!block.valid() || g==Gate::None || inputs.isEmpty() || inputs.size()>4 ||
        unary(g)!=(inputs.size()==1) || y<0 || y>7 ||
        (inputs.size()>2 && (g==Gate::Xor || g==Gate::Xnor))) return o;
    int used=1<<y;
    for (int channel:inputs) {
        if (channel<0 || channel>7 || (used & (1<<channel))) return o;
        used |= 1<<channel;
    }
    int previous=-1, age=0;
    for (unsigned char byte : block.data) {
        int row=0;
        for (int i=0;i<inputs.size();++i) row |= ((byte>>inputs[i])&1)<<i;
        if (previous!=row) { previous=row; age=0; }
        if (age++ < settle) continue;
        if (bool(byte & (1<<y)) == expectedRow(g,row,inputs.size())) ++o.good[row];
        else ++o.bad[row];
    }
    return o;
}
inline Observations check(const logic::Capture &block, Gate g, int a, int b, int y, int settle)
{
    return check(block,g,unary(g) ? QVector<int>{a} : QVector<int>{a,b},y,settle);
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
