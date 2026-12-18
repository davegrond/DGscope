"""Build DGscope controller layouts. See data/ic/README.md for dependencies and provenance."""

from pathlib import Path
import re, json, sys

import sexpdata as sex

base, fp, esp, st = map(Path, sys.argv[1:])


def children(o, key):
    return [x for x in o if isinstance(x, list) and str(x[0]) == key]


def val(o, key, default=""):
    return next((x[1] for x in children(o, key)), default)


def symbols(path):
    syms = {}
    for o in sorted(
        children(sex.loads(path.read_text(encoding="utf8")), "symbol"), key=lambda x: bool(val(x, "extends"))
    ):
        name = o[1]
        props, pins = syms.get(val(o, "extends"), ({}, {}))
        props = {**props, **{x[1]: x[2] for x in children(o, "property")}}
        pins = pins.copy()
        for unit in children(o, "symbol"):
            for pin in children(unit, "pin"):
                num = val(pin, "number")
                label = re.sub(r"~\{([^}]+)\}", r"/\1", val(pin, "name")).replace("~", "")
                for number in num.strip("[]").split(","):
                    pins[number] = label or "NC"
        syms[name] = (props, pins)
    return syms


def pads(file):
    out = {}
    for pad in children(sex.loads(file.read_text("utf8")), "pad"):
        if pad[1]:
            xy = children(pad, "at")[0]
            out.setdefault(pad[1], []).append(xy[1:3])
    return {k: [round(sum(x) / len(x), 3) for x in zip(*v)] for k, v in out.items()}


def read(path):
    for n, (p, pins) in symbols(path).items():
        name = p.get("Footprint", "")
        if ":" not in name:
            continue
        lib, f = name.split(":")
        file = (
            (esp / "footprints" if "Espressif" in lib else fp)
            / (lib.split("_")[-1] + ".pretty" if "Espressif" in lib else lib + ".pretty")
            / (f + ".kicad_mod")
        )
        if not file.exists():
            continue
        pp = pads(file)
        yield n, p, pins, pp


import functools

pads = functools.lru_cache(None)(pads)
out = {}
for path in [
    base / "RF_Module.kicad_sym",
    base / "MCU_Module.kicad_sym",
    base / "MCU_RaspberryPi.kicad_sym",
    base / "MCU_Espressif.kicad_sym",
    esp / "symbols/Espressif.kicad_sym",
] + [
    base / (f"MCU_{key}.kicad_sym")
    for key in "ST_STM32F1 ST_STM32F4 ST_STM32F0 ST_STM32G0 ST_STM32G4 Microchip_ATmega Microchip_ATtiny Microchip_AVR_Dx Microchip_PIC18 Microchip_PIC32 Microchip_SAMD Nordic NXP_LPC WCH_RiscV".split()
]:
    if not path.exists():
        continue
    for n, p, a, b in read(path):
        if not a.keys() <= b.keys():
            continue
        if not all(i.isdigit() for i in a):
            continue
        if set(map(int, a)) != set(range(1, len(a) + 1)):
            continue
        if path.stem not in ["MCU_Module", "RF_Module", "Espressif"] and not re.search(
            r":(LQFP|TQFP|QFN|VQFN|UQFN|HVQFN|WQFN)", p["Footprint"]
        ):
            continue
        out[n] = [
            path.stem,
            p,
            [a[str(i)] for i in range(1, len(a) + 1)],
            [b[str(i)] for i in range(1, len(a) + 1)],
        ]

db = out

existing = {r[0] for r in json.loads(Path("data/ic/chips.json").read_bytes())}
out = {}


def add(n, group, kind, a, b, url, desc="", src="D"):
    if n in existing:
        return
    assert n not in out and len(a) == len(b) and all(a), n
    url = url.replace("http://", "https://").replace("zh_CN", "en")
    if not re.match("https://[a-zA-Z0-9._-]+/", url):
        url = ""
    if not desc:
        desc = n
    out[n] = [n, kind + "-" + str(len(a)), desc, url, a, group, src, b]


def clone(orig, n, url):
    r = out[orig]
    add(n, r[5], r[1].split("-")[0], r[4].copy(), r[7], url, src=r[6])


def board(n, g, kind, l, r, url, w=17):
    left = l.split()
    right = r.split()
    a = left + right[::-1]
    b = [[0, i * 2.54] for i in range(len(left))] + [[w, i * 2.54] for i in reversed(range(len(right)))]
    add(n, g, kind, a, b, url)


