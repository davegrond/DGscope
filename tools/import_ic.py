"""Rebuild with Python 3 and PyYAML from the snapshots in data/ic/README.md."""
import html
import json
import re
import sys
from pathlib import Path
from urllib.parse import urlsplit
import yaml

base, chips, retro = map(Path, sys.argv[1:])
out = Path("data/ic")
out.mkdir(parents=True, exist_ok=True)
parts = {}
# Known English manufacturer documentation and distributors only.
domains = set("""
pe1abr.nl cygnus.speccy.cz wakamatsu.co.jp minuszerodegrees.net lo-tech.co.uk spectrumforeveryone.com tautec-electronics.de amigawiki.org cselettronica.com valoroso.it 8bitclub.com alldatasheet.com allegromicro.com amiga.net.au ams.com analog.com atarimania.com
atmel.com bitsavers.trailing-edge.com blog.3b2.sk broadcom.com datasheet.datasheetarchive.com
digikey.com digikey.de diodes.com espressif.com fairchildsemi.com farnell.com
files.serialport.org ftdichip.com ftp.whtech.com ftpmirror.your.org hansotten.file-hunter.com
hardwarecomputerist.atariverse.com hd.retrorewind.ca holtek.com hxc2001.com infineon.com
intel.com issi.com linear.com littelfuse.com map.grauw.nl markfixesstuff.com maximintegrated.com
mccsemi.com media.digikey.com microchip.com microsemi.com monolithicpower.com mouser.be
mouser.co.uk mouser.com mouser.de mouser.eu mouser.fr mouser.nl myoldcomputer.nl nexperia.com
nxp.com onsemi.com peacockmedia.software renesas.com retro-bobbel.de richardhess.com rohm.com
silabs.com sinclair.wiki.zxnet.co.uk skoe.de skyworksinc.com smiggy.com st.com
statics.cirrus.com texas-instruments.com ti.com toshiba.com toshiba.semicon-storage.com
vintageapple.org vishay.com westerndesigncenter.com winbond.com www.amigawiki.org
www.ardent-tool.com www.atarimania.com www.atarimax.com www.commodore.ca www.cypress.com
www.dinoboards.com.au www.dosdays.co.uk www.hxc2001.com www.opencbm.org www.ti.com
www.vgamuseum.info www.zimmers.net zilog.com
""".split())
def link(url):
    u = urlsplit(url)
    host = u.hostname or ""
    if (u.scheme in ("https", "http") and not u.username
            and any(host == d or host.endswith("." + d) for d in domains)
            and not re.search(r"/(cn|zh|jp|ja|fr|ko|ru|es)/|\.fr$|://(cn|jp|fr)\.", url, re.I)):
        return "https://" + url.split("://", 1)[1]
    return ""

def save(name, package, desc, url, pins, group, src):
    n = len(pins)
    if n < 4 or (n > 64 and not (package == 'PLCC' and n in (68, 84))) or n % 2 or set(pins) != set(range(1, n+1)):
        return
    if not package or any(not p for p in pins.values()):
        return
    row = [name, package + "-" + str(n), desc, link(url), [pins[i] for i in range(1,n+1)], group, src]
    key = (name.upper(), row[1])
    if key not in parts or (row[3] and not parts[key][3]):
        parts[key] = row

def label(s):
    s = html.unescape(s)
    return re.sub(r"~\{([^{}]*)\}", r"/\1", s).replace("~", "/").strip()

def package(fp, filters):
    # Exclude bottom pads, staggered leads and parts with a different orientation.
    value = fp.split(":")[-1] if fp else filters
    for p in ("DIP","PDIP","SOIC","SO","SOP","SSOP","TSSOP","MSOP","VSSOP","TSOP-II","SOJ"):
        if re.search(r"(?:^| )"+p+r"(?=[*?_\d-])", value, re.I):
            return "DIP" if p == "PDIP" else p
    return ""

legacy = {}
for path in sorted(chips.glob("*.yaml")):
    try:
        data = yaml.load(path.read_text(encoding="utf8"), Loader=yaml.BaseLoader)
        if data.get("package") != "DIP":
            continue
        pins = {int(p["num"]):label(p["sym"]) for p in data["pins"]}
        if len(pins) != int(data["pincount"]):
            continue
        legacy[path.stem] = pins
        save(path.stem, "DIP", data["description"], data.get("datasheet",""), pins, "ChipDB", "C")
    except (ValueError, KeyError, TypeError, yaml.YAMLError):
        continue

