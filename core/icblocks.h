#pragma once
#include "icprofile.h"
#include <QMap>

namespace component {
// Functional groups are derived from the terminals of this package. They
// describe measurement points, never an electrical short between pins.
inline bool retroPart(const QString &name,const QString &group)
{
    static const QRegularExpression classic(
        "^(?:MC68[AB]?\\d\\d|1802|6522|6581|6809E|6821|8254|8255A|Z80PIO|"
        "TMS99[12]8A|AY-3-8910|16550|8252|2114|6116|62[0-9]+|27C?\\d+|28C\\d+|MK41\\d+N)$");
    return group=="Retro" || group.startsWith("CPU") || group=="Memory_EPROM" ||
           classic.match(name).hasMatch();
}

inline void functionalBlocks(Profile &p,const QString &name,const QString &group,QStringList pins)
{
    for (auto &s:pins) s.remove('_').remove('{').remove('}').replace("∅","Φ");
    const auto layout=pins.join(' ');
    const int size=pins.size();
    auto add=[&](const QString &stage,int pin) {
        if (stage.isEmpty()) return;
        int n=p.stages.indexOf(stage);
        if (n<0) {
            n=p.stages.size();
            p.stages<<stage;
            p.units.append(QVector<int>{});
        }
        p.units[n].append(pin);
    };
    auto fixed=[&](QString title,QStringList labels,QVector<QVector<int>> units) {
        p.function=title;
        p.stages=labels;
        p.units=units;
        p.drawing=Drawing::Blocks;
    };
    static const QRegularExpression octal("^74(?:LS|HC|HCT)?24[04]$");
    if ((size==20 && octal.match(name).hasMatch()) ||
        (size==14 && (name=="74125" || name=="74126" || name=="74LS125A" || name=="74LS126A" || name=="4066"))) {
        const bool sw=name=="4066";
        p.drawing=sw ? Drawing::SwitchBank : Drawing::BufferBank;
        p.function=sw ? "SW" : name.endsWith("240") ? "INV 3-STATE" : "BUF 3-STATE";
        // Input, output, enable. Both groups on the octal buffers share an enable.
        if (sw) p.units={{1,2,13},{4,3,5},{8,9,6},{11,10,12}};
        else if (size==14) p.units={{2,3,1},{5,6,4},{9,8,10},{12,11,13}};
        else p.units={{2,18,1},{4,16,1},{6,14,1},{8,12,1},{11,9,19},{13,7,19},{15,5,19},{17,3,19}};
        const QString control=sw ? "EN" : name.contains("126") ? "OE" : "/OE";
        for (int i=0;i<p.units.size();++i) p.stages<<QString::number(i+1)+" · "+control;
        return;
    }
    static const QRegularExpression seq("^74(?:LS|HC|HCT)?(16[0-3]|166|168|169|19[0-7]|390|393|90|93|95)$");
    const auto code=seq.match(name).captured(1);
    if (!code.isEmpty()) {
        if (size==16 && pins[7]=="GND" && pins[15]=="VCC") {
            if (code=="390")
                fixed("2 × BCD",{"CP · MR 1","Q0 … Q3","CP · MR 2","Q0 … Q3"},{{1,4,2},{3,5,6,7},{15,12,14},{13,11,10,9}});
            else if (code=="166")
                fixed("PISO",{"D0 … D7","SER","CLK · CTRL","Q7"},{{2,3,4,5,10,11,12,14},{1},{7,6,9,15},{13}});
            else if (code=="194" || code=="195")
                fixed("SHIFT",{"D0 … D3","SER","CLK · CTRL","Q"},code=="194" ?
                    QVector<QVector<int>>{{3,4,5,6},{2,7},{11,9,10,1},{15,14,13,12}} :
                    QVector<QVector<int>>{{4,5,6,7},{2,3},{10,9,1},{15,14,13,12,11}});
            else if (code.startsWith("19")) {
                const bool dual=code=="192" || code=="193";
                fixed(code=="190" || code=="192" ? "BCD ±" : "BIN ±",
                      {"D0 … D3",dual ? "UP · DOWN" : "CLK · DIR","CTRL","Q0 … Q3","TC"},
                      {{15,1,10,9},dual ? QVector<int>{5,4} : QVector<int>{14,5},
                       dual ? QVector<int>{11,14} : QVector<int>{11,4},{3,2,6,7},{12,13}});
            } else
                fixed(code=="160" || code=="162" || code=="168" ? "BCD" : "BIN",
                      {"D0 … D3","CLK","CTRL","Q0 … Q3","TC"},{{3,4,5,6},{2},{1,7,9,10},{14,13,12,11},{15}});
        } else if (size==14 && pins[6]=="GND" && pins[13]=="VCC") {
            if (code=="393") fixed("2 × BIN",{"CP · MR 1","Q0 … Q3","CP · MR 2","Q0 … Q3"},{{1,2},{3,4,5,6},{13,12},{11,10,9,8}});
            if (code=="95") fixed("SHIFT",{"SER","D0 … D3","CLK · CTRL","Q0 … Q3"},{{1},{2,3,4,5},{8,9,6},{13,12,11,10}});
            if (code=="196" || code=="197") fixed(code=="196" ? "BCD" : "BIN",{"D0 … D3","CLK","CTRL","Q0 … Q3"},{{4,10,3,11},{8,6},{1,13},{5,9,2,12}});
        } else if (size==14 && pins[4]=="VCC" && pins[9]=="GND" && (code=="90" || code=="93"))
            fixed(code=="90" ? "BCD" : "BIN",{"CLK","RESET","Q0 … Q3"},{{14,1},code=="90" ? QVector<int>{2,3,6,7} : QVector<int>{2,3},{12,9,8,11}});
        return;
    }
    if (layout=="C1+ VS+ C1- C2+ C2- VS- T2OUT R2IN R2OUT T2IN T1IN R1OUT R1IN T1OUT GND VCC") {
        fixed("RS-232",{"C1 · C2 · V±","TX1 →","RX1 →","TX2 →","RX2 →"},{{1,3,4,5,2,6},{11,14},{13,12},{10,7},{8,9}});
        return;
    }
    if ((name=="L293D" || name=="L293" || name=="SN754410") && size==16) {
        fixed("4 × HALF H",{"EN 1/2 · 3/4","1A → 1Y","2A → 2Y","3A → 3Y","4A → 4Y","VCC1 · VCC2"},
              {{1,9},{2,3},{7,6},{10,11},{15,14},{16,8}});
        return;
    }
    if ((size==16 || size==18) && pins[size/2]=="COM" && (pins[size/2-1]=="GND" || pins[size/2-1]=="E")) {
        for (int i=0;i<size/2-1;++i) {
            const auto num=QString::number(i+1);
            if (!((pins[i]=="I"+num && pins[size-i-1]=="O"+num) ||
                  (pins[i]==num+"B" && pins[size-i-1]==num+"C"))) return;
        }
        p.drawing=Drawing::Darlington;
        p.function="DARLINGTON";
        if (name=="ULN2801A") p.baseInput=BaseInput::Direct;
        if (name=="ULN2002" || name=="ULN2002A" || name=="ULN2802A")
            p.baseInput=BaseInput::ZenerResistor;
        for (int i=1;i<size/2;++i) {
            p.units.append(QVector<int>{i,size+1-i});
            p.stages<<QString("IN %1 → OUT %1").arg(i);
        }
        return;
    }
    if (name=="6N137" && size==8) {
        fixed("OPTO",{"LED A · K","OUT · EN","VCC · GND"},{{2,3},{6,7},{8,5}});
        return;
    }
    if (p.family=="Isolator") {
        if (layout=="A K E C" || layout=="A K NC E C B") p.drawing=Drawing::Optical;
        else if (size==8 && pins[1]=="A" && pins[2]=="C" && pins[5]=="VO" && pins[4]=="GND")
            fixed("OPTO",{"LED A · K","RX","VCC · GND"},{{2,3},{6},{8,5}});
        return;
    }
    const bool memory=p.family=="Memory";
    const bool spi=memory && (pins.contains("SCK") || pins.contains("SCLK") || pins.contains("CLK")) &&
                   (pins.contains("/CS") || pins.contains("/CE"));
    const bool micro=p.family=="MCU" && (name.startsWith("AT",Qt::CaseInsensitive) || name.startsWith("PIC16") || name.startsWith("PIC18"));
    const bool dc=group=="Regulator_Switching" || group=="Regulator_Controller" || name=="MC34063";
    const bool adc=group=="Analog_ADC" || name.startsWith("MCP3") || name=="ADC0808";
    const bool dac=group=="Analog_DAC" || name=="AD7528" || name=="AD7805";
    const bool io=name=="PCF8574" || name=="MCP23017";
    if (!(p.retro || memory || micro || dc || adc || dac || io)) return;
    static const QRegularExpression address("^(?:A|MA|RA|ADDR)\\d+");
    static const QRegularExpression data("^(?:D|DB|AD|CD|RD|DQ|IO|I/O|DO|DI)\\d+");
    static const QRegularExpression port("(?:^|[ (\\/])((?:GP|P|R)[A-K]?)\\d+");
    static const QRegularExpression power("^(?:[ADP]?GND|[AD]?V(?:CC|DD|SS|EE|BB)|[+-]\\d+V|V[+-]$)");
    for (int i=0;i<size;++i) {
        const auto &s=pins[i];
        if (s=="NC" || s=="N.C." || s=="DNC" || s=="N/C") continue;
        const auto portName=port.match(s).captured(1);
        QString stage;
        if (s.contains("REF")) stage="REF";
        else if (power.match(s).hasMatch()) stage="SUPPLY";
        else if (dc) {
            if (s.contains("FB") || s.contains("FEED") || s.startsWith("COMP")) stage="FB · COMP";
            else if (s.startsWith("SW") || s=="LX" || s=="PH" || s=="PHASE" || s.contains("GATE") || s.startsWith("DRV")) stage="SW · DRIVE";
            else if (s.contains("SENSE") || s=="CS" || s=="ILIM") stage="SENSE";
            else if (s.contains("VIN") || s=="IN") stage="VIN";
            else if (s.contains("OUT")) stage="OUT";
            else if (s.contains("SYNC") || s=="RT" || s=="CT" || s=="OSC") stage="OSC";
            else stage="CTRL";
        } else if (spi) {
            if (s=="SCK" || s=="SCLK" || s=="CLK") stage="CLK";
            else if (s.startsWith("SO") || s.startsWith("SI") || s.contains("IO") || s=="MOSI" || s=="MISO" || s=="DO" || s=="DI") stage="SPI DATA";
            else stage="CTRL";
        } else if ((micro || io) && !portName.isEmpty()) stage=portName;
        else if (s.endsWith("MHZ") || s.startsWith("CCK") || s.contains("CLK") || s.startsWith("XTAL") || s.startsWith("EXTAL") || s=="SCK" ||
                 s=="CLOCK" || s.startsWith("Φ") || s.startsWith("PHI") || s.startsWith("OSC") ||
                 (name.startsWith("MC68") && (s=="E" || s=="Q"))) stage="CLK";
        else if (s=="/RES" || s.contains("RESET") || s.contains("MCLR") || s=="/RST" || s=="/CLEAR") stage="RESET";
        else if (s.contains("IRQ") || s.contains("NMI") || s.startsWith("/INT") || s.startsWith("/IPL")) stage="IRQ";
        else if (s=="SDA" || s=="SCL") stage="I²C";
        else if (s.startsWith("SDI") || s.startsWith("SDO") || s.startsWith("DIN") || s.startsWith("DOUT") ||
                 data.match(s).hasMatch()) stage="DATA";
        else if (adc && (s.startsWith("IN") || s.startsWith("VIN") || s.startsWith("AIN") || s.startsWith("CH"))) stage="ADC IN";
        else if (dac && (s.contains("OUT") || s=="VA" || s=="VB")) stage="DAC OUT";
        else if (address.match(s).hasMatch()) stage="ADDR";
        else if (!portName.isEmpty()) stage=portName;
        else if (s.contains("AUDIO") || s.startsWith("POT") || s.contains("EXT IN")) stage="AUDIO";
        else if (s.contains("VIDEO") || s.contains("LUM") || s.contains("COLOR") || s=="HS" || s=="VS") stage="VIDEO";
        else if (s.startsWith("TX") || s.startsWith("RX")) stage="UART";
        else stage="CTRL";
        add(stage,i+1);
    }
    const auto &groups=p.stages;
    bool matched=p.retro || io;
    if (spi) matched=groups.contains("SPI DATA");
    else if (memory) matched=groups.contains("ADDR") && groups.contains("DATA");
    else if (micro) matched=groups.contains("PA") || groups.contains("PB") || groups.contains("RA") || groups.contains("RC");
    else if (dc) matched=groups.contains("FB · COMP") && groups.contains("SW · DRIVE");
    else if (adc || dac) matched=groups.contains(adc ? "ADC IN" : "DAC OUT") &&
                                    (groups.contains("DATA") || groups.contains("I²C"));
    if (!matched || groups.size()<2) {
        p.units.clear();
        p.stages.clear();
        return;
    }
    p.drawing=Drawing::Blocks;
    if (spi) p.function="SPI";
    if (micro) p.function="GPIO";
    if (dc) p.function="DC/DC";
    if (adc || dac) p.function=adc ? "ADC" : "DAC";
    if (io) p.function="I²C GPIO";
    if (memory && !spi) p.retro=true;
    if (name=="YM2149") { p.function="PSG"; return; }
    if (p.family=="Retro") {
        static const QMap<QString,QString> roles={
            {"5C102E","ULA"},{"ZX8401","DRAM CTRL"},{"LM1889N","VIDEO"},{"M3732","DRAM"},
            {"uPD23128","ROM"},{"HN613128P","ROM"},{"Tandy-128K-ROM","ROM"},{"2364","ROM"},
            {"24S10","PROM"},{"28S42","PROM"},{"82S153","PLA"},{"HAL16L8","HAL"},
            {"80286","CPU"},{"80287","FPU"},{"8042","KBD"},{"MC146818","RTC"},
            {"82284","CLK"},{"82288","BUS CTRL"},{"SN76496","PSG"},{"FDC9216","DATA SEP"},
            {"Tandy-Video-Array","VIDEO"},{"8041087","LPT"},{"PE21213","DELAY"},
            {"251715","PLA"},{"252535","PLA"},{"251913-01","ROM"},{"8722","MMU"},
            {"8721","PLA"},{"8564","VIC-IIe"},{"8566","VIC-IIe"},{"8563","VDC"},
            {"AY-3-8912","PSG"},{"8364PL","PAULA"},{"8520PL","CIA"},{"C025913","DMA"},
            {"C025914","SHIFTER"},{"MC68901","MFP"},{"C025912","MMU"},{"C025915","GLUE"},
            {"TMM23256P","ROM"},{"MC4044","PLL"},{"MC1488","RS-232"},{"MC1489","RS-232"},
            {"7C001","ULA"},{"20RA043","GATE ARRAY"},
            {"FAT-BUSTER","BUSTER"},{"RAMSEY","RAMSEY"},{"4145F023A","GAYLE"},{"MC68901FN","MFP"},
            {"8372B","AGNUS"},{"4145R0F020","GAYLE"},{"2C210E","ULA"},
            {"906114-01","PLA"},{"901226-01","BASIC ROM"},{"901227-03","KERNAL ROM"},
            {"8372A","AGNUS"},{"8375","AGNUS"},{"8374","ALICE"},{"4203","LISA"},{"8373","DENISE"},
            {"901225-01","CHAR ROM"},{"7701","CLK"},{"8701","CLK"},{"8360","TED"},
            {"7501","CPU"},{"8501","CPU"},{"R65C02","CPU"},{"TIA","TIA"},{"C061618","MMU"},
            {"V9938","VDP"},{"V9958","VDP"},{"TMS9929A","VDP"},{"FREDDIE","DRAM CTRL"},
            {"Z80SIO/0","SIO"},{"Z80CTC","CTC"},{"Z80DMA","DMA"},
            {"8370","AGNUS"},{"8371","AGNUS"},{"8362","DENISE"},{"8364","PAULA"},{"5719","GARY"},
            {"8520","CIA"},{"5C112E","ULA"},{"6C001E","ULA"},{"6532","RIOT"},
            {"ANTIC","ANTIC"},{"POKEY","POKEY"},{"GTIA","GTIA"},{"6502C SALLY","CPU"}
        };
        if (name.startsWith("YM")) { p.function="FM"; return; }
        if (name.startsWith("WD") || name=="uPD765A") { p.function="FDC"; return; }
        if (name.startsWith("27") || name.startsWith("318")) { p.function="ROM"; return; }
        if (roles.contains(name)) { p.function=roles.value(name); return; }
        if (name.startsWith("4")) { p.function="DRAM"; return; }
        p.function=groups.contains("AUDIO") ? "SID" : groups.contains("VIDEO") ? "VIDEO" :
                   name=="6526" ? "CIA" : name.startsWith("W65C22") ? "VIA" :
                   groups.contains("ADDR") && pins.contains("A12") ? "CPU" : "I/O";
    }
}
} // namespace component
