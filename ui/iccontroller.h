#pragma once
#include "icdiagram.h"
#include "theme.h"
#include <QJsonArray>
#include <QPainter>
#include <QRegularExpression>

namespace controller {
inline const QStringList functions={"GPIO","ADC","PWM","UART","I²C","SPI","USB","Touch","VCC","GND","Reset"};

// A pin can participate in more than one bus. Match the names on this particular board.
inline int roles(QString label)
{
    static const QVector<QRegularExpression> patterns={
        QRegularExpression(R"(GPIO|\bIO\d+|\bP[A-Z0-9]\d+|\bD\d+|^\d+\b)"),
        QRegularExpression(R"(ADC|\bA\d+\b)"),QRegularExpression("PWM"),
        QRegularExpression(R"(UART|U\d*(RX|TX)|\b[RT]X)"),
        QRegularExpression("I2C|SCL|SDA"),QRegularExpression("SPI|MOSI|MISO|CIPO|COPI|SCK|SCLK"),
        QRegularExpression("USB[+_-]|USB_D"),QRegularExpression("TOUCH"),
        QRegularExpression(R"(^(\+?(3V3|5V)|VCC|VDD|VDDA|VSYS|VBAT|VUSB|VBUS|VIN|IOVDD|AVCC)(/|$))"),
        QRegularExpression("GND|VSS"),QRegularExpression("RST|RESET|BOOT|CHIP_PU|^EN$|^RUN$")
    };
    int bits=0;
    label=label.toUpper();
    for (int i=0;i<patterns.size();++i)
        if (patterns[i].match(label).hasMatch()) bits|=1<<i;
    return bits;
}

inline QColor colour(int bits,int filter)
{
    static const char *inks[]={"#7de0b0","#ffd678","#b79bff","#de9efa","#7ecaff","#ffab60",
                               "#72e3f0","#ff9bbd","#ff7775","#adbed0","#fff5cb"};
    if (filter>=0) return bits&(1<<filter) ? QColor(inks[filter]) : QColor("#637588");
    for (int i:{9,8,10,6,3,4,5,7,2,1,0}) if (bits&(1<<i)) return QColor(inks[i]);
    return QColor("#d1dce8");
}

struct Layout {
    QString kind;
    QVector<QPointF> points;
    QVector<int> masks;
    qreal w=0,h=0,step=25;
    bool chip=false;
    void load(const QJsonArray &row)
    {
        *this=Layout{};
        const auto coords=row.at(7).toArray();
        if (coords.isEmpty() || coords.size()!=row.at(4).toArray().size()) return;
        kind=row.at(1).toString().section('-',0,0);
        chip=kind.endsWith("FP") || kind.endsWith("FN");
        if (chip || kind=="Nucleo" || kind=="Mega") step=21;
        if (kind=="GPIO" || kind=="Header") step=30;
        for (auto v:coords) {
            const auto xy=v.toArray();
            QPointF pt(xy.at(0).toDouble()*step,xy.at(1).toDouble()*step);
            points<<pt;
            w=qMax(w,pt.x());
            h=qMax(h,pt.y());
        }
        for (auto pin:row.at(4).toArray()) masks<<roles(pin.toString());
    }
    bool valid() const { return !points.isEmpty(); }
    QSize size() const { return QSize(qCeil(w)+332,qCeil(h)+282); }
    QPointF pad(int index,int width,int height,bool bottom) const
    {
        QPointF p=points.value(index);
        if (bottom) p.setX(w-p.x());
        return p+QPointF((width-w)/2,(height-h)/2);
    }