for path in sorted(base.glob("*.kicad_sym")):
    group = path.stem
    if group.endswith("_IEEE") or not re.match(r"^(74|4xxx|Amplifier|Analog|Audio|Battery|Comparator|CPU|Clock|Converter|Driver|DSP|FPGA|GPU|Interface|Isolator|Logic|MCU|Memory|Motor|Multiplexer|Opto|Oscillator|Power|Reference|Regulator|RF|Sensor|Timer|Transistor_Array|Video)",group):
        continue
    known = {}
    for block in path.read_text(encoding="utf8").split('\n\t(symbol "')[1:]:
        name = block.split('"',1)[0]
        parent = re.search(r'\(extends "(.*?)"',block)
        props, pins = known.get(parent[1] if parent else "", ({},{}))
        props = {**props, **dict(re.findall(r'\(property "([^"]+)" "((?:[^"\\]|\\.)*)"',block))}
        if not parent:
            pins = {}
            for unit in block.split('\n\t\t(symbol "')[1:]:
                suffix = re.match(r'.*_(\d+)_(\d+)"',unit)
                if not suffix or suffix[2]=="2":
                    continue
                counts = {}
                for pin in unit.split('\n\t\t\t(pin ')[1:]:
                    num = re.search(r'\(number "([^"]+)"',pin)
                    text = re.search(r'\(name "([^"]+)"',pin)
                    if not num or not num[1].isdigit() or not text:
                        pins[-1] = ""
                        break
                    i = int(num[1])
                    role = pin.split()[0]
                    counts[role] = counts.get(role,0)+1
                    sym = label(text[1])
                    if sym == "/":
                        sym = {"input":"IN","output":"OUT","no_connect":"NC","bidirectional":"I/O"}.get(role,"")
                        if sym and sym != "NC":
                            sym += str(suffix[1])+"."+str(counts[role])
                    if i in pins and pins[i]!=sym:
                        pins[-1] = ""
                    pins[i] = sym
        known[name] = (props,pins)
        fp = props.get("Footprint","")
        pkg = package(fp,props.get("ki_fp_filters",""))
        if not pkg or re.search(r"EP|ExposedPad",fp) or props.get("Reference")!="U":
            continue
        count = re.match(r'^[A-Za-z]+-(\d+)(?:_|$)',fp.split(":")[-1])
        if count and int(count[1]) != len(pins):
            continue
        desc = props.get("Description","").replace('\\"','"')
        if group=="74xx":
            generic = re.sub(r"^74[A-Z]+(?=\d)", "74",name)
            ref = legacy.get(generic)
            if ref and set(ref)==set(pins) and any(re.match(r"^(IN|OUT)\d+\.",v) for v in pins.values()):
                pins = {n:ref[n] if re.match(r"^(IN|OUT)\d+\.",v) else v for n,v in pins.items()}
        save(name,pkg,desc,props.get("Datasheet",""),pins,group,"K")

# RetroLib 3 uses the KiCad 6 format. Only extract physical DIP layouts.
symbols = (retro/"65xx-library.kicad_sym").read_text(encoding="utf-8")
layouts = {}
for block in symbols.split('\n  (symbol "')[1:]:
    name = block.split('"', 1)[0]
    parent = re.search(r'\(extends "(.*?)"', block)
    props, pins = layouts[parent[1]] if parent else ({}, {})
    props = {**props, **dict(re.findall(r'\(property "([^"]+)" "([^"]*)"', block))}
    if not parent:
        pins = {}
        for pin in block.split('\n      (pin ')[1:]:
            num = int(re.search(r'\(number "(\d+)"', pin)[1])
            sym = label(re.search(r'\(name "([^"]+)"', pin)[1])
            assert num not in pins
            pins[num] = "NC" if pin.startswith("no_connect ") else sym
    layouts[name] = props, pins
    dip = re.match(r"Package_DIP:DIP-(\d+)_", props["Footprint"])
    if not dip or name in ("6522", "6581"):
        continue
    assert len(pins) == int(dip[1]), name
    part = re.sub(r"xP$", "", name)
    url = props["Datasheet"]
    if re.fullmatch(r"650[2-8]|651[2-5]|652[035]|6532|656[0-3]-[0-3]01", part):
        url = "https://www.zimmers.net/anonftp/pub/cbm/documents/chipdata/Commodore_Component_Data_Catalog_1981.pdf"
    if part in ("6510", "6526"):
        url = "https://www.commodore.ca/wp-content/uploads/2018/11/c64-programmers_reference_guide-07-appendices.pdf"
    if part == "6567":
        url = "https://www.zimmers.net/anonftp/pub/cbm/documents/chipdata/6567_vicII_preliminary.pdf"
    save(part, "DIP", props["ki_description"], url, pins, "Retro", "R")

