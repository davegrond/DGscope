#include "icprofile.h"
#include "icblocks.h"

namespace component {
namespace {
// ChipDB is a source rather than a functional category.
QString familyOf(const QString &name, const QString &group)
{
    if (group=="74xx" || group=="74xGxx" || group=="4xxx") return "Logic";
    if (group!="ChipDB") return group.section('_',0,0);
    static const QHash<QString,QString> families=[] {
        QHash<QString,QString> map;
        auto put=[&](QString group, QString names) {
            for (const auto &n:names.split(' ')) map.insert(n,group);
        };
        put("CPU","1802 6809E");
        put("Memory","24LC256 27C128 28C64 62256 6264 628128 628512");
        put("Timer","555 556 8254 DS1307");
        put("Amplifier","741 LF347 LF353 LF411 LF412 LF444 LM301A LM348 LM380 NE5532 TL081 TL082 TL084");
        put("Comparator","LM311 LM319 LM339 LM393");
        put("Driver","A6278 A6279 ICM7228B SN754410 SN75468 TC649 TPIC6B595 ULN2003 ULN2803");
        put("Analog","AD7528 AD7805 ADC0808 MCP3002 MCP3201 MCP3202 MCP3204");
        put("Isolator","4N35M 6N137 PS2501");
        put("Interface","6522 6821 8255A MCP23017 PCF8574 Z80PIO");
        put("Audio","6581 AY-3-8910");
        put("Sensor","DS1620 HSN-1000");
        put("Regulator","MAX1771 MC34063");
        put("Video","TMS9918A TMS9928A");
        return map;
    }();
    if (families.contains(name)) return families.value(name);
    if (name.startsWith("AT") || name.startsWith("PIC")) return "MCU";
    if (name.startsWith('4') || name.startsWith("74") || name=="54374") return "Logic";
    return {};
}

QString functionOf(QString family, const QString &group, const QString &desc)
{
    if (family=="Logic") {
        static const QVector<QPair<QString,QString>> terms{
            {"shift","SHIFT REG"},{"counter","COUNTER"},{"flip","FLIP-FLOP"},
            {"decoder","DECODER"},{"encoder","ENCODER"},{"demultiplex","DEMUX"},
            {"multiplex","MUX"},{"register","REGISTER"},{"latch","LATCH"},
            {"transceiver","BUS I/O"},{"buffer","BUFFER"},{"comparator","CMP"},
            {"switch","SWITCH"},{"adder","ADDER"},{"nand","NAND"},{"nor","NOR"},
            {"and gate","AND"},{"or gate","OR"}
        };
        for (const auto &term:terms)
            if (desc.contains(term.first,Qt::CaseInsensitive)) return term.second;
    }
    const auto suffix=group.section('_',1,1);
    if (family=="Memory" && !suffix.isEmpty()) return suffix;
    if (family=="Interface" && !suffix.isEmpty()) return suffix;
    if (family=="Analog" && !suffix.isEmpty()) return suffix;
    if (family=="Driver" && !suffix.isEmpty()) return suffix+" DRV";
    if (family=="Regulator" && suffix=="Linear") return "LIN REG";
    if (family=="Regulator" && suffix=="Switching") return "SW REG";
    if (family=="Reference") return "VREF";
    if (family=="Sensor" && suffix=="Current") return "I SENSE";
    if (family=="Sensor" && suffix=="Temperature") return "TEMP";
    return family.toUpper();
}
}

bool isolatedPair(QString a,QString b)
{
    return (a.size()>=2 && a.mid(1)==b.mid(1) && a.startsWith("A") && b.startsWith("B") && a[1].isDigit())
        || (a.startsWith("VI") && b=="VO"+a.mid(2)) || (a.startsWith("VO") && b=="VI"+a.mid(2))
        || (a.startsWith("IN") && b=="OUT"+a.mid(2)) || (b.startsWith("IN") && a=="OUT"+b.mid(2));
}

Profile profile(const QJsonArray &row)
{
    Profile p;
    const auto name=row.at(0).toString(), group=row.at(5).toString();
    if (name.isEmpty()) return p;
    p.retro=retroPart(name,group);
    p.family=familyOf(name,group);
    p.function=functionOf(p.family,group,row.at(2).toString());
    QStringList pins;
    for (const auto &v:row.at(4).toArray()) pins<<v.toString().toUpper();
    // Multi-input devices use numbered net labels so that gates spanning
    // both sides of the package do not require crossing long wires.
    static const QRegularExpression multi("^(?:40(?:02|23|25|68|72|73|75|82)|74(?:LS)?(?:10|11|20|21|27|30|133))$");
    static const QRegularExpression decoder("^(?:74(?:LS|HC|HCT)?(?:138|151|157|238|164|165)|4051|74HC4051|4017)$");
    static const QRegularExpression octal("^74(?:LS|HC|HCT)?(?:245|541|373|374|573|574)$");
    const QString layout=pins.join(' ');
    if (layout=="RO /RE DE DI GND A B VCC" || layout=="R /RE DE D GND A B VCC") {
        p.drawing=Drawing::Bus485;
        p.function="RS-485";
    } else if (name.startsWith("PIC12") && layout=="VDD GP5 GP4 GP3 GP2 GP1 GP0 VSS") {
        p.drawing=Drawing::PicGpio;
        p.function="PIC12 GPIO";
    } else if (group=="Reference_Voltage" && pins.size()==8 && pins[1]=="VIN" && pins[3]=="GND" &&
               (pins[5]=="VOUT" || pins[5]=="OUT")) {
        p.drawing=Drawing::VoltageReference;
        p.function="VREF";
    } else if (octal.match(name).hasMatch() && pins.size()==20 && pins[9]=="GND" && pins[19]=="VCC") {
        p.drawing=Drawing::Routing;
        const bool bus=name.endsWith("245"), buffer=name.endsWith("541");
        const bool interleaved=name.endsWith("373") || name.endsWith("374");
        p.function=bus ? "8 × A ↔ B" : buffer ? "8 × A → Y" : name.endsWith("3") ? "8 × LATCH" : "8 × D-FF";
        if (interleaved) p.units={{3,4,7,8,13,14,17,18},{1,11},{2,5,6,9,12,15,16,19}};
        else p.units={{2,3,4,5,6,7,8,9},{1,bus || buffer ? 19 : 11},{18,17,16,15,14,13,12,11}};
        if (!interleaved && !bus && !buffer) p.units.last()={19,18,17,16,15,14,13,12};
        p.stages={bus || buffer ? "A0 … A7" : "D0 … D7",
                  bus ? "DIR · /OE" : buffer ? "/OE1 · /OE2" : name.endsWith("3") ? "/OE · LE" : "/OE · CLK",
                  bus ? "B0 … B7" : buffer ? "Y0 … Y7" : "Q0 … Q7"};
    } else if (name=="LM339" || name=="LM319") {
        p.drawing=Drawing::Routing;
        p.function="CMP";
        if (name=="LM339") p.units={{5,4,2},{7,6,1},{9,8,14},{11,10,13}};
        else p.units={{4,5,12},{9,10,7}};
        for (int i=0;i<p.units.size();++i) p.stages<<QString("CMP %1   +   −   Y").arg(i+1);
    } else if (multi.match(name).hasMatch()) {
        const auto description=row.at(2).toString().toUpper();
        p.function=description.contains("NAND") ? "NAND" : description.contains("NOR") ? "NOR" :
                   description.contains("AND") ? "AND" : "OR";
        p.drawing=Drawing::MultiGate;
        const int count=pins.contains("3A") ? 3 : pins.contains("2A") ? 2 : 1;
        for (int n=1;n<=count;++n) {
            const QString prefix=count==1 ? QString() : QString::number(n);
            QVector<int> unit;
            int output=0;
            for (int k=0;k<pins.size();++k) {
                const auto label=pins[k];
                if (!label.startsWith(prefix) || label=="NC" || label=="GND" || label=="VCC") continue;
                if (label==prefix+"Y" || label.startsWith("OUT")) output=k+1;
                else unit.append(k+1);
            }
            if (!output || unit.size()<3) {
                p.drawing=Drawing::Ports;
                p.units.clear();
                break;
            }
            unit.append(output);
            p.units.append(unit);
        }
    } else if (decoder.match(name).hasMatch() && (pins.size()==16 || pins.size()==14)) {
        p.drawing=Drawing::Routing;
        if (name.endsWith("138") || name.endsWith("238")) {
            p.function="3 → 8";
            p.units={{1,2,3},{4,5,6},{15,14,13,12,11,10,9,7}};
            p.stages={"ADDR","EN",name.endsWith("138") ? "/Y" : "Y"};
        } else if (name.endsWith("151")) {
            p.function="8 → 1";
            p.units={{4,3,2,1,15,14,13,12},{11,10,9,7},{5,6}};
            p.stages={"DATA","SEL · EN","OUT"};
        } else if (name.endsWith("157")) {
            p.function="4× MUX";
            p.units={{2,3,4},{5,6,7},{11,10,9},{14,13,12},{1,15}};
            p.stages={"MUX 1","MUX 2","MUX 3","MUX 4","SEL · EN"};
        } else if (name.endsWith("4051")) {
            p.function="8 ↔ 1";
            p.units={{13,14,15,12,1,5,2,4},{11,10,9,6},{3}};
            p.stages={"CH 0…7","SEL · EN","COM"};
        } else if (name=="4017") {
            p.function="÷10";
            p.units={{14,13,15},{3,2,4,7,10,1,5,6,9,11},{12}};
            p.stages={"CLK · EN · R","Q0…9","CARRY"};
        } else if (name.endsWith("164")) {
            p.function="SIPO";
            p.units={{1,2},{8,9},{3,4,5,6,10,11,12,13}};
            p.stages={"SER","CLK · CLR","Q0…7"};
        } else {
            p.function="PISO";
            p.units={{11,12,13,14,3,4,5,6},{1,2,15},{10},{9,7}};
            p.stages={"D0…7","LOAD · CLK","SER","OUT"};
        }
    } else if (p.family=="Isolator" && name!="PS2501" && name!="4N35M") {
        for (int i=0;i<pins.size()/2;++i)
            if (isolatedPair(pins[i],pins[pins.size()-1-i])) p.drawing=Drawing::Isolation;
        if (pins.join(' ')=="A1 C1 C2 A2 GND VO2 VO1 VCC") p.drawing=Drawing::Isolation;
    } else if (group=="Sensor_Current" && pins.contains("IP+") && pins.contains("IP-") &&
               pins.lastIndexOf("IP-")<pins.size()/2 && (pins.contains("VIOUT") || pins.contains("VOUT"))) {
        p.drawing=Drawing::Current;
    } else if (p.family=="Memory" && pins.size()==8 && pins[4]=="SDA" && pins[5]=="SCL") {
        p.drawing=Drawing::SerialMemory;
        p.function=name.startsWith("FM24") ? "I²C FRAM" : "I²C EEPROM";
    } else if (group=="Regulator_Linear" && pins.size()>=6 &&
               (pins.contains("IN") || pins.contains("VIN") || pins.contains("VI")) &&
               (pins.contains("OUT") || pins.contains("VOUT") || pins.contains("VO"))) {
        p.drawing=Drawing::Linear;
    } else if (!circuit(name,pins).gates.isEmpty()) {
        p.drawing=Drawing::Gates;
    } else if (p.family=="Amplifier" || p.family=="Comparator") {
        // Match actual input polarity and output numbering, not just package size.
        auto unit=[&](int i,int plus,int minus,int out) {
            const QString n=QString::number(i);
            const auto a=pins.at(plus-1), b=pins.at(minus-1), y=pins.at(out-1);
            if ((a=="+" || a==n+"IN+" || (i==1 && a=="IN+")) &&
                (b=="-" || b==n+"IN-" || (i==1 && b=="IN-")) &&
                (y=="OUT"+n+".1" || y==n+"OUT" || (i==1 && y=="OUT")))
                p.amplifiers.append({plus,minus,out});
        };
        if (pins.size()==8) {
            unit(1,3,2,1); unit(2,5,6,7);
            if (p.amplifiers.size()!=2) {
                p.amplifiers.clear();
                unit(1,3,2,6);
                if (p.amplifiers.isEmpty()) unit(1,2,3,7);
            }
        } else if (pins.size()==14 || pins.size()==16) {
            const int last=pins.size();
            unit(1,3,2,1); unit(2,5,6,7);
            unit(3,last-4,last-5,last-6); unit(4,last-2,last-1,last);
            if (p.amplifiers.size()!=4) p.amplifiers.clear();
        }
        if (!p.amplifiers.isEmpty()) {
            p.drawing=Drawing::Amplifiers;
            p.function=p.family=="Comparator" ? "CMP" : "OP AMP";
        }
    } else if (p.family=="Timer" &&
               ((pins.size()==8 && pins[0]=="GND" && pins[7]=="VCC" && pins[1].startsWith("TR")) ||
                (pins.size()==14 && pins[6]=="GND" && pins[13]=="VCC" && pins[0].contains("DIS")))) {
        p.drawing=Drawing::Timer;
        p.function=pins.size()==8 ? "555" : "556";
    } else if (name=="74595" || (name.endsWith("595") && pins.size()==16 && pins[7]=="GND" && pins[15]=="VCC"
               && pins[14]=="QA" && pins[0]=="QB" && pins[6]=="QH")) {
        p.drawing=Drawing::Register;
    } else if (name=="4N35M" || name=="PS2501") {
        p.drawing=Drawing::Optical;
    } else if (name=="7474" || name=="4013" || pins.join(' ')=="/R D C /S Q /Q GND /Q Q /S C D /R VCC") {
        p.drawing=Drawing::FlipFlop;
    }
    if (p.drawing==Drawing::Ports) functionalBlocks(p,name,group,pins);
    return p;
}

QString terminalRole(const QString &label, const QString &family)
{
    QString canonical=label.toUpper();
    canonical.remove('_').remove('{').remove('}');
    if (family=="MCU") {
        static const QRegularExpression gpio("(?:^|/)(P[A-Z]|R[A-Z]|P[0-9]\\.)[0-9]");
        const auto port=gpio.match(canonical).captured(1);
        if (!port.isEmpty()) return port.section('.',0,0);
    }
    if (family=="Memory" && (canonical.startsWith("I/O") || canonical.startsWith("DQ"))) return "DATA";
    const QString pin=canonical.section('/',0,0,QString::SectionSkipEmpty);
    if (pin=="NC" || pin=="N.C." || pin=="DNC") return "NC";
    if (pin.contains("GND") || pin=="VSS" || pin=="VEE" || pin=="V-") return pin;
    if (pin.startsWith("VDD") || pin.startsWith("VCC") || pin=="V+" || pin=="AVDD" || pin=="AVCC") return pin;
    if (pin.contains("CLK") || pin=="SCK" || pin.startsWith("XTAL") || pin.startsWith("OSC")) return "CLK";
    if (pin.contains("RESET") || pin=="RST" || pin=="MCLR") return "RESET";
    if (pin.contains("REF")) return "REF";
    if (pin=="SDA" || pin=="SCL") return "I²C";
    if (pin=="MISO" || pin=="MOSI" || pin=="SDI" || pin=="SDO") return "SER";
    if (pin=="RX" || pin=="TX" || pin.startsWith("RXD") || pin.startsWith("TXD")) return "UART";
    if (pin.startsWith("INT") || pin=="IRQ" || pin=="NMI") return "IRQ";
    if (pin.size()>1 && pin[1].isDigit()) {
        if (family=="Memory" || family=="CPU" || family=="Interface") {
            if (pin[0]=='A') return "ADDR";
            if (pin[0]=='D') return "DATA";
        }
    }
    if (family=="MCU" && pin.size()>=3 && (pin[0]=='P' || pin[0]=='R') && pin[2].isDigit())
        return pin.left(2);
    if (family=="Regulator" || family=="Power" || family=="Converter") {
        if (pin=="FB" || pin=="FEEDBACK" || pin=="SENSE") return "SENSE";
        if (pin=="VIN" || pin=="VI" || pin=="IN") return "IN";
        if (pin=="VOUT" || pin=="VO" || pin=="OUT") return "OUT";
        if (pin=="SW" || pin=="LX") return "SW";
    }
    return {};
}
} // namespace component
