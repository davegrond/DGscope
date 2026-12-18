#pragma once
#include "measure.h"
#include <QVector>
#include <QStringList>
#include <cmath>

namespace iccheck {
enum Kind { Clock, Supply, ResetLow, ResetHigh };
struct Point {
    Kind kind;
    int pin;
    double target;
    double secondsPerDivision() const
    {
        if (kind!=Clock) return kind==Supply ? 1e-3 : 10e-3;
        // Roughly four cycles on ten divisions, using the firmware's 1-2-5 steps.
        for (double decade=1e-8;decade<1.;decade*=10.)
            for (double factor:{1.,2.,5.})
                if (factor*decade*target>=0.35) return factor*decade;
        return 1.;
    }
    meas::Kind quantity() const { return kind==Clock ? meas::Freq : meas::Mean; }
};
inline QVector<Point> points(const QString &part, int clockPin, double mhz,const QStringList &pins)
{
    QVector<Point> result;
    if (clockPin<1 || clockPin>pins.size() || !(mhz>0)) return result;
    result.append({Clock,clockPin,mhz*1e6});
    // Only the named reference ICs on the supported boards have a nominal 5 V rail.
    static const QStringList fiveVolt={"6502","6510","6532","7501","8253","8254","8374","8375",
        "8500","8501","8502","8372B","MC68008P","MC68901FN","YM2413","MC68000P","Z80","6502C SALLY","YM2149","R65C02","8088_Max_Mode"};
    for (int i=0;i<pins.size();++i) {
        auto pin=pins[i].toUpper().remove('_').remove('{').remove('}');
        if ((pin=="VCC" || pin=="VDD") && fiveVolt.contains(part)) result.append({Supply,i+1,5.});
        if (pin=="/RES" || pin=="/RESET" || pin=="/RST" || (part=="YM2413" && pin=="/IC")) result.append({ResetLow,i+1,1.});
        if (pin=="RESET") result.append({ResetHigh,i+1,0.});
    }
    return result;
}
enum Status { Missing, Clipped, Uncertain, Within, Outside };
inline Status compare(Point p, const meas::Result &r, double percent)
{
    if (r.clipHigh || r.clipLow) return Clipped;
    const auto kind=p.quantity();
    const double value=r.v[kind];
    if (!r.has(kind) || !std::isfinite(value) || (kind==meas::Freq && value<=0)) return Missing;
    if (p.kind==ResetLow || p.kind==ResetHigh) {
        // Check the released level only. A window spanning both levels proves neither.
        if (!r.has(meas::Min) || !r.has(meas::Max)) return Missing;
        const double lo=r.v[meas::Min], hi=r.v[meas::Max];
        if (!std::isfinite(lo) || !std::isfinite(hi) || lo>hi || lo<-.5 || hi>5.5) return Uncertain;
        if (lo>=2.) return p.kind==ResetLow ? Within : Outside;
        if (hi<=.8) return p.kind==ResetHigh ? Within : Outside;
        return Uncertain;
    }
    const double delta=std::abs(value-p.target);
    const double limit=p.target*percent/100.;
    const double error=std::abs(r.bound[kind]);
    if (!std::isfinite(error) || (error>0 && std::abs(delta-limit)<=error)) return Uncertain;
    return delta<=limit ? Within : Outside;
}
}