# Common two-row parts, physical pins in counter-clockwise order.
def dip(name, group, desc, labels, url=""):
    assert not any(key[0] == name.upper() for key in parts), name
    save(name, "DIP", desc, url, dict(enumerate(labels.split(), 1)), group, "D")

for code in ("125","126"):
    dip("74LS"+code+"A","74xx","Quad tri-state bus buffer",
        " ".join(legacy["74"+code][i] for i in range(1,15)),
        "https://www.ti.com/lit/ds/symlink/sn74ls126a.pdf")
dip("2114", "Memory_RAM", "1K x 4 static RAM", "A6 A5 A4 A3 A0 A1 A2 /CS GND /WE IO4 IO3 IO2 IO1 A9 A8 A7 VCC")
dip("6116", "Memory_RAM", "2K x 8 static RAM", "A7 A6 A5 A4 A3 A2 A1 A0 IO0 IO1 IO2 GND IO3 IO4 IO5 IO6 IO7 /CS A10 /OE /WE A9 A8 VCC")
for part in ("4N25", "4N26", "4N27", "4N28", "4N35", "4N36", "4N37"):
    dip(part, "Isolator", "Phototransistor optocoupler with base", "A K NC E C B",
        "https://www.vishay.com/docs/"+("83725/4n25" if part.startswith("4N2") else "81181/4n35")+".pdf")
for part in ("PC817", "EL817"):
    dip(part, "Isolator", "Phototransistor optocoupler", "A K E C")
for code in ("161", "163", "393"):
    dip("74HC"+code, "74xx", "Dual 4-bit binary counter" if code=="393" else "Synchronous 4-bit binary counter",
        "1/CP 1MR 1Q0 1Q1 1Q2 1Q3 GND 2Q3 2Q2 2Q1 2Q0 2MR 2/CP VCC" if code=="393"
        else "/MR CP D0 D1 D2 D3 CEP GND /PE CET Q3 Q2 Q1 Q0 TC VCC",
        "https://www.ti.com/lit/ds/symlink/sn74hc"+code+".pdf")

# Computer-specific package drawings and board references (see data/ic/README.md).
c64 = "https://8bitclub.com/wp-content/uploads/2024/06/C64-C64C_Service_Manual_314001-03_1992_Mar.pdf"
amiga = "https://amiga.net.au/files/Tech_Amiga/Commodore_Amiga_500_Technical_Manual.pdf"
atari = "https://hardwarecomputerist.atariverse.com/media/pdf/manual/Atari%20800XL%20-%20Service%20%28Rev.%202%29.pdf"
zx = "https://sinclair.wiki.zxnet.co.uk/wiki/ZX_Spectrum_ULA"
dip("906114-01", "Retro", "Commodore 64 PLA address decoder",
    "FE/NC A13 A14 A15 /VA14 /CHAREN /HIRAM /LORAM /CAS /ROMH /ROML /IO /GRW VSS /CHARROM /KERNAL /BASIC /CASRAM /OE VA12 VA13 /GAME /EXROM R/W /AEC BA A12 VCC",
    "https://skoe.de/docs/c64-dissected/pla/c64_pla_dissected_a4ss.pdf#page=17")
for part, rom in [("901226-01","BASIC"), ("901227-03","KERNAL")]:
    dip(part, "Retro", "Commodore 64 " + rom + " ROM 2364, 8K x 8",
        "A7 A6 A5 A4 A3 A2 A1 A0 D0 D1 D2 GND D3 D4 D5 D6 D7 A11 A10 /CS A12 A9 A8 VCC", c64)
dip("8362", "Retro", "Amiga OCS Denise video",
    "D6 D5 D4 D3 D2 D1 D0 M1H M0H RGA8 RGA7 RGA6 RGA5 RGA4 RGA3 RGA2 RGA1 BST VCC R0 R1 R2 R3 B0 B1 B2 B3 G0 G1 G2 G3 NC ZD NC CLK CCK VSS M0V M1V D15 D14 D13 D12 D11 D10 D9 D8 D7", amiga+"#page=13")
