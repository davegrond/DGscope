#pragma once
#include <QStringList>
#include <QVector>

namespace icboards {
struct Board {
    QString family, model;
    QStringList parts;
    const char *clock, *reset, *signal;
};

inline const QVector<Board> &boards()
{
    static const QVector<Board> table={
        {"Commodore 64","C64",{"6510","6510-1","8500","6567","6569","8562","8565","6581","8580","6526","906114-01","901226-01","901227-03","MK4164N","2114","74LS257","74LS139","74LS373","74LS08"},
         "6510 · Φ0 (1) ≈ 0,985 MHz PAL / 1,023 MHz NTSC.",
         "Meet bij inschakelen op de 6510. /RES (40) gaat van laag naar hoog.",
         "Controleer Φ2 (39) en daarna /CS (20) op de KERNAL-ROM. Verwacht lage pulsen bij het lezen."},
        {"Commodore Amiga","A500 OCS",{"MC68000P","8370","8371","8362","8364","5719","8520","MK4164N","74LS244"},
         "68000 · CLK (15) ≈ 7,09 MHz PAL / 7,16 MHz NTSC.",
         "Druk Ctrl en beide Amiga-toetsen in. Na reset moeten /RESET (18) en /HALT (17) op de 68000 hoog zijn.",
         "Zoek lage pulsen op /AS (6) van de 68000 bij busverkeer. Controleer ook de 7 MHz-uitgang van Agnus (38)."},
        {"MSX","MSX1",{"Z80","TMS9918A","TMS9928A","8255A","AY-3-8910","MK4116N","MK4164N","74LS138","74LS157"},
         "Z80 · CLK (6) ≈ 3,579545 MHz.",
         "Meet tijdens inschakelen op de Z80. /RESET (26) gaat van laag naar hoog.",
         "Verwacht lage pulsen op /M1 (27) bij het ophalen van instructies en op /IORQ (20) bij I/O."},
        {"ZX Spectrum","48K",{"5C112E","6C001E","Z80","MK4116N","74LS157","74LS32","74LS00"},
         "Z80 · CLK (6) ≈ 3,5 MHz.",
         "Meet tijdens inschakelen op de Z80. /RESET (26) gaat van laag naar hoog.",
         "De ULA kan de klok kort onderbreken. Bij lezen uit geheugen zijn /MREQ (19) en /RD (21) tegelijk laag."},
        {"Atari","800XL",{"6502C SALLY","ANTIC","GTIA","POKEY","MK4164N","74LS158"},
         "SALLY · Φ0 (37) ≈ 1,773 MHz PAL / 1,790 MHz NTSC.",
         "Meet bij inschakelen op SALLY. /RES (40) gaat van laag naar hoog.",
         "Bij DMA trekt ANTIC /HALT (35 op SALLY) kort laag. Controleer ook R/W (36) op schrijfactiviteit."},
        {"Atari","2600",{"6507","6532"},
         "6507 · Φ2 (28) ≈ 1,19 MHz NTSC.",
         "Meet bij inschakelen op de 6532 RIOT. /RES (34) gaat van laag naar hoog.",
         "Controleer Φ2 (39) op de RIOT. De RESET-schakelaar bedient PB0 (24) en geeft geen CPU-reset."},
        {"Apple II","II Plus",{"6502","MK4116N","74LS138","74LS153","74LS257","74LS74","74LS283","74LS08","74LS32","74LS04"},
         "6502 · Φ0 (37) ≈ 1,023 MHz NTSC.",
         "Gebruik RESET of Ctrl+RESET volgens het toetsenbord. /RES (40) op de 6502 wordt laag en keert terug naar hoog.",
         "Controleer Φ2 (39). Verwacht hoge pulsen op SYNC (7) bij het ophalen van instructies."}
    };
    return table;
}

inline QString series(const QString &id)
{
    if (id.startsWith("74HCT")) return "74HCT";
    if (id.startsWith("74HC")) return "74HC";
    if (id.startsWith("74LS")) return "74LS";
    if (id.startsWith("74") && id.size()>2 && id[2].isDigit()) return "74xx";
    if (id.size()==4 && (id.startsWith("40") || id.startsWith("45")) && id.toInt()) return "4000 CMOS";
    return {};
}
inline QString aliases(const QString &id)
{
    if (id=="8255A") return "PPI";
    if (id=="AY-3-8910") return "PSG";
    if (id=="TMS9918A" || id=="TMS9928A") return "VDP";
    if (id=="6532") return "RIOT";
    return {};
}
}
