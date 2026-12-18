#pragma once
#include <QStringList>
#include <QHash>
#include <QVector>

namespace icboards {
struct Board {
    QString family, model;
    QStringList parts;
    const char *clock, *reset, *signal;
    QHash<QString,QString> positions;
    QString clockPart;
    int clockPin;
    double mhz, alternate;
    QString keywords() const {
        QString key=family+" "+model+" "+QString(family).remove('-').remove(' ');
        if (family=="Commodore Amiga") key+=" Amiga "+model.mid(1);
        if (family=="Apple II") key+=" Apple "+model;
        return key;
    }
};

inline const QVector<Board> &boards()
{
    static const QVector<Board> table={
        {"Commodore 64","C64",{"6510","6510-1","8500","6567","6569","8562","8565","6581","8580","6526","906114-01","901226-01","901227-03","MK4164N","2114","74LS257","74LS139","74LS373","74LS08","901225-01","7701","8701","4464","74LS629","74LS258","74LS74","74LS193","LM556","4066"},
         "6510 · Φ0 (1) ≈ 0,985 MHz PAL / 1,023 MHz NTSC.",
         "Meet bij inschakelen op de 6510. /RES (40) gaat van laag naar hoog.",
         "Controleer Φ2 (39) en daarna /CS (20) op de KERNAL-ROM. Verwacht lage pulsen bij het lezen.",
         {},"6510",1,0.985,1.023},
        {"Commodore Amiga","A500 OCS",{"MC68000P","8370","8371","8362","8364","5719","8520","MK4164N","74LS244"},
         "68000 · CLK (15) ≈ 7,09 MHz PAL / 7,16 MHz NTSC.",
         "Druk Ctrl en beide Amiga-toetsen in. Na reset moeten /RESET (18) en /HALT (17) op de 68000 hoog zijn.",
         "Zoek lage pulsen op /AS (6) van de 68000 bij busverkeer. Controleer ook de 7 MHz-uitgang van Agnus (38).",
         {{"MC68000P","U1"},{"8370","U2"},{"8371","U2"},{"8362","U4"},{"8364","U3"},{"5719","U5"},{"8520","U7,U8"}},"MC68000P",15,7.09,7.16},
        {"MSX","MSX1",{"Z80","TMS9918A","TMS9928A","8255A","AY-3-8910","MK4116N","MK4164N","74LS138","74LS157","TMS9929A"},
         "Z80 · CLK (6) ≈ 3,579545 MHz.",
         "Meet tijdens inschakelen op de Z80. /RESET (26) gaat van laag naar hoog.",
         "Verwacht lage pulsen op /M1 (27) bij het ophalen van instructies en op /IORQ (20) bij I/O.",
         {},"Z80",6,3.579545,0},
        {"ZX Spectrum","48K",{"5C112E","6C001E","Z80","MK4116N","4532","74LS157","74LS32","74LS00"},
         "Z80 · CLK (6) ≈ 3,5 MHz.",
         "Meet tijdens inschakelen op de Z80. /RESET (26) gaat van laag naar hoog.",
         "De ULA kan de klok kort onderbreken. Bij lezen uit geheugen zijn /MREQ (19) en /RD (21) tegelijk laag.",
         {{"5C112E","IC1"},{"6C001E","IC1"},{"Z80","IC2"},{"MK4116N","IC6,IC7,IC8,IC9,IC10,IC11,IC12,IC13"},{"4532","IC15,IC16,IC17,IC18,IC19,IC20,IC21,IC22"}},"Z80",6,3.5,0},
        {"Atari","800XL",{"6502C SALLY","ANTIC","GTIA","POKEY","MK4164N","74LS158","C061618"},
         "SALLY · Φ0 (37) ≈ 1,773 MHz PAL / 1,790 MHz NTSC.",
         "Meet bij inschakelen op SALLY. /RES (40) gaat van laag naar hoog.",
         "Bij DMA trekt ANTIC /HALT (35 op SALLY) kort laag. Controleer ook R/W (36) op schrijfactiviteit.",
         {},"6502C SALLY",37,1.773,1.79},
        {"Atari","2600",{"6507","6532","TIA"},
         "6507 · Φ2 (28) ≈ 1,19 MHz NTSC.",
         "Meet bij inschakelen op de 6532 RIOT. /RES (34) gaat van laag naar hoog.",
         "Controleer Φ2 (39) op de RIOT. De RESET-schakelaar bedient PB0 (24) en geeft geen CPU-reset.",
         {{"6507","A200"},{"6532","A202"},{"TIA","A201"}},"6532",39,1.19,0},
        {"Apple II","II Plus",{"6502","MK4116N","74LS138","74LS153","74LS257","74LS74","74LS283","74LS08","74LS32","74LS04"},
         "6502 · Φ0 (37) ≈ 1,023 MHz NTSC.",
         "Gebruik RESET of Ctrl+RESET volgens het toetsenbord. /RES (40) op de 6502 wordt laag en keert terug naar hoog.",
         "Controleer Φ2 (39). Verwacht hoge pulsen op SYNC (7) bij het ophalen van instructies.",
         {},"6502",37,1.023,0},
        {"Commodore 64","C64 · 250407-04",{"6526","901226-01","901227-03","901225-01","2114","6510","MK4164N","74LS257","74LS258","74LS139","4066","906114-01","6581","6567","LM556","74LS373","74LS08","74LS74","74LS193","74LS629"},
         "6510 · Φ0 (1) ≈ 0,985 MHz PAL / 1,023 MHz NTSC.",
         "Meet bij inschakelen op de 6510. /RES (40) gaat van laag naar hoog.",
         "Controleer Φ2 (39) en daarna /CS (20) op de KERNAL-ROM. Verwacht lage pulsen bij het lezen.",
         {{"6526","U1,U2"},{"901226-01","U3"},{"901227-03","U4"},{"901225-01","U5"},{"2114","U6"},{"6510","U7"},{"MK4164N","U9,U10,U11,U12,U21,U22,U23,U24"},{"74LS257","U13,U25"},{"74LS258","U14"},{"74LS139","U15"},{"4066","U16,U28"},{"906114-01","U17"},{"6581","U18"},{"6567","U19"},{"LM556","U20"},{"74LS373","U26"},{"74LS08","U27"},{"74LS74","U29"},{"74LS193","U30"},{"74LS629","U31"}},"6510",1,0.985,1.023},
        {"Commodore 64","C64 · 250425-01",{"6526","901226-01","901227-03","901225-01","2114","6510","MK4164N","74LS257","74LS258","74LS139","4066","906114-01","6581","6567","LM556","74LS373","74LS08","7701","8701"},
         "6510 · Φ0 (1) ≈ 0,985 MHz PAL / 1,023 MHz NTSC.",
         "Meet bij inschakelen op de 6510. /RES (40) gaat van laag naar hoog.",
         "Controleer Φ2 (39) en daarna /CS (20) op de KERNAL-ROM. Verwacht lage pulsen bij het lezen.",
         {{"6526","U1,U2"},{"901226-01","U3"},{"901227-03","U4"},{"901225-01","U5"},{"2114","U6"},{"6510","U7"},{"MK4164N","U9,U10,U11,U12,U21,U22,U23,U24"},{"74LS257","U13,U25"},{"74LS258","U14"},{"74LS139","U15"},{"4066","U16,U28"},{"906114-01","U17"},{"6581","U18"},{"6567","U19"},{"LM556","U20"},{"74LS373","U26"},{"74LS08","U27"},{"7701","U31"},{"8701","U31"}},"6510",1,0.985,1.023},
        {"Commodore VIC-20","324003",{"6502","6522","6560-001","6561-001","74LS138","2114"},
         "6502 · 37 ≈ 1,108 / 1,023 MHz",
         "6502 (40) · Reset laag bij inschakelen, daarna hoog.",
         "Controleer Φ2 (39). Verwacht hoge pulsen op SYNC (7) bij het ophalen van instructies.",
         {},"6502",37,1.108,1.023},
        {"Commodore 16","C16",{"7501","8501","8360","4416","318006-01","318005-04","74LS257"},
         "7501 · 1 ≈ 0,886 / 1,773 MHz PAL",
         "7501 (40) · Reset laag bij inschakelen, daarna hoog.",
         "Controleer de klokuitgang van TED (12) en de activiteit op /RAS (10) en /CAS (11).",
         {{"7501","U2"},{"8501","U2"},{"8360","U1"},{"4416","U5,U6"},{"318006-01","U3"},{"318005-04","U4"}},"7501",1,0.886,1.773},
        {"Commodore 116","C116",{"7501","8501","8360","4416","318006-01","318005-04","74LS257"},
         "7501 · 1 ≈ 0,886 / 1,773 MHz PAL",
         "7501 (40) · Reset laag bij inschakelen, daarna hoog.",
         "Controleer de klokuitgang van TED (12) en de activiteit op /RAS (10) en /CAS (11).",
         {{"7501","U2"},{"8501","U2"},{"8360","U1"},{"4416","U5,U6"},{"318006-01","U3"},{"318005-04","U4"}},"7501",1,0.886,1.773},
        {"Commodore Plus/4","264",{"7501","8501","8360","6551","MK4164N","74LS257"},
         "8501 · 1 ≈ 0,886 / 1,773 MHz PAL",
         "8501 (40) · Reset laag bij inschakelen, daarna hoog.",
         "Controleer de klokuitgang van TED (12) en de activiteit op /RAS (10) en /CAS (11).",
         {{"7501","U2"},{"8501","U2"},{"8360","U1"}},"8501",1,0.886,1.773},
        {"Commodore 128","C128",{"8502","Z80","6526","6581","MK4164N"},
         "8502 · 1 ≈ 1 / 2 MHz",
         "8502 (40) · Reset laag bij inschakelen, daarna hoog.",
         "De 8502 kan stilstaan wanneer de Z80 de bus gebruikt. Controleer R/W (39) in 8502-modus.",
         {{"6526","U1,U4"}},"8502",1,1,2},
        {"Commodore PET","2001-N",{"6502","6520","6522","MK4116N"},
         "6502 · 37 ≈ 1 MHz",
         "6502 (40) · Reset laag bij inschakelen, daarna hoog.",
         "Controleer Φ2 (39). Verwacht hoge pulsen op SYNC (7) bij het ophalen van instructies.",
         {},"6502",37,1,0},
        {"Commodore 1541","1541",{"6502","6522","6116"},
         "6502 · 37 ≈ 1 MHz",
         "6502 (40) · Reset laag bij inschakelen, daarna hoog.",
         "Controleer Φ2 (39). Verwacht hoge pulsen op SYNC (7) bij het ophalen van instructies.",
         {{"6502","UC4"},{"6522","UC2,UC3"}},"6502",37,1,0},
        {"Commodore 1571","1571",{"6502","6522","6526","WD1770","6116"},
         "6502 · 37 ≈ 1 / 2 MHz",
         "6502 (40) · Reset laag bij inschakelen, daarna hoog.",
         "Controleer Φ2 (39). Verwacht hoge pulsen op SYNC (7) bij het ophalen van instructies.",
         {{"6502","U1"},{"6522","U4"},{"6526","U20"},{"WD1770","U11"}},"6502",37,1,2},
        {"Commodore 1581","250471-01",{"6502","6264","WD1772","WD1770","8520","74LS139","74LS00","74LS14","74LS241"},
         "6502 · 37 ≈ 2 MHz",
         "6502 (40) · Reset laag bij inschakelen, daarna hoog.",
         "Controleer Φ2 (39). Verwacht hoge pulsen op SYNC (7) bij het ophalen van instructies.",
         {{"6502","U1"},{"6264","U3"},{"WD1772","U4"},{"WD1770","U4"},{"8520","U5"},{"74LS139","U6"},{"74LS00","U7"},{"74LS14","U9"},{"74LS241","U13"}},"6502",37,2,0},
        {"Commodore Amiga","A500 ECS",{"MC68000P","8372A","8364","8362","5719","8520"},
         "MC68000P · 15 ≈ 7,09 / 7,16 MHz",
         "MC68000P (18) · Reset laag bij inschakelen, daarna hoog.",
         "Verwacht lage pulsen op /AS (6) van de 68000 bij busverkeer.",
         {{"MC68000P","U1"},{"8372A","U2"},{"8364","U3"},{"8362","U4"},{"5719","U5"},{"8520","U7,U8"}},"MC68000P",15,7.09,7.16},
        {"Commodore Amiga","A500+",{"MC68000P","8375","8364","8373","5719","8520"},
         "MC68000P · 15 ≈ 7,09 / 7,16 MHz",
         "MC68000P (18) · Reset laag bij inschakelen, daarna hoog.",
         "Verwacht lage pulsen op /AS (6) van de 68000 bij busverkeer.",
         {{"MC68000P","U1"},{"8375","U2"},{"8364","U3"},{"8373","U4"},{"5719","U5"},{"8520","U7,U8"}},"MC68000P",15,7.09,7.16},
        {"Commodore Amiga","A600 R2",{"8375","74LS244"},
         "8375 · 37 ≈ 7,09 / 7,16 MHz",
         "8375 (16) · Reset laag bij inschakelen, daarna hoog.",
         "Controleer /RAS0 (57) en /RAS1 (56) op Agnus bij geheugentoegang.",
         {{"8375","U2"}},"8375",37,7.09,7.16},
        {"Commodore Amiga","A1200",{"8374","4203"},
         "8374 · 38 ≈ 7,09 / 7,16 MHz",
         "8374 (16) · Reset laag bij inschakelen, daarna hoog.",
         "Controleer /RAS (57) en /CAS (54) op Alice bij geheugentoegang.",
         {{"8374","U2"},{"4203","U4"}},"8374",38,7.09,7.16},
        {"MSX","MSX2",{"Z80","V9938","8255A","AY-3-8910","YM2149","4464","MK4164N"},
         "Z80 · 6 ≈ 3,579545 MHz",
         "Z80 (26) · Reset laag bij inschakelen, daarna hoog.",
         "Verwacht lage pulsen op /M1 (27) bij het ophalen van instructies en op /IORQ (20) bij I/O.",
         {},"Z80",6,3.579545,0},
        {"MSX","MSX2+",{"Z80","V9958","YM2413","44256","4464"},
         "Z80 · 6 ≈ 3,579545 MHz",
         "Z80 (26) · Reset laag bij inschakelen, daarna hoog.",
         "Verwacht lage pulsen op /M1 (27) bij het ophalen van instructies en op /IORQ (20) bij I/O.",
         {},"Z80",6,3.579545,0},
        {"Atari","130XE",{"6502C SALLY","C061618","ANTIC","GTIA","POKEY","FREDDIE","MK4164N"},
         "SALLY · Φ0 (37) ≈ 1,773 MHz PAL / 1,790 MHz NTSC.",
         "Meet bij inschakelen op SALLY. /RES (40) gaat van laag naar hoog.",
         "Bij DMA trekt ANTIC /HALT (35 op SALLY) kort laag. Controleer ook R/W (36) op schrijfactiviteit.",
         {},"6502C SALLY",37,1.773,1.79},
        {"Atari ST","1040STF",{"MC68000P","YM2149","WD1772","MC6850"},
         "MC68000P · 15 ≈ 8 MHz",
         "MC68000P (18) · Reset laag bij inschakelen, daarna hoog.",
         "Verwacht lage pulsen op /AS (6) van de 68000 bij busverkeer.",
         {},"MC68000P",15,8,0},
        {"Atari STE","1040STE",{"YM2149","WD1772","MC6850"},
         "YM2149 · 22 ≈ 2 MHz",
         "YM2149 (23) · Reset laag bij inschakelen, daarna hoog.",
         "Verwacht activiteit op BDIR (27) van de YM2149 bij schrijven naar de PSG.",
         {},"YM2149",22,2,0},
        {"Amstrad CPC","CPC464",{"Z80","MC6845","8255A","MK4164N"},
         "Z80 · 6 ≈ 4 MHz",
         "Z80 (26) · Reset laag bij inschakelen, daarna hoog.",
         "Verwacht lage pulsen op /M1 (27) bij het ophalen van instructies en op /IORQ (20) bij I/O.",
         {},"Z80",6,4,0},
        {"ZX81","ZX81",{"Z80","2114"},
         "Z80 · 6 ≈ 3,25 MHz",
         "Z80 (26) · Reset laag bij inschakelen, daarna hoog.",
         "Verwacht lage pulsen op /M1 (27) bij het ophalen van instructies en op /IORQ (20) bij I/O.",
         {},"Z80",6,3.25,0},
        {"ZX Spectrum","128K",{"Z80","MK4164N"},
         "Z80 · 6 ≈ 3,5469 MHz",
         "Z80 (26) · Reset laag bij inschakelen, daarna hoog.",
         "Verwacht lage pulsen op /M1 (27) bij het ophalen van instructies en op /IORQ (20) bij I/O.",
         {},"Z80",6,3.5469,0},
        {"Apple II","IIe",{"6502","MK4164N"},
         "6502 · 37 ≈ 1,023 MHz NTSC",
         "6502 (40) · Reset laag bij inschakelen, daarna hoog.",
         "Controleer Φ2 (39). Verwacht hoge pulsen op SYNC (7) bij het ophalen van instructies.",
         {},"6502",37,1.023,0},
        {"Apple II","IIc",{"R65C02","6551","MK4164N"},
         "R65C02 · 37 ≈ 1,023 MHz NTSC",
         "R65C02 (40) · Reset laag bij inschakelen, daarna hoog.",
         "Controleer Φ2 (39). Verwacht hoge pulsen op SYNC (7) bij het ophalen van instructies.",
         {},"R65C02",37,1.023,0},
        {"IBM PC","5150",{"8088_Max_Mode","8253","8255A","8259A","8237","8284","8288","MK4116N","MK4164N"},
         "8088 · 19 ≈ 4,773 MHz",
         "8088 (21) · RESET hoog bij inschakelen, daarna laag.",
         "Bij lezen verwacht je lage pulsen op /RD (32) van de 8088.",
         {},"8088_Max_Mode",19,4.773,0},
        {"IBM XT","5160",{"8088_Max_Mode","8253","8255A","8259A","8237","8284","8288","MK4164N","41256"},
         "8088 · 19 ≈ 4,773 MHz",
         "8088 (21) · RESET hoog bij inschakelen, daarna laag.",
         "Bij lezen verwacht je lage pulsen op /RD (32) van de 8088.",
         {},"8088_Max_Mode",19,4.773,0},
        {"IBM AT","5170",{"8254","8259A","8237","41256"},
         "8254 · 9 ≈ 1,193182 MHz",
         "Start koud en controleer de timer na de BIOS-initialisatie.",
         "Na initialisatie verwacht je periodieke pulsen op OUT0 (10) van de timer.",
         {},"8254",9,1.193182,0},
        {"BBC Micro","Model B",{"6502","MC6845","6522"},
         "6502 · 37 ≈ 2 MHz",
         "6502 (40) · Reset laag bij inschakelen, daarna hoog.",
         "Controleer Φ2 (39). Verwacht hoge pulsen op SYNC (7) bij het ophalen van instructies.",
         {{"6502","IC1"},{"MC6845","IC2"},{"6522","IC3,IC69"}},"6502",37,2,0},
        {"Acorn Electron","Electron",{"6502","MK4164N"},
         "6502 · 37 ≈ 2 / 1 MHz",
         "6502 (40) · Reset laag bij inschakelen, daarna hoog.",
         "Controleer Φ2 (39). Verwacht hoge pulsen op SYNC (7) bij het ophalen van instructies.",
         {},"6502",37,2,1},
        {"TRS-80","Model I",{"Z80","MK4116N"},
         "Z80 · 6 ≈ 1,774 MHz",
         "Z80 (26) · Reset laag bij inschakelen, daarna hoog.",
         "Verwacht lage pulsen op /M1 (27) bij het ophalen van instructies en op /IORQ (20) bij I/O.",
         {},"Z80",6,1.774,0},
        {"Tandy 1000","1000",{"8253","8259A"},
         "8253 · 9 ≈ 1,193182 MHz",
         "Start koud en controleer de timer na de BIOS-initialisatie.",
         "Na initialisatie verwacht je periodieke pulsen op OUT0 (10) van de timer.",
         {},"8253",9,1.193182,0}
    };
    return table;
}

inline const QHash<QString,QList<int>> &membership()
{
    static const auto index=[] {
        QHash<QString,QList<int>> result;
        for (int i=0;i<boards().size();++i)
            for (const auto &part:boards()[i].parts) result[part]<<i;
        return result;
    }();
    return index;
}

inline QString series(const QString &id)
{
    if (id=="4203") return {};
    if (id.startsWith("74HCT")) return "74HCT";
    if (id.startsWith("74HC")) return "74HC";
    if (id.startsWith("74LS")) return "74LS";
    if (id.startsWith("74") && id.size()>2 && id[2].isDigit()) return "74xx";
    if (id.size()==4 && (id.startsWith("40") || id.startsWith("45")) && id.toInt()) return "4000 CMOS";
    return {};
}
inline QString aliases(const QString &id)
{
    if (id=="uPD765A") return "µPD765 NEC FDC";
    if (id=="8374") return "Alice AGA";
    if (id=="4203") return "Lisa AGA";
    if (id=="C061618") return "CO61618 MMU";
    if (id=="MK4164N" || id=="MK4116N") return "DRAM RAM geheugen";
    if (id=="8255A") return "PPI";
    if (id=="AY-3-8910") return "PSG";
    if (id=="TMS9918A" || id=="TMS9928A") return "VDP";
    if (id=="6532") return "RIOT";
    return {};
}
}