esplink = "https://www.espressif.com/en/support/documents/technical-documents"
for n, (g, p, a, b) in db.items():
    if not a or len(set(map(tuple, b))) != len(b):
        continue
    url = p.get("Datasheet", "")
    desc = p.get("Description", "")
    pkg = p["Footprint"].split(":")[1].split("-")[0]
    if n.startswith(("ESP", "WEMOS")) or "HUZZAH" in n or "ESP8266" in n:
        if n in ["ESP8266", "ESP32-C6-MINI-1/U", "ESP32-C5-DevKitC-1"] or "S31" in n:
            continue
        kind = "ESP" if "DevKit" in n or "Saola" in n else "Module"
        if "QFN" in pkg:
            kind = "QFN"
        if n.startswith("WEMOS") or "HUZZAH" in n or "Olimex" in n:
            kind = "WiFi"
        if n == "ESP-01":
            kind = "Header"
        if n.startswith("ESP32-C3"):
            a = [
                x.replace("GPIO19/USB_D-", "GPIO19/USB_D+").replace("GPIO18/USB_D+", "GPIO18/USB_D-")
                for x in a
            ]
        if kind == "ESP":
            b = [[round(x, 1), round(y, 1)] for x, y in b]
            if n == "ESP32-DevKitC":
                url = "https://docs.espressif.com/projects/esp-dev-kits/en/latest/esp32/esp32-devkitc/user_guide.html"
            if n == "ESP32-S3-DevKitC":
                url = "https://docs.espressif.com/projects/esp-dev-kits/en/latest/esp32s3/esp32-s3-devkitc-1/index.html"
        if "WEMOS" in n:
            url = "https://www.wemos.cc/en/latest/"
        if not url.startswith("http") or "zh_CN" in url:
            url = esplink
        name = n.replace("_", " ").replace("ESP32-S3-DevKitC", "ESP32-S3-DevKitC-1")
        group = "ESP8266" if re.search("ESP82|ESP-0|ESP-12|ESP-WROOM|D1_mini", n) else "Espressif"
        add(name, group, kind, a, b, url, desc, "E" if g == "Espressif" else "K")
    elif g == "MCU_RaspberryPi":
        add(n, "Raspberry Pi", "QFN", a, b, url, desc, "K")
    elif n.startswith("Arduino"):
        kind = "Uno" if "UNO" in n or "Leonardo" in n else "Nano"
        if kind == "Uno":
            b = [[y, x] for x, y in b]
        if n in ("Arduino_UNO_R3", "Arduino_UNO_R2", "Arduino_Nano_v3.x", "Arduino_Nano_v2.x"):
            a = [
                x
                + {
                    "D3": "/PWM",
                    "D5": "/PWM",
                    "D6": "/PWM",
                    "D9": "/PWM",
                    "D10": "/SS/PWM",
                    "D11": "/MOSI/PWM",
                    "D12": "/MISO",
                    "D13": "/SCK",
                    "A4": "/SDA",
                    "A5": "/SCL",
                }.get(x, "")
                for x in a
            ]
        if n.startswith("Arduino_Nano_v"):
            url = "https://docs.arduino.cc/hardware/nano/"
        add(n.replace("_", " "), "Arduino", kind, a, b, url, desc, "K")
    elif n.startswith("Adafruit_Feather") and "Generic" not in n or n == "Maple_Mini":
        add(n.replace("_", " "), "Adafruit" if "Adafruit" in n else "STM32", "Feather", a, b, url, desc, "K")
    elif n.startswith("NUCLEO144"):
        add(n, "STM32", "Nucleo", a, b, url, desc, "K")
    elif n == "RaspberryPi_Pico":
        for model in ["Pico", "Pico H", "Pico W", "Pico WH", "Pico 2", "Pico 2 W"]:
            pins = []
            for pin in a:
                m = re.match("GPIO([0-9]+)", pin)
                if m:
                    i = int(m[1])
                    pin += f"/I2C{(i//2)%2}_" + ("SCL" if i % 2 else "SDA")
                    if i % 4 < 2:
                        pin += f"/UART{((i+4)//8)%2}_" + ("RX" if i % 2 else "TX")
                    pin += f"/SPI{(i//8)%2}_" + ["RX", "CS", "SCK", "TX"][i % 4]
                pins.append(pin)
            add(
                "Raspberry Pi " + model,
                "Raspberry Pi",
                "Pico",
                pins,
                b,
                "https://www.raspberrypi.com/documentation/microcontrollers/pico-series.html",
                "RP2350" if "2" in model else "RP2040",
                "K",
            )
    elif (
        g.startswith("MCU_")
        and pkg in ["LQFP", "TQFP", "QFN", "VQFN", "UQFN", "HVQFN", "WQFN"]
        and 16 <= len(a) <= 101
        and "_" not in n.replace("_QDxx", "")
    ):
        if len(a) % 4 not in (0, 1):
            continue
        if len(a) % 4 and (abs(b[-1][0]) > 0.1 or abs(b[-1][1]) > 0.1):
            continue
        fam = next(
            (
                v
                for k, v in [
                    ("STM32", "STM32"),
                    ("ATmega", "AVR"),
                    ("ATtiny", "AVR"),
                    ("AVR", "AVR"),
                    ("PIC", "PIC"),
                    ("ATSAM", "SAMD"),
                    ("nRF", "Nordic"),
                    ("LPC", "NXP LPC"),
                    ("CH32", "WCH"),
                ]
                if n.startswith(k)
            ),
            None,
        )
        if fam and len(set(abs(x) for x, y in b)) > 3:
            add(n, fam, pkg, a, b, url, desc, "K")
