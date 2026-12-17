#pragma once
#include "logiccapture.h"
#include <cmath>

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