    void draw(QPainter &p,int width,int height,const QString &id,const QStringList &pins,
              int selected,bool bottom,int filter,icdiagram::Hits &hits) const
    {
        hits.clear();
        p.save();
        const bool module=kind=="Module", header=kind=="GPIO" || kind=="Header";
        const bool radio=kind=="ESP" || kind=="WiFi";
        const bool lower=radio || kind=="Nano" || kind=="Blue";
        const bool usb=!module && !chip && !header && kind!="Camera" && kind!="Nucleo";
        const qreal x=(width-w)/2, y=(height-h)/2;
        const QColor gold("#ffcf51");
        QFont font=theme::sansFont();
        font.setPixelSize(13);
        font.setBold(true);
        p.setFont(font);
        p.setPen(QColor("#adccdd"));
        p.drawText(QRect(6,5,width-12,24),Qt::AlignCenter,
                   id+"    ·    "+(bottom ? QObject::tr("ONDERAANZICHT") : QObject::tr("BOVENAANZICHT")));
        p.translate(width/2.,height/2.);
        if (bottom) p.scale(-1,1);
        const qreal extra=chip ? -3 : header ? 17 : 14;
        QRectF body(-w/2-extra,-h/2-extra,w+extra*2,h+extra*2);
        if (usb || module) body.adjust(0,-29,0,29);
        if (header) body.adjust(-5,-4,5,4);
        auto box=[&](QRectF r,QColor base,qreal radius=4.) {
            QLinearGradient g(r.topLeft(),r.bottomRight());
            g.setColorAt(0,base.lighter(145)); g.setColorAt(.47,base); g.setColorAt(1,base.darker(142));
            p.setBrush(g); p.setPen(QPen(QColor(0,0,0,180),1.6)); p.drawRoundedRect(r,radius,radius);
            p.setPen(QPen(QColor(255,255,255,44),1));
            p.setBrush(Qt::NoBrush);p.drawRoundedRect(r.adjusted(1.5,1.5,-1.5,-1.5),radius,radius);
        };
        QColor pcb(chip || header ? "#242931" : kind=="Pico" || kind=="Teensy" ? "#146144" :
                   kind=="Uno" || kind=="Mega" || kind=="Nano" ? "#08697a" :
                   kind=="Blue" || kind=="WiFi" ? "#204a86" : "#182731");
        p.setPen(Qt::NoPen);p.setBrush(QColor(0,0,0,95));
        p.drawRoundedRect(body.translated(4,6),8,8);
        box(body,pcb,7);
        if (!chip && !header) {
            p.setPen(QPen(QColor(189,224,210,32),1.4));
            for (const auto &pt:points) {
                const QPointF a=pt-QPointF(w/2,h/2);
                p.drawPolyline(QPolygonF{a,QPointF(a.x()*.72,a.y()),a*.43});
            }
            if (usb) {
                const qreal port=qMin(62.,body.width()*.4);
                const qreal cx=kind=="Uno" || kind=="Mega" ? body.width()*.2 : 0.;
                QRectF socket(cx-port/2,lower ? body.bottom()-27 : body.top()-6,port,33);
                box(socket,QColor("#a1adb4"));
                box(QRectF(socket.left()+4,lower ? socket.bottom()-8 : socket.top()+2,port-8,6),QColor("#1a2331"),2);
            }
            if (!bottom && w>70 && h>95) {
                const qreal d=qMin(w*.49,h*.29);
                for (int j:{-1,1}) for(int i=0;i<6;++i) {
                    const qreal yy=(i-2.5)*h*.105;
                    if (qAbs(yy)<d*.55) continue;
                    QRectF part(j*w*.28-8,yy,16,7);
                    p.fillRect(part,QColor("#bbc3bd"));
                    p.fillRect(part.adjusted(3,0,-3,0),QColor(i%2?"#96774d":"#222833"));
                }
                if (radio || module) {
                    QRectF shield(-w*.33,-h*.33,w*.66,h*.49);
                    box(shield,QColor("#98a5ac"));
                    p.setPen(QColor("#29343d"));
                    p.drawText(shield,Qt::AlignCenter,id.section('-',0,0).left(9));
                    if (radio) {
                        for (int side:{-1,1}) {
                            box(QRectF(side*w*.29-12,h*.41-10,24,20),QColor("#acb9be"));
                            p.setBrush(QColor("#273344"));p.drawEllipse(QPointF(side*w*.29,h*.41),7,7);
                        }
                    }
                } else {
                    p.save();p.rotate(45);
                    box(QRectF(-d/2,-d/2,d,d),QColor("#20262b"));
                    p.setBrush(Qt::lightGray);p.drawEllipse(QPointF(-d*.33,-d*.33),2,2);
                    p.restore();
                    if (kind=="Pico") {
                        box(QRectF(-w*.26-10,-h*.34,20,23),QColor("#d4d7cc"));
                        p.setPen(Qt::white);
                        p.drawText(QRectF(-w*.19,-h*.34,w*.65,23),Qt::AlignCenter,"BOOTSEL");
                    }
                }
            }
        }
        p.restore();
        if (chip && w>110) {
            p.setPen(QColor("#b7c8d3"));p.setFont(font);
            p.drawText(QRectF(x+18,y+h*.24,w-36,h*.2),Qt::AlignCenter,
                       QFontMetrics(font).elidedText(id,Qt::ElideMiddle,int(w)-36));
        }
        // Number and label positions follow the same reflection as the hit targets.
        for (int i=0;i<points.size();++i) {
            const auto pt=pad(i,width,height,bottom);
            const bool active=i+1==selected;
            const auto ink=active ? gold : colour(masks[i],filter);
            QRectF dot(pt.x()-9.5,pt.y()-9.5,19,19);
            p.setPen(QPen(active ? Qt::white : ink,active ? 2 : 1));
            p.setBrush(active ? gold : QColor("#10202a"));
            p.drawRoundedRect(dot,chip || module ? 2 : 6,chip || module ? 2 : 6);
            font.setPixelSize(i>=99 ? 9 : 11); p.setFont(font);
            p.setPen(active ? QColor("#15212b") : ink);
            p.drawText(dot,Qt::AlignCenter,QString::number(i+1));
            QPainterPath area; area.addRect(dot.adjusted(-1,-1,1,1));
            const qreal dx=pt.x()-x,dy=pt.y()-y;
            const bool horizontal=(dx<2 || dx>w-2) && kind!="Header";
            const bool vertical=!horizontal && (dy<2 || dy>h-2);
            if (horizontal || vertical) {
                const bool negative=horizontal ? dx<w/2 : dy<h/2;
                const int room=horizontal ? 146 : 93;
                const QRectF label(negative ? -room-13 : 13,-10,room,20);
                QTransform t;t.translate(pt.x(),pt.y());
                if (vertical) t.rotate(90);
                p.save();p.setTransform(t,true);font.setPixelSize(13);p.setFont(font);
                p.setPen(ink);
                auto name=pins[i];
                if (p.fontMetrics().horizontalAdvance(name)>room) {
                    const auto aliases=name.split('/');
                    for (const auto &alias:aliases)
                        if (alias.startsWith("GPIO")) { name=alias; break; }
                    if (filter>=0 && (masks[i]&(1<<filter))) {
                        for (const auto &alias:aliases)
                            if (roles(alias)&(1<<filter)) { name=alias; break; }
                    }
                }
                p.drawText(label,Qt::AlignVCenter|(negative ? Qt::AlignRight : Qt::AlignLeft),
                           p.fontMetrics().elidedText(name,Qt::ElideRight,room));
                p.restore();
                area.addRect(t.mapRect(label));
            }
            hits.append({area,i+1});
        }
        font.setPixelSize(15); p.setFont(font); p.setPen(gold);
        p.drawText(QRect(6,height-30,width-12,24),Qt::AlignCenter,
                   p.fontMetrics().elidedText(QString::number(selected)+"   ·   "+pins.value(selected-1),Qt::ElideRight,width-16));
    }
};
}
