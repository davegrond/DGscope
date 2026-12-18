#include "icdiagram.h"
#include "theme.h"
#include <QPainter>

namespace icdiagram {
using component::Drawing;
namespace {
const QColor signal("#87adbf"), yellow("#ffd35c"), cyan("#58d5ff"), green("#69e4ad"), orange("#ff9c73");

class Diagram {
public:
    QPainter &p;
    const component::Profile &info;
    const QStringList &pins;
    int pitch, selected;
    Hits &hits;
    void target(int pin, QRectF rect)
    {
        QPainterPath path;
        path.addRect(rect);
        hits.append({path,pin});
    }
    int half() const { return pins.size()/2; }
    int side(int pin) const { return pin<=half() ? -1 : 1; }
    int y(int pin) const { return pitch*(pin<=half() ? pin-1 : pins.size()-pin)+pitch/2; }
    void text(int x,int y,const QString &label,QColor ink=signal,int size=11,int width=60)
    {
        auto font=theme::sansFont();
        font.setBold(true);
        font.setPixelSize(size);
        while (font.pixelSize()>8 && QFontMetricsF(font).horizontalAdvance(label)>width)
            font.setPixelSize(font.pixelSize()-1);
        p.setFont(font);
        p.setPen(ink);
        p.drawText(QRectF(x-width/2.,y-10,width,20),Qt::AlignCenter,
                   p.fontMetrics().elidedText(label,Qt::ElideRight,width));
    }
    void trace(int pin,int x,int endY,int bend,QColor color)
    {
        p.setPen(QPen(pin==selected && info.amplifiers.isEmpty() ? yellow : color,pin==selected ? 2.7 : 1.7,
                      Qt::SolidLine,Qt::RoundCap,Qt::RoundJoin));
        const QPolygonF line{QPointF(96*side(pin),y(pin)),QPointF(bend,y(pin)),
                                QPointF(bend,endY),QPointF(x,endY)};
        p.drawPolyline(line);
        QPainterPath path;
        path.addPolygon(line);
        QPainterPathStroker stroke;
        stroke.setWidth(9);
        hits.append({stroke.createStroke(path),pin});
    }
    void box(int x,int y,int w,int h,QString name,QColor color=signal)
    {
        p.setPen(QPen(color,1.3));
        p.setBrush(QColor("#142d3b"));
        p.drawRoundedRect(QRectF(x-w/2.,y-h/2.,w,h),4,4);
        text(x,y,name,color,12,w-5);
    }
    void amplifier(component::GatePins unit,int index)
    {
        const int d=-side(unit.a);
        const int center=(y(unit.a)+y(unit.b))/2;
        const int x=side(unit.y)==d ? 0 : -51*d;
        const int dy=y(unit.a)<y(unit.b) ? -12 : 12;
        const bool active=unit.contains(selected);
        trace(unit.a,x-23*d,center+dy,-85*d,active ? yellow : signal);
        trace(unit.b,x-23*d,center-dy,-85*d,active ? cyan : signal);
        trace(unit.y,x+25*d,center,x+40*d,active ? green : signal);
        p.save();
        p.translate(x,center);
        p.scale(d,1);
        p.setPen(QPen(active ? cyan : signal,1.6));
        p.setBrush(QColor(active ? "#19495e" : "#1d2b35"));
        p.drawPolygon(QPolygonF{{-23,-27},{25,0},{-23,27}});
        QPainterPath body;
        body.addPolygon(QPolygonF{{x-23.*d,center-27.},{x+25.*d,double(center)},{x-23.*d,center+27.}});
        hits.append({body,unit.y});
        target(unit.a,QRectF(x-15*d-10,center+dy-10,20,20));
        target(unit.b,QRectF(x-15*d-10,center-dy-10,20,20));
        p.restore();
        text(x-15*d,center+dy,"+",Qt::white,15);
        text(x-15*d,center-dy,"−",Qt::white,15);
        text(x,center,QString::number(index),active ? green : signal);
    }
    void optical(int a,int k,int collector,int emitter)
    {
        const int cy=(y(a)+y(k))/2;
        const int outputY=(y(collector)+y(emitter))/2;
        trace(a,-48,cy-12,-48,yellow);
        trace(k,-48,cy+12,-48,cyan);
        trace(collector,48,outputY-16,48,green);
        trace(emitter,48,outputY+16,48,green);
        p.save();
        p.translate(0,cy);
        p.setPen(QPen(cyan,2));
        p.setBrush(QColor("#17425a"));
        p.drawPolygon(QPolygonF{{-59,-12},{-37,-12},{-48,12}});
        p.drawLine(-60,12,-36,12);
        p.setPen(QPen(yellow,1.6));
        for (int h:{-10,1}) {
            const int end=h+7+(outputY-cy)/2;
            p.drawLine(-28,h,10,end);
            p.drawLine(8,end-7,10,end);
            p.drawLine(2,end+1,10,end);
        }
        p.translate(0,outputY-cy);
        p.setPen(QPen(green,2));
        p.drawLine(27,-14,27,14);
        p.drawLine(27,-5,48,-16);
        p.drawLine(27,5,48,16);
        p.drawLine(38,16,48,16);
        p.drawLine(42,8,48,16);
        p.restore();
        if (pins.size()==6) trace(6,27,outputY,15,signal);
    }
    void timer(int d)
    {
        // Map each physical terminal to a functional stage. The comparators
        // drive the latch; Q drives OUT and the discharge switch.
        const bool dual=pins.size()==14;
        const int cy=pitch*half()/2;
        const int trig=dual ? (d<0 ? 6 : 8) : 2;
        const int thr=dual ? (d<0 ? 2 : 12) : 6;
        const int reset=dual ? (d<0 ? 4 : 10) : 4;
        const int out=dual ? (d<0 ? 5 : 9) : 3;
        const int dis=dual ? (d<0 ? 1 : 13) : 7;
        const int cv=dual ? (d<0 ? 3 : 11) : 5;
        const int center=dual ? (pitch*3+(d>0 ? pitch : 0)) : cy+pitch/2;
        const int latch=dual ? d*15 : 0;
        const int span=dual ? 5*pitch+32 : 2*pitch+32;
        box(latch,center,26,span,"");
        p.save();
        p.translate(latch,center);
        p.rotate(-90);
        text(0,0,"SR",Qt::white,13);
        p.restore();
        auto stage=[&](int pin,QString role,QColor ink) {
            const int dir=side(pin);
            const int x=dir*(dual ? 60 : 54);
            const int h=y(pin);
            trace(pin,x,h,x,ink);
            p.setPen(QPen(ink,1.5));
            if (pin!=cv) p.drawLine(x,h,latch+13*dir,h);
            box(x,h,dual ? 50 : 56,27,role,selected==pin ? yellow : ink);
        };
        stage(trig,"S · <",cyan);
        stage(thr,"R · >",cyan);
        stage(reset,"/RESET",orange);
        stage(out,"OUT",green);
        stage(dis,"DIS",green);
        stage(cv,"REF",orange);
        p.setPen(QPen(orange,1.5));
        const int sign=y(cv)>y(thr) ? 1 : -1;
        p.drawLine(dual ? d*60 : 54,y(thr)+sign*14,dual ? d*60 : 54,y(cv)-sign*14);
    }
    // Each pin terminates at the functional region it belongs to. Dashed
    // lines denote isolation or signal transfer, never a copper connection.
    void isolation()
    {
        p.setPen(QPen(QColor("#adbeda"),1.4,Qt::DashLine));
        for (int x:{-4,4}) p.drawLine(x,11,x,pitch*half()-10);
        if (pins.first()=="A1" && pins.value(1)=="C1") {
            for (int channel=0;channel<2;++channel) {
                const int a=channel ? 4 : 1, k=channel ? 3 : 2, out=7-channel;
                const int cy=(y(a)+y(k))/2, d=channel ? -1 : 1;
                trace(a,-50,cy-11*d,-50,yellow);
                trace(k,-50,cy+11*d,-50,cyan);
                p.setPen(QPen(cyan,2));
                p.setBrush(QColor("#17425a"));
                p.drawPolygon(QPolygonF{QPointF(-61,cy-11*d),QPointF(-39,cy-11*d),QPointF(-50,cy+11*d)});
                p.drawLine(-62,cy+11*d,-38,cy+11*d);
                text(-20,cy,"⇉",yellow,17);
                trace(out,46,cy,71,green);
                box(38,cy,50,32,"RX",green);
            }
            return;
        }
        for (int i=1;i<=half();++i) {
            const int j=pins.size()+1-i;
            const auto left=pins[i-1].toUpper(), right=pins[j-1].toUpper();
            const bool paired=component::isolatedPair(left,right);
            const int cy=y(i);
            for (int n:{i,j}) {
                if (pins[n-1]=="NC") continue;
                const int d=side(n);
                const QColor ink=(n==selected || (paired && (i==selected || j==selected))) ? yellow : signal;
                trace(n,d*66,cy,d*75,ink);
                box(44*d,cy,46,24,pins[n-1],ink);
                if (paired) {
                    p.setPen(QPen(ink,1.5,Qt::DotLine));
                    p.drawLine(d*20,cy,d*7,cy);
                }
            }
        }
    }
    void currentSensor()
    {
        const int cy=half()*pitch/2;
        int first=0,last=0;
        for (int n=1;n<=pins.size();++n) {
            const auto label=pins[n-1].toUpper();
            if (label=="IP+" || label=="IP-") {
                if (!first) first=y(n);
                last=y(n);
                trace(n,-52,y(n),-52,label=="IP+" ? orange : cyan);
            } else if (label!="NC") {
                const bool output=label=="VIOUT" || label=="VOUT";
                trace(n,62*side(n),y(n),76*side(n),output ? green : signal);
                box(44*side(n),y(n),44,23,label,output ? green : signal);
            }
        }
        p.setPen(QPen(orange,4));
        p.drawLine(-52,first,-52,last);
        p.setPen(QPen(cyan,1.5,Qt::DashLine));
        p.drawLine(-39,cy,-21,cy);
        p.save();
        p.translate(0,cy);
        p.rotate(-90);
        box(0,0,100,34,"I → V",green);
        p.restore();
    }
    void serialMemory()
    {
        const int cy=pitch*2;
        box(-30,cy,64,126,info.function.section(' ',-1),cyan);
        box(44,cy+pitch,52,124,"I²C",green);
        p.setPen(QPen(green,1.5));
        p.drawLine(2,cy+30,18,cy+30);
        for (int n:{1,2,3,7,6,5}) {
            if (pins[n-1]=="NC") continue;
            const bool bus=n==5 || n==6;
            trace(n,bus ? 70 : n==7 ? 2 : -62,bus ? y(n) : n==7 ? cy-40 : cy+49*(n-2),
                  side(n)*79,bus ? green : signal);
        }
    }
    void bus485()
    {
        const int cy=2*pitch;
        const int rx=cy-pitch, tx=cy+pitch;
        // The two junction dots mark the shared half-duplex bus.
        trace(7,60,y(7),80,cyan);
        trace(6,36,y(6),80,green);
        for (int n : {6,7}) {
            const int x=n==6 ? 36 : 60;
            const int dy=n==6 ? -17 : 17;
            const QColor ink=n==selected ? yellow : n==6 ? green : cyan;
            p.setPen(QPen(ink,1.8));
            const QPolygonF line{{10.,double(rx+dy)},{double(x),double(rx+dy)},
                                     {double(x),double(tx+dy)},{-19.,double(tx+dy)}};
            p.drawPolyline(line);
            QPainterPath bus;
            bus.addPolygon(line);
            QPainterPathStroker pen;
            pen.setWidth(9);
            hits.append({pen.createStroke(bus),n});
            p.setBrush(ink);
            p.drawEllipse(QPointF(x,y(n)),3,3);
        }
        for (int n : {1,4}) {
            const bool receive=n==1;
            const int c=receive ? rx : tx;
            const int enable=receive ? 2 : 3;
            const QColor ink=selected==n || selected==enable ? yellow : signal;
            trace(n,-54,c,-76,ink);
            if (receive) trace(enable,-26,c+25,-64,ink);
            else trace(enable,-26,c-21,-26,ink);
            p.setPen(QPen(ink,1.8));
            p.setBrush(QColor("#142d3b"));
            const QPolygonF shape=receive ?
                QPolygonF{{-54.,double(c)},{10.,c-38.},{10.,c+38.}} :
                QPolygonF{{-54.,c-38.},{10.,double(c)},{-54.,c+38.}};
            p.drawPolygon(shape);
            QPainterPath body;
            body.addPolygon(shape);
            hits.append({body,n});
            if (receive) p.drawEllipse(QPointF(-26,c+21),4,4);
            target(enable,QRectF(-36,c+(receive ? 16 : -31),20,17));
            text(receive ? -13 : -34,c,receive ? "RX" : "TX",ink,13);
            text(21,c-29,"A",green,11);
            text(21,c+29,"B",cyan,11);
        }
        text(-20,cy,"RS-485",Qt::white,13,85);
    }
    void picGpio()
    {
        box(0,2*pitch,56,3*pitch+10,"GPIO",green);
        text(0,pitch,"PIC12",Qt::white,12);
        for (int n=2;n<=7;++n) {
            const int d=side(n), h=y(n);
            const auto ink=n==selected ? yellow : n==4 ? orange : cyan;
            trace(n,d*28,h,d*77,ink);
            text(d*59,h-14,pins[n-1],ink,12);
            target(n,QRectF(d*59-20,h-24,40,33));
            p.setPen(QPen(ink,1.7));
            for (int arm : {-5,5}) {
                p.drawLine(37*d,h,44*d,h+arm);
                // GP3 is input only in GPIO mode.
                if (n!=4) p.drawLine(81*d,h,74*d,h+arm);
            }
        }
    }
    void reference()
    {
        box(0,2*pitch,102,2*pitch+22,"VREF",green);
        for (int n=1;n<=8;++n) {
            const auto label=pins[n-1].toUpper();
            if (label=="NC" || label=="DNC" || label=="TP" || label=="IC") continue;
            const int d=side(n);
            const QColor ink=n==selected ? yellow : n==2 ? orange : n==6 ? green : cyan;
            const int h=qBound(pitch,y(n),3*pitch);
            trace(n,d*51,h,d*72,ink);
            text(d*26,h,label,ink,11,48);
            target(n,QRectF(d*26-23,h-10,46,20));
        }
    }
    void regulator()
    {
        const int cy=pitch*half()/2;
        box(0,cy,132,2*cy-14,"");
        p.save();
        p.translate(0,cy);
        p.rotate(-90);
        box(0,0,100,26,"IN → REG → OUT",green);
        p.restore();
        for (int n=1;n<=pins.size();++n) {
            const auto role=component::terminalRole(pins[n-1],info.family);
            if (role=="NC") continue;
            const int d=side(n);
            const QColor ink=role=="OUT" ? green : role=="IN" ? orange : role=="GND" ? cyan : signal;
            trace(n,d*66,y(n),d*75,ink);
            text(41*d,y(n),role.isEmpty() ? pins[n-1] : role,n==selected ? yellow : ink,10,46);
        }
    }
    void shiftRegister()
    {
        const int cy=4*pitch;
        box(-42,cy-pitch/2,64,7*pitch-12,"",green);
        for (int n=1;n<=7;++n) {
            trace(n,-74,y(n),-80,green);
            text(-54,y(n),"Q"+QString::number(n),green);
        }
        p.save();
        p.translate(-25,cy-pitch/2);
        p.rotate(-90);
        text(0,0,"8×  LATCH    ·    3-STATE",green,12,230);
        p.restore();
        // Pin 15 is the first parallel output. OE and RCLK control this stage.
        for (int n:{15,13,12}) trace(n,-10,y(n),75,n==15 ? green : signal);
        text(33,y(15)-13,"Q0",green);
        // The shift stage takes serial data and drives the cascade output.
        for (int n:{14,11,10,9}) trace(n,39,y(n),76,cyan);
        box(39,y(14),56,34,"SER",cyan);
        box(39,y(10),56,2*pitch+42,"SHIFT",cyan);
        p.setPen(QPen(cyan,1.5));
        p.drawLine(11,y(10),-10,y(10));
        text(0,y(10)-12,"8",cyan);
        p.setPen(QPen(cyan,1.5,Qt::DashLine));
        p.drawLine(39,y(14)+17,39,y(11)-21);
    }
    void ports()
    {
        const auto kind=info.drawing;
        const bool iso=info.family=="Isolator";
        const bool flip=kind==Drawing::FlipFlop;
        const int cy=pitch*half()/2;
        if (iso) {
            p.setPen(QPen(QColor("#a3bbce"),1.4,Qt::DashLine));
            for (int x:{-3,3}) p.drawLine(x,11,x,cy*2-10);
        } else if (flip) {
            for (int d:{-1,1}) {
                const int center=cy+d*pitch/2;
                box(d*40,center,62,6*pitch-12,"");
                text(d*40,center,d<0 ? "D FF 1" : "D FF 2",green);
            }
        } else {
            p.setPen(QPen(QColor("#547284"),1));
            p.setBrush(QColor("#102432"));
            p.drawRoundedRect(QRectF(-73,5,146,2*cy-10),6,6);
            p.save();
            p.translate(0,cy);
            p.rotate(-90);
            text(0,0,info.function,Qt::white,13,2*cy-15);
            p.restore();
        }
        for (int n=1;n<=pins.size();++n) {
            const int d=side(n);
            QString role=component::terminalRole(pins[n-1],info.family);
            if (role=="NC") continue;
            const bool focus=n==selected;
            QColor color=focus ? yellow : signal;
            if (flip && n!=7 && n!=14) {
                const int unit=d<0 ? 1 : 2;
                role=pins[n-1];
                if (role.startsWith(QString::number(unit))) role.remove(0,1);
                if (role=="CP" || role=="C") role="▷ CLK";
                trace(n,d*71,y(n),d*80,color);
                text(d*40,y(n),role,color,12,56);
                continue;
            }
            if (role.isEmpty()) role=pins[n-1];
            if (!focus) {
                if (role.contains("GND") || role.startsWith("VSS") || role=="V-") color=cyan;
                else if (role.startsWith("VCC") || role.startsWith("VDD") || role=="V+") color=orange;
                else if (role.startsWith("OUT") || role.startsWith("Q")) color=green;
            }
            trace(n,d*70,y(n),d*80,color);
            box(d*43,y(n),54,qMin(24,pitch-5),role,color);
        }
    }
    void blocks()
    {
        // Scale each section by its row count. The numbers are individual
        // physical pin targets, in package order within each signal group.
        const int height=half()*pitch;
        int lines=0;
        for (const auto &unit:info.units) lines+=1+(unit.size()+5)/6;
        const double step=qMin(30.,(height-8.)/lines);
        double start=(height-lines*step)/2;
        for (int i=0;i<info.units.size();++i) {
            const auto &unit=info.units[i];
            const auto &label=info.stages[i];
            const int rows=(unit.size()+5)/6;
            const double h=step*(1+rows);
            const QColor ink=unit.contains(selected) ? yellow :
                label=="SUPPLY" ? orange : label.contains("DATA") || label.contains("OUT") ? green : cyan;
            p.setPen(QPen(ink,unit.contains(selected) ? 1.7 : 0.9));
            p.setBrush(QColor("#102432"));
            p.drawRoundedRect(QRectF(-79,start+2,158,h-4),5,5);
            text(0,qRound(start+step*.55),label,ink,qBound(9,int(step*.57),14),150);
            for (int j=0;j<unit.size();++j) {
                const int columns=qMin(6,int(unit.size())-6*(j/6));
                const int x=(2*(j%6)-columns+1)*12;
                const int cy=qRound(start+step*(1.45+j/6));
                const int n=unit[j];
                const QRectF pad(x-11,cy-step*.4,22,step*.8);
                target(n,pad);
                p.setPen(Qt::NoPen);
                p.setBrush(n==selected ? yellow : QColor("#243e50"));
                p.drawRoundedRect(pad,3,3);
                text(x,cy,QString::number(n),n==selected ? Qt::black : Qt::white,qBound(9,int(step*.54),13),21);
            }
            start+=h;
        }
    }
    void channels()
    {
        const bool sw=info.drawing==Drawing::SwitchBank;
        const bool inverted=info.function.startsWith("INV");
        const int span=half()*pitch/info.units.size();
        for (int i=0;i<info.units.size();++i) {
            const auto &u=info.units[i];
            const int cy=span*i+span/2+6;
            const auto ink=u.contains(selected) ? yellow : signal;
            const auto control=info.stages[i].section(' ',2);
            const bool low=control.startsWith('/');
            p.setBrush(Qt::NoBrush);
            p.setPen(QPen(ink,1.8));
            p.drawLine(-58,cy,-16,cy);
            p.drawLine(inverted?24:16,cy,58,cy);
            if (sw) {
                for (int x:{-16,16}) p.drawEllipse(QPoint(x,cy),3,3);
                p.drawLine(-14,cy-2,16,cy-12);
                p.setPen(QPen(ink,1,Qt::DashLine));
                p.drawLine(0,cy-7,0,cy-21);
            } else {
                p.drawPolygon(QPolygon({{-16,cy-17},{16,cy},{-16,cy+17}}));
                if (inverted) p.drawEllipse(QPoint(20,cy),4,4);
                if (low) p.drawEllipse(QPoint(0,cy-12),3,3);
                p.drawLine(0,cy-(low?15:9),0,cy-21);
            }
            text(-69,cy,QString::number(u[0]),selected==u[0]?yellow:cyan,13);
            text(69,cy,QString::number(u[1]),selected==u[1]?yellow:green,13);
            text(0,cy-28,control+" "+QString::number(u[2]),selected==u[2]?yellow:orange);
            target(u[0],{-87.,cy-11.,71.,22.});
            target(u[1],{-16.,cy-10.,103.,22.});
            target(u[2],{-27.,cy-37.,54.,26.});
        }
    }
    void darlington()
    {
        const int e=half(), com=e+1, bottom=y(e);
        const QColor emitter=selected==e ? yellow : cyan;
        const QColor clamp=selected==com ? yellow : orange;
        const auto pen=[&](QColor c,double width=1.6) {
            p.setPen(QPen(c,width,Qt::SolidLine,Qt::RoundCap,Qt::RoundJoin));
        };
        const auto dot=[&](int x,int h,QColor c) {
            p.setPen(Qt::NoPen);
            p.setBrush(c);
            p.drawEllipse(QPointF(x,h),2.6,2.6);
            pen(c);
        };
        // The two rails terminate on distinct package pins. A wire bridge
        // marks a crossing without a junction, even on a monochrome print.
        pen(emitter);
        p.drawLine(43,y(1)+31,43,bottom);
        p.drawLine(43,bottom,-96,bottom);
        pen(clamp);
        p.drawLine(82,y(1)-31,82,bottom);
        p.drawLine(82,bottom,96,bottom);
        target(e,QRectF(38,y(1)+31,10,bottom-y(1)-31));
        target(e,QRectF(-96,bottom-6,144,12));
        target(com,QRectF(77,y(1)-34,10,bottom-y(1)+39));
        target(com,QRectF(78,bottom-6,18,12));
        text(-34,bottom-14,"E · "+QString::number(e),emitter,12);
        text(64,bottom-14,"COM",clamp,10,31);
        for (int n=1;n<e;++n) {
            const int out=pins.size()+1-n;
            const int cy=y(n);
            const auto ink=selected==n || selected==out ? yellow : signal;
            p.save();
            p.translate(0,cy);
            pen(ink);
            const auto bridge=[&](int x,int h) {
                const QRectF arc(x-5,h-5,10,10);
                pen(QColor("#191f25"),4.4);
                p.drawArc(arc,0,180*16);
                pen(ink);
                p.drawArc(arc,0,180*16);
            };
            const auto resistor=[&](int x,int h) {
                p.setBrush(QColor("#142d3b"));
                p.drawRect(QRectF(x,h-3.5,16,7));
            };
            const auto npn=[&](int x,int h) {
                p.drawLine(x,h-10,x,h+10);
                p.drawLine(x,h-4,x+16,h-13);
                p.drawLine(x+16,h-13,x+16,-31);
                p.drawLine(x,h+4,x+16,h+13);
                // Keep the entire outward arrowhead on the oblique lead.
                p.save();
                p.translate(x+13,h+4+13*9./16);
                p.rotate(29.36);
                p.setPen(Qt::NoPen);
                p.setBrush(ink);
                p.drawPolygon(QPolygonF{{0,0},{-7,-3.6},{-7,3.6}});
                p.restore();
            };
            p.drawPolyline(QPolygonF{{-96,0},{-88,0},{-88,-7},{-26,-7}});
            if (info.baseInput!=component::BaseInput::Direct) resistor(-65,-7);
            if (info.baseInput==component::BaseInput::ZenerResistor) {
                p.setBrush(ink);
                p.drawPolygon(QPolygonF{{-71,-12},{-71,-2},{-81,-7}});
                p.drawPolyline(QPolygonF{{-84,-10},{-81,-13},{-81,-1},{-78,-4}});
            }
            npn(-26,-7);
            npn(7,11);
            p.drawLine(-10,6,-10,22);
            p.drawLine(-10,11,7,11);
            dot(-10,11,ink);
            // Each base-emitter shunt returns to its own transistor emitter.
            p.drawLine(-40,-7,-40,22);
            dot(-40,-7,ink);
            p.drawLine(-40,22,-10,22);
            resistor(-33,22);
            dot(-10,22,ink);
            p.drawLine(-10,22,-10,31);
            p.drawLine(-10,31,23,31);
            resistor(-2,31);
            p.drawLine(23,24,23,31);
            dot(23,31,ink);
            pen(emitter);
            p.drawLine(23,31,43,31);
            dot(43,31,emitter);
            // Common collectors, output and flyback diode (cathode at COM).
            pen(ink);
            p.drawLine(-10,-31,38,-31);
            dot(23,-31,ink);
            if (n==1) p.drawLine(38,-31,48,-31);
            else bridge(43,-31);
            p.drawLine(48,-31,58,-31);
            p.drawLine(58,-31,58,0);
            dot(58,-31,ink);
            p.drawLine(58,0,77,0);
            bridge(82,0);
            p.drawLine(87,0,96,0);
            pen(clamp);
            p.drawLine(58,-31,82,-31);
            p.setBrush(clamp);
            p.drawPolygon(QPolygonF{{64,-37},{64,-25},{74,-31}});
            p.drawLine(74,-37,74,-25);
            dot(82,-31,clamp);
            p.restore();
            target(n,QRectF(-96,cy-16,89,33));
            target(n,QRectF(-45,cy+17,35,11));
            target(out,QRectF(-6,cy-36,38,61));
            target(out,QRectF(32,cy-37,30,12));
            target(out,QRectF(53,cy-31,10,31));
            target(out,QRectF(-15,cy-36,15,12));
            target(out,QRectF(58,cy-7,38,14));
            target(com,QRectF(62,cy-39,20,16));
            target(e,QRectF(20,cy+26,26,10));
        }
    }
    void units()
    {
        const int count=info.units.size();
        const int span=half()*pitch/count;
        for (int i=0;i<count;++i) {
            const auto &unit=info.units[i];
            const bool focus=unit.contains(selected);
            const auto ink=focus ? yellow : signal;
            const int cy=span*i+span/2;
            if (info.drawing==Drawing::Routing) {
                target(unit.first(),QRectF(-67,cy-span/2+8,134,span-16));
                box(0,cy,134,span-16,"",ink);
                text(0,cy-16,info.stages[i],focus ? yellow : cyan,13,122);
                QStringList numbers;
                for (int pin:unit) numbers<<QString::number(pin);
                const int split=unit.size()>5 ? (unit.size()+1)/2 : unit.size();
                text(0,cy+6,numbers.mid(0,split).join("  ·  "),ink,12,120);
                if (split<unit.size()) text(0,cy+25,numbers.mid(split).join("  ·  "),ink,12,120);
                continue;
            }
            const int inputs=unit.size()-1;
            const int step=inputs>4 ? 25 : 28;
            const bool negative=info.function.startsWith("N");
            target(unit.last(),QRectF(-31,cy-step*inputs/2-2,62,step*inputs+4));
            target(unit.last(),QRectF(31,cy-11,49,22));
            box(0,cy,62,step*inputs+4,"",ink);
            text(0,cy-10,info.function.contains("AND") ? "&" : "≥1",ink,18);
            text(0,cy+12,info.function,ink,12);
            for (int a=0;a<inputs;++a) {
                const int pos=cy+(2*a-inputs+1)*step/2;
                p.setPen(QPen(ink,1.6));
                p.drawLine(-55,pos,-31,pos);
                target(unit[a],QRectF(-80,pos-11,49,22));
                text(-68,pos,QString::number(unit[a]),unit[a]==selected ? yellow : cyan,13,24);
            }
            p.setPen(QPen(green,1.8));
            if (negative) p.drawEllipse(QPointF(35,cy),4,4);
            p.drawLine(negative ? 39 : 31,cy,55,cy);
            text(68,cy,QString::number(unit.last()),green,13,24);
        }
    }
    void render()
    {
        switch (info.drawing) {
        case Drawing::Blocks: blocks(); break;
        case Drawing::BufferBank: case Drawing::SwitchBank: channels(); break;
        case Drawing::Darlington: darlington(); break;
        case Drawing::MultiGate:
        case Drawing::Routing: units(); break;
        case Drawing::Bus485: bus485(); break;
        case Drawing::PicGpio: picGpio(); break;
        case Drawing::VoltageReference: reference(); break;
        case Drawing::Register: shiftRegister(); break;
        case Drawing::Current: currentSensor(); break;
        case Drawing::Linear: regulator(); break;
        case Drawing::SerialMemory: serialMemory(); break;
        case Drawing::Isolation: isolation(); break;
        case Drawing::Amplifiers: {
            int index=0;
            for (auto unit:info.amplifiers) amplifier(unit,++index);
            break;
        }
        case Drawing::Optical:
            if (pins.size()==4) optical(1,2,4,3);
            else if (pins.size()==6) optical(1,2,5,4);
            else for (int i=0;i<4;i++) optical(1+2*i,2+2*i,16-2*i,15-2*i);
            break;
        case Drawing::Timer:
            timer(-1);
            if (pins.size()==14) timer(1);
            break;
        default: ports(); break;
        }
    }
};
}

void draw(QPainter &p,const component::Profile &profile,const QStringList &pins,
          const QRectF &body,int top,int pitch,int selected,Hits &hits)
{
    p.save();
    p.translate(body.center().x(),top);
    hits.clear();
    Diagram{p,profile,pins,pitch,selected,hits}.render();
    p.restore();
}
} // namespace icdiagram
