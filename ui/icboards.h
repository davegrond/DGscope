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
    QString reference() const {
        static const QHash<QString,QString> links={
            {"IBM PC","https://markfixesstuff.com/wp-content/uploads/2026/10/Sams_IBM_5150.pdf#page=29"},
            {"5160 (256-640 KB)","https://www.minuszerodegrees.net/manuals/IBM/IBM_5155_5160_Technical_Reference_6280089_MAR86.pdf#page=69"},
            {"IBM XT","https://www.minuszerodegrees.net/manuals/IBM/IBM_5160_Technical_Reference_APR83.pdf#page=468"},
            {"IBM AT","https://www.minuszerodegrees.net/manuals/IBM_5170_Technical_Reference_6280070_SEP85.pdf#page=114"},
            {"Tandy 1000","https://www.lo-tech.co.uk/downloads/manuals/tandy/Tandy_1000_Technical_Reference_Manual.pdf#page=485"},
            {"C64 · 326298","https://www.opencbm.org/doc/c64/hardware_reference_and_repair_guide/pcb/326298.html"},
            {"C64 · 250441","https://www.opencbm.org/doc/c64/hardware_reference_and_repair_guide/pcb/250441.html"},
            {"C64 · 250466","https://www.opencbm.org/doc/c64/hardware_reference_and_repair_guide/pcb/250466.html"},
            {"C64 · 250407-04","https://www.opencbm.org/doc/c64/hardware_reference_and_repair_guide/pcb/250407.html"},
            {"C64 · 250425-01","https://www.opencbm.org/doc/c64/hardware_reference_and_repair_guide/pcb/250425.html"},
            {"A500 OCS","https://www.amiga.net.au/files/Tech_Amiga/Commodore_A500_System_Schematics.pdf#page=4"},
            {"A500 ECS","https://www.amiga.net.au/files/Tech_Amiga/Commodore_A500_System_Schematics.pdf#page=16"},
            {"800XL","https://ezcontents.org/atari-800xl-bill-materials-bom"},
            {"130XE","https://www.atarimania.com/documents/130XE%20-%20Sams%20ComputerFacts.pdf#page=19"},
            {"1040STF","https://markfixesstuff.com/wp-content/uploads/2026/11/Atari-1040STf-Schematic-1986.pdf"},
            {"II Plus","https://vintageapple.org/apple_ii/pdf/Apple_II_Plus_IIe_Troubleshooting_%26_Repair_Guide_1984.pdf#page=83"},
            {"IIe","https://mirrors.apple2.org.za/ftp.apple.asimov.net/documentation/hardware/machines/Apple%20IIe%20Repair%20Guide%20-%20Double%20Density.pdf"},
            {"A1000","https://amiga.net.au/files/Tech_Amiga/Commodore_Amiga_Computer_Model_1000_Assembly_and_Component_Level_Repair.pdf"},
            {"CDTV","https://amiga.net.au/files/Tech_Amiga/Commodore_CDTV_Servicemanual_%28pn-400403-01%29%281991-05%29_ocr.pdf"},
            {"Mega STE","https://wizztronics.com/wp-content/uploads/2024/03/Recovered-Mega-STe-Rev2-1.pdf"},
            {"324003","https://myoldcomputer.nl/technical-info/mainboards/commodore-vic-20/board-324003-vic-20/"},
            {"C64C · 250469 Rev. A","https://www.opencbm.org/doc/c64/hardware_reference_and_repair_guide/pcb/250469.html"},
            {"C64C · 250469 Rev. B","https://www.opencbm.org/doc/c64/hardware_reference_and_repair_guide/pcb/250469.html"},
            {"SX-64 · CPU","https://myoldcomputer.nl/technical-info/mainboards/commodore-sx-64-mainboards/sx-64-cpu-board/"},
            {"MAX Machine","https://www.c64-wiki.com/wiki/VC_10"},
            {"C128","https://retro-bobbel.de/zimmers/cbm/schematics/computers/c128/servicemanuals/Commodore_128_128D_Service_Manual_314001-08_%281987_Nov%29_Alt_Ver.pdf"},
            {"C128D","https://myoldcomputer.nl/technical-info/mainboards/commodore-128/board-310379-c128d/"},
            {"C128DCR · 250477","https://myoldcomputer.nl/technical-info/mainboards/commodore-128/board-250477-c128dcr/"},
            {"A1200","https://amigawiki.org/dnl/schematics/A1200_R2.pdf"},
            {"A600 R2","https://amigawiki.org/dnl/schematics/A600_R2.pdf"},
            {"A3000","https://www.amigawiki.org/dnl/schematics/A3000.pdf"},
            {"A4000","https://www.amigawiki.org/dnl/schematics/A4000_Rb.pdf"},
            {"CD32","https://www.amigawiki.org/dnl/schematics/CD32_R4.pdf"},
            {"Philips VG-8020","https://www.msx.org/wiki/Philips_VG-8020"},
            {"Philips VG-8235","https://hansotten.file-hunter.com/uploads/files/vg8235sm00.pdf"},
            {"Philips NMS 8250","https://www.msx.org/wiki/Philips_NMS_8250"},
            {"Philips NMS 8255","https://www.msx.org/wiki/Philips_NMS_8255"},
            {"Philips NMS 8280","https://retrotechwiki.com/Philips_NMS_8280"},
            {"Panasonic FS-A1ST · turbo R","https://www.msx.org/wiki/Panasonic_FS-A1ST"},
            {"Panasonic FS-A1GT · turbo R","https://www.msx.org/wiki/Panasonic_FS-A1GT"},
            {"128K","https://spectrumforeveryone.com/wp-content/uploads/2017/11/ZX-Spectrum-128-Service-Manual.pdf"},
            {"ZX81","https://www.spectrumforeveryone.com/wp-content/uploads/2023/11/ZX81_Issue_1_-Layout.pdf"},
            {"ZX80","https://www.retromaniek.pl/wp-content/uploads/2019/03/zx80_schema.pdf"},
            {"QL","https://sinclairql.speccy.org/archivo/docs/hard/QL_ServiceManual.pdf"},
            {"CPC464","https://www.valoroso.it/file-share/documenti-manuali/Amstrad-CPC464-service-manual.pdf"},
            {"TT030","https://www.atariworld.org/files/docs/Atari_TT030_Service_Manual.pdf"},
            {"Falcon030","https://atarimuseum.nl/wp-content/uploads/2017/10/Atari-Falcon030-Service-Guide.pdf"},
            {"Atari ST","https://www.atarimania.com/documents/Atari-ST-Internals.pdf"},
            {"Commodore Amiga","https://www.amigawiki.org/doku.php?id=en%3Aservice%3Aschematics"},
            {"Atari","https://mcurrent.name/manuals.html"},
            {"+2","https://spectrumforeveryone.com/wp-content/uploads/2017/11/ZXSpectrum1282_ServiceManual.pdf"},
            {"+2A","https://sinclair.wiki.zxnet.co.uk/wiki/ZX_Spectrum_%2B2A/2B%2C_%2B3/3B"},
            {"+2B","https://sinclair.wiki.zxnet.co.uk/wiki/ZX_Spectrum_%2B2A/2B%2C_%2B3/3B"},
            {"+3","https://sinclair.wiki.zxnet.co.uk/wiki/ZX_Spectrum_%2B2A/2B%2C_%2B3/3B"},
            {"ZX Spectrum","https://spectrumforeveryone.com/wp-content/uploads/2017/08/ZX-Spectrum-Service-Manual.pdf"},
            {"1040STE","https://retrotechwiki.com/Atari_STE_Troubleshooting_Guide"},
        };
        return links.value(model,links.value(family));
    }
    QString keywords() const {
        QString key=family+" "+model+" "+QString(family).remove('-').remove(' ');
        if (family=="Commodore Amiga" && model.startsWith("A")) key+=" Amiga "+model.mid(1);
        if (family.startsWith("ZX")) key+=" Sinclair";
        if (family=="MSX" && model.startsWith("Philips"))
            key+=model.contains("8020") ? " MSX1" : " MSX2";
        if (model.contains("8235")) key+=" NMS 8235 NMS8235";
        if (model=="MAX Machine") key+=" Ultimax VC10";
        if (model.startsWith("SX-64")) key+=" SX64";
        if (model.contains("turbo R")) key+=" turboR";
        key+=" "+QString(model).remove('-').remove(' ');
        if (family=="Apple II") key+=" Apple "+model;
        return key;
    }
};

// Sinclair service manual, IC tables on PDF pages 44 and 55. The 48K
// overview is the union of revisions. IC27 replaces the discrete muxes.
enum class SpectrumIssue { All, Two, Three, Four, Late };