dip("8364", "Retro", "Amiga Paula audio, floppy and serial",
    "D8 D7 D6 D5 D4 D3 D2 VSS D1 D0 /RES DMAL /IPL0 /IPL1 /IPL2 /INT2 /INT3 /INT6 RGA8 RGA7 RGA6 RGA5 RGA4 RGA3 RGA2 RGA1 VCC CCK CCKQ AUDB AUDA P0X P0Y AGND P1X P1Y /DKRD /DKWD /DKWE TXD RXD D15 D14 D13 D12 D11 D10 D9", amiga+"#page=15")
dip("5719", "Retro", "Amiga Gary system control",
    "GND1 /VPA DEL /DEB /KBRESET VCC1 /MTR DKWE /DKWD /LDS /UDS R/W /AS /BGACK /BLIT /SEL VCC2 /REGEN /BLISS /RAMEN /ROMEN /CLKRD /CLKWR GND2 /LATCH /CDAC CCKQ CCK /OVR OVL XRDY /EXRAM A17 A18 A19 A20 A21 A22 A23 GND3 /RST /HLT /DTACK DKWEB DKWDB MTRON MTRX VCC3", amiga+"#page=17")
dip("8520", "Retro", "Amiga CIA complex interface adapter",
    "VSS PA0 PA1 PA2 PA3 PA4 PA5 PA6 PA7 PB0 PB1 PB2 PB3 PB4 PB5 PB6 PB7 /PC TOD VCC /IRQ R/W /CS /FLAG Φ2 D7 D6 D5 D4 D3 D2 D1 D0 /RES RS3 RS2 RS1 RS0 SP CNT", amiga+"#page=19")
agnus = ("RD13 RD12 RD11 RD10 RD9 RD8 RD7 RD6 RD5 RD4 RD3 RD2 RD1 RD0 VCC /RST /INT3 DMAL /BLS /DBR RRW PRW /RGEN /AS /RAMEN "
         "RGA8 RGA7 RGA6 RGA5 RGA4 RGA3 RGA2 RGA1 28MHz XCLK /XCLKEN /CDAC 7MHz CCKQ CCK TEST VSS "
         "MA0 MA1 MA2 MA3 MA4 MA5 MA6 MA7 MA8 /LDS /UDS /CASL /CASU /RAS1 /RAS0 VSS A19 A1 A2 A3 A4 A5 A6 A7 A8 A9 A10 A11 A12 A13 A14 A15 A16 A17 A18 /LP /VSY /CSY /HSY VSS RD15 RD14").split()
for part, standard in [("8370","NTSC"),("8371","PAL")]:
    save(part, "PLCC", "Amiga Fat Agnus OCS " + standard, amiga+"#page=11", dict(enumerate(agnus,1)), "Retro", "D")
for part in ("5C102E", "5C112E", "6C001E"):
    dip(part,"Retro","ZX Spectrum 16K/48K ULA",
        "/CAS /WR /RD /WE A0 A1 A2 A3 A4 A5 A6 /INT VCC-L VCC-IO U V /Y D0 KB0 KB1 D1 D2 KB2 KB3 D3 KB4 D4 SOUND D5 D6 D7 CLK /IORQ /ROMCS /RAS A14 A15 /MREQ OSC GND",zx)
dip("6502C SALLY","Retro","Atari XL/XE modified CPU with HALT",
    "VSS RDY Φ1 /IRQ NC /NMI NC VCC A0 A1 A2 A3 A4 A5 A6 A7 A8 A9 A10 A11 VSS A12 A13 A14 A15 D7 D6 D5 D4 D3 D2 D1 D0 NC /HALT R/W Φ0 SO Φ2 /RES",atari+"#page=13")
dip("ANTIC","Retro","Atari 800XL display processor",
    "VSS AN0 AN1 /LP AN2 /RNMI /NMI /REF /HALT A3 A2 A1 A0 R/W RDY A10 A12 A13 A14 A15 VCC A11 A9 A8 A7 A6 A5 A4 Φ2 D0 D1 D2 D3 Φ0 FΦ0 /RST D7 D6 D5 D4",atari+"#page=14")
dip("GTIA","Retro","Atari 800XL graphics and television interface",
    "A1 A0 VSS D3 D2 D1 D0 T0 T1 T2 T3 S0 S1 S2 S3 PAL CADJ AN0 AN1 AN2 COL LUM0 LUM1 LUM2 CSYNC /HALT VCC OSC FΦ0 Φ2 LUM3 /CS R/W D7 D6 D5 D4 A4 A3 A2",atari+"#page=15")