board(
    "ESP32 DOIT DevKit V1 30",
    "Espressif",
    "ESP",
    "EN GPIO36/VP GPIO39/VN GPIO34 GPIO35 GPIO32 GPIO33 GPIO25/DAC1 GPIO26/DAC2 GPIO27 GPIO14 GPIO12 GPIO13 GND VIN",
    "GPIO23/MOSI GPIO22/SCL GPIO1/TX0 GPIO3/RX0 GPIO21/SDA GPIO19/MISO GPIO18/SCK GPIO5/SS GPIO17/TX2 GPIO16/RX2 GPIO4 GPIO2 GPIO15 GND 3V3",
    "https://randomnerdtutorials.com/esp32-pinout-reference-gpios/",
    25.4,
)
board(
    "ESP32-C3 SuperMini",
    "Espressif",
    "Compact",
    "5V GND 3V3 GPIO4/A4/SCK GPIO3/A3 GPIO2/A2 GPIO1/A1 GPIO0/A0",
    "GPIO5/A5/MISO GPIO6/MOSI GPIO7/SS GPIO8/SDA GPIO9/SCL GPIO10 GPIO20/RX GPIO21/TX",
    "https://www.makerguides.com/wp-content/uploads/2025/04/ESP32-C3-SuperMini-Manual.pdf",
    15.24,
)
board(
    "ESP32-CAM AI-Thinker",
    "Espressif",
    "Camera",
    "5V GND GPIO12 GPIO13 GPIO15 GPIO14 GPIO2 GPIO4",
    "3V3 GPIO16 GPIO0 GND VCC GPIO3/U0RX GPIO1/U0TX GND",
    "https://aggregate.ee.engr.uky.edu/DIT/ESP32CAM/esp32cam20210317.pdf#page=16",
    22.86,
)
board(
    "NodeMCU ESP8266 V1.0",
    "ESP8266",
    "ESP",
    "A0 RSV RSV SD3 SD2 SD1 CMD SD0 CLK GND 3V3 EN RST GND VIN",
    "D0/GPIO16 D1/GPIO5/SCL D2/GPIO4/SDA D3/GPIO0 D4/GPIO2 3V3 GND D5/GPIO14/SCK D6/GPIO12/MISO D7/GPIO13/MOSI D8/GPIO15/SS RX/GPIO3 TX/GPIO1 GND 3V3",
    "https://github.com/nodemcu/nodemcu-devkit-v1.0",
    22.86,
)
for k, ids in [("C3", [2, 3, 4, 5, 6, 7, 21, 20, 8, 9, 10]), ("S3", [1, 2, 3, 4, 5, 6, 43, 44, 7, 8, 9])]:
    q = [
        f"D{i}/GPIO{x}" + ["", "", "", "", "/SDA", "/SCL", "/TX", "/RX", "/SCK", "/MISO", "/MOSI"][i]
        for i, x in enumerate(ids)
    ]
    board(
        "Seeed XIAO ESP32" + k,
        "Espressif",
        "Compact",
        " ".join(q[:7]),
        "5V GND 3V3 " + " ".join(q[7:][::-1]),
        "https://wiki.seeedstudio.com/XIAO_ESP32" + k + "_Getting_Started/",
        15.24,
    )