inline Board spectrum48(QString model, SpectrumIssue issue)
{
    const bool upper=model!="16K";
    const bool all=issue==SpectrumIssue::All;
    const bool discrete=issue!=SpectrumIssue::Late;
    Board board{"ZX Spectrum",model,{}, "Z80 · CLK (6) ≈ 3,5 MHz.",
        "Meet tijdens inschakelen op de Z80. /RESET (26) gaat van laag naar hoog.",
        "De ULA kan de klok kort onderbreken. Bij lezen uit geheugen zijn /MREQ (19) en /RD (21) tegelijk laag.",
        {},"Z80",6,3.5,0};
    auto add=[&](const QString &part,const QString &locations) {
        board.parts.append(part);
        board.positions.insert(part,locations);
    };
    if (all || issue==SpectrumIssue::Two) {
        add("5C102E","IC1");
        add("5C112E","IC1");
    }
    if (issue!=SpectrumIssue::Two) add("6C001E","IC1");
    add("Z80","IC2");
    if (discrete) add("74LS157",upper ? "IC3,IC4,IC25,IC26" : "IC3,IC4");
    add("uPD23128","IC5");
    add("HN613128P","IC5");
    add("MK4116N","IC6,IC7,IC8,IC9,IC10,IC11,IC12,IC13");
    add("LM1889N","IC14");
    if (upper) {
        const QString bank="IC15,IC16,IC17,IC18,IC19,IC20,IC21,IC22";
        add("4532",bank);
        if (issue!=SpectrumIssue::Two) add("M3732",bank);
        if (discrete) {
            add("74LS32","IC23");
            add("74LS00","IC24");
        }
        if (all || issue==SpectrumIssue::Four) {
            add("74ALS32","IC23");
            add("74ALS00","IC24");
            add("74157","IC25,IC26");
        }
        if (all || issue==SpectrumIssue::Late) {
            add("ZX8401","IC27");
            add("74LS04","IC28");
        }
    }
    return board;
}

inline Board located(Board board)
{
    board.parts=board.positions.keys();
    board.parts.sort();
    return board;
}

inline Board c64Long(const QString &model)
{
    Board board={"Commodore 64",model,{},
         "6510 · Φ0 (1) ≈ 0,985 MHz PAL / 1,023 MHz NTSC.",
         "Meet bij inschakelen op de 6510. /RES (40) gaat van laag naar hoog.",
         "Controleer Φ2 (39) en daarna /CS (20) op de KERNAL-ROM. Verwacht lage pulsen bij het lezen.",
         {
            {"6526","U1,U2"},{"901226-01","U3"},{"901227-03","U4"},
            {"901225-01","U5"},{"2114","U6"},{"6510","U7"},
            {"MK4164N","U9,U10,U11,U12,U21,U22,U23,U24"},{"74LS257","U13,U25"},{"74LS258","U14"},
            {"74LS139","U15"},{"4066","U16,U28"},{"906114-01","U17"},
            {"6581","U18"},{"6567","U19"},{"LM556","U20"},
            {"74LS373","U26"},{"74LS08","U27"},{"7701","U31"},
            {"8701","U31"},{"6569","U19"},{"7406","U8"}
         },"6510",1,0.985,1.023};
    auto &pos=board.positions;
    if (model.contains("250407") || model.contains("250425")) pos["7416"]="U8";
    if (model.contains("326298") || model.contains("250407")) {
        pos.remove("7701");
        pos.remove("8701");
        pos["74LS74"]="U29";
        pos["74LS193"]="U30";
        pos["74LS629"]="U31";
        pos["MC4044"]="U32";
    }
    if (model.contains("250466")) {
        pos.remove("MK4164N");
        pos.remove("74LS08");
        pos["41464"]="U9,U10";
    }
    return located(board);
}

inline Board ibm5150(bool expanded)
{
    return located({"IBM PC",expanded ? "5150 (64-256 KB)" : "5150 (16-64 KB)",{},
     "8088 · 19 ≈ 4,773 MHz",
     "8088 (21) · RESET hoog bij inschakelen, daarna laag.",
     "Bij lezen verwacht je lage pulsen op /RD (32) van de 8088.",
     {
        {"741","U1"},
        {"8259A","U2"},
        {"8088_Max_Mode","U3"},
        {"8087","U4"},
        {"74LS30","U5"},
        {"8288","U6"},
        {"74LS373","U7,U9,U10,U18"},
        {"74LS245","U8,U12,U13,U14"},
        {"8284","U11"},
        {"74LS244","U15,U16,U17,U23"},
        {"74LS670","U19"},
        {"74LS322","U24"},
        {"74LS175","U26"},
        {"74LS02","U27,U50"},
        {"2364","U29,U30,U31,U32,U33"},
        {"8253","U34"},
        {"8237","U35"},
        {"8255A","U36"},
        {expanded ? "MK4164N" : "MK4116N","U37,U38,U39,U40,U41,U42,U43,U44,U45,U53,U54,U55,U56,U57,U58,U59,U60,U61,U69,U70,U71,U72,U73,U74,U75,U76,U77,U85,U86,U87,U88,U89,U90,U91,U92,U93"},
        {"74LS138","U46,U47,U48,U66"},
        {"74S08","U49,U97"},
        {"74LS04","U51,U83,U99"},
        {"74LS00","U52"},
        {"74LS158","U62,U79"},
        {"74LS38","U63"},
        {"74LS20","U64"},
        {"74S138","U65"},
        {"74LS74","U67,U96"},
        {"74LS125A","U80"},
        {"74S00","U81"},
        {"74S74","U82"},
        {"74LS10","U84"},
        {"74S280","U94"},
        {"SN75477","U95"},
        {"74LS75","U98"}
     },"8088_Max_Mode",19,4.773,0});
}

inline Board ibm5160(bool expanded)
{
    Board board{"IBM XT",expanded ? "5160 (256-640 KB)" : "5160 (64-256 KB)",{},
     "8088 · 19 ≈ 4,773 MHz",
     "8088 (21) · RESET hoog bij inschakelen, daarna laag.",
     "Bij lezen verwacht je lage pulsen op /RD (32) van de 8088.",
     {
        {"8284","U1"},
        {"74LS245","U2,U9,U15"},
        {"8088_Max_Mode","U3"},
        {"8087","U4"},
        {"74LS373","U5,U7,U11"},
        {"74LS244","U6,U12,U14,U16,U17,U41"},
        {"8288","U8"},
        {"74LS670","U10"},
        {"74LS243","U13"},
        {"27256","U18,U19"},
        {"74S280","U20"},
        {"74LS175","U21,U88"},
        {"74LS04","U22,U71,U89"},
        {"74LS27","U23"},
        {"74LS00","U24,U74"},
        {"8259A","U25"},
        {"8253","U26"},
        {"74LS322","U27"},
        {"8237","U28"},
        {"8255A","U29"},
        {"41256","U30,U31,U32,U33,U34,U35,U36,U37,U38,U46,U47,U48,U49,U50,U51,U52,U53,U54"},
        {"MK4164N","U59,U60,U61,U62,U63,U64,U65,U66,U67,U75,U76,U77,U78,U79,U80,U81,U82,U83"},
        {"74LS158","U39,U40,U84"},
        {"74LS138","U42,U43,U45"},
        {"24S10","U44"},
        {"74S08","U55,U87"},
        {"74S138","U56"},
        {"74LS20","U57"},
        {"74LS32","U58"},
        {"7407","U68"},
        {"74S00","U69"},
        {"74S74","U70"},
        {"74LS10","U72"},
        {"74LS74","U73,U86"},
        {"SN75477","U85"}
     },"8088_Max_Mode",19,4.773,0};
    if (!expanded) board.positions["MK4164N"]=board.positions.take("41256")+","+board.positions.value("MK4164N");
    return located(board);
}

