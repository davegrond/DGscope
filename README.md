# DGscope

**A bilingual desktop oscilloscope, signal generator and multimeter for the ZOYI ZT703S and ZT706S.**

Connect your OpenOSC-equipped scopemeter over USB to see both channels on a larger screen. Adjust the timebase and trigger beside the waveform, then inspect a single pulse, decode a transmission or reconstruct a video frame from the same samples. You can also try DGscope with its built-in virtual meter.

**[DGscope 2.59 for Windows 10 and 11 (64-bit .exe)](https://github.com/davegrond/DGscope/releases/download/2.59-windows/DGscope-2.59-windows-x64.exe)** · [Release notes](https://github.com/davegrond/DGscope/releases)

![Oscilloscope with automatic time and voltage markers, a waveform overview and physical-style controls](docs/beta/oscilloscope.png)

Use the flag in the desktop toolbar to switch between **English and Dutch**. The desktop examples here show the English interface. [Browse the Dutch screenshots](docs/beta/nl).

[Android client](#android-client) · [Themes](#themes) · [Video decoder](#composite-video-decoder) · [Getting started](#getting-started) · [Measurements](#from-waveform-to-measurement) · [Protocol decoder](#protocol-decoder) · [IC database](#ic-database) · [Toolset](#toolset) · [Build from source](#build-from-source)

<a id="screenshots"></a>

## Android client

Keep the meter connected to your PC and use your phone as a portrait front panel at the bench. Download the Android panel APK from the [DGscope releases](https://github.com/davegrond/DGscope/releases) and connect both devices to the same trusted network.

1. Open **Server settings** beside the MCP switch on the top toolbar. The server is off by default.
2. Start the server and enable **Ook op het netwerk** (LAN access).
3. Scan the QR code in the server dialog with the Android app. It saves the address and port for the next session. You can also enter them manually.

> **Network access**
> The server has no password or TLS. Any device that can reach the port can view measurements and control the scope. Leave LAN access off when you do not need it.

If the PC is unavailable at startup or the link drops, the app switches to its own VIRTUAL meter and checks for the PC every five seconds. The header shows **OFFLINE** alongside **VIRTUAL** during this fallback. It reconnects automatically when the PC answers.

### Using the front panel

Choose Nederlands or English under **Settings → System → Language**. The app remembers your choice and switches immediately.

The scope, multimeter and generator share a recessed screen, illuminated keys and a strip of digital readouts. Tap **GEN** or **DMM** to switch instruments. Tap **SCOPE** or use Android Back to return. The help key explains the controls for the active instrument.

<table>
<tr>
<th width="50%">Panel</th>
<th width="50%">Settings</th>
</tr>
<tr>
<td width="50%"><a href="docs/beta/android-panel.png"><img src="docs/beta/android-panel.png" width="320" alt="The panel app: a screen, four knobs, the keys and the readouts"></a></td>
<td width="50%"><a href="docs/beta/android-settings.png"><img src="docs/beta/android-settings.png" width="320" alt="The Themes tab with all 17 colour themes"></a></td>
</tr>
<tr>
<th>Android multimeter</th>
<th>Android generator</th>
</tr>
<tr>
<td><a href="docs/beta/android-dmm.png"><img src="docs/beta/android-dmm.png" width="320" alt="AC voltage with a held trend and all thirteen multimeter functions"></a></td>
<td><a href="docs/beta/android-generator.png"><img src="docs/beta/android-generator.png" width="320" alt="Square-wave preview with two dials, output and virtual probes"></a></td>
</tr>
</table>

- **Oscilloscope.** Both channels have Vpp, RMS and frequency readouts. Tap the left or right side of a dial to step it, or drag vertically to turn it. On the plot, tap left or right for the time base and above or below the centre for the selected channel’s V/div.
- **Multimeter.** All 13 functions are one tap away. The trend, minimum, average and maximum use the last 180 valid readings. HOLD pauses the graph. Changing function or switching REL starts a fresh series.
- **Generator.** Choose from six waveforms and preview two cycles. Adjust frequency and square-wave duty with the dials or the separate − and + keys. The output indicator follows the meter. In VIRTUAL mode, connect CH1 or CH2 to view the generated signal on the scope.

To annotate a trace, tap the chalk key (✎). It stops the meter and opens a white chalk layer over the plot with an eraser, a clear key and a done key. A short tube effect plays when the app opens and closes. A dot expands into a line and then a picture, reversing on exit.

## Themes

Windows and Android share **17 themes**. Standard, Black, White, Dark blue, Dark gray, Dark green, Dark purple, Warm light and Dark mode are joined by Night, Amber, Green, Ocean, Mono, OLED, Plum and Ember. Existing selections are preserved.

Click the theme button in the desktop toolbar to pick a palette directly or open **Settings → Themes** on Android. Both apps let you customise the two channel colours. The separate [Instrument Theme Editor](#wave-sketch-and-instrument-themes) changes the meter's own display.

| White | Dark blue | Dark mode |
| --- | --- | --- |
| [![Light theme with a white scope background](docs/beta/theme-light.png)](docs/beta/theme-light.png) | [![Dark blue theme with a navy control panel](docs/beta/theme-navy.png)](docs/beta/theme-navy.png) | [![Deep dark theme with a near-black scope background](docs/beta/theme-dark-mode.png)](docs/beta/theme-dark-mode.png) |
| [![Android in White](docs/beta/android-theme-light.png)](docs/beta/android-theme-light.png) | [![Android in Dark blue](docs/beta/android-theme-navy.png)](docs/beta/android-theme-navy.png) | [![Android in Dark mode](docs/beta/android-theme-dark-mode.png)](docs/beta/android-theme-dark-mode.png) |

### Android display settings

Open **Settings** and choose **Themes** for all 17 palettes, **Display** for grid and axis brightness and channel colours, or **System** for the connection and app updates. Standard is the default on new installations. The app remembers your choice after a restart. Grid and axis brightness can be set independently from 50% to 250% in steps of ten. Both start at 130%.

<a id="composite-video-analyzer"></a>

## Composite video decoder

Open **VIDEO** to turn a PAL or NTSC capture into a still picture. DGscope finds horizontal and vertical sync in the recorded voltages and combines the fields line by line. Click a line to inspect its sync pulse, colour burst and active video in the waveform below. Zoom with the wheel, drag to pan, or double-click for full screen. Save a clean PNG without the line marker.

### Try the Philips PM5544 on a virtual probe

1. Open **Simulator** and leave generator coupling off for the probe you want to use.
2. Select **Video PAL** on CH1 or **Video NTSC** on CH2. Start the virtual meter and keep that channel enabled.
3. Inspect the composite waveform in the scope. Try **10 µs/div** to see a complete line. A 512K record at 12.5 MS/s keeps the whole frame available as you zoom in.
4. Click **VIDEO** in the measurement row. DGscope selects the video probe and captures automatically. If both probes carry video, it starts with CH1. Select the other input and press **Capture** to switch.

Both screenshots below use the ordinary virtual scope acquisition path. The decoder reconstructs the picture from digitized voltage samples alone.

**CH1 · PAL 576i** — The dashed marker highlights line 215. The graph below shows its composite signal, from the sync pulse through the colour burst to the active picture.

[![PAL measurement on CH1 with the Philips PM5544 and its composite line waveform](docs/beta/video-pal.png)](docs/beta/video-pal.png)

**CH2 · NTSC 480i** — the same card with 480 active lines and three tiled monitors.

[![NTSC measurement on CH2 with the Philips PM5544 and three tiled monitors](docs/beta/video-ntsc.png)](docs/beta/video-ntsc.png)

### Video Analysis Lab

Choose **Tiles** to see all three monitors alongside the picture. The diagnostic row shows the mean line period and estimated peak colour burst amplitude from the latest capture, plus the number of missing lines in the reconstructed picture. Treat the burst reading as an estimate, especially when the sample rate is low.

VIDEO opens with the full display area available for the picture. Click the image to inspect a line and press **Line** to hide the waveform again. **WAVEFORM**, **VECTORSCOPE** and **RGB PARADE** each toggle a separate floating window. Open one or all three, drag their title bars or resize them from the corner. The picture keeps its size. Closing VIDEO also closes its monitors.

| Instrument | What to look for |
| --- | --- |
| Waveform | All available composite lines overlaid in IRE. The back porch sets zero and 700 mV represents 100 IRE. The plot uses the latest raw samples for each line. |
| Vectorscope | Decoded Cb/Cr colour distribution with six 75% targets. Neutral greys fall at the centre. |
| RGB Parade | Red, green and blue levels across the picture from 0 to 100%. Compare the three traces to check colour balance. |

In **TEST**, add an echo, mains hum, colour loss or weak horizontal sync. Adjust strength and noise to see how the decoder reacts. Try full colour loss and watch the vectorscope collapse towards the centre. Brightness, contrast and colour controls affect the decoded picture and colour monitors only.

### More ways to capture

- **TEST** generates samples inside the analyzer. Try the Philips card, colour bars, grey steps, checkerboard or a local PNG/JPEG. Add noise and compare 1×, 4×, 16× and 64× averaging.
- **Physical inputs** are experimental. Start with one active channel, RUN, 512K and about 12.5 MS/s. Keep the scene static so complementary fields can be combined. Missing rows remain black. The percentage tracks coverage across all requested captures.
- **Android** can display the picture and request another capture. Leave VIDEO open on the connected desktop, then choose **Measure → Video** on the phone.

The simulator runs entirely in software. It does not drive the instrument's physical generator output.

## Getting started

To start measuring with a physical instrument, use a ZT703S or ZT706S running [OpenOSC firmware](https://github.com/bve/OpenOSC/releases) with desktop SCPI support. On Windows 10 and 11 you can run the standalone 64-bit executable directly.

1. On the meter, enable **Settings → Files & USB → USB Remote**.
2. Connect the meter over USB, run the Windows executable and select the meter's COM port.
3. Choose English or Dutch with the flag button. Use **AUTO** to let the scope set its initial scale and trigger.

### Check the connection

The status bar says **LIVE**, **OLD 2.4 s** or **NO LINK** right after the clock frequency. It updates every half second.
 Check the meter's high-speed clock setting if the app connects but no waveform data arrives.

On the system page, **Check connection** verifies the selected port, IDN, firmware, mode, 200 MHz clock and live frames with read-only queries. It reuses an online link or opens the selected port. You can copy the result from the dialog.

### Try the virtual meter

With no instrument connected, the empty plot offers **Start virtual meter** and the **Simulator** key between **Single** and **Auto** opens the virtual meter settings. Each channel gets a sine, square, triangle or sawtooth wave with its own amplitude, frequency, phase, DC level and AC/DC coupling. The display carries a **SIMULATION** tag and the meter's readouts and frequency counter follow the simulated signal.

The virtual settings page can also couple CH1, CH2 or both to the generator output, after which that probe follows the generator's waveform, frequency, level and output state. The generator page itself is unchanged and uncoupling restores the channel's manual settings.

The same virtual link opens the **Multimeter** and **Generator** pages. V DC, V AC and the frequency readout follow CH1, the other DMM functions have fixed values, and the generator output only reaches the simulated scope through an explicit virtual coupling. A connected hardware meter always takes priority and disables the virtual coupling.

[![Virtual meter with a Philips PAL signal on CH1 and a square wave on CH2](docs/beta/virtual-meter.png)](docs/beta/virtual-meter.png)

## From waveform to measurement

The scope, overview and analysis plots share a recessed display. The channel, timebase and trigger dials have knurled rims and colour-coded pointers. The illuminated keys show which functions are active. Math and Bode sit below the waveform. Use the sun icon beside the theme controls to toggle trace glow.

View two channels live. Set coupling, probe attenuation, voltage scale, timebase and trigger from the side panel. Use averaging and stabilization to make repetitive signals easier to read. Inspect a full capture in the overview and place time and voltage markers by hand or automatically. Hover over a flagged measurement to see why it may be clipped.

Click a reading to choose what it shows. Drag any row to move that channel’s three readings to another corner. Dropping on the other channel swaps their positions. DGscope remembers both the measurements and their locations. In **Display → Graph**, turn the brief lighting of dials and displays on or off.

### Signal generator and multimeter

| Signal generator | Multimeter |
| --- | --- |
| [![Square-wave preview and generator settings](docs/beta/signal-generator.png)](docs/beta/signal-generator.png) | [![Large multimeter reading with colour bar and history](docs/beta/multimeter.png)](docs/beta/multimeter.png) |

In **Generator**, preview the waveform before applying it. Set the frequency in Hz, kHz or MHz, choose an output level and use presets or load a custom waveform. The enlarged preview shows frequency, duty cycle where applicable and the output state. The green output indicator shows when the meter has confirmed that the generator is on. Check for pending changes before applying settings.

Switch to **Multimeter** for a large seven-segment display, a scaled colour bar and a history of readings. Select the measuring function directly and save readings to CSV.

### Logic levels and ripple

The **1/0** button puts a **1** at the top of every high pulse and a **0** at the bottom of every low pulse. Each channel uses its own high and low levels, so a 3.3 V and a 1.8 V logic family are both labelled period by period, each at its own frequency. A floating or analog line gets **?** at its own level. When the pulses pack so tightly that the labels would overlap, the per-pulse labels stay off instead of piling up. Zoom in or widen the window and they return.

[![Logic-level 1 and 0 badges above and below every pulse on two digital channels at different frequencies](docs/beta/logic-levels.png)](docs/beta/logic-levels.png)

The **Ripple** button finds the periodic ripple on a supply and draws its top and bottom markers with a Vpp and frequency badge. A **?** replaces the reading when noise, clipping or too little vertical resolution makes the measurement unreliable.

[![AC-coupled 100 mV ripple with top and bottom markers and a 100.0 mVpp badge](docs/beta/ripple.png)](docs/beta/ripple.png)

### Spectrum, Bode and X-Y

Open **Spectrum** to see the frequency plot below the time-domain signal. Follow a spectral peak and adjust the frequency span. Drag the divider to resize Spectrum, Bode or Decoder, or double-click it to reset the panel height. DGscope remembers each panel's height. Meter-side decoding and Bode sweeps depend on the features advertised by the connected OpenOSC firmware.

[![Scope waveform and spectrum centered on a 1 kHz peak](docs/beta/spectrum-analyzer.png)](docs/beta/spectrum-analyzer.png)

The **X-Y (Lissajous)** toolbar button opens a window with CH1 on the X axis and CH2 on the Y axis, both from the same capture instants. A quarter-period shift draws a circle. Two signals in phase draw a line. Under the plot it reads the phase of CH2 against CH1 in degrees, the amplitude ratio in dB and the frequency from CH1. The reading uses one Fourier term at that frequency, so a DC offset does not move it.

### Save a measurement

The scope header distinguishes the physical meter from simulation. Continuous scope CSV logs include a source column. Logging stops on a write failure and reports the number of rows successfully written.

Copy the plot, grid and markers included, to the clipboard as a PNG image from its context menu or with **Ctrl+Shift+C**.

For a complete record, press **Ctrl+Shift+E** or choose **Rapport (PDF)** on the Capture page. The first page of the PDF shows the plot and the meter, firmware and app versions. The second page lists time/div, channel settings, trigger level and the measurements on screen.

## Protocol decoder

Open **Decoder** and choose **Meter** for the instrument decoder or **PC** to analyze a full capture locally. Press **STOP** or **Single** and select the protocol, channel and bit rate where applicable. PC decoding requires raw samples, one point per sample. The available record depth depends on the instrument and the number of enabled channels.

The PC tab supports UART, RS-232, RS-485, I²C, SPI, CAN and CAN FD, LIN, DMX512, Modbus RTU, 1-Wire, MDIO, WS2812 and infrared (NEC and RC5). Search the event table or show only errors. Select a row to locate the event on the waveform. The counter shows visible and total events. Use the arrows to jump between visible errors. The CSV menu exports all events or just the filtered rows with their original indices.

![PC decoder with a selected byte in a simulated UART capture](docs/beta/decoder-pc.png)

### Logic Analyzer

Select **Ulegqin** between Decoder and Xgecu to inspect eight digital inputs (D0–D7) with the existing PC protocol decoders. Select a decoded byte to zoom in on its waveform and use cursors A and B to measure timing. The USB analyzer connects directly to the PC and uses its own clock, independent of CH1 and CH2. Drag the window edges to resize it or double-click the title bar to maximize or restore it. Protocol settings stay visible while the event list scrolls.

**Hardware target** — [Ulegqin 8-channel USB Logic Analyzer, 24 MHz](https://www.amazon.nl/dp/B0GY87RSCN). DGscope requires a device recognized by sigrok’s `fx2lafw` driver. The sigrok demo driver has been tested up to 24 MS/s. Compatibility with this specific Ulegqin model still needs a physical test.

![DGscope Logic Analyzer showing D0–D7 and a selected UART byte on D0 in demo mode](docs/beta/logic-analyzer.png)

1. For a physical capture use an eight-channel FX2 analyzer supported by [sigrok](https://sigrok.org/wiki/Fx2lafw). Install [sigrok-cli](https://sigrok.org/wiki/Downloads) with the matching firmware files. On Windows check the analyzer's USB driver in PulseView. Close PulseView before acquiring in DGscope. Select **sigrok-cli…** if the executable is outside the standard directories and PATH.
2. Connect one analyzer, select **Find USB**, then choose the sample rate and depth. **Capture** normally reads one block. The software trigger accepts a block containing the selected edge and sets time zero at its first occurrence. A miss or short transfer leaves the previous capture on screen. Enable **Continuous USB** for a rolling buffer with adjustable pretrigger history. Stop manually to keep the latest samples or trigger on an edge, an eight-bit pattern, a short high pulse, a missing rising edge or a falling edge after an idle-high interval (UART start candidate). Durations are in samples. Decoding runs on the final block.
3. **Demo** works offline. Try UART on D0 at 115200 baud, 8N1, or SPI mode 0 with D1 as CLK and D2 as DATA. Assign digital inputs in the PC decoder and select an event to zoom. Use the wheel to zoom, drag to pan, and left/right click to set A/B. **Samples CSV** exports all eight inputs and timestamps. The decoder has its own event export.

When opened, Ulegqin scans for a compatible FX2 device. If **Connect USB Device** appears, connect the analyzer and retry, choose **Demo** for simulated samples or cancel. If sigrok-cli is missing, use the program picker.

![USB connection prompt for the Ulegqin analyzer](docs/beta/usb-connect.png)

### Xgecu programmer on Windows

Select **Xgecu** to launch the installed Xgpro software. DGscope checks the installer registry entry, Start menu shortcut and common folders once. Change the saved executable under **Connection → Xgecu settings**. If the file is missing, the settings open automatically. Use **Detect automatically** to repeat the search.

Each launch checks for the XGecu USB device identified by the WinUSB driver (`VID_A466&PID_0A53`). If it is unavailable, choose **Try again**, **Offline** to open Xgpro anyway, or **Cancel**. Programming and any subsequent prompts are handled by Xgpro.

### Terminal

Open **Decoder → Terminal** and select CH1 or CH2 as the UART RX probe. Use **STOP** or **Single** to capture the signal. Choose or enter the baud rate, then switch between ASCII and hexadecimal or invert the signal. The terminal decodes 8N1 with an automatic voltage threshold. Use at least four raw samples per bit and preferably ten or more.

![Terminal reading a simulated UART signal from CH1](docs/beta/terminal.png)

The popup reads the latest full capture and reinterprets it when you change settings. RUN clears the held data. This is a receive-only view of the probe signal. It does not open a serial port or provide a continuous stream between captures.

Choose **Auto** in the baud list to estimate baud rate and polarity in the terminal or the PC UART decoder, including Ulegqin inputs. At least three complete frames and enough single-bit transitions are needed. Confirm the result against known data. A repetitive waveform can be ambiguous.

## IC database

Select **Database** below **Toolset**. Search 5,650 entries offline by name or function. Click a numbered pin in the top view to highlight it and see the probe readings. Check the exact package, orientation and ratings against the manufacturer's datasheet before connecting anything. The 4,406 classic IC layouts cover two-row packages and square PLCC packages with 44, 52, 68 or 84 pins. Drawings are schematic. The classic collection links 3,779 entries to datasheets or reference manuals. Some cover a part family or a later revision, such as a 74LS A variant. Confirm the suffix and use the Mouser search for alternatives.

![IC database with a 74HC00 and probe measurements](docs/beta/ic-database.png)

- **Measure** shows the selected scope channel or the current multimeter reading. Move the probe yourself.
- Filter by component family or diagram type. All entries have a pinout. **Internal circuit** covers 2,244 parts with specific logic, analogue or functional diagrams. Another 2,162 have a **Function block** view that groups labelled pins by role, including address, data and GPIO. It does not infer internal wiring.
- **Internal circuit** includes 79 parts with live logic tests, 293 amplifier and comparator layouts, 29 timer layouts and 1,843 other diagrams. Examples include CMOS 4000 logic, small 74-series gates, multi-input gates, flip-flops, decoders, multiplexers, shift registers, optocouplers, isolators, current sensors, serial memory, octal bus transceivers, 74-series three-state buffers, 4066 switches, latches, linear regulators, RS-485 transceivers, PIC12 GPIO and voltage references. Numbers beside multi-input symbols refer to physical pins. Select a signal pin to see the associated stage. On an amplifier, click + or − to select the corresponding input, or click the triangle centre to select the output.
- **Live test available** filters for supported buffers, inverters and gates with two to four inputs. For eight- and thirteen-input NAND gates, the Logic tab summarizes the truth table. Capturing all inputs and the output simultaneously would require more than eight channels. Click a gate or signal pin to highlight its connections. Yellow and blue mark inputs A and B. Green marks the expected output Y. Switch between gate shapes and rectangular IEC symbols. Supply ranges are family references, never measurements. Check the exact manufacturer and suffix before applying power. Drag the window edges to scale the drawing or double-click the title bar to maximize and restore it.
- **Live test** compares the latest rolling Ulegqin buffer with the selected truth table. Connect the displayed inputs (A through D as applicable) and Y to distinct digital channels, then start **Continuous USB** in Ulegqin. A red result indicates a mismatch in the displayed buffer. Check wiring, input thresholds and settling time before suspecting a faulty chip. A dash means the combination has not been observed. A mixed result shows both levels.
- **Check last capture** uses the last completed recording. The lookup and comparison assume that you connected the selected pins to the assigned channels.
- **R / L / C** estimates an isolated component from the AC voltage ratio across a series reference resistor and the component. Use a single sine wave and a common ground. The estimate assumes an ideal component.
- **Datasheet** opens the linked reference when available. **Find PDF** searches AllDataSheet when a reference is missing. **Mouser** searches by part number. External references may change. The embedded [KiCad, ChipDB and RetroLib data](data/ic/README.md) have [separate license terms](data/ic/LICENSE.txt).

### Microcontrollers and development boards

Use **Board and chip layouts** to browse 1,244 additional entries, each with a reference link. These include ESP32 and ESP8266 modules and boards, Arduino, Raspberry Pi GPIO headers and Pico, STM32, Teensy, AVR and PIC. Search for a model such as `ESP32-DevKitC` or combine a family and a pin label, for example `Pico GPIO26`.

Switch between **Top** and **Bottom** to keep track of the same contact when turning the board over. Select a function such as UART, I²C or SPI to highlight matching labels. The firmware determines which functions are active. Board numbers can be diagram positions. Follow the silkscreen and verify the revision before probing. Drawings show the mapped headers and may omit auxiliary connectors and test pads.

Open **Board info** for alternate functions, supply limits and startup notes where documented. Check the exact input mode and voltage rating before connecting a 5 V signal. The LILYGO T-Display-S3 view follows the header numbering in the schematic. M5Stack Atom entries show the four-wire Grove connector in cable colour order.

![ESP32 development board with colour-coded pins](docs/beta/ic-controllers.png)

![LILYGO T-Display-S3 with boot and GPIO notes](docs/beta/ic-board-info.png)

### IC diagram examples

![74HC00 internal circuit with the first NAND gate selected](docs/beta/ic-gates.png)

| LM358 dual op amp | NE555 timer |
| --- | --- |
| [![LM358 signal paths](docs/beta/ic-opamp.png)](docs/beta/ic-opamp.png) | [![NE555 functional stages](docs/beta/ic-timer.png)](docs/beta/ic-timer.png) |

### Retro computers and signal tracing

Choose **Retro computers** or **Retro PCs**, then select the system and board revision. Select **74LSxxx** directly to browse a logic family. Use **In category** to narrow the results. **Entire database** searches across families, keeping your diagram and collection filters. Try `C64 CIA`, `MSX PSG` or `Atari RIOT`. Mark a favourite with the star. **Recently used** remembers the last 20 distinct selections on this computer when you click an entry, confirm a search or select a pin.

Filter the list by package and pin count together, or enter a marked part such as `DM74LS00N`, `SN74ALS245N`, `74F74N` or `SN74AHC244PWR`. An exact part number takes priority over a generic match. Confirm the suffix and package before use. **Add note** stores a private repair note for this part number in local settings. Select **With notes** to find annotated parts. Save an empty note to delete it.

Choose a computer, then a model or board revision. Search for a location such as C64 U5, C64 U31 or 1581 U4. U31 on C64 250407-04 and 250425-01 identifies different clock circuits. **All models** shows the alternatives. The location index is partial. Check the printed assembly number and the exact device suffix before considering a replacement.

Try **250469 U9** for the C64C SID, **324003 UAB1** for the VIC-20 VIA or **128K IC32** for the Spectrum sound chip. Select the C64C board revision to distinguish external colour RAM on revision A from integrated colour RAM on revision B.

Open **System documentation** in the test plan where available for schematics, service manuals or machine references. The pinouts and measurement plans work offline. For example, **A4000 U890** opens the Ramsey memory controller, **NMS8255 IC153** finds the Philips floppy controller and **Falcon030 U31** selects the PLCC version of the MFP. The reference clock belongs to the displayed chip. On the MSX turbo R it is the YM2413 sound clock.

For a **ZX Spectrum 48K**, select the PCB issue before looking up an IC number. Try `IC5` for the two ROM pinouts or `IC27` for the ZX8401 on Issue 5 and 6A. The **48K** overview combines alternatives. Under **Retro PCs**, try `U74` on the IBM AT for the 80286 or `U64` on the original Tandy 1000 for the 8088 in minimum mode. Lists show each part number once. **Test plan** lists the board positions for that part.

Search for **326298 U32** to locate the early C64 clock circuit, **250466 U10** for a later C64 RAM chip, **Apple IIe B4** for the CPU or **VG8235 U38** for the Philips Z80. If more than one chip is listed at the same position, check the marking on your board.

The 88 reference profiles also cover Commodore VIC-20, 16, 116, Plus/4, 128, PET and 1541/1571/1581 drives, Amiga 500+, 600 and 1200, MSX2 and MSX2+, ZX81 and Spectrum 128K, Atari 130XE, ST and STE, Amstrad CPC, Apple IIe and IIc, IBM PC, XT and AT, BBC Micro, Acorn Electron, TRS-80 and Tandy 1000. Each profile is a selection of supported parts. For example, the IBM AT plan uses the timer clock. Further profiles cover the SX-64, MAX, C128D and DCR, Amiga 1000/2000/3000/4000, CDTV, CD32, ZX80, Spectrum 16K and +2 through +3, Sinclair QL, Atari 400/800, XL/XE, XEGS, Mega ST/STE, TT030 and Falcon030, Philips VG and NMS models and Panasonic turbo R ST and GT. See [sources and package limitations](data/ic/README.md).

Open **Test plan** and select a symptom for troubleshooting hints. A note appears when there is a known substitution or a variant to check. The plan includes a clock test point, reset sequence and expected signal activity. For shared parts such as the Z80, choose the machine in the plan. The pin numbers refer to the chip named in each step. These are nominal references for specific boards. Check your revision and video standard before comparing readings.

| Family | Representative parts |
| --- | --- |
| Commodore 64 | 6510, PLA, VIC-II, SID, CIA, BASIC and KERNAL ROMs, 4164 and 2114 RAM |
| Commodore Amiga 500 OCS | 68000, Fat Agnus 8370/8371, Denise, Paula, Gary and CIA |
| MSX1 | Z80, TMS9918A/9928A VDP, 8255A PPI and AY-3-8910 PSG |
| ZX Spectrum 48K | ULA, Z80, ROM, lower and upper RAM, LM1889N and revision-specific memory logic |
| Atari | 800XL SALLY, ANTIC, GTIA and POKEY, plus 2600 6507 and RIOT |
| Apple II Plus | 6502, 4116 DRAM and supporting 74LS logic |

### Comparing a test point

Choose **Test plan → Test points** on a supported board. DGscope selects the reference IC and highlights the physical pin. Choose a clock, supply or reset point from the list, or click a supported pin. Select the matching clock rate where multiple standards or operating modes are listed. Connect CH1 or CH2 to that pin and verify ground, the probe ratio and the actual board revision.

The drawing illustrates the expected signal. It does not show the measured trace or specify a duty cycle. The comparison uses the latest scope measurements. The default tolerances of ±2% for clock frequency and ±5% for mean supply voltage are adjustable screening values. Reset checks use the released level only, with indicative low and high thresholds of 0.8 V and 2.0 V. Inspect the captured waveform to verify pulse length, clock gating, ripple and transitions. A discrepancy alone cannot identify a faulty chip.

**Set scope** requests the displayed timebase, DC coupling, 2 V/div and zero offset on the selected enabled channel during RUN. It preserves the probe ratio and trigger settings. The timebase is shared by both channels. The app does not start acquisition or drive the circuit.

[![C64 clock reference and measurement controls](docs/beta/ic-signals.png)](docs/beta/ic-signals.png)

[![Fat Agnus PLCC-84 and Amiga 500 test plan](docs/beta/ic-agnus.png)](docs/beta/ic-agnus.png)

Select **Retro computers** in the category filter or search for a device such as **MOS 6510**, **6502**, **Z80**, **6809**, **6522**, **8255A**, **2114** or **6116**. In the internal view, click a physical pin number in a group such as CLK, RESET, ADDR or DATA. Grouped pins share a function and can carry different signals.

In **Measure**, select the Ulegqin input D0–D7 wired to the pin. The readout shows edge count, percentage high, final level and capture duration. It uses the continuous preview when available and labels the last recording separately. Moving the selection does not move the probe. Recapture after rewiring. A steady level alone does not establish a fault.

| MOS 6510 processor | ULN2003 Darlington driver |
| --- | --- |
| [![MOS 6510 bus and clock pins](docs/beta/ic-retro.png)](docs/beta/ic-retro.png) | [![ULN2003 paired inputs and outputs](docs/beta/ic-driver.png)](docs/beta/ic-driver.png) |

Other profiles cover 74-series counters and registers, motor drivers, switching regulators, SPI memory, RS-232 transceivers, ADCs and DACs, AVR and PIC ports, and optocouplers. The Darlington view shows the base-emitter resistors, common emitter rail and flyback diodes. Select E or COM to identify its package pin. The diagrams simplify internal circuitry and omit parasitic structures.

## Toolset

Use the **Toolset** to check a circuit value or plan a capture. Its menu puts all 108 calculators in a single grid. Type part of a name to filter the keys, press Enter to open the first match or Esc in the search field to restore the full grid.

[![Toolset menu with 108 keys including RF matching, timing and oscilloscope calculations](docs/beta/toolset-menu.png)](docs/beta/toolset-menu.png)

Choose a key to see the schematic, formula, inputs and results together. **Back to menu** returns to the grid. The drawings use IEC-style rectangular resistors and logic gates.

The last four rows group 24 additional calculators by topic.

| Area | Calculators |
| --- | --- |
| RF | T and π attenuators, reflection and SWR, RF power and dBm, quarter-wave matching, coaxial cable |
| Components | Series and parallel capacitors, uncoupled inductors, star to delta, delta to star, resistor drift, thermal noise |
| Conversion and timing | ADC effective bits, clock jitter, alias frequency, PWM pulses, 16-bit timer registers, AVR UART baud rate |
| Measurements and transients | Record length, FFT bin spacing, phase delay, RL step response, inductor energy, capacitor ESR |

[![Wheatstone bridge with four IEC resistor symbols and a voltmeter](docs/beta/toolset-wheatstone.png)](docs/beta/toolset-wheatstone.png)

The **Kleurcode** page shows the resistor colour code on its own: four- and five-band resistors sit side by side, with the horizontal resistor, the band selectors and the value beside the schematic.

[![Toolset colour code page with four- and five-band resistors, a horizontal 4.7 kΩ ±5% resistor, the formula and the band selectors](docs/beta/toolset-colour-code.png)](docs/beta/toolset-colour-code.png)

## Wave Sketch and instrument themes

You can send a custom waveform to the generator or change the appearance of the instrument itself. Both editors let you preview your changes on the desktop.

| Wave Sketch | Instrument Theme Editor |
| --- | --- |
| [![English waveform editor with a stepped-amplitude sine wave](docs/beta/wave-sketch.png)](docs/beta/wave-sketch.png) | [![English instrument theme editor with a live colour preview](docs/beta/instrument-theme-editor.png)](docs/beta/instrument-theme-editor.png) |

- **Wave Sketch.** Draw a generator waveform freehand or with straight segments, edit the sample count and rate, and undo changes. Open or save OpenOSC waveform CSV files. Replay uses the displayed trace and adapts the table to the meter and sample rate. Isolated pulses are retained during reduction, but multiple edges can merge. Check the preview before SET. Peak envelopes require a new raw capture. On instruments with arbitrary waveform support, **SET** transfers the waveform to the meter.
- **Instrument Theme Editor.** The pencil icon beside the app theme button opens a colour editor in the scope area. Preview the palette on the scope, multimeter, generator and menu screens. Start from a preset, edit individual colours, then open or save an OpenOSC theme JSON file. With the meter in **Recovery** (restart it while holding **F2**), **Save to instrument** writes the theme to `openosc/UI/theme.json`, sets `display.theme` to `custom` in `settings.json`, keeps a `.bak` of both files and reads them back. The first write also records the original display settings in `settings.json.dgscope`. **Built-in theme** restores `display.theme` to `builtin` and the remembered plot preference after any number of custom writes. **Previous state** restores `settings.json` and `theme.json` from the `.bak` files, one write back. Restart the meter to apply the theme.
- **Get current instrument theme.** Shut down the meter normally and restart it with **F2** held. Once Windows shows the OpenOSC recovery drive, open the editor and click **Get current instrument theme**. DGscope checks whether the meter was using the built-in appearance or a custom theme. This reads the meter over its recovery drive. The normal COM connection exposes measurement data and supported files. [OpenOSC desktop SCPI](https://github.com/bve/OpenOSC/blob/main/docs/SCPI_DESKTOP.md#files)

## Image Converter

**Image Converter** turns photos and diagrams into 320 × 240 RGB PNG files for the OpenOSC screenshot viewer on the ZT703S and ZT706S. It works offline and supports both English and Dutch.

1. Open **Instrument menus → Instrument files → Convert images**.
2. Choose one or more images. Select a file to preview it on a 320 × 240 canvas. Large images are scaled to fit without changing their proportions. Small images are centred at their original size on a black background.
3. On Windows, start the meter with **F2** held and connect the Recovery drive over USB. Click **Save to instrument** to place the PNG in `openosc/SCREENSHOTS`. If the filename already exists, DGscope adds a numbered suffix. You can also use **Save OpenOSC PNG** to save a local copy.
4. Safely eject the drive and restart the meter normally. Open **Settings → Files & USB → Screenshots** on the meter.

The converter supports JPEG, PNG and BMP. See the [original OpenOSC Image Converter](https://github.com/Nikonist/OpenOSC-Image-Converter) and [OpenOSC PNG format](https://github.com/bve/OpenOSC/blob/v0.23.3/src/screenshot/png.cpp) for the device format.

## Device maintenance and updates

Browse supported files on the meter and preview recordings in the app. A step-by-step firmware wizard for the ZT703S displays the installed and downloaded versions and guides you through the F1 and F2 update stages.

DGscope checks once a day for a newer release and shows a notice in the status bar. Click it to open the release page. Right-click it to stop checking. When a meter is connected, DGscope also checks once a day whether OpenOSC has a newer release for that model. On the ZT703S the notice opens firmware maintenance. On the ZT706S it opens the OpenOSC release page. Right-click the notice to hide that version or stop firmware checks.

## AI and phone access

The same server that connects the [Android client](#android-client) also serves local AI clients over MCP. DGscope keeps the USB connection to the meter and shares the frames it already retrieves with both types of client.

Open **Server settings** beside the MCP switch on the top toolbar to configure the server and display the QR code. The server is off by default.

### Connect an MCP client

MCP listens on `http://127.0.0.1:8731/mcp` using Streamable HTTP (protocol revision 2026-07-28).

- **Tools** — `device_status`, `get_settings`, `capture_waveform`, `get_measurements`, `screenshot`, `set_channel`, `set_timebase`, `set_trigger`, `run_control`.
- **Resources** — `dgscope://status`, `dgscope://settings`, `dgscope://waveform/1`, `dgscope://waveform/2`, `dgscope://screenshot.png`.

For Claude Desktop, add the following server configuration.

```json
{
  "mcpServers": {
    "dgscope": {
      "type": "http",
      "url": "http://127.0.0.1:8731/mcp"
    }
  }
}
```

### Shared control and network access

When two clients send commands, the most recent writer holds control for three seconds. Other clients can still read measurements during that time. Each client can send up to 20 write commands per second.

Keep LAN access on a trusted network. The server provides neither authentication nor TLS. Direct access from another network would require router port forwarding and would expose full instrument control to anyone who could reach the port.

Without the GUI, `make mcp-stand` starts the same endpoints on the internal
virtual meter for testing with MCP Inspector or a phone.

## Feedback

Found a bug or have an idea? [Open an issue](https://github.com/davegrond/DGscope/issues/new/choose). For a bug, use **Info → Probleem melden** in the app (the English interface calls it **Report a problem**). DGscope shows a report with its version, operating system and Qt versions and the current meter connection. Review the text, copy it and paste it into the bug report. The report contains no measurements or SCPI traffic. It does include the COM port and the meter model and firmware.

## Build from source

The app is written in C++17 and uses Qt Widgets, Serial Port, Network and zlib. The downloadable Windows build was built and tested on Windows 10 and 11. The source also contains build targets for macOS and Linux.

- **Windows:** Install [MSYS2](https://www.msys2.org/). From UCRT64, run `setup_msys2.sh` once, then `make`. Run `make test` to run the Windows regression tests without a connected instrument. Run `make screenshots` to rewrite the front-page screenshots in `docs/beta` from a simulated meter state. Before a release, `make release-links VERSION=1.0` points only the download links above at the new tags. `make check-release-links` fails when a label and its URL disagree.
- **macOS:** Install Qt with Homebrew and run `make -f Makefile.mac zip`.
- **Linux:** Install `qt6-base-dev`, `libqt6serialport6-dev` and `zlib1g-dev`, then run `make -f Makefile.linux`.

### Simulator endurance test on Windows

Run `make soak` from UCRT64 to exercise the virtual meter without opening a physical port. The test reconnects 100 times, runs 100 STOP/RUN cycles, checks 1,000 timebase changes and renders every theme. It then checks for fresh frames for 30 minutes and reports the process's private memory usage every minute. Use `make soak SOAK_SECONDS=180` for a three-minute monitoring phase with the same initial checks.

## Releasing

Ordinary pushes and pull requests select builds by changed files. Documentation updates run link checks, desktop and Android changes build their respective platforms, and shared version or palette changes build both. Manual runs include the additional platforms.

Only when preparing a release on `smooth-nl`, add `DGscope-CI: release-prep` as a separate trailer in the source commit. The preparation pushes then run lightweight checks. The release script tests the updated version locally and pushes the final branch commit and release tag atomically. The tag always runs the full Windows and Android checks. If preparation stops before tagging, complete the release or trigger a manual build.

For example, to publish version 1.0, write the highlights in `release/1.0.md` and run the following command from UCRT64.

    make publish VERSION=1.0

This checks the current version and README links, bumps `core/version.h`, points the download links above at the new tags, regenerates the screenshots in `docs/beta`, prepends `CHANGELOG.md`, commits, tags and pushes the release. The tag workflow builds the Windows package, verifies the draft and publishes it. Then `make publish` copies the published EXE and the APK into `build/local/`, so the release can be started from the checkout. Use `make sync-local VERSION=1.0` to fetch those files again without a new release. Use `make release` to prepare and push without the workflow check, or `make verify-release VERSION=1.0` to check an existing release. Use `make screenshots` or `make release-links` for those steps on their own.

## Credits and license

The embedded [Philips PM5544 test card by Ebnz](https://commons.wikimedia.org/wiki/File:Philips_PM5544.svg) is used under [CC BY 2.5](https://creativecommons.org/licenses/by/2.5/). DGscope uses the Wikimedia Commons PNG rasterization and simulates composite encoding and decoding, which changes the reproduced image.

DGscope uses [OpenOSC firmware by bve and contributors](https://github.com/bve/OpenOSC). This repository is distributed under the [MIT License](LICENSE).
