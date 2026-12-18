#pragma once
#include "icdiagram.h"
#include "theme.h"
#include <QJsonArray>
#include <QPainter>
#include <QRegularExpression>

namespace controller {
inline const QStringList functions={"GPIO","ADC","PWM","UART","I²C","SPI","USB","Touch","VCC","GND","Reset","DAC","CAN","TIM","I²S"};

// A pin can participate in more than one bus. Match the names on this particular board.
inline int roles(QString label)
{
    static const QVector<QRegularExpression> patterns={
        QRegularExpression(R"(GPIO|\bIO\d+|\bP[A-Z0-9]\d+|\bD\d+|^\d+\b)"),
        QRegularExpression(R"(ADC|\bA\d+\b)"),QRegularExpression("PWM|OC[012][AB]"),
        QRegularExpression(R"(USART|UART|U\d*(RX|TX)|\b[RT]X)"),
        QRegularExpression("I2C|SCL|SDA"),QRegularExpression("SPI|MOSI|MISO|CIPO|COPI|SCK|SCLK"),
        QRegularExpression("USB[+_-]|USB_D"),QRegularExpression("TOUCH"),
        QRegularExpression(R"(^(\+?(3V3|5V)|VCC|VDD|VDDA|VSYS|VBAT|VUSB|VBUS|VIN|IOVDD|AVCC)(/|$))"),
        QRegularExpression("GND|VSS"),QRegularExpression("RST|RESET|BOOT|CHIP_PU|^EN$|^RUN$"),
        QRegularExpression("DAC"),QRegularExpression("CAN"),QRegularExpression("TIM[0-9]+_CH"),QRegularExpression("I2S[0-9]+_")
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
                               "#72e3f0","#ff9bbd","#ff7775","#adbed0","#fff5cb","#f9bb70","#9afadc","#a8ccff","#bb9eff"};
    if (filter>=0) return bits&(1<<filter) ? QColor(inks[filter]) : QColor("#637588");
    for (int i:{9,8,10,6,3,4,5,12,14,7,2,1,11,13,0}) if (bits&(1<<i)) return QColor(inks[i]);
    return QColor("#d1dce8");
}

inline QString reference(const QString &id,const QString &label,const QString &desc)
{
    const auto pin=label.section('/',0,0);
    QString supply,boot;
    const auto logic=QObject::tr("GPIO tot 3,3 V. Geen 5 V aansluiten.");
    const auto usb=QObject::tr("USB 5 V · logica 3,3 V. ");
    if (id.startsWith("STM32") || id.startsWith("Blue Pill") || id.startsWith("Black Pill")) {
        supply=desc.startsWith("VDD ") ? desc.section(" · ",0,0) : QObject::tr("Controleer VDD van de chip en de voeding van het bord afzonderlijk.");
        supply+="\n"+QObject::tr("Gebruik maximaal VDD op GPIO. Alleen FT-ingangen kunnen onder de voorwaarden in de datasheet 5 V verdragen.");
        if (id.startsWith("Blue Pill") || id.startsWith("STM32F103C8") || id.startsWith("STM32F103CB")) {
            if (QStringList{"PA9","PA10","PB6","PB7"}.contains(pin))
                supply+="\n"+QObject::tr("Deze pin is FT bij digitale invoer. Controleer de pull-up en voedingsvoorwaarden.");
            if (pin=="PA0") supply+="\n"+QObject::tr("PA0 is niet 5 V-tolerant.");
            boot=QObject::tr("BOOT0 laag voor flash. Voor de systeemlader BOOT0 hoog en BOOT1 (PB2) laag. Trek NRST kort laag.");
        } else boot=QObject::tr("Trek NRST kort laag voor reset. Controleer de BOOT-configuratie en optiebits van dit type.");
    } else if (id.startsWith("ATmega") || id.startsWith("ATtiny")) {
        supply=QObject::tr("GPIO tot VCC. Controleer de minimale voeding voor de gekozen klokfrequentie.");
        if (id.startsWith("ATmega328P-")) supply.prepend("VCC 1,8–5,5 V\n");
        boot=QObject::tr("Controleer de fuses. Bij ingeschakelde externe reset start een lage puls op RESET de chip opnieuw.");
    } else if (id.startsWith("ATSAMD21")) {
        supply="VDD 1,62–3,63 V\n"+QObject::tr("GPIO tot VDDIO. Geen 5 V aansluiten.");
        boot=QObject::tr("Trek RESETN kort laag. De bootloader hangt af van de firmware.");
    } else if (id.startsWith("PIC18")) {
        boot=QObject::tr("Controleer MCLRE. Bij ingeschakelde externe reset trekt een lage puls op MCLR de chip in reset.");
    } else if (id.startsWith("Raspberry Pi Pico")) {
        supply="VSYS 1,8–5,5 V · 3V3\n"+(id.contains("Pico 2") ?
            QObject::tr("Gebruik 3,3 V. Controleer de FT-specificatie per RP2350-pin. ADC-ingangen tot 3,3 V.") : logic);
        boot=QObject::tr("RUN kort naar GND voor reset. Houd BOOTSEL ingedrukt terwijl je USB aansluit voor de UF2-lader.");
    } else if (id.startsWith("Raspberry Pi ")) {
        supply="GPIO · BCM · 3V3\n"+logic;
        boot=QObject::tr("Sluit het besturingssysteem af voordat je de voeding onderbreekt. Controleer de opstartvolgorde van dit model.");
    } else if (id.startsWith("Teensy 4.")) {
        supply=usb+logic;
        boot=QObject::tr("Druk kort op Program voor de bootloader. Dit is geen resetknop.");
    } else if ((id.contains("ESP32") && !id.startsWith("ESP32-P4")) || id.startsWith("M5Stack") || id.startsWith("LILYGO")) {
        const bool grove=id.startsWith("M5Stack");
        supply=(grove ? QObject::tr("Grove · zwart GND, rood 5 V, geel en wit data. ") :
                QObject::tr("Logica 3,3 V. Controleer de voedingspin van de module. "))+logic;
        if (id.startsWith("ESP32-DevKitC") || id.startsWith("ESP32-WROOM-32"))
            supply+=QObject::tr(" GPIO-grens 3,6 V bij 3,3 V voeding.");
        if (id.startsWith("LILYGO")) {
            supply=usb+logic;
            boot=QObject::tr("Houd BOOT (GPIO0) ingedrukt tijdens het aansluiten van USB. Laat BOOT los voor de downloadmodus. Reset zonder BOOT voor normaal starten.");
        } else if (id.startsWith("M5Stack AtomS3"))
            boot=QObject::tr("Houd reset ingedrukt tot de groene led brandt. Laat los voor de downloadmodus.");
        else if (grove) boot=QObject::tr("Gebruik de resetknop op de behuizing. De Grove-poort heeft geen resetpin.");
        else if (id.contains("ESP32-C3") || id.contains("ESP32C3"))
            boot=QObject::tr("Download met GPIO9 laag en GPIO8 hoog tijdens reset. Laat GPIO9 los voor normaal starten.");
        else if (id.contains("ESP32-S3") || id.contains("ESP32S3") || id.startsWith("LILYGO") || id=="Arduino Nano ESP32")
            boot=QObject::tr("Download met GPIO0 laag tijdens reset. Laat GPIO46 vrij of laag. Laat GPIO0 los en reset voor normaal starten.");
        else if (id=="ESP32" || id.startsWith("ESP32-DevKitC") || id.startsWith("ESP32-WROOM-32") || id.startsWith("ESP32-WROVER") || id.startsWith("ESP32 DOIT") || id.startsWith("ESP32-CAM"))
            boot=QObject::tr("Houd GPIO0 laag en trek EN kort laag voor download. Laat GPIO0 los en reset voor normaal starten. Controleer GPIO2 en GPIO12.");
    } else if (id.startsWith("Arduino ")) {
        const bool low=id=="Arduino Due" || id.startsWith("Arduino Nano 33") || id.contains("RP2040");
        supply=low ? usb+logic : QObject::tr("USB 5 V · digitale GPIO tot 5 V bij 5 V voeding.");
        boot=QObject::tr("Gebruik RESET om opnieuw te starten. Controleer het type bootloader bij deze bordversie.");
    } else if (id.contains("ESP8266") || id.startsWith("ESP-12") || id.startsWith("ESP-01") || id=="WEMOS D1 mini") {
        supply="3V3 · "+logic+QObject::tr(" Controleer de aparte limiet van A0.");
        boot=QObject::tr("GPIO15 laag, GPIO2 hoog. Houd GPIO0 laag tijdens reset voor download en hoog voor flash.");
    }
    if (supply.isEmpty()) supply=QObject::tr("Spanningsgrens onbekend. Controleer VDD, VIO en de limiet van deze pin in de datasheet. Ga niet uit van 5 V-tolerantie.");
    if (boot.isEmpty()) boot=QObject::tr("Controleer resetpolariteit, opstartpinnen en configuratie in de datasheet.");
    auto section=[](const QString &heading,QString value) {
        return "<p><b>"+heading+"</b><br>"+value.toHtmlEscaped().replace("\n","<br>")+"</p>";
    };
    return section(QObject::tr("Pinfuncties"),QString(label).replace("/"," / "))+
        section(QObject::tr("Voeding en GPIO"),supply)+section(QObject::tr("Opstarten en reset"),boot);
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
        if (kind=="Grove") step=58;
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
        const bool grove=kind=="Grove";
        const bool radio=kind=="ESP" || kind=="WiFi";
        const bool lower=kind=="LCD" || (radio && !id.startsWith("Adafruit")) || kind=="Nano" || kind=="Blue";
        const bool usb=!grove && !module && !chip && !header && kind!="Camera" && kind!="Nucleo";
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
        const QColor steel("#aeb8bf"), carbon("#202327"),silk("#ecf1e7");
        auto print=[&](QRectF r,QString text,int px,QColor ink) {
            auto f=font;f.setPixelSize(px);p.setFont(f);p.setPen(ink);
            p.drawText(r,Qt::AlignCenter,QFontMetrics(f).elidedText(text,Qt::ElideRight,int(r.width())));
        };
        auto contact=[&](QPointF c,qreal radius,QColor rim) {
            QRadialGradient g(c,radius,c-QPointF(radius*.38,radius*.48));
            g.setColorAt(0,Qt::white);g.setColorAt(.65,rim);g.setColorAt(1,rim.darker(165));
            p.setBrush(g);p.setPen(QPen(QColor("#161d22"),.8));p.drawEllipse(c,radius,radius);
            p.setBrush(QColor("#060a10"));p.drawEllipse(c,radius*.55,radius*.55);
        };
        auto passive=[&](qreal cx,qreal cy,int i) {
            p.fillRect(QRectF(cx-6,cy-2,13,6),QColor(0,0,0,85));
            p.fillRect(QRectF(cx-6,cy-3,12,6),steel);
            p.fillRect(QRectF(cx-4,cy-3,8,6),i%3 ? QColor("#b88a5b"):carbon);
        };
        auto die=[&](QPointF center,qreal side,int angle,QString name) {
            p.save();p.translate(center);p.rotate(angle);
            const int count=qBound(4,int(side/5),16);
            for (int j=0;j<4;++j) {
                for (int i=0;i<count;++i)
                    p.fillRect(QRectF((i-(count-1)*.5)*side*.85/count-1,-side/2-5,2.4,6),steel);
                p.rotate(90);
            }
            box(QRectF(-side/2,-side/2,side,side),carbon,2);
            p.setBrush(QColor("#cfd4d9"));p.drawEllipse(QPointF(-side*.36,-side*.36),1.9,1.9);
            print(QRectF(-side*.48,-9,side*.96,18),name,side<46 ? 7 : 10,QColor("#b8c0bc"));
            p.restore();
        };
        if (grove) {
            box(body.adjusted(-4,-7,4,7),QColor("#d6d3cb"));
            const QColor wires[]={carbon,QColor("#eb4643"),gold,silk};
            for (int i=0;i<4;++i) {
                const qreal u=(i-1.5)*step;
                p.setPen(QPen(wires[i],13,Qt::SolidLine,Qt::RoundCap));
                p.drawLine(QPointF(u,14),QPointF(u,91));
                box(QRectF(u-12,-15,24,30),carbon);
            }
        } else if (chip) {
            if (w>90) {
                p.setPen(QPen(QColor("#505660"),1.5));p.setBrush(QColor("#171a20"));
                p.drawEllipse(QPointF(-w*.5+22,-h*.5+22),6,6);
                if (bottom && points.size()%4==1) box(QRectF(-w*.23,-h*.23,w*.46,h*.46),steel,2);
            }
        } else if (!header) {
            p.save();p.setClipRect(body.adjusted(3,3,-3,-3));
            for (const auto &pt:points) {
                const QPointF a=pt-QPointF(w/2,h/2);
                const QPointF b(a.x()*.7,a.y()),c(a.x()*.43,a.y()-qBound(-w*.135,a.y(),w*.135));
                p.setPen(QPen(QColor(132,209,176,50),1.6));
                p.drawPolyline(QPolygonF{a,b,c,QPointF(c.x()*.56,c.y())});
                p.setBrush(pcb.darker(170));p.setPen(QPen(QColor(220,229,199,92),.9));
                p.drawEllipse(c,1.8,1.8);
            }
            p.restore();
            if (usb) {
                const bool dual=id.startsWith("ESP32-S3-DevKitC");
                for (int j=0;j<1+int(dual);++j) {
                    const qreal port=qMin(62.,body.width()*.34);
                    const qreal cx=dual ? (j-.5)*w*.45 : kind=="Uno" || kind=="Mega" ? body.width()*.2 : 0.;
                    const qreal cy=lower ? body.bottom()-12 : body.top()+12;
                    box(QRectF(cx-port/2,cy-18,port,36),steel);
                    box(QRectF(cx-port/2+3,cy+(lower ? 10:-17),port-6,7),carbon,2);
                    for (int k:{-1,1}) p.fillRect(QRectF(cx+k*port*.24-4,cy-4,8,6),QColor("#555d64"));
                    for (int i=-3;i<=3;++i) p.fillRect(QRectF(cx+i*4-1,cy+(lower ? -23:18),2,5),gold);
                }
            }
            if (w>70 && h>95) {
                if (!module && kind!="Mega" && kind!="Nucleo") {
                    for (int j:{-1,1}) for(int k:{-1,1})
                        contact(QPointF(j*(w/2-17),k*(h/2-4)),7,steel);
                }
                if (!bottom) {
                    for (int j:{-1,1}) for(int i=0;i<8;++i)
                        passive(j*w*.34,(i-3.5)*h*.081,i);
                    if (kind=="LCD") {
                        box(QRectF(-w*.4,-h*.48,w*.8,h*.87),carbon,7);
                        box(QRectF(-w*.37,-h*.45,w*.74,h*.79),QColor("#13232d"),6);
                        print(QRectF(-w*.38,-24,w*.76,48),"LILYGO",17,steel);
                        for (int j:{-1,1}) box(QRectF(j*w*.25-14,h*.43,28,16),carbon);
                    } else if (radio || module) {
                        const qreal sw=w*.68,sh=h*(module ? .59:.39);
                        const qreal sy=-h*.45;
                        box(QRectF(-sw/2-4,sy-19,sw+8,sh+24),QColor("#13221f"),2);
                        if (!id.contains("32UE") && !id.contains("WROVER-IE") && !id.endsWith('U')) {
                            p.setPen(QPen(QColor("#b3a464"),2));
                            for(int i=0;i<10;++i) {
                                qreal a=(i-5)*sw*.085;
                                p.drawLine(QPointF(a,sy-16),QPointF(a,sy-5));
                                p.drawLine(QPointF(a,sy-(i%2?16:5)),QPointF(a+sw*.085,sy-(i%2?16:5)));
                            }
                        }
                        QRectF shield(-sw/2,sy,sw,sh);
                        box(shield,steel);
                        QLinearGradient sheen(shield.topLeft(),shield.bottomRight());
                        sheen.setColorAt(0,QColor(255,255,255,24));sheen.setColorAt(.43,QColor(255,255,255,118));
                        sheen.setColorAt(.47,QColor(255,255,255,52));sheen.setColorAt(1,QColor(0,0,0,35));
                        p.fillRect(shield.adjusted(3,3,-3,-3),sheen);
                        for(int i=5;i<sh-4;i+=3) p.fillRect(QRectF(-sw/2+4,sy+i,sw-8,1),QColor(25,30,35,13));
                        for(int i:{-1,1}) for(int j=0;j<12;++j)
                            p.fillRect(QRectF(i*sw/2-3,sy+sh*(j+.5)/12,6,3),steel);
                        print(QRectF(-sw/2,sy+sh*.27,sw,18),id.contains("8266")?"ESP8266":id.section('-',0,1),12,carbon);
                        if(sh>74) print(QRectF(-sw/2,sy+sh*.55,sw,20),"2.4 GHz",10,carbon);
                        if (radio && h>210) {
                            die(QPointF(0,h*.23),qMin(44.,w*.28),45,"USB");
                            for(int j:{-1,1}) {
                                const qreal cx=j*w*.3,cy=h*.413;
                                box(QRectF(cx-13,cy-11,26,22),steel,2);
                                p.setBrush(carbon);p.drawEllipse(QPointF(cx,cy),7,7);
                                print(QRectF(cx-22,cy-28,44,16),j<0?"EN":"BOOT",10,silk);
                                for(int i=0;i<4;++i) passive(j*w*.26,h*.12+i*11,i);
                            }
                        }
                    } else {
                        const bool pico=kind=="Pico";
                        const qreal d=qMin(w*.45,h*.27);
                        die(QPointF(),d,45,pico ? (id.contains("Pico 2")?"RP2350":"RP2040") : id.section(' ',0,0));
                        if (pico) {
                            box(QRectF(-w*.27-10,-h*.34,22,22),steel);
                            box(QRectF(-w*.27-7,-h*.34+3,16,16),silk);
                            print(QRectF(-w*.18,-h*.34,w*.59,22),"BOOTSEL",11,silk);
                            print(QRectF(-w*.4,h*.3,w*.8,22),"PICO",15,silk);
                        }
                        if(h>240) die(QPointF(0,h*.23),30,0,"");
                    }
                }
            }
        }
        p.restore();
        if (chip && !bottom && w>110) {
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
            if (chip || module) p.drawRoundedRect(dot,2,2);
            else {
                if (!active && !grove) {
                    p.setPen(QPen(QColor("#cba962"),2.1));
                    p.setBrush(QColor("#081118"));
                }
                p.drawEllipse(dot);
            }
            font.setPixelSize(i>=99 ? 9 : 11); p.setFont(font);
            p.setPen(active ? QColor("#15212b") : ink);
            p.drawText(dot,Qt::AlignCenter,QString::number(i+1));
            QPainterPath area; area.addRect(dot.adjusted(-1,-1,1,1));
            const qreal dx=pt.x()-x,dy=pt.y()-y;
            const bool horizontal=(dx<2 || dx>w-2) && kind!="Header" && !grove;
            const bool vertical=!horizontal && (dy<2 || dy>h-2);
            if (grove) {
                QRectF label(pt.x()-28,pt.y()-53,56,24);
                print(label,pins[i].section('/',0,0),13,ink);
                area.addRect(label);
            } else if (horizontal || vertical) {
                const bool negative=horizontal ? dx<w/2 : dy<h/2;
                const int room=horizontal ? 146 : 93;
                const QRectF label(negative ? -room-13 : 13,-10,room,20);
                QTransform t;t.translate(pt.x(),pt.y());
                if (vertical) t.rotate(90);
                p.save();p.setTransform(t,true);font.setPixelSize(13);p.setFont(font);
                p.setPen(ink);
                auto name=pins[i];
                if (p.fontMetrics().horizontalAdvance(name)>room || (filter>=0 && (masks[i]&(1<<filter)))) {
                    const auto aliases=name.split('/');
                    if (!aliases.first().isEmpty()) name=aliases.first();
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