inline const QVector<Board> &boards()
{
    static const QVector<Board> table={
        {"Commodore 64","C64",{"6510","6510-1","8500","6567","6569","8562","8565","6581","8580","6526","906114-01","901226-01","901227-03","MK4164N","2114","74LS257","74LS139","74LS373","74LS08","901225-01","7701","8701","4464","74LS629","74LS258","74LS74","74LS193","LM556","4066","251715","252535","251913-01","41464"},
         "6510 · Φ0 (1) ≈ 0,985 MHz PAL / 1,023 MHz NTSC.",
         "Meet bij inschakelen op de 6510. /RES (40) gaat van laag naar hoog.",
         "Controleer Φ2 (39) en daarna /CS (20) op de KERNAL-ROM. Verwacht lage pulsen bij het lezen.",
         {},"6510",1,0.985,1.023},
        located({"Commodore Amiga","A500 OCS",{},
         "68000 · CLK (15) ≈ 7,09 MHz PAL / 7,16 MHz NTSC.",
         "Druk Ctrl en beide Amiga-toetsen in. Na reset moeten /RESET (18) en /HALT (17) op de 68000 hoog zijn.",
         "Zoek lage pulsen op /AS (6) van de 68000 bij busverkeer. Controleer ook de 7 MHz-uitgang van Agnus (38).",
         {
            {"MC68000P","U1"},{"8370","U2"},{"8371","U2"},
            {"8362","U4"},{"8364","U3"},{"5719","U5"},
            {"8520","U7,U8"},{"41256","U16,U17,U18,U19,U20,U21,U22,U23,U24,U25,U26,U27,U28,U29,U30,U31"},{"MC1488","U38"},
            {"MC1489","U39"},{"LF347","U14"},{"TL084","U14"},
            {"NE555P","U42"},{"74F04","U33"},{"74LS32","U37"},
            {"74LS38","U36"},{"74F74","U32"},{"74LS157","U15"},
            {"74F244","U34,U35"},{"74LS244","U10,U12"},{"74HC245","U40,U41"},
            {"74LS373","U11,U13"}
         },"MC68000P",15,7.09,7.16}),
        {"MSX","MSX1",{"Z80","TMS9918A","TMS9928A","8255A","AY-3-8910","MK4116N","MK4164N","74LS138","74LS157","TMS9929A"},
         "Z80 · CLK (6) ≈ 3,579545 MHz.",
         "Meet tijdens inschakelen op de Z80. /RESET (26) gaat van laag naar hoog.",
         "Verwacht lage pulsen op /M1 (27) bij het ophalen van instructies en op /IORQ (20) bij I/O.",
         {},"Z80",6,3.579545,0},
        spectrum48("48K",SpectrumIssue::All),
        spectrum48("48K · Issue 2",SpectrumIssue::Two),
        spectrum48("48K · Issue 3",SpectrumIssue::Three),
        spectrum48("48K · Issue 4A / 4B",SpectrumIssue::Four),
        spectrum48("48K · Issue 5 / 6A",SpectrumIssue::Late),
        located({"Atari","800XL",{},
         "SALLY · Φ0 (37) ≈ 1,773 MHz PAL / 1,790 MHz NTSC.",
         "Meet bij inschakelen op SALLY. /RES (40) gaat van laag naar hoog.",
         "Bij DMA trekt ANTIC /HALT (35 op SALLY) kort laag. Controleer ook R/W (36) op schrijfactiviteit.",
         {
            {"LM358","U1"},{"74LS138","U2"},{"C061618","U3"},
            {"ANTIC","U7"},{"6502C SALLY","U8"},{"MK4164N","U9,U10,U11,U12,U13,U14,U15,U16"},
            {"GTIA","U17"},{"74LS08","U18"},{"74LS14","U19"},
            {"4050","U20"},{"74LS74","U21"},{"POKEY","U22"},
            {"6520","U23"},{"4051","U24,U25"},{"74LS158","U26,U27"},
            {"74LS375","U28"}
         },"6502C SALLY",37,1.773,1.79}),
        {"Atari","2600",{"6507","6532","TIA"},
         "6507 · Φ2 (28) ≈ 1,19 MHz NTSC.",
         "Meet bij inschakelen op de 6532 RIOT. /RES (34) gaat van laag naar hoog.",
         "Controleer Φ2 (39) op de RIOT. De RESET-schakelaar bedient PB0 (24) en geeft geen CPU-reset.",
         {{"6507","A200"},{"6532","A202"},{"TIA","A201"}},"6532",39,1.19,0},
        {"Apple II","II Plus",{"6502","MK4116N","74LS138","74LS153","74LS257","74LS74","74LS283","74LS08","74LS32","74LS04","74LS175","74LS161","74LS00","74LS02","74LS20","74LS51","74S86","74LS151","74LS194","74LS195","74LS174","74LS251","741"},
         "6502 · Φ0 (37) ≈ 1,023 MHz NTSC.",
         "Gebruik RESET of Ctrl+RESET volgens het toetsenbord. /RES (40) op de 6502 wordt laag en keert terug naar hoog.",
         "Controleer Φ2 (39). Verwacht hoge pulsen op SYNC (7) bij het ophalen van instructies.",
         {
            {"6502","H7"},{"74LS00","A2"},{"74LS02","B13,A12"},
            {"74LS04","C11"},{"74LS20","D2"},{"74LS51","C13"},
            {"74LS74","B10"},{"74S86","B2"},{"74LS151","A9"},
            {"74LS161","D11,D12,D13,D14"},{"74LS194","A10,B4,B9"},{"74LS195","C2"},
            {"74LS257","A8,C12,B6,B7"},{"74LS174","B5,B8"},{"74LS32","C14"},
            {"74LS08","B11,A11"},{"74LS153","C1"},{"74LS175","B1"},
            {"74LS138","F13"},{"74LS251","H14"},{"741","K13"}
         },"6502",37,1.023,0},
        c64Long("C64 · 250407-04"),
        c64Long("C64 · 250425-01"),
        c64Long("C64 · 326298"),
        c64Long("C64 · 250441"),
        c64Long("C64 · 250466"),
        {"Commodore VIC-20","324003",{"6502","6522","6560-001","6561-001","74LS138","2114","74LS74","74LS04","74LS02","4066","74LS245","74LS133"},
         "6502 · 37 ≈ 1,108 / 1,023 MHz",
         "6502 (40) · Reset laag bij inschakelen, daarna hoog.",
         "Controleer Φ2 (39). Verwacht hoge pulsen op SYNC (7) bij het ophalen van instructies.",
         {{"6502","UE10"},{"6522","UAB1,UAB3"},{"6560-001","UB7"},{"6561-001","UB7"},{"74LS74","UB10"},{"74LS04","UC2"},{"74LS02","UC3"},{"74LS138","UC4,UC5,UC6"},{"4066","UD1"},{"2114","UD2,UD3,UD4,UD5,UD6,UE1,UE2,UE3,UE4,UE5,UE6"},{"74LS245","UD8,UE8"},{"74LS133","UD9"}},"6502",37,1.108,1.023},
        {"Commodore 16","C16",{"7501","8501","8360","4416","318006-01","318005-04","74LS257","6529"},
         "7501 · 1 ≈ 0,886 / 1,773 MHz PAL",
         "7501 (40) · Reset laag bij inschakelen, daarna hoog.",
         "Controleer de klokuitgang van TED (12) en de activiteit op /RAS (10) en /CAS (11).",
         {{"7501","U2"},{"8501","U2"},{"8360","U1"},{"4416","U5,U6"},{"318006-01","U3"},{"318005-04","U4"}},"7501",1,0.886,1.773},
        {"Commodore 116","C116",{"7501","8501","8360","4416","318006-01","318005-04","74LS257","6529"},
         "7501 · 1 ≈ 0,886 / 1,773 MHz PAL",
         "7501 (40) · Reset laag bij inschakelen, daarna hoog.",
         "Controleer de klokuitgang van TED (12) en de activiteit op /RAS (10) en /CAS (11).",
         {{"7501","U2"},{"8501","U2"},{"8360","U1"},{"4416","U5,U6"},{"318006-01","U3"},{"318005-04","U4"}},"7501",1,0.886,1.773},
        {"Commodore Plus/4","264",{"7501","8501","8360","6551","MK4164N","74LS257","6529","74LS08"},
         "8501 · 1 ≈ 0,886 / 1,773 MHz PAL",
         "8501 (40) · Reset laag bij inschakelen, daarna hoog.",
         "Controleer de klokuitgang van TED (12) en de activiteit op /RAS (10) en /CAS (11).",
         {{"7501","U2"},{"8501","U2"},{"8360","U1"}},"8501",1,0.886,1.773},
        located({"Commodore 128","C128",{},
         "8502 · 1 ≈ 1 / 2 MHz",
         "8502 (40) · Reset laag bij inschakelen, daarna hoog.",
         "De 8502 kan stilstaan wanneer de Z80 de bus gebruikt. Controleer R/W (39) in 8502-modus.",
         {
            {"6526","U1,U4"},{"4066","U2,U20"},{"74LS138","U3"},
            {"6581","U5"},{"8502","U6"},{"8722","U7"},
            {"74LS08","U8,U61"},{"74LS32","U9,U54"},{"Z80","U10"},
            {"8721","U11"},{"74LS373","U12"},{"74LS257","U14,U15,U26"},
            {"8564","U21"},{"8566","U21"},{"8563","U22"},
            {"4416","U23,U25"},{"8701","U28"},{"74LS00","U31"},
            {"251913-01","U32"},{"MK4164N","U38,U39,U40,U41,U42,U43,U44,U45,U46,U47,U48,U49,U50,U51,U52,U53"},{"74LS245","U55"},
            {"74LS74","U56"},{"74LS03","U58"},{"74LS244","U13,U24,U62"},
            {"74LS14","U16"},{"74ALS373","U17"},{"6116","U19"},
            {"LM556","U27"},{"7406","U29,U30,U37"},{"7407","U57,U60"}
         },"8502",1,1,2}),
        {"Commodore PET","2001-N",{"6502","6520","6522","MK4116N","74LS138","74LS244","74LS157"},
         "6502 · 37 ≈ 1 MHz",
         "6502 (40) · Reset laag bij inschakelen, daarna hoog.",
         "Controleer Φ2 (39). Verwacht hoge pulsen op SYNC (7) bij het ophalen van instructies.",
         {},"6502",37,1,0},
        {"Commodore 1541","1541",{"6502","6522","6116","74LS14","74LS06","74LS00","74LS42","74LS86","74LS74"},
         "6502 · 37 ≈ 1 MHz",
         "6502 (40) · Reset laag bij inschakelen, daarna hoog.",
         "Controleer Φ2 (39). Verwacht hoge pulsen op SYNC (7) bij het ophalen van instructies.",
         {{"6502","UC4"},{"6522","UC2,UC3"}},"6502",37,1,0},
        {"Commodore 1571","1571",{"6502","6522","6526","WD1770","6116","74LS14","74LS06","74LS00","74LS74"},
         "6502 · 37 ≈ 1 / 2 MHz",
         "6502 (40) · Reset laag bij inschakelen, daarna hoog.",
         "Controleer Φ2 (39). Verwacht hoge pulsen op SYNC (7) bij het ophalen van instructies.",
         {{"6502","U1"},{"6522","U4"},{"6526","U20"},{"WD1770","U11"}},"6502",37,1,2},
        {"Commodore 1581","250471-01",{"6502","6264","WD1772","WD1770","8520","74LS139","74LS00","74LS14","74LS241"},
         "6502 · 37 ≈ 2 MHz",
         "6502 (40) · Reset laag bij inschakelen, daarna hoog.",
         "Controleer Φ2 (39). Verwacht hoge pulsen op SYNC (7) bij het ophalen van instructies.",
         {{"6502","U1"},{"6264","U3"},{"WD1772","U4"},{"WD1770","U4"},{"8520","U5"},{"74LS139","U6"},{"74LS00","U7"},{"74LS14","U9"},{"74LS241","U13"}},"6502",37,2,0},
        located({"Commodore Amiga","A500 ECS",{},
         "MC68000P · 15 ≈ 7,09 / 7,16 MHz",
         "MC68000P (18) · Reset laag bij inschakelen, daarna hoog.",
         "Verwacht lage pulsen op /AS (6) van de 68000 bij busverkeer.",
         {
            {"MC68000P","U1"},{"8372A","U2"},{"8364","U3"},
            {"8362","U4"},{"5719","U5"},{"8520","U7,U8"},
            {"44256","U16,U17,U18,U19"},{"MC1488","U38"},{"MC1489","U39"},
            {"LF347","U14"},{"TL084","U14"},{"NE555P","U42"},
            {"74F04","U33"},{"74LS32","U37"},{"74LS38","U36"},
            {"74LS157","U15"},{"74F244","U34,U35"},{"74LS244","U10,U12"},
            {"74HC245","U40,U41"},{"74LS373","U11,U13"}
         },"MC68000P",15,7.09,7.16}),
        {"Commodore Amiga","A500+",{"MC68000P","8375","8364","8373","5719","8520","74LS244","44256"},
         "MC68000P · 15 ≈ 7,09 / 7,16 MHz",
         "MC68000P (18) · Reset laag bij inschakelen, daarna hoog.",
         "Verwacht lage pulsen op /AS (6) van de 68000 bij busverkeer.",
         {{"MC68000P","U1"},{"8375","U2"},{"8364","U3"},{"8373","U4"},{"5719","U5"},{"8520","U7,U8"}},"MC68000P",15,7.09,7.16},
        located({"Commodore Amiga","A600 R2",{},
         "8375 · 37 ≈ 7,09 / 7,16 MHz",
         "8375 (16) · Reset laag bij inschakelen, daarna hoog.",
         "Controleer /RAS0 (57) en /RAS1 (56) op Agnus bij geheugentoegang.",
         {
            {"8375","U2"},{"8364PL","U3"},{"8520PL","U7,U8"},
            {"4145R0F020","U5"},{"NE555D","U14"},{"74F258D","U25"},
            {"74LS245D","U21,U22,U41,U42,U43,U45,U46,U47"},{"74F139D","U27,U37"},{"74F00D","U26"},
            {"74LS74AD","U33"},{"74HCT244D","U31,U32"},{"74LS157D","U34"},
            {"74F27D","U36"},{"74F02D","U44"}
         },"8375",37,7.09,7.16}),
        located({"Commodore Amiga","A1200",{},
         "8374 · 38 ≈ 7,09 / 7,16 MHz",
         "8374 (16) · Reset laag bij inschakelen, daarna hoog.",
         "Controleer /RAS (57) en /CAS (54) op Alice bij geheugentoegang.",
         {
            {"8374","U2"},{"4203","U4"},{"8364PL","U3"},
            {"8520PL","U7,U8"},{"NE555D","U14"},{"4145F023A","U5"},
            {"74LS86D","U26"},{"74F139D","U23"},{"74HCT244D","U32"},
            {"74F32D","U37"},{"74LS166D","U34"},{"74LS245D","U43,U45,U46,U47"}
         },"8374",38,7.09,7.16}),
        {"MSX","MSX2",{"Z80","V9938","8255A","AY-3-8910","YM2149","4464","MK4164N","WD2793","74LS138","74LS157"},
         "Z80 · 6 ≈ 3,579545 MHz",
         "Z80 (26) · Reset laag bij inschakelen, daarna hoog.",
         "Verwacht lage pulsen op /M1 (27) bij het ophalen van instructies en op /IORQ (20) bij I/O.",
         {},"Z80",6,3.579545,0},
        {"MSX","MSX2+",{"Z80","V9958","YM2413","44256","4464","YM2149","8255A"},
         "Z80 · 6 ≈ 3,579545 MHz",
         "Z80 (26) · Reset laag bij inschakelen, daarna hoog.",
         "Verwacht lage pulsen op /M1 (27) bij het ophalen van instructies en op /IORQ (20) bij I/O.",
         {},"Z80",6,3.579545,0},
        {"Atari","130XE",{"6502C SALLY","C061618","ANTIC","GTIA","POKEY","FREDDIE","MK4164N","6520","4051","74LS138"},
         "SALLY · Φ0 (37) ≈ 1,773 MHz PAL / 1,790 MHz NTSC.",
         "Meet bij inschakelen op SALLY. /RES (40) gaat van laag naar hoog.",
         "Bij DMA trekt ANTIC /HALT (35 op SALLY) kort laag. Controleer ook R/W (36) op schrijfactiviteit.",
         {
            {"ANTIC","U7"},{"6502C SALLY","U8"},{"MK4164N","U9,U10,U11,U12,U13,U14,U15,U16,U26,U27,U28,U29,U30,U31,U32,U33"},
            {"GTIA","U17"},{"POKEY","U22"},{"6520","U23"},
            {"4051","U24,U25"},{"74LS138","U2"}
         },"6502C SALLY",37,1.773,1.79},
        {"Atari ST","1040STF",{"MC68000P","YM2149","WD1772","MC6850","C025912","C025913","C025914","C025915","MC68901","41256","MC1489"},
         "MC68000P · 15 ≈ 8 MHz",
         "MC68000P (18) · Reset laag bij inschakelen, daarna hoog.",
         "Verwacht lage pulsen op /AS (6) van de 68000 bij busverkeer.",
         {
            {"MC6850","U52,U54"},{"MC68901","U43"},{"YM2149","U16"},
            {"C025912","U56"},{"C025913","U31"},{"C025914","U49"},
            {"C025915","U65"},{"WD1772","U15"},{"MC1489","U17"},
            {"41256","U3,U4,U5,U6,U10,U11,U12,U13,U18,U19,U20,U21,U22,U23,U24,U25,U27,U28,U29,U30,U34,U35,U36,U37,U39,U40,U41,U42,U44,U45,U46,U47"}
         },"MC68000P",15,8,0},
        {"Atari STE","1040STE",{"YM2149","WD1772","MC6850","MC68901"},
         "YM2149 · 22 ≈ 2 MHz",
         "YM2149 (23) · Reset laag bij inschakelen, daarna hoog.",
         "Verwacht activiteit op BDIR (27) van de YM2149 bij schrijven naar de PSG.",
         {{"MC68901","U203"},{"YM2149","U202"},{"MC6850","U200,U201"}},"YM2149",22,2,0},
        located({"Amstrad CPC","CPC464",{},
         "Z80 · 6 ≈ 4 MHz",
         "Z80 (26) · Reset laag bij inschakelen, daarna hoog.",
         "Verwacht lage pulsen op /M1 (27) bij het ophalen van instructies en op /IORQ (20) bij I/O.",
         {
            {"74LS145","IC101"},{"AY-3-8912","IC102"},{"74LS153","IC104,IC105,IC109,IC113"},
            {"74LS273","IC106"},{"8255A","IC107"},{"MC6845","IC108"},
            {"74LS132","IC110,IC112"},{"Z80","IC111"},{"74LS373","IC114"},
            {"74LS244","IC115"},{"MK4164N","IC117,IC118,IC119,IC120,IC121,IC122,IC123,IC124"},{"7400","IC125"},
            {"20RA043","IC116"},{"TMM23256P","IC103"}
         },"Z80",6,4,0}),
        {"ZX81","ZX81",{"Z80","2114","2C210E"},
         "Z80 · 6 ≈ 3,25 MHz",
         "Z80 (26) · Reset laag bij inschakelen, daarna hoog.",
         "Verwacht lage pulsen op /M1 (27) bij het ophalen van instructies en op /IORQ (20) bij I/O.",
         {{"2C210E","IC1"},{"Z80","IC2"}},"Z80",6,3.25,0},
        located({"ZX Spectrum","128K",{},
         "Z80 · 6 ≈ 3,5469 MHz",
         "Z80 (26) · Reset laag bij inschakelen, daarna hoog.",
         "Verwacht lage pulsen op /M1 (27) bij het ophalen van instructies en op /IORQ (20) bij I/O.",
         {
            {"Z80","IC2"},{"MK4164N","IC6,IC7,IC8,IC9,IC10,IC11,IC12,IC13,IC15,IC16,IC17,IC18,IC19,IC20,IC21,IC22"},{"74LS04","IC28"},
            {"74LS157","IC30"},{"74LS174","IC31"},{"AY-3-8912","IC32"},
            {"7C001","IC1"},{"ZX8401","IC27"},{"MC1488","IC33"},
            {"MC1489","IC34"},{"74S04","IC37"}
         },"Z80",6,3.5469,0}),
        {"Apple II","IIe",{"6502","MK4164N","74LS02","74LS138","74LS154","74LS166","74LS244","74LS245","74LS251","74LS374","74LS10","R65C02","74S10","74S109","74LS125","741"},
         "6502 · 37 ≈ 1,023 MHz NTSC",
         "6502 (40) · Reset laag bij inschakelen, daarna hoog.",
         "Controleer Φ2 (39). Verwacht hoge pulsen op SYNC (7) bij het ophalen van instructies.",
         {
            {"74LS02","B8"},{"74S10","C5"},{"74S109","C1"},
            {"74LS125","E1"},{"74LS138","B5"},{"74LS154","C10"},
            {"74LS166","F5"},{"74LS244","B1,B3"},{"74LS245","B2"},
            {"74LS251","C11"},{"74LS374","D3"},{"741","A11"},
            {"MK4164N","F6,F7,F8,F9,F10,F11,F12,F13"},{"6502","B4"}
         },"6502",37,1.023,0},
        {"Apple II","IIc",{"R65C02","6551","MK4164N","74LS245","74LS138"},
         "R65C02 · 37 ≈ 1,023 MHz NTSC",
         "R65C02 (40) · Reset laag bij inschakelen, daarna hoog.",
         "Controleer Φ2 (39). Verwacht hoge pulsen op SYNC (7) bij het ophalen van instructies.",
         {},"R65C02",37,1.023,0},
        ibm5150(false),
        ibm5150(true),
        ibm5160(false),
        ibm5160(true),
        located({"IBM AT","5170 (Type 2)",{},
         "8254 · 9 ≈ 1,193182 MHz",
         "Start koud en controleer de timer na de BIOS-initialisatie.",
         "Na initialisatie verwacht je periodieke pulsen op OUT0 (10) van de timer.",
         {
            {"27256","U27,U47"},
            {"28S42","U72"},
            {"4069","U108"},
            {"41256","U2,U3,U8,U9,U14,U15,U20,U21,U24,U25,U29,U30,U34,U35,U40,U41,U44,U45"},
            {"7407","U116"},
            {"74ALS00","U94,U120"},
            {"74ALS02","U91,U99"},
            {"74ALS04","U81,U107,U121"},
            {"74ALS08","U110"},
            {"74ALS10","U98"},
            {"74ALS138","U123"},
            {"74ALS175","U127"},
            {"74ALS244","U49,U75,U128"},
            {"74ALS245","U5,U11,U38,U48,U65,U66,U102,U113"},
            {"74ALS27","U84"},
            {"74ALS573","U56,U60,U64,U73,U101,U112"},
            {"74ALS74","U68,U90,U104,U105,U106,U109,U118"},
            {"74F00","U96"},
            {"74F08","U59,U92"},
            {"74F10","U53,U58,U97"},
            {"74F11","U70"},
            {"74F139","U71"},
            {"74F153","U132"},
            {"74F158","U54,U55"},
            {"74F174","U93,U119"},
            {"74F175","U95,U100"},
            {"74F20","U63"},
            {"74F257","U129"},
            {"74F280","U6,U12"},
            {"74F32","U80"},
            {"74F74","U51,U77,U86"},
            {"74LS112","U88"},
            {"74LS125A","U79"},
            {"74LS245","U89"},
            {"74LS51","U69,U85"},
            {"74LS590","U32"},
            {"74LS612","U124"},
            {"74LS646","U67"},
            {"74S288","U115"},
            {"74S51","U62,U78"},
            {"80286","U74"},
            {"80287","U76"},
            {"8042","U126"},
            {"82284","U82"},
            {"82288","U83"},
            {"8237","U111,U122"},
            {"8254","U103"},
            {"8259A","U114,U125"},
            {"8284","U18"},
            {"HAL16L8","U87,U130"},
            {"MC146818","U117"},
            {"PE21213","U61"},
            {"SN75477","U52"}
         },"8254",9,1.193182,0}),
        {"BBC Micro","Model B",{"6502","MC6845","6522","MC6850","74LS244","74LS245","74LS138"},
         "6502 · 37 ≈ 2 MHz",
         "6502 (40) · Reset laag bij inschakelen, daarna hoog.",
         "Controleer Φ2 (39). Verwacht hoge pulsen op SYNC (7) bij het ophalen van instructies.",
         {{"6502","IC1"},{"MC6845","IC2"},{"6522","IC3,IC69"}},"6502",37,2,0},
        {"Acorn Electron","Electron",{"6502","MK4164N","74LS245","74LS00","74LS04","74LS10","74LS27","74LS32","74LS74","74LS114","74LS138","74LS240","74LS244"},
         "6502 · 37 ≈ 2 / 1 MHz",
         "6502 (40) · Reset laag bij inschakelen, daarna hoog.",
         "Controleer Φ2 (39). Verwacht hoge pulsen op SYNC (7) bij het ophalen van instructies.",
         {},"6502",37,2,1},
        {"TRS-80","Model I",{"Z80","MK4116N","74LS157","74LS244","74LS32","74LS00","74LS04"},
         "Z80 · 6 ≈ 1,774 MHz",
         "Z80 (26) · Reset laag bij inschakelen, daarna hoog.",
         "Verwacht lage pulsen op /M1 (27) bij het ophalen van instructies en op /IORQ (20) bij I/O.",
         {},"Z80",6,1.774,0},
        located({"Tandy 1000","1000",{},
         "8253 · 9 ≈ 1,193182 MHz",
         "Start koud en controleer de timer na de BIOS-initialisatie.",
         "Na initialisatie verwacht je periodieke pulsen op OUT0 (10) van de timer.",
         {
            {"14529","U105"},
            {"7407","U24"},
            {"7416","U84"},
            {"74ALS253","U72,U73,U74,U75"},
            {"74F04","U5,U6,U44,U58"},
            {"74F109","U15,U16,U23,U37,U47"},
            {"74F161","U39"},
            {"74LS00","U92"},
            {"74LS02","U86"},
            {"74LS04","U1,U40,U107,U109,U111"},
            {"74LS05","U102"},
            {"74LS08","U22,U70,U78,U117"},
            {"74LS112","U30"},
            {"74LS125A","U110"},
            {"74LS138","U38,U79"},
            {"74LS14","U85"},
            {"74LS153","U90"},
            {"74LS157","U89"},
            {"74LS161","U31"},
            {"74LS164","U91"},
            {"74LS174","U100,U106"},
            {"74LS195","U50"},
            {"74LS244","U13,U18,U42,U43,U59,U60,U82,U113"},
            {"74LS245","U14,U62,U97"},
            {"74LS273","U71,U99"},
            {"74LS32","U17,U51,U93,U98,U112"},
            {"74LS373","U36,U41,U57,U61"},
            {"74LS374","U35,U56"},
            {"74LS38","U83"},
            {"74LS74","U94,U104,U116"},
            {"74LS86","U77"},
            {"74S04","U29"},
            {"74S260","U81"},
            {"8041087","U108"},
            {"8088_Min_Mode","U64"},
            {"8253","U114"},
            {"8255A","U101"},
            {"8259A","U63"},
            {"8284","U45"},
            {"82S153","U46,U53,U80,U103"},
            {"FDC9216","U69"},
            {"LM339","U119"},
            {"LM386","U118"},
            {"MC6845","U88"},
            {"MK4164N","U11,U12,U25,U26,U27,U28,U33,U34,U48,U49,U54,U55,U65,U66,U67,U68"},
            {"SN76496","U96"},
            {"Tandy-128K-ROM","U9,U10"},
            {"Tandy-Video-Array","U76"},
            {"uPD765A","U52"}
         },"8253",9,1.193182,0}),
        {"Commodore 64","C64C · 250469 Rev. A",{"6526","74LS08","251913-01","901225-01","8500","8562","8565","8580","41464","4066","8701","7404","251715","2114"},
         "8500 · Φ0 (1) ≈ 0,985 MHz PAL / 1,023 MHz NTSC.",
         "Meet bij inschakelen op de 8500. /RES (40) gaat van laag naar hoog.",
         "Controleer /CASRAM op U8 (22) en vergelijk de datalijnen van U10 en U11.",
         {{"6526","U1,U2"},{"74LS08","U3"},{"251913-01","U4"},{"901225-01","U5"},{"8500","U6"},{"8562","U7"},{"8565","U7"},{"8580","U9"},{"41464","U10,U11"},{"4066","U18,U21"},{"8701","U20"},{"7404","U22,U23"},{"251715","U8"},{"2114","U19"}},"8500",1,0.985,1.023},
        {"Commodore 64","C64C · 250469 Rev. B",{"6526","74LS08","251913-01","901225-01","8500","8562","8565","8580","41464","4066","8701","7404","252535"},
         "8500 · Φ0 (1) ≈ 0,985 MHz PAL / 1,023 MHz NTSC.",
         "Meet bij inschakelen op de 8500. /RES (40) gaat van laag naar hoog.",
         "Controleer /CASRAM op U8 (22) en vergelijk de datalijnen van U10 en U11.",
         {{"6526","U1,U2"},{"74LS08","U3"},{"251913-01","U4"},{"901225-01","U5"},{"8500","U6"},{"8562","U7"},{"8565","U7"},{"8580","U9"},{"41464","U10,U11"},{"4066","U18,U21"},{"8701","U20"},{"7404","U22,U23"},{"252535","U8"}},"8500",1,0.985,1.023},
        {"Commodore 64","SX-64 · CPU",{"6526","6510","6581","906114-01","2114","6567","6569","74LS257","74LS258","74LS373","MK4164N","74LS139","901226-01","901225-01","4066"},
         "6510 · Φ0 (1) ≈ 0,985 MHz PAL / 1,023 MHz NTSC.",
         "Meet bij inschakelen op de 6510. /RES (40) gaat van laag naar hoog.",
         "Controleer Φ2 (39) en de databus. De SX-64 heeft een eigen KERNAL. Test de drive afzonderlijk.",
         {{"6510","UD7"},{"6581","UE3"},{"906114-01","UE4"},{"2114","UE7"},{"6567","UF4"},{"6569","UF4"},{"74LS257","UA3,UB3"},{"74LS258","UB1"},{"74LS373","UB2"},{"MK4164N","UA4,UA5,UA6,UA7,UB4,UB5,UB6,UB7"},{"74LS139","UC1"},{"901226-01","UD4"},{"901225-01","UD1"},{"4066","UG6"}},"6510",1,0.985,1.023},
        {"Commodore MAX","MAX Machine",{"6510","6526","6581","2114"},
         "6510 · Φ0 (1) ≈ 1,023 MHz NTSC.",
         "Meet bij inschakelen op de 6510. /RES (40) gaat van laag naar hoog.",
         "Start met een geschikte MAX-cartridge. Controleer Φ2 (39) en leesactiviteit op de cartridgebus.",
         {},"6510",1,1.023,0},
        {"Commodore 128","C128D",{"8502","Z80","6526","6581","8721","8722","8564","8566","8563","4416","8701","251913-01","MK4164N","74LS257","74LS373","4066","74LS138","74LS08","74LS244","74LS14","74LS00"},
         "8502 · 1 ≈ 1 / 2 MHz",
         "8502 (40) · Reset laag bij inschakelen, daarna hoog.",
         "Controleer na de Z80-start de 8502-bus. Meet bij uitval van alleen 80 kolommen /RAS (47) op de 8563.",
         {{"6526","U1,U4"},{"4066","U2,U20"},{"74LS138","U3"},{"6581","U5"},{"8502","U6"},{"8722","U7"},{"74LS08","U8"},{"Z80","U10"},{"8721","U11"},{"74LS373","U12"},{"74LS244","U13,U24"},{"74LS257","U14,U15,U26"},{"74LS14","U16"},{"8564","U21"},{"8566","U21"},{"8563","U22"},{"4416","U23,U25"},{"8701","U28"},{"74LS00","U31"},{"251913-01","U32"},{"MK4164N","U38,U39,U40,U41,U42,U43,U44,U45,U46,U47,U48,U49,U50,U51,U52,U53"}},"8502",1,1,2},
        {"Commodore 128","C128DCR · 250477",{"6526","4066","74LS138","8580","8502","8722","Z80","8721","8564","8566","4464","8701"},
         "8502 · 1 ≈ 1 / 2 MHz",
         "8502 (40) · Reset laag bij inschakelen, daarna hoog.",
         "Controleer de MMU op U7 en /CAS0 (12). De 80-kolommenchip op U22 is een 8568.",
         {{"6526","U1,U4"},{"4066","U2,U20"},{"74LS138","U3"},{"8580","U5"},{"8502","U6"},{"8722","U7"},{"Z80","U10"},{"8721","U11"},{"8564","U21"},{"8566","U21"},{"4464","U23,U25"},{"8701","U28"}},"8502",1,1,2},
        {"Commodore Amiga","A1000",{"MC68000P","8362","8364","8520","MK4164N"},
         "68000 · CLK (15) ≈ 7,09 MHz PAL / 7,16 MHz NTSC.",
         "Druk Ctrl en beide Amiga-toetsen in. Na reset moeten /RESET (18) en /HALT (17) op de 68000 hoog zijn.",
         "Controleer /AS (6) op de 68000 en de CCK-ingang (28) van Paula.",
         {},"MC68000P",15,7.09,7.16},
        {"Commodore Amiga","A2000 Rev. 6",{"MC68000P","8362","8364","8372A","5719","8520","44256"},
         "68000 · CLK (15) ≈ 7,09 MHz PAL / 7,16 MHz NTSC.",
         "Druk Ctrl en beide Amiga-toetsen in. Na reset moeten /RESET (18) en /HALT (17) op de 68000 hoog zijn.",
         "Controleer /AS (6) op de 68000 en de CCK-ingang (28) van Paula.",
         {},"MC68000P",15,7.09,7.16},
        {"Commodore Amiga","CDTV",{"MC68000P","8362","8364","8372A","5719","8520"},
         "68000 · CLK (15) ≈ 7,09 MHz PAL / 7,16 MHz NTSC.",
         "Druk Ctrl en beide Amiga-toetsen in. Na reset moeten /RESET (18) en /HALT (17) op de 68000 hoog zijn.",
         "Controleer /AS (6) op de 68000 en de CCK-ingang (28) van Paula.",
         {},"MC68000P",15,7.09,7.16},
        {"Commodore Amiga","A3000",{"8372B","8520","8364","8373","FAT-BUSTER","RAMSEY"},
         "8372B · 7MHz (38) ≈ 7,09 MHz PAL / 7,16 MHz NTSC.",
         "8372B (16) · Reset laag bij inschakelen, daarna hoog.",
         "Controleer /RAS (57) op Agnus voor chip-RAM. Controleer bij problemen met Fast RAM de RAS-lijnen op Ramsey.",
         {{"8372B","U205"},{"8520","U300,U350"},{"8364","U400"},{"8373","U450"},{"FAT-BUSTER","U700"},{"RAMSEY","U890"}},"8372B",38,7.09,7.16},
        {"Commodore Amiga","A4000",{"8374","4203","8364PL","8520PL","FAT-BUSTER","RAMSEY"},
         "8374 · 38 ≈ 7,09 / 7,16 MHz",
         "8374 (16) · Reset laag bij inschakelen, daarna hoog.",
         "Controleer /RAS (57) op Alice. Vergelijk op Buster de signalen /AS (9) en /DTACK (20).",
         {{"8374","U211"},{"4203","U450"},{"8364PL","U400"},{"8520PL","U300,U350"},{"FAT-BUSTER","U700"},{"RAMSEY","U890"}},"8374",38,7.09,7.16},
        {"Commodore Amiga","CD32",{"8374","8364PL","4203"},
         "8374 · 38 ≈ 7,09 / 7,16 MHz",
         "8374 (16) · Reset laag bij inschakelen, daarna hoog.",
         "Controleer /RAS (57) op Alice en CCK (31) op Paula. De CD32 gebruikt Akiko voor de cd-interface.",
         {{"8374","U2"},{"8364PL","U3"},{"4203","U4"}},"8374",38,7.09,7.16},
        {"ZX80","ZX80",{"Z80","2114","74LS373","74LS157","74LS165","74LS365","74LS00","74LS04","74LS05","74LS10","74LS32","74LS74","74LS86"},
         "Z80 · 6 ≈ 3,25 MHz",
         "Z80 (26) · Reset laag bij inschakelen, daarna hoog.",
         "Controleer /M1 (27) en /RFSH (28) bij beeldopbouw. De ZX80 gebruikt losse TTL-logica.",
         {{"Z80","IC1"},{"2114","IC3,IC4"},{"74LS373","IC5"},{"74LS157","IC6,IC7,IC8"},{"74LS165","IC9"},{"74LS365","IC10"},{"74LS00","IC11,IC12"},{"74LS04","IC13"},{"74LS05","IC14,IC15"},{"74LS10","IC16"},{"74LS32","IC17"},{"74LS74","IC18,IC19"},{"74LS86","IC20"}},"Z80",6,3.25,0},
        spectrum48("16K",SpectrumIssue::All),
        located({"ZX Spectrum","+2",{},
         "Z80 · 6 ≈ 3,5469 MHz",
         "Z80 (26) · Reset laag bij inschakelen, daarna hoog.",
         "Controleer bij de grijze +2 de klok (15) en BDIR (18) op de AY-3-8912 tijdens geluidsweergave.",
         {
            {"Z80","IC9"},{"7C001","IC14"},{"27256","IC8"},
            {"MK4164N","IC17,IC18,IC19,IC20,IC21,IC22,IC23,IC24,IC25,IC26,IC27,IC28,IC29,IC30,IC31,IC32"},{"74LS157","IC16"},{"74LS04","IC15"},
            {"74LS174","IC6"},{"74F74","IC13"},{"74HCU04","IC12"},
            {"AY-3-8912","IC4"},{"ZX8401","IC10"},{"MC1488","IC3"},
            {"MC1489","IC5"}
         },"Z80",6,3.5469,0}),
        located({"ZX Spectrum","+2A",{},
         "Z80 · 6 ≈ 3,5469 MHz",
         "Z80 (26) · Reset laag bij inschakelen, daarna hoog.",
         "Vergelijk de RAM-activiteit op IC3–IC6. Controleer bij geluidsuitval de klok (15) van IC11.",
         {
            {"Z80","IC2"},{"4464","IC3,IC4,IC5,IC6"},{"AY-3-8912","IC11"},
            {"MC1488","IC12"},{"MC1489","IC13"},{"74HCU04","IC15"}
         },"Z80",6,3.5469,0}),
        located({"ZX Spectrum","+2B",{},
         "Z80 · 6 ≈ 3,5469 MHz",
         "Z80 (26) · Reset laag bij inschakelen, daarna hoog.",
         "Vergelijk de RAM-activiteit op IC3–IC6. Controleer bij geluidsuitval de klok (15) van IC11.",
         {
            {"Z80","IC2"},{"4464","IC3,IC4,IC5,IC6"},{"AY-3-8912","IC11"},
            {"MC1488","IC12"},{"MC1489","IC13"},{"74HCU04","IC15"}
         },"Z80",6,3.5469,0}),
        located({"ZX Spectrum","+3",{},
         "Z80 · 6 ≈ 3,5469 MHz",
         "Z80 (26) · Reset laag bij inschakelen, daarna hoog.",
         "Zoek bij schijfgebruik pulsen op /IORQ (20) en /RD (21) van de Z80. Controleer daarna IC16.",
         {
            {"Z80","IC2"},{"4464","IC3,IC4,IC5,IC6"},{"AY-3-8912","IC11"},
            {"uPD765A","IC16"},{"MC1488","IC12"},{"MC1489","IC13"},
            {"74HCU04","IC15"}
         },"Z80",6,3.5469,0}),
        {"Sinclair QL","QL",{"MC68008P","MK4164N"},
         "MC68008P · CLK (34) ≈ 7,5 MHz",
         "MC68008P (37) · Reset laag bij inschakelen, daarna hoog.",
         "Controleer /AS (28) en /DTACK (31) op de 68008 tijdens een buscyclus.",
         {},"MC68008P",34,7.5,0},
        {"Atari","400 · 6502B",{"6502","ANTIC","POKEY","6520","MK4116N"},
         "6502B · Φ0 (37) ≈ 1,79 MHz NTSC.",
         "Gebruik RESET of Ctrl+RESET volgens het toetsenbord. /RES (40) op de 6502 wordt laag en keert terug naar hoog.",
         "Controleer Φ2 (39) en de ANTIC-klok. Bij deze vroege NTSC-print verzorgt externe logica de busstop.",
         {},"6502",37,1.79,0},
        {"Atari","400 · SALLY",{"6502C SALLY","ANTIC","POKEY","GTIA","6520","MK4116N"},
         "SALLY · Φ0 (37) ≈ 1,773 MHz PAL / 1,790 MHz NTSC.",
         "Meet bij inschakelen op SALLY. /RES (40) gaat van laag naar hoog.",
         "Bij DMA trekt ANTIC /HALT (35 op SALLY) kort laag. Controleer ook R/W (36) op schrijfactiviteit.",
         {},"6502C SALLY",37,1.773,1.79},
        {"Atari","800 · 6502B",{"6502","ANTIC","POKEY","6520","MK4116N"},
         "6502B · Φ0 (37) ≈ 1,79 MHz NTSC.",
         "Gebruik RESET of Ctrl+RESET volgens het toetsenbord. /RES (40) op de 6502 wordt laag en keert terug naar hoog.",
         "Controleer Φ2 (39) en de ANTIC-klok. Bij deze vroege NTSC-print verzorgt externe logica de busstop.",
         {},"6502",37,1.79,0},
        {"Atari","800 · SALLY",{"6502C SALLY","ANTIC","POKEY","GTIA","6520","MK4116N"},
         "SALLY · Φ0 (37) ≈ 1,773 MHz PAL / 1,790 MHz NTSC.",
         "Meet bij inschakelen op SALLY. /RES (40) gaat van laag naar hoog.",
         "Bij DMA trekt ANTIC /HALT (35 op SALLY) kort laag. Controleer ook R/W (36) op schrijfactiviteit.",
         {},"6502C SALLY",37,1.773,1.79},
        {"Atari","600XL",{"6502C SALLY","ANTIC","POKEY","GTIA","6520","4416"},
         "SALLY · Φ0 (37) ≈ 1,773 MHz PAL / 1,790 MHz NTSC.",
         "Meet bij inschakelen op SALLY. /RES (40) gaat van laag naar hoog.",
         "Bij DMA trekt ANTIC /HALT (35 op SALLY) kort laag. Controleer ook R/W (36) op schrijfactiviteit.",
         {},"6502C SALLY",37,1.773,1.79},
        {"Atari","1200XL",{"6502C SALLY","ANTIC","POKEY","GTIA","6520","MK4164N"},
         "SALLY · Φ0 (37) ≈ 1,773 MHz PAL / 1,790 MHz NTSC.",
         "Meet bij inschakelen op SALLY. /RES (40) gaat van laag naar hoog.",
         "Bij DMA trekt ANTIC /HALT (35 op SALLY) kort laag. Controleer ook R/W (36) op schrijfactiviteit.",
         {},"6502C SALLY",37,1.773,1.79},
        {"Atari","65XE",{"6502C SALLY","ANTIC","POKEY","GTIA","6520","FREDDIE","MK4164N","4464"},
         "SALLY · Φ0 (37) ≈ 1,773 MHz PAL / 1,790 MHz NTSC.",
         "Meet bij inschakelen op SALLY. /RES (40) gaat van laag naar hoog.",
         "Bij DMA trekt ANTIC /HALT (35 op SALLY) kort laag. Controleer ook R/W (36) op schrijfactiviteit.",
         {},"6502C SALLY",37,1.773,1.79},
        {"Atari","800XE",{"6502C SALLY","ANTIC","POKEY","GTIA","6520","FREDDIE","4464"},
         "SALLY · Φ0 (37) ≈ 1,773 MHz PAL / 1,790 MHz NTSC.",
         "Meet bij inschakelen op SALLY. /RES (40) gaat van laag naar hoog.",
         "Bij DMA trekt ANTIC /HALT (35 op SALLY) kort laag. Controleer ook R/W (36) op schrijfactiviteit.",
         {},"6502C SALLY",37,1.773,1.79},
        {"Atari","XEGS",{"6502C SALLY","ANTIC","POKEY","GTIA","6520","FREDDIE","4464"},
         "SALLY · Φ0 (37) ≈ 1,773 MHz PAL / 1,790 MHz NTSC.",
         "Meet bij inschakelen op SALLY. /RES (40) gaat van laag naar hoog.",
         "Bij DMA trekt ANTIC /HALT (35 op SALLY) kort laag. Controleer ook R/W (36) op schrijfactiviteit.",
         {},"6502C SALLY",37,1.773,1.79},
        {"Atari ST","520ST",{"MC68000P","MC68901","MC6850","YM2149","WD1772","C025912","C025913","C025914","C025915","41256"},
         "MC68000P · 15 ≈ 8 MHz",
         "MC68000P (18) · Reset laag bij inschakelen, daarna hoog.",
         "Verwacht lage pulsen op /AS (6) van de 68000 bij busverkeer.",
         {},"MC68000P",15,8,0},
        {"Atari ST","Mega ST",{"MC68000P","MC68901","MC6850","YM2149","WD1772","C025912","C025913","C025914","C025915"},
         "MC68000P · 15 ≈ 8 MHz",
         "MC68000P (18) · Reset laag bij inschakelen, daarna hoog.",
         "Controleer /AS (6) van de 68000 en de 2 MHz-uitgang van GLUE (54) naar de PSG.",
         {},"MC68000P",15,8,0},
        {"Atari STE","Mega STE",{"YM2149","MC6850","WD1772"},
         "YM2149 · 22 ≈ 2 MHz",
         "YM2149 (23) · Reset laag bij inschakelen, daarna hoog.",
         "Controleer of de PSG-klok (22) blijft lopen bij wisseling tussen 8 en 16 MHz.",
         {},"YM2149",22,2,0},
        {"Atari TT","TT030",{"YM2149","MC6850","WD1772"},
         "YM2149 · 22 ≈ 2 MHz",
         "YM2149 (23) · Reset laag bij inschakelen, daarna hoog.",
         "Meet de PSG-klok, niet de 32 MHz CPU-klok. Controleer bij MIDI-problemen ook Rx_CLK (3) op de 6850.",
         {},"YM2149",22,2,0},
        {"Atari Falcon","Falcon030",{"MC68901FN","MC6850"},
         "MC68901FN · CLK (39) ≈ 4 MHz",
         "MC68901FN (24) · Reset laag bij inschakelen, daarna hoog.",
         "Controleer /IRQ (36) op de MFP bij interruptverkeer. De timerklok is een apart signaal.",
         {{"MC68901FN","U31"},{"MC6850","U24,U52"}},"MC68901FN",39,4,0},
        {"MSX","Philips VG-8020",{"Z80","TMS9929A","MK4164N","AY-3-8910","8255A"},
         "Z80 · CLK (6) ≈ 3,579545 MHz.",
         "Meet tijdens inschakelen op de Z80. /RESET (26) gaat van laag naar hoog.",
         "Controleer /IORQ (20) en /WR (22) bij VDP-toegang. Controleer de VDP-versie op de print.",
         {},"Z80",6,3.579545,0},
        located({"MSX","Philips VG-8235",{},
         "Z80 · 6 ≈ 3,579545 MHz",
         "Z80 (26) · Reset laag bij inschakelen, daarna hoog.",
         "Controleer /RAS (62) op de V9938 en /IORQ (20) op de Z80 bij I/O.",
         {
            {"74LS175","U2,U29"},{"WD1793","U3"},{"74LS368","U5"},
            {"74LS138","U6,U33"},{"74LS20","U7"},{"74LS139","U8"},
            {"74LS32","U10,U12"},{"74LS08","U11"},{"74LS04","U13"},
            {"4464","U14,U15,U16,U17,U44,U45,U46,U47"},{"7438","U18,U19"},{"74LS74","U20"},
            {"74LS125","U21"},{"74LS244","U22"},{"74LS670","U23"},
            {"74LS157","U24,U42,U43"},{"V9938","U25"},{"74LS367","U26,U35,U36,U37"},
            {"74LS14","U27"},{"74LS145","U28"},{"74LS00","U30"},
            {"74LS133","U31"},{"74LS30","U32"},{"74LS245","U34"},
            {"Z80","U38"},{"74LS86","U102"}
         },"Z80",6,3.579545,0}),
        located({"MSX","Philips NMS 8250",{},
         "Z80 · 6 ≈ 3,579545 MHz",
         "Z80 (26) · Reset laag bij inschakelen, daarna hoog.",
         "Controleer /RAS (62) op IC106. Zoek bij schijftoegang lage pulsen op /CS (3) van IC153.",
         {
            {"Z80","IC145"},{"V9938","IC106"},{"WD2793","IC153"},
            {"41464","IC102,IC103,IC104,IC105,IC133,IC134,IC135,IC136"},{"74LS04","IC110,IC114,IC121,IC163"},{"74LS32","IC111,IC124,IC137,IC155,IC175,IC180,IC181"},
            {"74LS30","IC115,IC123"},{"74HC04","IC116"},{"74LS20","IC125"},
            {"74LS138","IC126,IC127"},{"74HC133","IC128"},{"74LS367","IC130,IC132,IC138,IC144,IC148,IC156,IC165,IC167,IC168,IC169,IC170"},
            {"74LS125","IC131"},{"74LS175","IC139,IC171"},{"74LS14","IC140"},
            {"74LS10","IC141"},{"7438","IC142,IC164"},{"74LS08","IC143"},
            {"74LS157","IC146,IC147,IC150"},{"74LS670","IC149"},{"74LS74","IC151,IC152"},
            {"74LS00","IC157"},{"74LS139","IC159"},{"74LS243","IC161"},
            {"74LS245","IC166"},{"74LS173","IC172"}
         },"Z80",6,3.579545,0}),
        located({"MSX","Philips NMS 8255",{},
         "Z80 · 6 ≈ 3,579545 MHz",
         "Z80 (26) · Reset laag bij inschakelen, daarna hoog.",
         "Controleer /RAS (62) op IC106. Zoek bij schijftoegang lage pulsen op /CS (3) van IC153.",
         {
            {"Z80","IC145"},{"V9938","IC106"},{"WD2793","IC153"},
            {"41464","IC102,IC103,IC104,IC105,IC133,IC134,IC135,IC136"},{"74LS04","IC110,IC114,IC121,IC163"},{"74LS32","IC111,IC124,IC137,IC155,IC175,IC180,IC181"},
            {"74LS30","IC115,IC123"},{"74HC04","IC116"},{"74LS20","IC125"},
            {"74LS138","IC126,IC127"},{"74HC133","IC128"},{"74LS367","IC130,IC132,IC138,IC144,IC148,IC156,IC165,IC167,IC168,IC169,IC170"},
            {"74LS125","IC131"},{"74LS175","IC139,IC171"},{"74LS14","IC140"},
            {"74LS10","IC141"},{"7438","IC142,IC164"},{"74LS08","IC143"},
            {"74LS157","IC146,IC147,IC150"},{"74LS670","IC149"},{"74LS74","IC151,IC152"},
            {"74LS00","IC157"},{"74LS139","IC159"},{"74LS243","IC161"},
            {"74LS245","IC166"},{"74LS173","IC172"}
         },"Z80",6,3.579545,0}),
        {"MSX","Philips NMS 8280",{"Z80","V9938","WD2793","41464"},
         "Z80 · 6 ≈ 3,579545 MHz",
         "Z80 (26) · Reset laag bij inschakelen, daarna hoog.",
         "Controleer /RAS (62) en de videosynchronisatie van de V9938 vóór de mengtrap.",
         {{"Z80","IC145"},{"V9938","IC106"},{"WD2793","IC153"},{"41464","IC102,IC103,IC104,IC105,IC133,IC134,IC135,IC136"}},"Z80",6,3.579545,0},
        {"MSX","Panasonic FS-A1ST · turbo R",{"V9958","YM2413","41464"},
         "YM2413 · XIN (8) ≈ 3,579545 MHz",
         "YM2413 · /IC (13) laag bij reset, daarna hoog.",
         "Controleer /CS (12) en /WE (11) bij FM-weergave. De R800 gebruikt een andere klok dan de OPLL.",
         {},"YM2413",8,3.579545,0},
        {"MSX","Panasonic FS-A1GT · turbo R",{"V9958","YM2413","41464"},
         "YM2413 · XIN (8) ≈ 3,579545 MHz",
         "YM2413 · /IC (13) laag bij reset, daarna hoog.",
         "Controleer /CS (12) en /WE (11) bij FM-weergave. De R800 gebruikt een andere klok dan de OPLL.",
         {},"YM2413",8,3.579545,0}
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

inline bool retroPc(const QString &family)
{
    return family=="IBM PC" || family=="IBM XT" || family=="IBM AT" || family=="Tandy 1000";
}
inline QString series(const QString &id)
{
    if (id=="4203" || id=="741") return {};
    const int start=id.startsWith("SN74") || id.startsWith("MC74") ? 2 : 0;
    if (id.mid(start,2)=="74" && id.size()>start+2) {
        int end=start+2;
        while (end<id.size() && id[end].isLetter()) ++end;
        if (end<id.size() && id[end].isDigit())
            return end==start+2 ? QStringLiteral("74xx") : id.mid(start,end-start);
    }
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
    if (id=="M3732") return "MSM3732 OKI DRAM RAM";
    if (id=="4532") return "TMS4532 TI DRAM RAM";
    if (id=="ZX8401") return "ZX84/01 ULA2";
    if (id=="8255A") return "PPI";
    if (id=="AY-3-8910") return "PSG";
    if (id=="TMS9918A" || id=="TMS9928A") return "VDP";
    if (id=="6532") return "RIOT";
    return {};
}
}
