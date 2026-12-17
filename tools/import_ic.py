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
domains = set("""www.zimmers.net www.commodore.ca ti.com analog.com st.com microchip.com onsemi.com nxp.com nexperia.com
diodes.com renesas.com mouser.com digikey.com rohm.com infineon.com silabs.com
maximintegrated.com intel.com atmel.com ftdichip.com toshiba.com vishay.com
mouser.de mouser.nl espressif.com littelfuse.com allegromicro.com broadcom.com
toshiba.semicon-storage.com holtek.com mouser.co.uk skyworksinc.com
mouser.be monolithicpower.com ams.com littelfuse.com ti.com zilog.com
microsemi.com mouser.fr fairchildsemi.com analog.com mccsemi.com westerndesigncenter.com
linear.com alldatasheet.com mouser.eu farnell.com texas-instruments.com
winbond.com issi.com mouser.de digikey.de""".split())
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
    if n < 4 or n > 64 or n % 2 or set(pins) != set(range(1, n+1)):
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

# Reconcile common devices against manufacturer package drawings.
for code, gate in (("08","AND"),("32","OR")):
    save("74HC"+code, "DIP", "Quad 2-input "+gate+" gate",
         "https://www.ti.com/lit/ds/symlink/sn74hc"+code+".pdf", legacy["74"+code], "74xx", "C")
parts.pop(("Z80","DIP-40"), None)  # ChipDB interchanges data bits 3 and 5.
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