dip("POKEY","Retro","Atari 800XL audio, keyboard and serial I/O",
    "VSS D3 D4 D5 D6 D7 Φ2 P6 P7 P4 P5 P2 P3 P0 P1 /KR2 VCC /K5 /K4 /K3 /K2 /K1 /K0 SID /KR1 BCLK ACLK SOD /IRQ /CS0 CS1 R/W A3 A2 A1 A0 AUDIO D0 D1 D2",atari+"#page=16")

# Reconcile common devices against manufacturer package drawings.
for code, gate in (("08","AND"),("32","OR")):
    save("74HC"+code, "DIP", "Quad 2-input "+gate+" gate",
         "https://www.ti.com/lit/ds/symlink/sn74hc"+code+".pdf", legacy["74"+code], "74xx", "C")
parts.pop(("Z80","DIP-40"), None)  # ChipDB interchanges data bits 3 and 5.
# Pin assignments transcribed from the individual references in retro.tsv.
for entry in (out/"retro.tsv").read_text(encoding="utf-8").splitlines():
    names, body, desc, reference, labels = entry.split("\t")
    assert link(reference) == reference, reference
    for name in names.split():
        package_pins = labels.split()
        assert not any(k[0]==name.upper() for k in parts), name
        save(name, body, desc, reference, dict(enumerate(package_pins,1)),
             "74xx" if name.startswith(("74LS","74S","74F","74ALS","7407","7416","7406","7438","74HC")) else "Retro", "D")
        assert (name.upper(),body+"-"+str(len(package_pins))) in parts, name

overrides = json.loads((out/"links.json").read_text(encoding="utf-8"))
for row in parts.values():
    name, pkg, _, url, labels, group, source = row
    if group == "Retro" or name in ("6522", "6581"):
        row[4] = [p.replace("ϕ", "Φ").replace("∅", "Φ").replace("R//W", "R/W") for p in labels]
    if name == "Z80CPU":
        row[0] = "Z80"
        row[4][5] = "CLK"
        row[3] = "https://www.zilog.com/docs/z80/ps0178.pdf"
    if name == "LM358":
        row[4] = "1OUT 1IN- 1IN+ V- 2IN+ 2IN- 2OUT V+".split()
    if name == "LM324":
        row[4] = "1OUT 1IN- 1IN+ V+ 2IN+ 2IN- 2OUT 3OUT 3IN- 3IN+ V- 4IN+ 4IN- 4OUT".split()
    if name == "NE556":
        row[4] = "1DISCH 1THRES 1CONT /1RESET 1OUT 1TRIG GND 2TRIG 2OUT /2RESET 2CONT 2THRES 2DISCH VCC".split()
    if name in ("555","NE555D","NE555P"):
        row[4] = ["GND","TRIG","OUT","/RESET","CONT","THRES","DISCH","VCC"]
        row[3] = "https://www.ti.com/lit/ds/symlink/ne555.pdf"
    if "standardics.nxp.com/" in url or "nxp.com/acrobat_download" in url:
        row[3] = ""
    if name in ("LM358","LM311","LM393","LM339","LM324","LM741","NE556"):
        row[3] = "https://www.ti.com/lit/ds/symlink/"+name.lower()+".pdf"
    if re.fullmatch(r"74(?:HC|LS|HCT)(?:00|02|04|08|14|32|74|138|245|595)",name):
        row[3] = "https://www.ti.com/lit/ds/symlink/sn"+name.lower()+".pdf"
    if name in ("7400","7402","7404","7408","7432","7486"):
        row[3] = "https://www.ti.com/lit/gpn/sn"+name
    if name == "74LS86":
        row[3] = "https://www.ti.com/lit/ds/symlink/sn74ls86a.pdf"
    if name in ("4017","4066"):
        row[3] = "https://www.ti.com/lit/ds/symlink/cd"+name+"b.pdf"

    if name == "4068":
        row[2] = "HEF4068B 8-input NAND gate (pin 1 NC)"
    if name == "74LV14":
        row[4][-1] = "VCC"
    if name in overrides:
        assert link(overrides[name]) == overrides[name]
        row[3] = overrides[name]

assert all(len(p[4]) == int(p[1].split("-")[-1]) and all(p[4]) for p in parts.values())
rows=sorted(parts.values(),key=lambda p:(p[0].upper(),p[1]))
(out/"chips.json").write_bytes(("[\n"+",\n".join(json.dumps(p,ensure_ascii=False,separators=(',',':')) for p in rows)+"\n]\n").encode())
print(len(rows),len(set(p[0].upper() for p in rows)),sum(bool(p[3]) for p in rows))