for model in ["ESP32-WROVER-E", "ESP32-WROVER-IE"]:
    clone(
        "ESP32-WROOM-32E",
        model,
        "https://www.espressif.com/sites/default/files/documentation/esp32-wrover-e_esp32-wrover-ie_datasheet_en.pdf",
    )
    out[model][4][26:28] = ["NC", "NC"]
clone("ESP-01", "ESP-01S", "https://docs.ai-thinker.com/en/esp8266")
for model in [
    "3 Model B",
    "3 Model B+",
    "3 Model A+",
    "4 Model B",
    "5",
    "Zero",
    "Zero W",
    "Zero WH",
    "Zero 2 W",
    "400",
    "2 Model B",
    "1 Model B+",
    "1 Model A+",
    "1 Model B Rev 2",
    "1 Model B Rev 1",
]:
    a = "3V3 5V GPIO2/SDA1 5V GPIO3/SCL1 GND GPIO4 GPIO14/TXD GND GPIO15/RXD GPIO17 GPIO18/PWM0 GPIO27 GND GPIO22 GPIO23 3V3 GPIO24 GPIO10/MOSI GND GPIO9/MISO GPIO25 GPIO11/SCLK GPIO8/CE0 GND GPIO7/CE1 GPIO0/ID_SD GPIO1/ID_SC GPIO5 GND GPIO6 GPIO12/PWM0 GPIO13/PWM1 GND GPIO19/PWM1 GPIO16 GPIO26 GPIO20 GND GPIO21".split()
    if "Rev" in model:
        a = a[:26]
    if "Rev 1" in model:
        a[2], a[4], a[12] = "GPIO0/SDA0", "GPIO1/SCL0", "GPIO21"
    add(
        "Raspberry Pi " + model,
        "Raspberry Pi",
        "GPIO",
        a,
        [[i % 2 * 2.54, i // 2 * 2.54] for i in range(len(a))],
        "https://www.raspberrypi.com/documentation/computers/raspberry-pi.html#gpio",
        "GPIO · BCM",
    )
for model in ["UNO R4 Minima", "UNO R4 WiFi", "UNO WiFi Rev2"]:
    clone(
        "Arduino UNO R3",
        "Arduino " + model,
        "https://docs.arduino.cc/hardware/" + model.lower().replace(" ", "-") + "/",
    )
for model in [
    "Nano 33 BLE",
    "Nano 33 BLE Sense",
    "Nano 33 IoT",
    "Nano 33 BLE Rev2",
    "Nano 33 BLE Sense Rev2",
]:
    clone(
        "Arduino Nano v3.x",
        "Arduino " + model,
        "https://docs.arduino.cc/hardware/" + model.lower().replace(" ", "-") + "/",
    )
    out["Arduino " + model][4][26] = "VUSB"
nano = out["Arduino Nano ESP32"][4]
for i, x in enumerate(
    [
        43,
        44,
        None,
        None,
        5,
        6,
        7,
        8,
        9,
        10,
        17,
        18,
        21,
        38,
        47,
        48,
        None,
        46,
        1,
        2,
        3,
        4,
        11,
        12,
        13,
        14,
        None,
        0,
        None,
        None,
    ]
):
    if x != None:
        nano[i] += "/GPIO" + str(x)
for m in ["Mega 2560 Rev3", "Due"]:
    l = "NC IOREF /RESET 3V3 5V GND GND VIN A0 A1 A2 A3 A4 A5 A6 A7 A8 A9 A10 A11 " + (
        "A12 A13 A14 A15" if m.startswith("Mega") else "DAC0 DAC1 CANRX CANTX"
    )
    r = "SCL SDA AREF GND D13 D12 D11 D10 D9 D8 D7 D6 D5 D4 D3 D2 D1/TX0 D0/RX0 D14/TX3 D15/RX3 D16/TX2 D17/RX2 D18/TX1 D19/RX1 D20/SDA D21/SCL"
    pins = l.split() + r.split()
    coords = [[0, 12.7 + 2.54 * i] for i in range(24)] + [[48.26, 2.54 * i] for i in range(26)]
    pins += ["5V", "5V"] + ["D" + str(i) for i in range(22, 54)] + ["GND", "GND"]
    coords += [[45.72 - 2.54 * (i // 2), 78.74 + 2.54 * (i % 2)] for i in range(36)]
    add(
        "Arduino " + m,
        "Arduino",
        "Mega",
        pins,
        coords,
        "https://docs.arduino.cc/hardware/" + ("mega-2560" if m.startswith("Mega") else "due") + "/",
    )
for model in ["4.0", "4.1", "3.2"]:
    l = "GND 0/RX1 1/TX1 2 3 4 5 6 7 8 9 10/CS 11/MOSI 12/MISO"
    r = "VIN GND 3V3 23/A9 22/A8 21/A7 20/A6 19/A5/SCL 18/A4/SDA 17/A3 16/A2 15/A1 14/A0 13/SCK"
    if model == "4.1":
        l += " 3V3 24/A10 25/A11 26/A12 27/A13 28 29 30 31 32"
        r += " GND 41/A17 40/A16 39/A15 38/A14 37 36 35 34 33"
    board("Teensy " + model, "Teensy", "Teensy", l, r, "https://www.pjrc.com/teensy/pinout.html", 15.24)
board(
    "Blue Pill STM32F103C8T6",
    "STM32",
    "Blue",
    "VBAT PC13 PC14 PC15 PA0 PA1 PA2 PA3 PA4 PA5 PA6 PA7 PB0 PB1 PB10 PB11 NRST 3V3 GND GND",
    "3V3 GND 5V PB9 PB8 PB7 PB6 PB5 PB4 PB3 PA15 PA12/USB+ PA11/USB- PA10/RX1 PA9/TX1 PA8 PB15 PB14 PB13 PB12",
    "https://stm32-base.org/boards/STM32F103C8T6-Blue-Pill.html",
    15.24,
)

board(
    "Black Pill STM32F411CEU6 V2",
    "STM32",
    "Black",
    "PB12 PB13 PB14 PB15 PA8 PA9/TX1 PA10/RX1 PA11/USB- PA12/USB+ PA15 PB3 PB4 PB5 PB6 PB7 PB8 PB9 5V GND 3V3",
    "5V GND 3V3 PB10 PB2 PB1 PB0 PA7 PA6 PA5 PA4 PA3 PA2 PA1 PA0 NRST PC15 PC14 PC13 VBAT",
    "https://stm32-base.org/boards/STM32F411CEU6-WeAct-Black-Pill-V2.0.html",
    15.24,
)


# Header numbering follows the manufacturer's schematic. P2 and P1 run 12 to 1.
lily = "https://wiki.lilygo.cc/products/t-display-series/t-display-s3/"
board(
    "LILYGO T-Display-S3",
    "LILYGO",
    "LCD",
    "3V3 GPIO1 GPIO2 GPIO3 GPIO10 GPIO11 GPIO12 GPIO13 NC NC GND 5V",
    "GND GND GPIO43/U0TXD GPIO44/U0RXD GPIO18/SDA GPIO17/SCL TP_RESET TP_INT NC GND GND 3V3",
    lily,
    25.4,
)
out["LILYGO T-Display-S3"][2] = "ESP32-S3 · P2 / P1 · 12 → 1 · ST7789"
# Cable order, independent of which way the enclosure is held.
for name in ["Atom-Lite", "Atom-Matrix", "AtomS3", "AtomS3-Lite", "AtomS3R", "AtomS3R-CAM"]:
    pair = ["GPIO2", "GPIO1"] if "S3" in name else ["GPIO26", "GPIO32"]
    add(
        "M5Stack " + name + " Grove",
        "M5Stack",
        "Grove",
        ["GND", "5V"] + pair,
        [[i, 0] for i in range(4)],
        "https://docs.m5stack.com/en/core/" + name,
        "HY2.0-4P · PORT.CUSTOM",
    )
for version, pin in [("v1.0", 48), ("v1.1", 38)]:
    name = "ESP32-S3-DevKitC-1 " + version
    clone(
        "ESP32-S3-DevKitC-1",
        name,
        "https://docs.espressif.com/projects/esp-dev-kits/en/latest/esp32s3/esp32-s3-devkitc-1/"
        + ("user_guide_v1.1.html" if pin == 38 else "user_guide.html"),
    )
    a = out[name][4]
    a[a.index("GPIO" + str(pin))] += "/RGB"
for model in ["WROOM-32E", "WROVER-E"]:
    name = "ESP32-DevKitC V4 " + model
    clone("ESP32-DevKitC", name, out["ESP32-DevKitC"][3])
    if model == "WROVER-E":
        a = out[name][4]
        for label in ["GPIO16", "GPIO17"]:
            a[a.index(label)] = "NC"

# Match ST metadata by exact ordering code AND physical pin. Board headers use the port name.
import xml.etree.ElementTree as ET

stfiles = {}
for f in sorted((st / "mcu").glob("STM32*.xml")):
    for key in re.sub(r"\(([^)]+)\)", r"{\1}", f.stem).split(","):
        m = re.fullmatch(r"(.*)\{(.*)\}(.*)", key)
        for part in ([m[1] + i + m[3] for i in m[2].split("-")] if m else [key]):
            stfiles[part] = f


def stm_pins(n, r):
    code = {"Blue": "STM32F103C8Tx", "Black": "STM32F411CEUx"}.get(r[1].split("-")[0], n)
    if code not in stfiles:
        return
    root = ET.parse(stfiles[code]).getroot()
    for pin in root.findall("{*}Pin"):
        port = re.match(r"P[A-Z]\d+", pin.get("Name"))
        if not port:
            continue
        pos = pin.get("Position")
        if code == n and not pos.isdigit():
            continue
        for i, label in enumerate(r[4]):
            if code == n and i + 1 != int(pos):
                continue
            if label.split("/")[0] != port[0]:
                continue
            signals = [s.get("Name") for s in pin.findall("{*}Signal")]
            extra = [
                s
                for s in signals
                if re.match(
                    r"((LPUART|USART|UART|I2C|SPI|CAN|FDCAN|I2S|TIM|ADC|DAC|USB|SYS|RCC)\d*_|USB_)", s
                )
                and not re.search("EXTI|EVENTOUT", s)
            ]
            r[4][i] = "/".join([label] + sorted(set(extra)))
    voltage = root.find("{*}Voltage")
    if n == code and voltage is not None:
        r[2] = "VDD " + voltage.get("Min") + "–" + voltage.get("Max") + " V · " + r[2]


def aliases(n, r):
    # Microchip DS40002061B, port functions shared across the listed package options.
    if re.match(r"ATmega(48|88|168|328)(A|P|PA)?-", n):
        avr = {
            "PD0": "RXD",
            "PD1": "TXD",
            "PD2": "INT0",
            "PD3": "INT1/OC2B",
            "PD5": "OC0B",
            "PD6": "OC0A",
            "PB1": "OC1A",
            "PB2": "SS/OC1B",
            "PB3": "MOSI/OC2A",
            "PB4": "MISO",
            "PB5": "SCK",
            "PC6": "RESET",
        }
        for channel in range(6):
            avr["PC" + str(channel)] = "ADC" + str(channel) + {4: "/SDA", 5: "/SCL"}.get(channel, "")
        r[4] = [x + "/" + avr[x] if x in avr else x for x in r[4]]
    if n.startswith("ATSAMD21"):
        r[4] = [{"PA24": "PA24/USB_DM", "PA25": "PA25/USB_DP"}.get(x, x) for x in r[4]]
    for i, label in enumerate(r[4]):
        m = re.search(r"(?:^|/)(?:GP)?IO(\d+)\b", label)
        if not m:
            continue
        x = int(m[1])
        extra = []
        if n.startswith(("ESP32-S3", "Arduino Nano ESP32", "LILYGO", "Seeed XIAO ESP32S3", "M5Stack AtomS3")):
            if 1 <= x <= 14:
                extra.append("TOUCH" + str(x))
            if 1 <= x <= 20:
                extra.append(f"ADC{1+(x-1)//10}_CH{(x-1)%10}")
            extra += {
                0: ["BOOT"],
                17: ["U1TXD"],
                18: ["U1RXD"],
                19: ["USB_D-"],
                20: ["USB_D+"],
                43: ["U0TXD"],
                44: ["U0RXD"],
            }.get(x, [])
        elif n.startswith(("ESP32-WROOM", "ESP32-WROVER", "ESP32-DevKitC", "ESP32 DOIT", "M5Stack Atom-")):
            if x in (4, 0, 2, 15, 13, 12, 14, 27, 33, 32):
                extra.append("TOUCH" + str((4, 0, 2, 15, 13, 12, 14, 27, 33, 32).index(x)))
            for unit, ports in enumerate(
                ((36, 37, 38, 39, 32, 33, 34, 35), (4, 0, 2, 15, 13, 12, 14, 27, 25, 26)), 1
            ):
                if x in ports:
                    extra.append(f"ADC{unit}_CH{ports.index(x)}")
            extra += {
                0: ["BOOT"],
                1: ["U0TXD"],
                3: ["U0RXD"],
                5: ["VSPICS0"],
                18: ["VSPICLK"],
                19: ["VSPIQ"],
                23: ["VSPID"],
                25: ["DAC_1"],
                26: ["DAC_2"],
            }.get(x, [])
        elif n.startswith(("ESP32-C3", "Seeed XIAO ESP32C3")):
            if x < 5:
                extra.append("ADC1_CH" + str(x))
            extra += {9: ["BOOT"], 18: ["USB_D-"], 19: ["USB_D+"], 20: ["U0RXD"], 21: ["U0TXD"]}.get(x, [])
        elif n.startswith("Raspberry Pi Pico") and "Pico 2" not in n:
            extra.append(f"PWM{(x//2)%8}" + ("B" if x % 2 else "A"))
        r[4][i] = "/".join([label] + [a for a in extra if a not in label.split("/")])


for n, r in out.items():
    if n in ("ESP32-P4", "ESP32-P4X", "ESP32-S3-PICO-1"):
        r[1] = "QFN-" + str(len(r[4]))
    if n.startswith("ESP32-WROOM-32") or n.startswith("ESP32-WROVER"):
        r[4] = [
            x.replace("SENSOR_VP", "SENSOR_VP/GPIO36").replace("SENSOR_VN", "SENSOR_VN/GPIO39") for x in r[4]
        ]
    if n.startswith("Arduino UNO R4"):
        r[4] = [x.replace("/PWM", "").replace("MOSI", "COPI").replace("MISO", "CIPO") for x in r[4]]
    if n.startswith("Arduino Nano 33"):
        r[4] = [x.replace("/PWM", "") for x in r[4]]
    if n == "Arduino Nano ESP32":
        r[3] = "https://docs.arduino.cc/tutorials/nano-esp32/cheat-sheet/"
    if n == "Arduino UNO R3":
        r[3] = "https://docs.arduino.cc/hardware/uno-rev3/"
    if n == "Arduino Leonardo":
        r[3] = "https://docs.arduino.cc/hardware/leonardo/"
    if n == "WEMOS D1 mini":
        r[4] = [
            x + ("/GPIO" + str(i) if i != None else "")
            for x, i in zip(r[4], [None, None, 16, 14, 12, 13, 15, None, None, None, 2, 0, 4, 5, 3, 1])
        ]
    if "Pico" in n and r[5] == "Raspberry Pi":
        r[2] += " · GPIO / UART / I²C / SPI"
    if "FN-" in r[1] and len(r[4]) % 4 == 1:
        r[1] = r[1].split("-")[0] + "-" + str(len(r[4]) - 1) + "+EP"
    if r[5] == "STM32":
        stm_pins(n, r)
    aliases(n, r)
    # Store pad positions in minimum-pitch units. Keep the aspect ratio and original orientation.
    b = r[7]
    pitch = min(max(abs(x - u), abs(y - v)) for i, (x, y) in enumerate(b) for u, v in b[:i])
    assert pitch > 0, n
    x0, y0 = map(min, zip(*b))
    r[7] = [[round((x - x0) / pitch, 3), round((y - y0) / pitch, 3)] for x, y in b]
    assert len(r[4]) == len(r[7]) and all(r[4]), n
    assert len(set(map(tuple, r[7]))) == len(b)
assert len({x.upper() for x in out}) == len(out)
rows = sorted(out.values(), key=lambda x: x[0].upper())
Path("data/ic/controllers.json").write_bytes(
    (
        "[\n" + ",\n".join(json.dumps(r, ensure_ascii=False, separators=(",", ":")) for r in rows) + "\n]\n"
    ).encode()
)
print(len(rows), max(max(max(x) for x in r[7]) for r in rows))
