# Changelog

## DGscope 2.60 – 2026-12-28

The Android panel uses the shorter **Settings** label in both English and Dutch.

## DGscope 2.59 – 2026-12-28

The Android panel is now available in Dutch and English. Choose a language under **Settings → System → Language** to switch on the spot. DGscope remembers the choice, and uses the phone's language on first launch when it is Dutch or English.

## DGscope 2.58 – 2026-12-28

The Android panel is now available in Dutch and English. Choose a language under **Settings → System → Language** to switch on the spot. DGscope remembers the choice, and uses the phone's language on first launch when it is Dutch or English.

## DGscope 2.57 – 2026-12-20

- Search the offline IC database faster with precomputed part descriptions, aliases, controller pins and board keywords. Results still update immediately as you type.
- Use the existing board index and populate pin labels in one batch when switching components.
- Check multiple socket references on the same board and clear stale pin labels when a query returns no components.

## DGscope 2.56 – 2026-12-20

- Look up 498 additional board positions across 21 existing profiles and three new Commodore 64 revisions (326298, 250441 and 250466).
- Search for Apple II grid locations such as Apple IIe B4. Other examples include VG8235 U38, 800XL U22 and A1200 U34.
- Browse 5,650 offline entries including 25 additional chips and package variants. Check the PCB revision and markings where several alternatives share a position.

## DGscope 2.55 – 2026-12-20

- Find chips by markings such as SN74ALS245N, 74F74N and SN74AHC244PWR. Search now handles more manufacturer prefixes, package endings and gate counts.
- Exact catalogue names keep priority. The search preserves logic families and A revisions when removing a package suffix.

## DGscope 2.54 – 2026-12-20

- Scope replay adapts the DAC table to the meter, capture duration and nominal sample rate. Short positive and negative pulses between the old fixed sampling points are retained.
- Replay warns about time resolution and frequency rounding. Peak envelopes require a new raw capture because their sample order is unknown.

## DGscope 2.53 – 2026-12-20

- Browse the offline IC database by category, logic family, computer and board revision. Select Retro PCs or a family such as 74LSxxx directly and clear all filters with one click.
- Explore 73 additional pinouts, bringing the offline catalogue to 5,625 entries. The ZX Spectrum 48K profiles distinguish Issues 2, 3, 4A/4B and 5/6A, including ROM alternatives and the ZX8401.
- Look up motherboard positions for the IBM PC, XT, AT Type 2 and original Tandy 1000. The Tandy now uses the 8088 minimum-mode pinout. Check the linked manuals for revision differences and optional sockets.

## DGscope 2.52 – 2026-12-20

- Generator SET now enables and verifies the output, returns to scope mode, resumes acquisition and runs AUTO. A stopped trace is replaced by the newly scaled signal without a separate button press.
- The virtual meter now supports AUTO and reports the resulting scope settings. A regression test switches from a held trace to a square wave and then a sine wave at a different frequency.

## DGscope 2.51 – 2026-12-19

- The embossed scope symbol now forms the D in the toolbar wordmark, with a two-pixel gap before the G. Simulator moves between Single and Auto.
- Launch Xgpro from the new Xgecu button on Windows. The first lookup saves the executable path. Change it or repeat detection in Connection → Xgecu settings.
- Xgecu and Ulegqin check USB availability when opened. Retry, cancel, open Xgpro offline or explore the analyzer demo without hardware.
- Refresh the screenshots and document the USB connection prompt and the developer handover.

## DGscope 2.50 – 2026-12-18

- Inspect more detailed board drawings with plated contacts, connectors, shields and silkscreen. Selecting a contact on the underside keeps that side visible.
- Browse 5,552 database entries including the LILYGO T-Display-S3, six M5Stack Atom Grove connector maps and four ESP32 development board variants.
- See expanded pin labels on 575 existing entries. Board info includes supply, GPIO limits, boot and reset guidance where documented. Check the exact revision and pin mode before connecting hardware.

## DGscope 2.49 – 2026-12-18

- Find 1,233 more boards, modules and microcontroller variants in the embedded database, bringing the total to 5,541. The additions include ESP32, ESP8266, Arduino, Raspberry Pi, STM32, Teensy, AVR and PIC.
- Switch between top and bottom views while keeping the same contact selected. Highlight labelled functions such as UART, I²C and SPI and use the existing probe readout.
- Search pin labels and browse by family or layout. Check the linked documentation, board revision and firmware before probing. The drawings are schematic and may omit auxiliary connectors.

## DGscope 2.48 – 2026-12-18

- 79 profiles across 31 system categories. Add the SX-64, MAX, C128D/DCR, six Amigas, ZX80, Spectrum variants, QL, Atari 8-bit and ST successors, Philips MSX and Panasonic turbo R models.
- 4,308 offline IC entries with 2,211 specific circuit or functional diagrams. New layouts include Fat Buster, Ramsey, two Gayle variants, 8372B Agnus, ZX81 ULA and the Falcon PLCC MFP.
- Find parts by board position with searches such as A4000 U890, NMS8255 IC153 or Falcon030 U31. Open available system documentation from the test plan. Verify the actual model, board revision and package before measuring.

## DGscope 2.47 – 2026-12-18

- 4,301 offline parts, including 18 new pinouts for Commodore, Amiga, Atari ST, ZX Spectrum and Amstrad CPC. PLCC views now handle 44, 52, 68 and 84 pins.
- 41 board profiles with separate C64C 250469 A and B layouts. Find the short-board SID at U9, the VIC-20 VIA at UAB1 and the Spectrum 128K sound chip at IC32.
- Expanded parts and location indexes, including the C128 MMU, PLA, VDC and VIC-IIe. Repair hints follow the selected board.

## DGscope 2.46 – 2026-12-18

- The desktop toolbar pairs a silver DG and sine trace with a blue steel scope wordmark and square wave. Raised highlights and shadows follow the brushed finish in light and dark themes.
- Logo placement, control spacing and startup splash colours stay the same.

## DGscope 2.45 – 2026-12-18

- The desktop toolbar now shows a recessed DGscope emblem and wordmark with a brushed steel finish. Light and dark themes use different shades to keep the lettering legible.
- The toolbar layout and logo dimensions stay the same. The startup splash retains its original colours.

## DGscope 2.44 – 2026-12-18

- Open Test points in a retro test plan to select its reference chip and physical pin. Choose a clock rate, supply or released reset level and inspect a schematic reference waveform.
- Compare CH1 or CH2 readings with adjustable clock and supply tolerances. Missing, clipped or uncertain readings receive separate indications. Reset checks apply to the released level only.
- Request a scope preset during RUN with DC coupling, 2 V/div, zero offset and a timebase for the selected point. Confirm the probe ratio and board variant before use. The README shows a simulated C64 clock measurement.

## DGscope 2.43 – 2026-12-18

- Browse 39 model and board profiles, including the additional Commodore computers and drives, Amigas, Atari systems, MSX, Sinclair, Apple, Amstrad, Acorn, IBM, TRS-80 and Tandy families. Select a revision or search for a board position such as C64 U31 or 1581 U4.
- Inspect 49 new pinouts including character ROM, clock, DRAM, EPROM, TTL, Z80 peripherals, floppy, video and sound chips. The catalogue contains 4,283 entries and 3,656 reference links.
- Select a symptom in the test plan for troubleshooting guidance. Check variant notes for selected parts such as Agnus and the 1581 controller. Reference profiles cover selected parts and positions. Verify your actual board before probing or replacing components.

## DGscope 2.42 – 2026-12-18

- Combine package and pin-count filters with family and text searches. Find common manufacturer markings such as DM74LS00N while keeping exact part matches first.
- Save a local repair note per IC, retrieve annotated parts through With notes, and clear a note by saving empty text.

## DGscope 2.41 – 2026-12-18

- Search within a family or across the offline IC catalogue. Combine a computer and a function such as C64 CIA or MSX PSG. Save favourites and revisit the last 20 parts.
- Open the test plan for Commodore 64, Amiga 500 OCS, MSX1, ZX Spectrum 48K, Atari 800XL, Atari 2600 or Apple II Plus. Compare clock, reset and bus activity with the named reference board. Confirm the exact board revision before probing.
- Explore the 84-pin Fat Agnus package and the new custom chip pinouts. The database now contains 4,234 parts with 3,520 linked references and a PDF search for missing documents.
- Inspect individual channels and shared enables on 74-series three-state buffers and 4066 switches. The README includes the Amiga test plan and refreshed screenshots.

## DGscope 2.40 – 2026-12-17

The IC database now shows clearer Darlington circuits for 21 seven- and eight-channel driver parts.

- Follow each angled emitter arrow through a vertical lead to the next connection. The drawing includes the base-emitter resistors and flyback diodes.
- Trace the separate E and COM rails to their physical pins. Select a rail to identify its function.
- See the series Zener on ULN2002 and ULN2802 variants and the direct base input on the ULN2801A.

The diagrams are simplified functional schematics. Software checks cover channel pairing, input variants and rail selection. Physical hardware was unavailable.

## DGscope 2.39 – 2026-12-17

DGscope now includes 4,217 IC entries and 2,116 specific circuit or functional views. The new Retro computers filter brings together processors, interface chips, video and sound chips, and memory.

- Explore 72 added parts including the MOS 6502 and 6510, CIA, VIC-II and SID variants, 2114 and 6116 RAM.
- Click individual pin numbers in clock, reset, interrupt, address and data groups. Select Ulegqin D0–D7 in Measure to see edge count, time high, last level and capture duration for a manually connected probe. Live data and recorded samples are labelled separately.
- Explore additional counters, registers, Darlington arrays, motor drivers, switching regulators, SPI memory, UART interfaces, ADCs, DACs, MCU ports and optocouplers.

Functional groups show related terminals. They do not indicate that the pins are wired together. Confirm the exact part, package and ratings before connecting equipment. Software checks passed. Physical measurements are pending.

New 65xx data adapted from RetroLib 3.0.0 by Nicholas Parks Young (CC BY-SA 4.0). See the embedded credits and data/ic/LICENSE.txt for details.

## DGscope 2.38 – 2026-12-17

The IC database now includes 1,101 specific diagrams across 4,145 entries.

- Trace the transmit and receive paths on 47 RS-485 transceivers.
- View GPIO directions on 68 PIC12 microcontrollers and identify measurement points on 94 voltage references.
- Select a pin for measurement guidance. Hover over a shortened part description to read the full text.
- Follow 24 repaired datasheet links.

The new diagrams passed software regression tests. Physical measurements are pending. Check the exact part and package against the manufacturer's datasheet before connecting hardware.

## DGscope 2.37 – 2026-12-17

DGscope now shows 892 specific IC diagrams and supports live Ulegqin checks for 78 parts.

- Compare three- and four-input gates against their truth tables. Larger NAND gates show a compact truth table and the number of channels required.
- Select amplifier inputs and outputs directly on the drawing. Explore 19 additional octal buffer, transceiver, latch and register diagrams.
- Review updated supply references and datasheet links. The catalogue includes 3,420 references and a distributor search. An optional link checker is included for maintainers.

Check the exact manufacturer, suffix, package and ratings before connecting a device. Software tests passed. Physical measurements are pending.

## DGscope 2.36 – 2026-12-17

All 4,145 ICs now have functional categories. Use the new view filter to find 873 parts with specific circuit or functional diagrams, including 63 with live Ulegqin logic checks. The remaining 3,272 have pin function overviews without inferred internal wiring.

- Explore CMOS gates, compact logic, multi-input gates, flip-flops, registers, decoders and multiplexers.
- Select an amplifier input or output to identify related pins. View timers, isolation channels, current sensors, serial memories and linear regulators.
- The README includes new LM358 and NE555 diagrams in addition to the logic examples.

Drawings are simplified. Check each package and supply rating against the exact datasheet before connecting hardware. Catalogue and simulated checks passed. Physical measurements are pending.

## DGscope 2.35 – 2026-12-17

The IC database now shares the Ulegqin Logic Analyzer window frame, draggable title bar and minimize, maximize, restore and close controls. Drag an edge or corner to resize the window. Double-click the title bar to maximize or restore it.

- Gate shapes show their name and logic mark, with upright lettering on both sides of the chip. Rectangular IEC symbols remain available.
- The diagram scales with the window while preserving the package proportions and clickable positions.
- Searching for another supported chip keeps the internal circuit visible.

## DGscope 2.34 – 2026-12-17

Open Database and select Internal circuit to trace the connections inside 24 supported DIP-14 logic parts. Click a gate or signal pin to highlight its inputs and output.

- Switch between distinctive gate shapes and rectangular IEC symbols for AND, NAND, OR, NOR, XOR, inverter and Schmitt inverter circuits.
- Identify ground and the recommended supply range next to the correct pins. The range is a TI family reference. Check the exact device datasheet before applying power.
- Compare expected levels with stable samples from the latest Ulegqin capture or use Live test during continuous USB acquisition. Unseen combinations remain blank and mismatches are highlighted.

Automated tests cover all 24 pin mappings and simulated live measurements. Physical USB testing is pending.

## DGscope 2.33 – 2026-12-17

DGscope now includes an offline database of 4,145 IC part numbers in the Windows executable. Select Database below Toolset to find a part, highlight its pins and view probe measurements. The catalogue includes 3,561 datasheet references, a Mouser search and source credits.

- Compare stable Ulegqin samples with truth tables for common 74-series gates. Estimate R, L or C using two scope channels, a reference resistor and an external or instrument sine signal.
- Choose Auto in the terminal or UART decoder to estimate baud rate and polarity from the captured waveform.
- Use continuous USB acquisition with rolling history and pretrigger samples. Trigger on edges, a byte pattern, short high pulses, missing rising edges or a possible UART start.
- AUTO moves to the right of the top row. Toolset and Database complete the two rows of four instrument keys.

Check pin assignments and ratings against the exact manufacturer's datasheet. Measurements and logic comparisons require manual wiring. Physical meter and Ulegqin streaming tests are still pending.

## DGscope 2.32 – 2026-12-17

DGscope now builds the Toolset, its 108 calculators and the instrument theme editor on demand. Opened calculators retain your inputs when you switch tools or close and reopen the menu.

- Scope drawing reads shared sample buffers directly. A stationary plot no longer repaints four times a second just to keep the display current. Temporary adjustment labels still disappear automatically.
- Connection checks ignore replies from earlier attempts and keep the original disconnect error when a timeout arrives late.
- Calculator formulas, measurement input actions and trace drawing now live in separate source files. Run `make startup` in UCRT64 for five isolated measurements from main window construction through the first rendered image.

## DGscope 2.31 – 2026-12-17

DGscope keeps the existing front panel and separates the DIGITAL and ripple overlays from the main window. Regression tests now cover clearing stale labels when samples disappear and restoring ripple markers after toggling the display.

- Port discovery, reconnection timers and connection diagnostics are grouped together.
- CSV, PDF, screenshot and clipboard actions now share a dedicated source file.
- The Dutch and English DIGITAL and ripple screenshots match the previous layout.

## DGscope 2.30 – 2026-12-17

DGscope now scans serial ports in the background during startup and automatic reconnection. An explicit port choice takes priority, followed by a port with the meter's USB vendor and product IDs.

- After a disconnect, DGscope can follow a changed COM number when exactly one matching meter reports the previously observed USB serial number. Without a serial number it waits for the original port.
- A port that disappears and returns gets another chance after a failed probe. A late scan cannot take over a manually started simulator session.
- Windows developers can run `make soak` to exercise reconnects, STOP/RUN cycles, timebase changes and all themes, then monitor fresh simulator frames and private memory usage.

## DGscope 2.29 – 2026-12-17

PC protocol decoding and threshold scans now run in the background. Stop a decode at any time. Changing the capture or settings discards outdated results.

- Ulegqin sample CSV export shows progress and supports cancellation. An existing file is replaced only after the entire export succeeds.
- The front panel receives each frame in one transfer while audio, measurements and analysis still receive every frame.
- The oscilloscope allocates a separate trace history buffer only while persistence is enabled.

## DGscope 2.28 – 2026-12-17

DGscope now clears the waveform and capture buffer on disconnect so simulated readings cannot appear as real measurements. Averaging starts fresh after STOP/RUN and changes to channel settings.

- Full-buffer export asks for confirmation if the running overview and the displayed capture have different sequence numbers.
- Scope CSV exports replace an existing file only after a successful write. CSV and PDF exports preserve the source of the capture selected before the save dialog opens.
- Phosphor rendering reuses intermediate results and drawing buffers. Run `make benchmark` on Windows to compare redraw times with one or two channels and glow on or off.

## DGscope 2.27 – 2026-12-16

The desktop oscilloscope now draws a fine signal core with a softer phosphor glow. The core stays bright on dark screens and darkens on light screens for contrast. The toolbar still lets you switch the glow off independently of persistence.

Front-panel LCDs now show larger segmented digits, smaller units and a subtle reflection along the upper edge. Inactive segments remain faintly visible behind the reading.

## DGscope 2.26 – 2026-12-16

The desktop button indicators now have a visible recessed lens in both states. A dark lens with a small reflection marks an inactive function. Active lamps add a colored core and a soft glow.

- All six instrument keys keep their lenses visible, including Generator and Multimeter. Their lights follow the active meter mode.
- Smaller channel, trigger, roll, filter, alignment and analysis buttons use compact lenses that leave the labels and symbols clear.

## DGscope 2.25 – 2026-12-16

The desktop oscilloscope now has a recessed screen edge with a subtle shadow. The calibrated grid, LCD readouts and control layout stay in place.

- All four dials have a satin metal face, a beveled rim and finer grip detail.
- Integrated indicator lights show the active channel, coupling, trigger settings and running state. The channel lights follow the selected channel colors.
- Toolbar and panel icons use consistent stroke widths and align to the center of each symbol.

## DGscope 2.24 – 2026-12-16

The DGscope name now uses silver and muted steel blue on the startup screen and dark desktop toolbars. Light themes use darker slate tones for readability. The dual-trace icon and the alignment of the lettering stay the same.

## DGscope 2.23 – 2026-12-16

The DGscope name in the desktop toolbar now sits three pixels lower to line up with the logo. The logo, trigger status, controls and startup screen stay in their original positions.

## DGscope 2.22 – 2026-12-16

DGscope now shows a **startup screen** while the instruments load. It displays the version and build number and closes automatically when the main window appears, without adding a delay.

- The new dual-trace logo and two-tone DGscope name also appear before the trigger status in the desktop toolbar.
- Light themes use navy and deep teal lettering directly on the brushed surface. Dark themes use the same white and cyan as the startup screen.
- The trigger status and three controls shift together to make room. The extra divider after the speaker is gone.

## DGscope 2.21 – 2026-12-16

The **Ulegqin** key now opens the Logic Analyzer in a resizable window with the same brushed finish and rounded case as DGscope. Drag an edge or corner to resize it. Double-click the title bar to maximize or restore the window, or use the minimize, maximize and close buttons.

- Settings for all 13 protocols fit without scrolling. The decoded event table scrolls independently.
- Updated English and Dutch screenshots show the new window and shorter panel label.

## DGscope 2.20 – 2026-12-16

Open **Logic Analyzer** between Decoder and Simulator to capture eight digital inputs with sigrok-cli or explore the built-in UART and SPI demo. Choose a software trigger, zoom in on decoded events, measure intervals with A/B cursors and export samples or events to CSV.

- The analyzer reuses the 13 PC protocol decoders. Assign D0–D7 independently of the scope probes.
- The MCP server switch and settings are together on the top toolbar.
- The README includes a screenshot and setup instructions for the Ulegqin 8-channel USB analyzer. Physical compatibility with that model still needs confirmation. USB acquisition requires a device supported by sigrok’s fx2lafw driver.

## DGscope 2.19 – 2026-12-16

Open **Decoder → PC → Drempeltest** on a stopped or single capture to compare five voltage thresholds per line. The table shows changed, missing and extra events, errors and the time of the first difference.

- Use the measurement icon in compatible Toolset fields to copy a recent reading from the connected physical scope or multimeter. DGscope converts the units and keeps manual entry available.
- The mask test now checks both extrema of each peak interval and evaluates the current capture immediately. Missing samples no longer leave a stale pass result.
- Waveform transfers are checked for instrument errors before analysis so interrupted, zero-padded blocks are discarded. The parser also rejects unknown formats and malformed channel data.

## DGscope 2.18 – 2026-12-16

Open **Decoder → Terminal** to read UART RX on the CH1 or CH2 probe. Stop or take a single capture, select the baud rate and inspect 8N1 data in ASCII or hex. The popup uses the recorded waveform and does not open a serial port.

- Scope CSV logging checks write errors and records the measurement source. Android identifies automatic fallback to the simulator.
- Search all 108 Toolset calculators by name. The PC decoder shows the filtered count, jumps between errors and exports visible rows or the full table.
- The generator preview fills the available space and shows output status and pending waveform changes.
- Composite video adds tiled monitors, line timing, a burst amplitude estimate and missing-line diagnostics.

## DGscope 2.17 – 2026-12-15

The README now introduces the oscilloscope, Android client, shared themes and composite video decoder first. A linked contents row helps readers jump to setup, measurements, protocol decoding, calculators and build instructions. The existing screenshots now appear alongside the features they illustrate.

This is a documentation release. Instrument controls and measurement behaviour are unchanged.

## DGscope 2.16 – 2026-12-15

The Decoder panel now offers full-record decoding on the PC alongside the existing meter decoder. Stop the acquisition or take a single capture, then choose the PC tab to inspect raw samples.

- Decode UART, RS-232, RS-485, I²C, SPI, CAN and CAN FD, LIN, DMX512, Modbus RTU, 1-Wire, MDIO, WS2812 and infrared (NEC and RC5).
- Search decoded events, show only errors, select a row to locate it on the waveform or export the whole event list to CSV.
- Manual SCPI queries with arguments now receive their replies. Multimeter CSV logging stops and reports a file error if it cannot write the data.

## DGscope 2.15 – 2026-12-15

The Windows Toolset now has 108 calculators. Four new rows keep the original 84 keys in place and add 24 tools with schematics or signal plots, formulas and live results.

- RF includes T and π attenuators, reflection and SWR, dBm and voltage, quarter-wave matching and coaxial lines.
- Components include capacitor and inductor pairs, both star-delta conversions, resistor drift and thermal noise.
- Digital tools cover effective ADC bits, clock jitter, aliasing, PWM, timer registers and UART baud rate.
- Measurement tools cover record length, FFT bin spacing, phase delay, RL step response, inductor energy and capacitor ESR.

The new pages support Dutch and English. Regression tests check the results of all 24 calculators and input limits such as PWM duty cycle and the Nyquist frequency.

## DGscope 2.14 – 2026-12-15

DGscope 2.14 updates the Windows Toolset drawings to use European schematic conventions.

- Rectangular IEC resistor symbols now appear throughout the schematics and on the menu keys. The colour code tool still shows the physical bands.
- AND, OR, XOR and NOT use rectangular function blocks with IEC operators. Flat backgrounds, clearer outlines and aligned labels make the circuit paths easier to follow.
- The Sallen-Key and difference amplifier drawings now show the feedback components used by the calculators. Several junctions and capacitor leads have been corrected.
- The screenshot gallery now includes the Wheatstone bridge in Dutch and English.

## DGscope 2.13 – 2026-12-15

DGscope 2.13 republishes the Windows executable and Android panel APK from 2.12 with a new version and build number. The controls, LCD colours and measurement behaviour are unchanged.

## DGscope 2.12 – 2026-12-15

DGscope 2.12 softens the Windows LCD backlight in dark themes. The glass now takes a subtle tint from the surrounding panel, with a shaded upper edge and bright digits for readability.

White and Warm Light keep their reflective grey-green LCDs and dark digits.

## DGscope 2.11 – 2026-12-15

DGscope 2.11 matches the Windows front-panel LCDs to the selected theme.

- Standard, Navy, Ocean and Night use deep blue backlighting with bright digits.
- Black, Dark Mode, Mono and OLED use near-black displays. Other dark themes draw the backlight from their own palette.
- White and Warm Light keep the reflective grey-green LCD with dark digits.

## DGscope 2.10 – 2026-12-15

DGscope 2.10 gives the Windows front panel recessed LCD readouts. The grey-green glass, dark digits and faint inactive segments make the displays easy to distinguish from the surrounding keys.

The channel scales, positions, timebase, trigger level and audio volume share this finish. Values and units are centred together and the digits adapt to the available space.

## DGscope 2.9 – 2026-12-15

DGscope 2.9 brings the Android panel's visual style to the Windows oscilloscope.

- **Centred controls.** Acquisition and instrument keys now show a line icon above the caption. Text is centred on the visible letters, independently of the indicator lamp.
- **Recessed dial groups.** Two inset sections pair the channels and the timebase and trigger controls. Matching dials have finer graduations, and active keys use coloured outlines on the brushed-metal panel.
- **Clearer readouts.** Each scale display centres its digits and unit together. The compact layout keeps the icons visible at 1600 × 900.

## DGscope 2.8 – 2026-12-15

DGscope 2.8 gives the Windows oscilloscope a narrower front panel and more space for the waveform.

- **Four matching dials.** CH1 and CH2 sit side by side above the timebase and trigger level. All four dials resize together, with the digital readouts directly below them.
- **One brushed-metal face.** The panel uses the same grain and colours as the top bar. Compact keys group acquisition, audio, trigger actions and the six instrument shortcuts. Advanced trigger settings use two full-width rows.
- **More room for traces.** The control dock shrinks from 510 to 366 pixels. The default window is 1600 × 1050, with a compact layout for shorter screens. The updated screenshots show the new panel in Dutch and English.

## DGscope 2.7 – 2026-12-15

DGscope 2.7 refreshes all 84 desktop Toolset pages to make circuits, inputs and results easier to read.

- **Find a tool by its symbol.** Colour-coded electronics icons distinguish tool families while all 84 keys fit on one screen at 1600 × 900.
- **Read the circuit alongside the calculation.** Larger schematics use a subtle dot grid, contrasting connections and clearer component labels. The 555 timer diagrams now show pin names inside the IC.
- **Check values at a glance.** Separate panels group inputs, formulas and results. The colour-code reference and interactive resistor share the same band positions, and copper traces and wires have a shaded finish.

## DGscope 2.6 – 2026-12-15

DGscope 2.6 gives the Toolset menu one extra pixel of vertical space between its keys. All 84 tools still fit in one grid without a scrollbar.

- **More space between the Toolset rows.** The vertical gap between the menu keys grows from 8 to 9 pixels; the horizontal gap stays 8 pixels. All 14 rows keep room inside the menu card at 1600 × 900 and larger window sizes, without overlap or a scrollbar.

## DGscope 2.5 – 2026-12-15

DGscope 2.5 completes the Toolset with 30 new electronics calculators and dedicated waveform, rise-time, E-series and temperature pages. The menu now holds 84 tools.

- **Thirty new calculators.** Impedance and phase, RC charge curve, LC circuit, C/L network, loaded divider, current shunt, Sallen-Key, difference amplifier, op-amp speed, I²C pull-up, ADC input, buck converter, boost converter, rectifier with smoothing, MOSFET gate, inductor saturation, RC snubber, TVS protection, inrush current, battery runtime, AC power, transformer efficiency, AWG wire, trace impedance, trace fusing current and crystal load.
- **Four dedicated pages.** RMS and crest factor for sine, square, triangle and sawtooth waves; rise time and bandwidth in both directions; E-series combinations for series and parallel pairs in E6, E12, E24 and E96 with the error; and NTC or PT100 sensors from resistance to temperature and back.
- **Same compact pages and drawings.** Every new tool uses the four blocks, a closing 560 × 420 schematic and the selected theme and language. The Dutch and English labels and translations are complete.
- **README Toolset chapter.** The chapter shows the complete menu of 84 tools and the updated colour-code page, with matching Dutch screenshots.

## DGscope 2.4 – 2026-12-15

DGscope 2.4 makes the Toolset pages compact and clear, gives the capacitor and resistor codes their own diagrams and adds a Toolset chapter with two screenshots to the README.

- **Compact, full-width Toolset pages.** Each tool keeps its content on one compact card across the available width. The four blocks no longer draw frames or separate backgrounds; only their headings split the page.
- **Results share the right-hand cell when they fit.** The schematic sits top left and the formula bottom left. The inputs sit top right; when the results fit under them, they join that cell and the lower-right cell stays empty. Larger result sets keep their own bottom-right cell.
- **Clear colour-code page.** Colour code draws only resistor bands: four- and five-band resistors sit side by side without a divider. Capacitor and SMD resistor codes have their own diagrams on Componentcode and switch with **Type**; the code example follows the selected type.
- **Related drawings stay together.** Series and parallel resistors, capacitor and coil reactance, Kirchhoff's laws and the low/high-pass filters sit in columns without a separator line.
- **README Toolset chapter.** The README shows the complete menu of 54 tools and the resistor colour-code page in a new Toolset chapter, with matching Dutch screenshots.

## DGscope 2.3 – 2026-12-15

DGscope 2.3 gives every Toolset page four clear blocks and finishes the remaining 30 calculators from the QTronics Toolset.

- **Four blocks per page.** The schematic sits top left, the inputs top right, the formula and explanation bottom left and the results bottom right. Every drawing uses one 560 × 420 canvas and keeps true component proportions instead of stretching across the panel.
- **Closed, standard schematics.** All 54 calculators show compact electronics drawings with standard symbols, closed current loops and readable labels. The resistor on the colour-code page is horizontal and moderate in size, with the band selectors and value beside it.
- **Thirty new tools.** Kirchhoff, capacitor charge and energy, coil, transformer VA, LED on high voltage, charge from high voltage, transformerless supply, flip-flop, TL431, current limit, transistor regulator, current mirror, battery charger, LM3xx charger, BJT saturation, MOSFET, high/low-pass, Schmitt trigger, signal generator, Darlington/Sziklai, ladder DAC, long-tailed pair, buck-boost, logic gates with truth table, unit converter, cable diameter, electronic filter, 7-segment display, toroid core and heatsink.
- **All keys are live.** The menu holds 54 tools with no placeholder keys left. Inputs keep their values while switching pages, and the drawings follow the selected theme and language.

## DGscope 2.2 – 2026-12-15

DGscope 2.2 gives every Toolset calculator a proper schematic and a full tool view.

- Choose a key and the key grid hides. **Terug naar menu** brings it back, so the schematic and the inputs get the whole panel.
- All 24 drawings use a larger 4:3 canvas and standard symbols: zigzag resistors, capacitors, coils, diodes, transistors, op-amps and logic blocks. The Wheatstone bridge, the 555 circuits, the transformer and the regulator stages keep their real proportions.
- **Kleurcode** is the showcase: the vertical resistor fills the left panel and the four or five band selectors and result sit beside it.
- The menu is filled with 30 dashed keys for the missing QTronics Toolset functions. They stay disabled until a later round.
- The new tool view, the drawings and the README showcase follow the selected theme and language. The README shows the colour-code page as the Toolset showcase.

All 24 calculators keep their values and results. The Android panel is included with the new version number.

## DGscope 2.1 – 2026-12-14

DGscope 2.1 fills every key of the desktop **Toolset**. The 18 keys that were reserved since 1.100 now open a working tool.

- Design a supply with **LM317**, the **555** in astable or monostable mode, a **zener** stabiliser or a **78xx** regulator with its dissipation and efficiency.
- Drive a transistor, read capacitor and SMD resistor codes, and find the nearest **E-reeks** value in E6, E12, E24 or E96.
- Work on AC and RF with **Reactantie** (Xc and Xl), **Transformator**, **Antenne** and **Decibel**, including negative gain.
- Check a battery, a string of **Leds in serie**, a **Wheatstone** bridge, an **Opamp** stage, **Sporenbreedte** for a PCB trace and the loss in a **Kabelverlies**.
- Every tool keeps its values while you switch pages, and follows the selected theme and language.

All 24 keys now open a tool. The Android panel is included with the new version number.

## DGscope 2.0 – 2026-12-14

DGscope 2.0 brings the desktop **Toolset** into the main instrument window. Select **Toolset** between Single and Auto, even when no meter is connected.

- Read four- and five-band resistor markings with a live colour preview, tolerance and resistance limits.
- Calculate current and power, voltage divider output, LED resistance, RC cutoff frequency and series or parallel resistance.
- Switch between tools while retaining the values entered during the session.
- Recognise active controls by the larger indicator lights, the waveform icon on Auto and the green triggered status next to the plain DGscope title.

This is the 1.101 feature set released as 2.0. The desktop tools follow the selected theme and language. The Android panel is included with the updated version number.

## DGscope 1.101 – 2026-12-14

The desktop toolbar once again shows the plain DGscope title without a metallic frame. The triggered indicator keeps its dark green background and light green lettering across themes.

The desktop Toolset remains available between Single and Auto. It includes a four- and five-band resistor decoder and five electronics calculators.

## DGscope 1.100 – 2026-12-14

The new desktop **Toolset** opens between Single and Auto and works without a connected instrument.

- Decode four- and five-band resistors with a live colour preview, tolerance and minimum and maximum resistance.
- Calculate current and power, voltage divider output, LED resistance, RC cutoff frequency and series or parallel resistance.
- Switch between six calculators without losing inputs. The other eighteen keys are reserved for future tools.
- Spot active controls with larger, illuminated indicators and recognise Auto by its waveform icon.

The Toolset follows the selected theme and supports Dutch and English. The Android panel is included unchanged.

## DGscope 1.99 – 2026-12-14

The desktop **Video Analysis Lab** combines a composite picture, a selected scan line and three monitors.

- VIDEO opens with the full picture. Click to inspect a line and toggle **Line** to reclaim the space.
- Toggle Waveform, Vectorscope and RGB Parade independently. Move or resize each floating monitor without shrinking the picture.
- Inspect the composite signal in IRE, compare decoded colours with 75% reference targets and check RGB levels.
- Choose TEST to simulate echoes, hum, colour loss, weak sync and noise before decoding. Probe captures remain unchanged.

The README includes PAL and NTSC screenshots from the virtual probes. Physical video inputs remain experimental.

## DGscope 1.98 – 2026-12-14

DGscope 1.98 adds a composite video analyzer for still images and two virtual video probes.

- Select **Video PAL** or **Video NTSC** independently on CH1 and CH2 in Simulator. The Philips PM5544 travels through the virtual scope as a composite waveform.
- Open **VIDEO** in the measurement row to decode a frame. Click any line to inspect its voltages, zoom, adjust colour and brightness, or export a PNG.
- Compare test patterns and imported pictures with noise and per-line averaging. The analyzer also supports PAL-60, 288p and 240p.
- On Android, open **Measure → Video** to view the desktop result or request another capture.

The README screenshots show simulated probe measurements. Physical composite inputs remain experimental.

Test card by [Ebnz](https://commons.wikimedia.org/wiki/File:Philips_PM5544.svg), [CC BY 2.5](https://creativecommons.org/licenses/by/2.5/), rasterized and passed through composite encoding and decoding.

## DGscope 1.97 – 2026-12-14

DGscope 1.97 removes the bright dots at grid intersections on the Windows oscilloscope. The grid lines, highlighted axes and scale ticks stay in place.

## DGscope 1.96 – 2026-12-14

DGscope 1.96 refreshes the Windows front panel while keeping the familiar controls in place.

- **Dials** — The textured metal rims turn with the pointers. A short illuminated arc tracks the setting on each active dial.
- **Displays** — Scope and multimeter readouts have a recessed glass finish with subtle reflections and faint inactive segments.
- **Waveform** — Finer grid lines, highlighted axes and colour bars identify the channel readouts. Adjust the brightness of previous traces in **Display → Graph → Afterglow**. The default intensity is 22%. Set it to 0% to clear the trails while keeping the separate glow around the current trace.
- **Case** — Brushed metal grain, inset panel edges and a DGscope badge complete the desktop update.

The Android download follows the release version. These visual changes are specific to Windows.

## DGscope 1.95 – 2026-12-14

DGscope 1.95 adds direct controls to the Windows waveform display.

- **Move readings** — Drag a channel’s measurements into any corner. A dashed outline previews the destination. Dropping on the other channel exchanges their positions.
- **Choose a measurement** — Click a reading to select from 14 measurement types. The hardware frequency counter remains tied to the trigger source. Each channel remembers its choices and corner.
- **Dial lighting** — Turning a channel, time base or trigger dial briefly lights its rim and display. Switch the effect off in **Display → Graph** independently of trace glow.

The Android download follows the same release version. These new controls are specific to Windows.

## DGscope 1.94 – 2026-12-14

DGscope 1.94 improves the readability of the on-screen measurements and brings the Windows and Android screenshots into the same Night theme.

- **Windows scope** — Vpp, FC1, FC2 and RMS reserve space for the entire unit and a separate gap after the number. Both corners keep the unit prefix visible when space is tight.
- **Screenshots** — The instrument views in the documentation and release use Night on both platforms. Theme comparisons still show their individual palettes. Your selected app theme stays unchanged.

## DGscope 1.93 – 2026-12-14

DGscope 1.93 makes theme selection and instrument controls easier to see on Windows and Android.

- **Light themes** — White and Warm light now have matching metal dials and contrasting scale marks. Desktop shadows fit inside the dial area, including the compact trigger control.
- **Windows** — Click the theme button to open a menu beside it. Pick any of the 17 themes directly using the screen and channel colour previews.
- **Android** — Settings keeps three tabs in view. Themes holds the palettes, Display groups brightness and channel colours, and System contains the connection and updates.

## DGscope 1.92 – 2026-12-14

DGscope 1.92 brings the same 17 themes to Windows and Android. The screenshot gallery pairs each desktop example with its Android counterpart.

- **Shared colours** — Choose from all 17 themes on either platform. Existing selections are preserved. New installations start with Standard.
- **Desktop controls** — Small buttons have a visible lower rim and an inset shadow. The CPU key opens the simulator. The MCP Server key opens server settings and indicates when the server is running.
- **Measurement bar** — Math and Bode remain directly accessible below the waveform alongside Digital, Ripple and the other analysis tools.

## DGscope 1.91 – 2026-12-14

DGscope 1.91 brings the Android panel design to the desktop and keeps both channels' measurements in view.

- **Desktop controls** — Large keys pair icons with labels and highlight active functions. Each channel has dedicated AC and DC buttons. The time base and trigger sit side by side, with dials that adapt to the window height.
- **Measurements** — A full-width bar shows Vpp, RMS and frequency for both channels by default. Existing measurement choices are preserved. Digital, Ripple, Decoder, Math, X-Y, Eye, Bode and the markers remain within reach below the trace.
- **Spectrum** — The header fits complete fields into the available space. Hover over the summary to see the full reading, including harmonic distortion when available.

## DGscope 1.90 – 2026-12-13

DGscope 1.90 aligns the desktop time base and trigger controls with the two channel cards.

- **Time base** — Buffer and Roll now sit in the header. The time and position readouts line up with the channel displays, with the centring button on the right.
- **Trigger** — Select the trigger mode in the header and reset the level to 0 V beside its readout. The source and edge controls share the bottom row.
- **Advanced settings** — Open the trigger configuration without moving the dial, level readout or neighbouring cards. The controls keep their spacing in both compact and tall windows.

## DGscope 1.89 – 2026-12-13

DGscope 1.89 refreshes the desktop oscilloscope while keeping the controls in their familiar positions.

- **Front panel.** Sculpted keys catch the light along the top edge. Active controls have a lit outline on all four sides. The recessed channel cards pick up the selected trace colours.
- **Window sizing.** The five control cards share the extra space in taller windows. The dials grow slightly and the audio readout keeps its compact height.
- **Scope display.** The switchable glow fades more gradually around the trace. Larger axis labels, longer ticks and aligned Vpp, frequency and RMS values make the display easier to read. When the channel zero markers coincide, you can now grab either one separately.

## DGscope 1.88 – 2026-12-13

The Android multimeter and signal generator now share the oscilloscope’s front panel. Each instrument keeps its controls in view and highlights active keys on all four sides.

- **Multimeter.** Select any of the 13 functions directly. The large reading, trend and MIN, AVG and MAX strip stay together. HOLD pauses the graph, and changing function or relative mode clears incompatible readings.
- **Generator.** Preview two cycles, choose from six waveforms and adjust frequency and square-wave duty with dials or step keys. The positive sine now matches the desktop waveform.
- **Three new dark themes.** OLED, Plum and Ember bring the Android total to eight. Night remains the default. The app preserves existing theme and channel colour choices.
- **Navigation.** Settings and instrument help are available directly from both screens. Android Back and SCOPE both return to the oscilloscope.

## DGscope 1.87 – 2026-12-13

The corner readouts on the scope screen no longer repeat the channel name. The
colour of the values already shows the channel, so the reading takes less room
over the trace.

## DGscope 1.86 – 2026-12-13

The Android help page is now a real guide. Every key and knob has a short
English description, grouped by the panel sections, and the screen gestures
are listed at the end. The page scrolls and the CLOSE key stays on top.

## DGscope 1.85 – 2026-12-13

The Android panel fills the whole screen in immersive mode. The status bar
stays hidden, the camera cutout gets no empty strip, and the panel face runs to
the top edge. The scope uses that room for one more pixel per vertical
division, so the volts/div grid is slightly taller while the measurements
still fit without scrolling.

## DGscope 1.84 – 2026-12-13

The Android panel now uses the whole screen. The empty strip of the status bar
is gone, and the oscilloscope grid keeps the full width with slightly lower
divisions, so the panel and its measurements fit without scrolling.

## DGscope 1.83 – 2026-12-13

DGscope 1.83 lets the Android oscilloscope grid use the full available width
with square divisions. On shorter screens, scroll the front panel to reach the
controls and measurements while keeping the grid at full width.

## DGscope 1.82 – 2026-12-13

DGscope 1.82 brings the new oscilloscope front panel to Android.

- **Full panel at a glance.** The 24 scope keys, four dials and three header
  keys fit together on a Galaxy S25 Ultra-sized portrait display. The labeled
  keys keep their existing direct actions.
- **Instrument styling.** Knurled dial caps, color-coded pointers, recessed
  seven-segment readouts and a graduated time and voltage grid follow the
  design mock-up.
- **Active keys glow all the way around.** The status light and illuminated
  outline make the selected channel, trigger, markers and display modes easy
  to spot.

## DGscope 1.81 – 2026-12-13

DGscope 1.81 keeps the generator probe and the scope channel together in the
panel app.

- **Probe picks the channel**: a tap on CH1 or CH2 in the generator now also
  selects that channel for the scope. V/div and position change the trace that
  follows the generator output, not the other channel.
- **Same choice on return**: opening the generator with one coupled probe
  selects that probe, so the amplitude keys keep working on the right trace
  after the user returns to the scope.

## DGscope 1.80 – 2026-12-13

DGscope 1.80 gives the panel app a new generator screen.

- **Preview on top**: a small picture at the top shows the waveform, the
  frequency and the output state. It no longer takes the room that the keys
  need.
- **Fixed keys**: waveform, frequency, duty, output and probe each have their
  own card, always in the same place. The duty keys no longer appear only for a
  square wave, and the probe keys no longer appear only in VIRTUAL; they stay
  in place and go quiet when they do not apply.
- **Easier operation**: every shape has a small drawing of its waveform, the
  frequency and duty use large step keys with the value between them, and the
  output key spans the card. The screen shows what the meter confirms.

## DGscope 1.79 – 2026-12-13

DGscope 1.79 keeps the panel app working when the link drops during use.

- **Own meter on a drop**: when the link falls away while the panel app runs,
  the app switches to its own meter (VIRTUAL) without a restart. The traces and
  the keys keep working.
- **Back to the server**: while that VIRTUAL is on, the app checks the saved
  address every five seconds. The moment the PC answers, it leaves VIRTUAL and
  opens the link again.
- **Start and use**: the fallback after the start stays as it was. A tap on
  VIRTUAL, CONNECT or a scanned code still stops the automatic switch until
  the link answers.
- **Silent loss**: the link now sends a keepalive every five seconds, so a
  network that goes away without a message is noticed too.

## DGscope 1.78 – 2026-12-13

DGscope 1.78 keeps the panel app working when the PC is away.

- **Own meter at start**: when the saved server does not answer a few seconds
  after launch, the panel app switches to its own meter (VIRTUAL). The screen
  shows traces and the keys work without a PC.
- **Back to the server**: while VIRTUAL is on, the app checks the saved address
  every five seconds. The moment the PC answers, it leaves VIRTUAL and opens
  the link again.
- **Manual choice**: a tap on VIRTUAL stops the automatic switch. CONNECT or a
  scanned code also leaves VIRTUAL, so a chosen server wins.
- **Docs**: one script makes the panel and settings screenshots at the same
  size, with the installed version.

## DGscope 1.77 – 2026-12-13

DGscope 1.77 installs the panel update from the app.

- **Panel update**: the INSTALL key in SETTINGS downloads the APK of the newest
  release, shows the percent on the key and opens the system installer. The
  file is checked against the SHA-256 of the release before the installer sees
  it, and the phone no longer goes to the release page for a manual download.
- **Permission**: the first time, Android asks to allow installs from this app.
  The ABOUT card says so, and the app opens that setting for the user.
- **Fallback**: a release without an APK file still opens its page.

## DGscope 1.76 – 2026-12-12

DGscope 1.76 makes the panel app report its real version.

- **Panel version**: a build from the source tree carried version 1.0, so the
  status line always offered a new release, even when the phone had the newest
  one. The build now reads the version from `core/version.h`, the same file
  that the desktop app uses.
- **Unknown version**: when the app cannot read its own version, it no longer
  offers an update.

## DGscope 1.75 – 2026-12-12

DGscope 1.75 gives the AUTO key a clearer sign.

- **AUTO**: the key shows an A made of segments, like the trigger digits, in
  place of the arrow with a plus.

## DGscope 1.74 – 2026-12-12

DGscope 1.74 keeps the traces inside the screen frame.

- **Screen**: a trace that runs past the top or bottom edge now stops at the
  border. It no longer covers the status line, the knobs or the keys.

## DGscope 1.73 – 2026-12-12

DGscope 1.73 gives the 50% key the same colour as the other keys.

- **50%**: the key had the orange trigger colour. It now uses the white text
  colour, like CH1, CH2 and the other text keys.

## DGscope 1.72 – 2026-12-12

DGscope 1.72 fills the three free keys of the panel.

- **50%**: one key sets the trigger level to the middle of the signal on the
  trigger source. The level no longer has to be turned in by hand.
- **MEASURE**: a page with Vpp, RMS, frequency and period of both channels,
  and the trigger, time and marker values under them.
- **SCREENSHOT**: the camera key saves the panel to the gallery and opens the
  share sheet.
- **Help**: the help names the new keys and shows their signs.

## DGscope 1.71 – 2026-12-12

DGscope 1.71 gives the trigger source keys a complete sign.

- **Trigger sources**: the two keys show a digital number, made of segments,
  above the trigger flank (the step the scope triggers on).

## DGscope 1.70 – 2026-12-12

DGscope 1.70 makes the trigger numbers large and puts the help on one page.

- **Trigger numbers**: the 1 and 2 on the two trigger source keys are now
  large, readable numerals.
- **Help**: every section fits on one screen, with three keys per row.

## DGscope 1.69 – 2026-12-12

DGscope 1.69 makes the trigger signs clear and adds a help page.

- **Trigger signs**: the 1 and 2 on the two trigger source keys now have one
  size and are easy to read.
- **Header**: the power key has a drawn power sign, and a ? key sits between
  the notes key and the power key.
- **Help**: the ? key opens a full screen page with every section, the icon of
  each key and its name.

## DGscope 1.68 – 2026-12-12

DGscope 1.68 gives the knob labels more room and prepares three panel keys.

- **Knob labels**: the space now sits between a knob and its label, so the text
  is further from the knob and the gap under the text is gone.
- **Placeholders**: the trigger card gets key A, and the analysis card gets keys
  B and C. They have no function yet.

## DGscope 1.67 – 2026-12-12

DGscope 1.67 refreshes the icons of the phone panel and the release pictures.

- **Icons**: the generator key shows a screen with a wave, the virtual key
  shows the chip of the desktop toolbar, and the multimeter key shows a needle
  on an analog scale. The multimeter key now has the same colour as the other
  keys.
- **Knob labels**: the text under the four knobs sits 2 dp lower.
- **Pictures**: the panel shot is taken at 1440 by 3120 and scaled to 1080
  wide, and the settings shot is refreshed at the same size, for the README and
  the release.

## DGscope 1.66 – 2026-12-12

DGscope 1.66 puts the keys of the phone panel in cards of related functions.

- **Cards**: the channels, the acquisition keys, the trigger, the analysis
  keys, the screens and the display keys each sit in their own card with a
  name on top.
- **One key size**: the card widths follow the number of keys, so every key in
  every card stays the same size. A row with one key less is centred, so the
  card keeps its balance.

## DGscope 1.65 – 2026-12-12

DGscope 1.65 gives the phone panel one key size and a line icon on every key
except CH1 and CH2.

- **Line icons**: each key draws an icon of its function on the same 16 by 16
  grid as the desktop toolbar: settings, auto, run, single, normal sweep, both
  trigger sources, center, slope, generator, marker, place, FFT, math, DMM,
  virtual, persist, average and history. CH1 and CH2 keep their text, because
  the colour and the number say more than a glyph. The function name stays
  available to TalkBack.
- **One key size**: all four rows hold six keys, so the small keys are gone and
  every key matches the FFT row. The icon fills 80% of the key height.
- **New order**: settings, channels, auto, run and single come first; the
  normal sweep and the trigger keys follow; then the marker, view and virtual
  keys; the persist, average and history keys close the panel.
- **Free space**: the 6 dp and 4 dp gaps between the keys stay the same, so the
  room that the shorter key block frees stays open at the bottom.

## DGscope 1.64 – 2026-12-12

DGscope 1.64 gives the GEN key on the phone panel the same look as the keys
beside it.

- **One key style**: GEN now uses the same text colour and size as START,
  CENTER and SLOPE. It kept its own green text and smaller font from the first
  version.

## DGscope 1.63 – 2026-12-12

DGscope 1.63 gives the phone panel its generator.

- **Generator key**: the second pen key is now GEN. It opens a full-screen
  generator with the six waveforms, a frequency step from 0.1 Hz to 1 MHz, the
  duty cycle for square waves and the output switch.
- **Real meter**: GEN switches the meter to GEN mode and every key sets the
  generator over the link. The screen shows what the meter confirms. SCOPE
  returns to the trace.
- **Virtual meter**: the generator also works in Virtual. CH1 and CH2 can
  follow the generator output, like the probe coupling in the desktop app.
  The readouts follow the chosen waveform.
- **Clearer name**: the TEST key is now VIRTUAL, and the same name is used in
  the strip and the header.

## DGscope 1.62 – 2026-12-12

DGscope 1.62 cleans up the code of the phone panel. Nothing changes on screen.

- **Smaller files**: the connection, the app lifecycle, the TEST source and the
  dialogs now live in their own files. The main file holds the state and the
  layout.
- **Less repeat**: a repeated import is gone.
- **Same behaviour**: the panel, SETTINGS and the saved colours work as before.

## DGscope 1.61 – 2026-12-12

DGscope 1.61 gives the phone panel the same horizontal margins on every key
row.

- **Wider keys**: the three rows of four keys now use 6 dp between the keys,
  like the marker and tool rows. The keys are a little wider and the gaps line
  up.
- **Same edges**: every key row keeps 12 dp at the left and right edge.
- **Same height and gap**: all five rows stay 40 dp high with 4 dp above them.

## DGscope 1.60 – 2026-12-12

DGscope 1.60 gives every key row of the phone panel the same height and the
same gap, and makes the settings screen a little tighter.

- **Same height**: all five rows of keys are 40 dp high, from SETTINGS down to
  PERSIST.
- **Same gap**: every row now has 4 dp of space above it, and so does the
  marker row and the tool row. Before, the gaps were 8, 6 and 4 dp.
- **Room at the bottom**: the space that this frees stays empty under the
  measurement lines.
- **Settings**: the blocks and the space inside them are smaller. The screen
  keeps empty space below the last block.

## DGscope 1.59 – 2026-12-12

DGscope 1.59 makes all five key rows of the phone panel the same height.

- **Equal rows**: the three rows with SETTINGS, CH1 and CH2, the trigger keys
  and the trace keys are now 40 dp high, the same as the marker and tool rows.
  Before, they were 44 dp.
- **Room at the bottom**: the space that this frees stays empty under the
  measurement lines.

## DGscope 1.58 – 2026-12-12

DGscope 1.58 lets you pick the colour of each channel on the phone panel, and
makes the CH2 measurements fit on a small screen.

- **Channel colours**: SETTINGS has a CHANNEL COLOURS block. CH1 and CH2 each
  get THEME plus seven colours. The pick paints the trace, the corner readout,
  the channel tag and the active channel key.
- **Theme or your own**: THEME keeps the colour of the chosen theme. A pick
  overrides the theme and stays after a restart.
- **Room for CH2**: the measurement lines are more compact and the gaps under
  the knobs are smaller, so the CH2 line fits on a 360 by 800 dp screen.

## DGscope 1.57 – 2026-12-12

DGscope 1.57 puts the channel information in the top corners of the phone
panel, in the colour of each channel and with the same layout.

- **CH1 left, CH2 right**: the screen has a block in the top-left corner for
  CH1 and one in the top-right corner for CH2. Each block shows the channel
  name, Vpp, the frequency and RMS.
- **Channel colours**: the CH1 block is yellow and the CH2 block is cyan, the
  same colours as their traces.
- **One layout**: both blocks use the same lines, text size and spacing, so
  the two channels read the same way.
- **More room**: the CH1 lines at the bottom left are gone. The marker values
  keep the bottom left corner, and the V/div and time base line stays at the
  bottom right.

## DGscope 1.56 – 2026-12-12

DGscope 1.56 gives the phone panel a brightness setting for the grid and the
X and Y axis, and makes a key answer fast repeated taps.

- **Brightness**: SETTINGS has a BRIGHTNESS block with GRID and X AND Y AXIS.
  Each line has a − and a + key and steps from 50% to 250% in tens. The default
  is 130%, so the screen starts a little lighter than in 1.55.
- **Every theme**: the brightness scales the grid colour of the theme in use,
  so Night, Amber, Green, Ocean and Mono all follow it. The choice is kept in
  the app settings and comes back after a restart.
- **Keys**: every key of the panel now handles fast repeated taps, so a run of
  taps on − or + does not lose a step.

## DGscope 1.55 – 2026-12-12

DGscope 1.55 turns the Android panel into an English app, makes MENU into
SETTINGS and gives that screen five colour themes plus room for more settings.

- **English labels**: every key, readout and hint on the phone is English:
  SETTINGS, SINGLE, CENTER, SLOPE, PERSIST, AVERAGE, HISTORY, SOURCE and
  RECEIVED, and the texts of the DMM, generator, chalk and version screens.
- **Settings**: SETTINGS opens one screen with a block per subject. The theme,
  the link (the address, CONNECT and SCAN QR) and the version (CHECK and the
  release page) each have their block. The screen scrolls, so a new setting is
  one more block.
- **Five themes**: Night (the default, the look of 1.54), Amber, Green, Ocean
  and Mono. A theme repaints the screen, the grid, both traces, the readouts,
  the keys and the knobs. Each swatch shows its own colours, and the choice
  stays after a restart.
- **Version card moves**: the update check lives in SETTINGS now. The strip
  still says when a newer release exists.

## DGscope 1.54 – 2026-12-12

DGscope 1.54 gives the phone panel a second key row with four tools: the
fading picture of the last sweeps, an average over a number of sweeps, a
roll-back over the last seconds, and a check for a newer version of the app.

- **Nabeeld**: NABEELD keeps the last eight sweeps of the chosen channel on the
  screen as fading lines. A short glitch stays visible even when the next frame
  has already replaced it.
- **Middelen**: MIDDEL steps through 1, 4, 16 and 64. Above 1 the live trace is
  dimmed and an exponential average over that many sweeps is drawn in the
  colour of the channel, so noise calms down without a jump.
- **Terugspoelen**: the app keeps the last 80 frames. TERUG holds them and a
  drag on the screen walks back through them, with the seq and the age of the
  frame on the plot. A tap or the LIVE key returns to the running trace.
- **Versiecontrole**: VERSIE asks GitHub for the newest release. When a newer
  version exists, one line in the strip says so and the key is lit. The card
  shows the installed and the new version, and OPEN DOWNLOAD opens the release
  page.

## DGscope 1.53 – 2026-12-12

DGscope 1.53 shows the RMS value on the scope screen and keeps the numbers of
CH1 in the corner, so a reading is never a guess.

- **RMS at the top right**: the corner readout of the selected channel shows
  `Vpp`, the frequency and now `RMS` instead of the V/div value. The RMS value
  carries the yellow of CH1.
- **CH1 in the corner**: the left corner under the screen shows `Vpp`, the
  frequency and `RMS` of channel 1 in the yellow of CH1. Markers on: the `ΔT`
  and `ΔV` lines sit above it.

## DGscope 1.52 – 2026-12-11

DGscope 1.52 repairs the marker drag and the spectrum view, and adds a DMM key
that switches the meter and the phone to the multimeter.

- **Markers by hand**: A and B answer over the whole height of their dashed
  line, not only in a strip under the top edge. A round A or B handle in the
  middle of each line marks where to grab. MARKER switches the pair on even
  when the trace has no readable period, and PLAATS places it again. `ΔT`,
  `1/ΔT` and `ΔV` for both channels stay on the plot.
- **Readable spectrum**: the FFT shows one decade around the strongest peak,
  so a square wave no longer fills the screen with harmonics. The label gives
  the shown range and the peak line stays in view. A long frame no longer
  writes past the transform block.
- **Multimeter key**: a DMM key in the marker row switches the meter to DMM and
  turns the scope screen into the digital display. The phone holds the DMM
  screen while the link restarts after the mode change. The 13 functions,
  AUTO, HOLD, REL and SCOPE are keys on the phone; every setting goes to the
  meter.
- **TEST**: the built-in test meter also has a DMM face, so the display and its
  keys work without a link.

## DGscope 1.51 – 2026-12-11

DGscope 1.51 puts the manual markers, the multimeter, the generator and a
spectrum and math view in the phone app.

- **Markers by hand**: a drag that starts in the strip under the top edge grabs
  A or B. The line snaps to the nearest sample with a short tick, and the trace
  stays where it is. The labels show the time at A and B; the plot shows `ΔT`,
  `1/ΔT` and `ΔV` for CH1 and CH2. PLAATS keeps the automatic pair.
- **Multimeter**: when the meter is in DMM mode the phone shows the reading,
  its unit and function, a short trend, the health warning and the secondary
  frequency. AUTO, HOLD and REL are keys on the phone.
- **Generator**: in GEN mode the phone shows the shape, frequency, duty and
  output state with a preview. It steps the frequency, walks the shapes and
  switches the output; every value shown is confirmed by the meter.
- **Spectrum and math**: the FFT key shows a Hann-windowed spectrum of CH1 or
  CH2 with the peak in Hz and V, in dBV or linear. The MATH key draws CH1+CH2,
  CH1−CH2 or −CH1 with its own V/div.
- **Mode follows the meter**: the phone reads the mode from the meter and
  shows the matching screen. It does not switch the mode, so a link that
  re-enumerates on a mode change cannot surprise the user.

## DGscope 1.50 – 2026-12-11

DGscope 1.50 shows the frame rate on the phone and stops the stream when the
app goes to the background.

- **Rate line**: the strip under the screen shows `BRON`, the frames per second
  that the meter makes, and `ONTVANGEN`, the frames per second that reach the
  app. A lower received rate points at the link, not at the meter.
- **Background**: when the app is not visible, it closes the stream and clears
  the rate line. It opens the link again when it comes back, so a phone that
  lies down does not keep the meter busy.

## DGscope 1.49 – 2026-12-11

DGscope 1.49 adds a hold-and-drag position control to the phone.

- **Phone screen**: hold the plot and drag up or down to move the chosen
  channel. The trace follows the finger, and the new position is sent when
  the finger lifts. A long drag costs one command, not a stream of them.
- **No conflict**: a tap on the left or right half still steps the time base,
  and a tap above or below the middle still steps the V/div. A hold blocks
  that tap, even when the finger does not move.

## DGscope 1.48 – 2026-12-11

DGscope 1.48 raises the frame rate to the phone.

- **Phone app**: asks for 40 frames per second instead of 10, so the plot
  follows the meter more closely on a local network.
- **Server**: sends up to 40 frames per second (was 30) and now meets the
  rate a client asks for. Before, a request for 10 gave about 7, because
  the gap check dropped two of every three captures.
- **Meter link**: a new capture may follow every 25 ms instead of 33 ms.
  A slow timebase still gives fewer frames, because the meter needs more
  time for a record.

## DGscope 1.47 – 2026-12-11

DGscope 1.47 corrects the separator in the top bar.

- **Top bar**: the separator now follows Smoothing and Stabilize. The speaker
  stands on its own, after the line, so the trace switches and the audio
  switch no longer share one group by mistake.

## DGscope 1.46 – 2026-12-11

DGscope 1.46 moves the last function switches from the top bar into the
measurement row, so every analysis switch sits next to MATH.

- **Measurement row**: Digital, X-Y, Eye and Bode are text buttons after
  Decoder, in the same style, and show when they are on. Digital is the new
  name for the logic-level switch.
- **Top bar**: only smoothing, stabilization and audio stay there, so the bar
  keeps room for the trace controls on small screens.

## DGscope 1.45 – 2026-12-11

DGscope 1.45 puts the server and its settings in one toolbar section and
brings the ripple and decoder switches to the measurement row, next to MATH.

- **Server**: the MCP switch and a new settings button share one section in
  the top bar. The settings button opens the address, LAN, port and phone QR
  code in one click; a right-click on the MCP switch still works too.
- **Measurement row**: Ripple and Decoder are text buttons next to MATH, in
  the same style, and show when they are on. The speaker stays in the top bar.
- **Markers**: the marker icons sit one pixel lower, so they line up with the
  values beside them.

## DGscope 1.44 – 2026-12-11

DGscope 1.44 opens the function menus in floating panels and puts MATH, the
markers and the server one click away from the waveform.

- **Functions**: the FUNCTIES card and the empty card below it are gone. Save
  and Connection are toolbar buttons. Bode and Decoder are toolbar toggles,
  like Eye. MATH and the readout choice open from the measurement row. Every
  settings page opens in a floating panel next to its button, like the virtual
  meter, so the waveform stays in sight.
- **Measurement row**: the row under the waveform is always visible. MATH
  shows the mode it is in (MATH, MATH +, MATH −). The five marker buttons
  (horizontal, vertical, automatic, off and the channel) sit next to the
  measured values that they change.
- **Server**: a right-click on the MCP button opens the server settings. The
  phone QR code is at the top of that panel, with the address, LAN, port and
  clients below it. The Server entry in the connection page is gone.
- **Colours and brightness**: the theme button's menu now holds the colours,
  the grid and the brightness of the trace.
- **Space**: the front panel ends with the trigger card. The waveform gains
  about 200 pixels in height.

## DGscope 1.44 – 2026-12-11

DGscope 1.44 opens the function menus in floating panels and puts MATH, the
markers and the server one click away from the waveform.

- **Functions**: the FUNCTIES card and the empty card below it are gone. Save
  and Connection are toolbar buttons. Bode and Decoder are toolbar toggles,
  like Eye. MATH and the readout choice open from the measurement row. Every
  settings page opens in a floating panel next to its button, like the virtual
  meter, so the waveform stays in sight.
- **Measurement row**: the row under the waveform is always visible. MATH
  shows the mode it is in (MATH, MATH +, MATH −). The five marker buttons
  (horizontal, vertical, automatic, off and the channel) sit next to the
  measured values that they change.
- **Server**: a right-click on the MCP button opens the server settings. The
  phone QR code is at the top of that panel, with the address, LAN, port and
  clients below it. The Server entry in the connection page is gone.
- **Colours and brightness**: the theme button's menu now holds the colours,
  the grid and the brightness of the trace.
- **Space**: the front panel ends with the trigger card. The waveform gains
  about 200 pixels in height.

## DGscope 1.43 – 2026-12-11

DGscope 1.43 gives the phone knobs a colour, moves the time base and the
V/div into the screen, and makes the knobs quicker to turn.

- **Colours**: each knob pointer now has the colour of the line that it
  changes: pink for V/div, yellow for CH1, blue for CH2, white for the time
  base and orange for the trigger. These are the accents of the desktop front
  panel.
- **Screen**: a tap on the left or right half of the screen steps the time base
  down or up. A tap above or below the middle of the screen steps the V/div of
  the channel that the knobs work on. The plot and the status bar follow at
  once.
- **Knobs**: a knob now answers over its whole width, label included, and a
  short drag turns it step by step. One step needs 12 dp of travel, so a small
  movement is enough. A tap still steps one place, and it starts from the value
  on screen at that moment.

## DGscope 1.42 – 2026-12-11

DGscope 1.42 makes the phone picture fit the page, lines up the bottom key row
and turns TEST into a full virtual meter that follows the knobs.

- **Pictures**: the panel screenshot in the README and in the release notes is
  320 px wide now instead of the full page width. The page keeps its shape on a
  PC, and the picture still fits a phone.
- **Keys**: the bottom row is centred with equal margins, so MARKER, PLAATS and
  TEST no longer look like a row that stops short.
- **Virtual meter**: TEST now runs a meter made by the app itself: a block of
  2 Vpp on CH1 and a sine of 1 Vpp on CH2. The V/DIV, POSITIE, TIJD and
  TRIGGER knobs change it, and so do AUTO, MID, START/STOP, ENKEL, HELLING and
  TRIG CH1/CH2. The markers work on this signal too.
- **Header**: while the test meter runs, the badge behind the name says VIRTUAL
  instead of GEEN LINK. The panel closes the link while it runs and opens it
  again when the test stops.

## DGscope 1.41 – 2026-12-11

DGscope 1.41 gives the panel one key size, moves every message into the status
bar under the screen and adds a TEST key that works without a meter.

- **Keys**: every key is now 44 dp high, the size of the marker keys, and each
  row has four equal columns. A later row can hold more keys without a new
  size. The free space under the keys grows.
- **Status bar**: the text that stood next to the keys is gone. The bar under
  the screen has two lines: CH1, CH2 and TRIG on the first line, and all text
  of the app on the second. That line shows the marker state (`markers uit`,
  `geen periode gevonden`, `ΔT … · … Hz · ΔV CH1 … · CH2 …`), notices and
  errors. Before, a loose message floated over the top of the screen.
- **Test**: a new TEST key draws a block on CH1 and a sine on CH2, with the
  matching Vpp, RMS and FREQ. The markers work on this frame too, so the app
  can be tried without a meter or a server. A real link always wins over the
  test frame.
- **Metingen**: the status bar keeps CH1, CH2 and TRIG in view, also while a
  marker or a notice writes its text.
- **Docs**: a new screenshot of the panel app, in `docs/beta/android-panel.png`.

## DGscope 1.40 – 2026-12-11

DGscope 1.40 switches to the panel app as the only phone app, shows the
measurements of both channels and adds time markers with auto place.

- **Paneel**: the panel app is now the only Android app. The wide landscape app
  is gone, so the download is one APK. The panel keeps every function: connect,
  scan, run, single, autoscale, centre, channel, time base, trigger, the chalk
  layer and the tube effect.
- **Metingen**: Vpp, RMS and FREQ now have one line per channel, CH1 and CH2.
  The tag of the channel that the knobs work on is bright, the other tag is
  grey. Before, the bottom always showed channel 1 and never said so.
- **Markers**: a new MARKER key puts two time markers on the plot; PLAATS
  places them again. Auto place sets A and B one period apart on the chosen
  channel, from the first two crossings of the trigger level, or from the
  measured period when the trace has no two crossings. The plot shows the two
  lines with A and B, a shaded band and the time between them. Under the keys
  the panel shows the time, the frequency that belongs to it and the voltage
  change on CH1 and CH2.
- **Docs**: a new screenshot of the panel app with the markers on, in
  `docs/beta/android-panel.png`.

## DGscope 1.39 – 2026-12-11

DGscope 1.39 makes the panel app calmer to use: smaller knobs with space
between them, smaller keys, and free space under the keys for later.

- **Paneel**: the four knobs are now 64 dp instead of 96 dp and stand apart
  from each other, so they no longer touch and each one is the same size. A
  tap on the left half steps one place back, a tap on the right half one place
  forward, as before.
- **Toetsen**: the keys have a fixed height of 56 dp instead of filling the
  space down to the readouts. All three rows fit on a short screen.
- **Ruimte**: the space under the keys stays empty for now, so a later block
  of controls can go there.
- **Docs**: a new screenshot of the panel app in `docs/beta/android-panel.png`.

The wide app is unchanged.

## DGscope 1.38 – 2026-12-10

DGscope 1.38 gives the panel app a balanced front: a screen that keeps the true
shape of the trace, more room for the keys, and knobs that step on every tap.

- **Paneel**: the screen is now 10 by 8 divisions with square cells, so a sine
  looks like a sine and not like a stretched wave. It takes about a third of
  the height; the rest is the control panel. The knobs are larger, the keys
  fill the space down to the readouts, and a later row of keys still fits.
- **Knoppen**: a tap on the left half of a knob steps one place back, a tap on
  the right half steps one place forward. Dragging is gone: it made the first
  tap fall away and the knob stepped from an old value. Each tap now counts
  once and reads the value that is on the meter.
- **Docs**: a new screenshot of the panel app in `docs/beta/android-panel.png`.

The wide app is unchanged.

## DGscope 1.37 – 2026-12-10

DGscope 1.37 adds a second phone app with the look of the meter itself, a tube
effect on start and close, and chalk notes on the plot.

- **Paneel**: a new Android app in portrait that turns the phone into the front
  of the meter. A screen with both traces, four knobs you drag (V/DIV, POSITIE,
  TIJD, TRIGGER), twelve keys and the Vpp, RMS and FREQ readouts. It carries
  every function of the wide app: connect, scan, run, single, autoscale,
  centre, channel, time base, trigger, the measurement box and the notes. The
  package is `nl.dgscope.remote.panel`, so it installs next to the wide app.
- **Tube**: both apps play a short CRT effect when they open and when they
  close. A dot becomes a line, the line opens into the picture, and on the way
  out the picture falls back to a line and a dot. The whole screen is scaled,
  with a glow, a flash and fine scanlines; about 0.7 s on and 0.55 s off.
- **Chalk**: the new ✎ key stops the meter and opens a white chalk layer over
  the plot. Draw with a finger, switch to the eraser to cut strokes away, clear
  the layer or tap KLAAR. The scope stays stopped so the trace under the notes
  no longer moves; press START to run again.
- **Shared code**: the protocol, socket, connect dialog, scanner, keys, tube
  and chalk now live in one module, used by both apps.
- **Downloads**: the release carries `DGscope-1.37-android.apk` (wide) and
  `DGscope-1.37-android-panel.apk` (panel), next to the Windows executable.

## DGscope 1.36 – 2026-12-10

DGscope 1.36 puts the toolbar icons and the app icon back as they were in 1.34.

- **Toolbar icons**: back to 15 pixels with the earlier stroke width. The fuller
  drawings of markers, ripple, stable trigger, logic levels, virtual meter,
  server, spectrum and the tabs are restored.
- **App icon**: the Windows program file, the window and the Android launcher
  use the earlier mark again.
- **Why**: the 20 pixel icons and the new mark from 1.35 did not read better on
  the small buttons.
- **Nothing else changed**: the meter, the phone controls and the X-Y view are
  as they were in 1.35.

## DGscope 1.35 – 2026-12-10

DGscope 1.35 gives the toolbar bigger icons and gives both apps a new icon.

- **Bigger icons**: the icons in the toolbar and the side panel grow from 15 to
  20 pixels, and the stroke gets bolder. A button is easier to read at a glance.
- **Fewer lines per icon**: markers, ripple, stable trigger, logic levels,
  virtual meter, server, spectrum and the tabs are redrawn with two or three
  lines instead of up to ten.
- **Sharp in every theme**: the icons are still vectors that take the ink
  colour of the theme. They stay crisp on the standard, dark, navy and light
  themes, and at any screen scale.
- **New app icon**: a dark blue circle with a cyan pulse on a faint grid. The
  same mark is on the Windows program file, the window and the Android
  launcher.
- **CHANGELOG**: the double 1.34 entry is gone.
- **Nothing else changed**: the phone controls are as they were in 1.34.

## DGscope 1.34 – 2026-12-10

DGscope 1.34 adds an X-Y view with a phase readout.

- **X-Y (Lissajous)**: the new button in the toolbar opens a window that puts CH1
  on the X axis and CH2 on the Y axis, both from the same capture instants. A
  90 degree phase shift shows a circle, in phase shows a straight line.
- **Phase and gain**: under the plot it reads the phase of CH2 against CH1 in
  degrees, the amplitude ratio in dB and the frequency found in CH1. The reading
  uses one Fourier term at that frequency, so a DC offset or a different
  vertical position does not move it.
- **Nothing periodic**: a signal without two crossings only shows its shape, and
  the line says so.
- **Live**: the window follows the meter while it runs, and it empties when the
  link closes.
- **Nothing else changed**: the phone app is as it was in 1.33.

## DGscope 1.33 – 2026-12-10

DGscope 1.33 gives the phone column a little more room.

- **Every key is two pixels shorter**: the step keys, the CH and sweep keys and
  the readout fields lose one pixel at the top and one at the bottom. The gap
  between the keys stays as it was, so the column reads the same.
- **The bottom bar follows**: the CH1, CH2 and no link chips lose a pixel at the
  top and at the bottom, and no link also sits one pixel higher.
- **No scrolling**: the whole column, down to the trigger row, stays visible
  above the bottom bar. A phone in landscape shows it all at once.
- **Nothing else changed**: the desktop app is as it was in 1.32.

## DGscope 1.32 – 2026-12-10

DGscope 1.32 moves the link state off the plot and into the status bar.

- **The plot is clear again**: the LIVE tag sat in the bottom-left corner of the
  plot, where it covered a measurement. The tag is gone.
- **The status bar says it instead**: right after the clock frequency you now
  see `LIVE` in green, `OLD 2.4 s` in amber when frames stop arriving, or
  `NO LINK` in red when the link is closed. It uses the same half-second tick as
  the readouts, so a lost link shows up at once.
- **No frame, no text**: before the first frame arrives the status bar shows
  nothing extra.
- **One thing to know**: a temporary status message (like "Report saved") hides
  the plain status bar text for a few seconds, as it already does for the other
  status fields.
- **Nothing else changed**: the phone app is as it was in 1.31.

## DGscope 1.31 – 2026-12-10

DGscope 1.31 gives the phone keys their margin back.

- **The rows breathe again**: 1.29 squeezed the space between the rows to one
  pixel to make the column fit. That looked cramped. The rows are back to three
  pixels apart and the section labels keep their three pixels above. The keys
  stay two pixels lower, which is what won the room.
- **Still no scrolling**: the column ends above the measurement strip on a
  phone screen, and the trigger row stays visible.
- **Nothing else changed**: the desktop app is as it was in 1.30, with the link
  mark in the bottom-left corner of the plot.

## DGscope 1.30 – 2026-12-10

DGscope 1.30 moves the link mark out of the readouts.

- **The mark no longer covers a measurement**: the **LIVE**, **OLD** and
  **NO LINK** tag sat in the top-left corner of the plot, where the scope
  readouts are. It now sits in the bottom-left corner, on the same line as the
  **SIMULATION** tag, above the time labels.
- **Nothing else changed**: the keys, the server, the QR code and the PDF
  report are as they were in 1.29.

## DGscope 1.29 – 2026-12-10

DGscope 1.29 makes the phone control column fit the screen.

- **No more scrolling in the column**: every key in the side column is two
  pixels lower, and every row gives one pixel above and one below. The trigger
  row now ends above the measurement strip, so the whole column is on screen at
  once. The keys in the top bar keep their size.
- **Nothing else changed**: the desktop app and the phone face are as they were
  in 1.28, including the open server, the QR code, the live mark and the PDF
  report.

## DGscope 1.28 – 2026-12-10

DGscope 1.28 opens the server, scans the code and writes a report.

- **No password any more**: the server had a bearer token and a six-digit
  pairing code. Both are gone, with the two buttons that went with them. Every
  device that can reach the port may now watch and drive the scope. That is on
  purpose: the data is not secret, and the code only got in the way of the
  engineer holding the probe. *Ook op het netwerk* (LAN access) still starts
  off, and it is the only switch left. From another network you still need a
  port forward in your router.
- **Scan the code instead of typing**: the server page shows a QR code with the
  address and the port. The DGscope Android app has a **Scan QR** button, reads
  it and connects at once, then remembers the address for the next start.
  Typing the address by hand still works the same way.
- **Is this picture live?** A small tag in the top-left corner of the plot says
  **LIVE** in green, **OLD 2.4 s** in amber once frames stop arriving, or
  **NO LINK** in red when the link closes. **BUF** joins the tag when the plot
  shows the fetched record instead of the meter screen. An empty plot shows no
  tag.
- **Bench report as a PDF**: **Rapport (PDF)** on the Capture page, or
  **Ctrl+Shift+E**, writes a two-page A4 file. Page one has the plot with the
  meter model, the firmware and the DGscope version. Page two has the time/div,
  the window, the channel settings, the trigger level and the measurements on
  screen. That is the note you keep, or paste into a bug report.

The phone app is English and has no code field. The desktop app keeps its
English and Dutch interface. The QR code is made with the MIT-licensed library
by Project Nayuki; its licence stays in `core/qrcodegen.h`.

## DGscope 1.27 – 2026-12-10

DGscope 1.27 puts the phone app in English.

- **The phone app speaks English**: the app did not follow the language of the
  phone. The text was Dutch and fixed in the code, so a phone set to English
  still showed Dutch. All text is English now: the keys (`START`, `SINGLE`,
  `AUTO`, `CENTER`, `Connect`, `Close`), the sections (`TIME/DIV`,
  `VERTICAL`, `TRIGGER`), the status line, the notices and the connect window.
- **Same face, same keys**: only the words changed. The layout, the colours,
  the tap zones and the control column are as they were.
- **The desktop app is unchanged**: it still has English and Dutch, and the
  flag button still switches between them.

The phone app has one language now, English, in every country. The README says
so, and the picture of the phone app shows the English face.

## DGscope 1.26 – 2026-12-10

DGscope 1.26 cleans up the time/div card and the top bar of the phone app.

- **One buffer setting**: the buffer picker was in the top bar and again in the
  time/div card. The top bar one is gone. The picker in the card is now the
  only place to set the record depth.
- **The card is called TIJD/DIV**: the heading said HORIZONTAAL and the row
  under it said Tijd/div. That was the same thing twice. The heading is
  TIJD/DIV now and the row is Tijd. In English: TIME/DIV and Time.
- **The phone app uses the same name**: the section that was HORIZONTAAL is
  TIJD/DIV on Android too.

Time/div is one setting for both channels. That is how the meter works: one
sample clock, one `TIM:SCAL`, one record. V/div, position, coupling and probe
stay per channel.

## DGscope 1.25 – 2026-12-10

DGscope 1.25 makes the edge of the phone screen quieter.

- **A dark grey edge**: the line around the screen was white and took the eye
  away from the traces. It is dark grey now, close to the black screen. You
  still see where the display ends, but the line no longer stands out.
- **The same line all round**: the line keeps its width of one dot and is still
  drawn over the top bar and the panels, so the edge has no gaps.

The desktop app is unchanged.

## DGscope 1.24 – 2026-12-10

DGscope 1.24 gives the phone app its own keys and a key to close the app.

- **Keys in the desktop look**: the scope keys, the step keys and the choices
  use one design now: a dark plate, a light edge, a bright line on top and a
  small LED. A key that is on has a teal face. The step keys repeat while you
  hold them down.
- **Close key**: the top bar has a ✕ key. It closes the link to the computer
  and then closes the app, so the phone does not keep a session open.
- **More room in the top bar**: the bar is higher and the running/stopped text
  is gone. The ✕ key fits at the right. The connect window uses the same keys,
  so the whole app looks alike.

The desktop app is unchanged.

## DGscope 1.23 – 2026-12-10

DGscope 1.23 makes the white frame of the phone app visible and keeps the phone
picture current.

- **The frame is on top now**: 1.22 drew the white line under the top bar and
  the panels, which reach the screen edges, so the line stayed hidden. The line
  is now drawn after them and all four edges show the white frame.
- **The phone picture follows the app**: `make screenshots`, and with it
  `make publish`, now refreshes `docs/beta/android.png` from an emulator or a
  phone with the app open. When nothing answers on port 8731, the step starts
  the virtual stand for the shot and stops it again, so the phone shows live
  traces. A capture without a link is thrown away and the old picture stays.
  The README and the release page then show the same screen as the APK.

The desktop app is unchanged.

## DGscope 1.22 – 2026-12-10

DGscope 1.22 puts a white frame around the phone app.

- **The screen has an edge**: the phone app now draws a thin white line around
  the whole screen. It runs over the top bar and the side panels, so the app
  has a clear outer edge on every phone.
- **Same line as the rest**: the frame is 1 dp, the width of the other borders
  in the app.

The desktop app is unchanged.

## DGscope 1.21 – 2026-12-10

DGscope 1.21 puts the MCP server switch in the top bar.

- **One click on the server**: a new button with a small LED sits next to the
  simulator button in the top bar. It turns the MCP server on and off, and with
  it the phone page on the network. The button uses the same switch as
  **Systeem → Server**, so the checkbox in the Server window and the top bar
  button always show the same state.
- **The LED shows the state**: the button lights while the server listens, and
  the tooltip shows the MCP address on the local machine. When the port is
  busy, the button stays off and the status bar says why.

The Server window is unchanged. The port, the network access and the pairing
code still live there.

## DGscope 1.20 – 2026-12-09

DGscope 1.20 makes the mode buttons of the phone app say what they do.

- **The mode buttons answer the tap**: ENKEL, AUTO and MIDDEN on the phone were
  silent. Each one now lights up for a moment and leaves a short line in the
  banner, for example "Eenmalige opname gestart: wacht op de trigger" or
  "Triggerpunt naar het midden". Without a link to the PC the phone says so
  instead of sending a command nobody hears.
- **You can see the mode**: ENKEL stays lit while the meter holds single sweep,
  and AUTO stays lit while the meter runs Auto Setup. The PC now sends that
  Auto Setup state with the settings.
- **MIDDEN explains itself**: centring the trigger point needs a running
  acquisition. When the meter is stopped, the phone says so instead of sending
  a command the meter ignores.
- **The test stand follows a release**: `make` and `make publish` now also build
  `build/win/mcpstand.exe`, so a release never leaves an old stand next to a
  new program.

Everything else is unchanged from 1.19.

## DGscope 1.19 – 2026-12-09

DGscope 1.19 fixes the readouts of the second channel in the phone app.

- **CH2 values on the phone**: the phone API sent the measurements of one
  channel only. The pump asks for CH1 and CH2 in the same cycle, and a single
  4 Hz clock per client dropped the second reply every time, so the strip and
  the measurement box showed dashes for channel 2. Each channel now has its own
  clock, and a regression test waits for both.

Everything else is unchanged from 1.18.

## DGscope 1.18 – 2026-12-09

DGscope 1.18 fixes the phone app after the first test on a real phone.

- **Tap zones that work**: each band is a third of its side now. Left makes the
  time base slower, right makes it faster, so the wave widens or narrows in both
  directions. Before, a tap in the left third counted as a middle tap and opened
  the full measurement box.
- **Every value stays in view**: the thin strip shows Vmin, Vmax, Vpp,
  frequency, period and duty for both channels all the time. The full box still
  opens on a tap in the middle and closes after six seconds.
- **Dutch labels on the phone**: LOOPT, GESTOPT, START, ENKEL, MIDDEN,
  HORIZONTAAL and VERTICAAL.
- **A clear message when the meter is stopped**: the meter takes a new time base
  only while it runs. A tap on the left or right third then says: press START to
  change the time/div.
- **A cleaner launcher icon**: the drawing sits inside the safe zone of the
  round mask, so no wave is cut off. The APK carries the icon; if the phone
  still shows the old one, remove the app and install it again.

Everything else is unchanged from 1.17.

## DGscope 1.17 – 2026-12-09

DGscope 1.17 gives both apps a new icon and makes the phone app easier to use.

- **A new icon on every screen**: a dark scope screen with a teal square wave and
  a yellow sine. It sits on the Windows window and taskbar, on the executable
  file, and on the Android launcher.
- **A thin measurement strip on the phone**: Vmin, Vmax, Vpp, frequency, period
  and duty for both channels in two lines along the bottom of the plot. The wave
  in the middle stays free. A tap in the middle opens the full box for six
  seconds.
- **No scrolling on the phone**: run, stop, single, autoscale and centre moved to
  the header, and the three section headings became short bars. The trigger row
  now fits on one screen.
- **Tap zones on the plot**: left steps through the measurements, right makes the
  time base finer, top and bottom change the volts per division of the chosen
  channel. A swipe changes nothing.
- **Screenshots of both apps**: this page shows the Windows window and the phone
  app, one above the other, so it also reads well on a phone.

Everything else is unchanged from 1.16.

## DGscope 1.16 – 2026-12-09

DGscope 1.16 makes the phone app look and work like the meter itself. The meter
stays on USB and DGscope stays the only program that talks to it.

- **A black scope face on the phone**: a 10 by 8 grid with brighter centre
  lines, a thin trace per channel (yellow and teal), trigger arrows on both
  edges, and the measurement box with Vmin, Vmax, Vpp, frequency, period and
  duty per channel.
- **All controls on one screen**: run and stop, single, autoscale, centre,
  time per division, channel choice with V/div and position, and the trigger
  source, sweep, level and slope. Press and hold a step button to repeat.
- **Full screen, landscape**: no system bars, the screen stays on, and the
  header shows the sample rate, the points, the time base and RUNNING.
- **No pairing code on your own network**: turn **Koppelcode vereisen** off in
  Systeem, Server. The phone then asks for the address only and fetches the
  token itself. The code still works when the switch is on.
- **A lost connection comes back**: the app retries with a growing wait, and
  the phone sees its own writes at once, also when the meter is stopped.
- **The APK is in this release**: `DGscope-1.16-android.apk`, beside the
  Windows executable, with its own SHA-256. It needs Android 8.0 or later.
- The app ran on an Android emulator against the virtual meter. It has not run
  on a real phone with a real meter yet. The horizontal position has no op in
  the protocol, so the app has no knob for it.

Everything else is unchanged from 1.15.

## DGscope 1.15 – 2026-12-09

DGscope 1.15 comes with a phone app. The meter stays on USB and DGscope stays
the only program that talks to it; the phone joins over your own network.

- **DGscope remote for Android**: a new app, in the same release as the
  Windows program. It pairs with the six-digit code from Systeem, Server,
  remembers the PC, and shows both channels live on a 10 by 8 grid, with Vpp,
  Vrms, frequency and period under the plot.
- **The main controls on the phone**: run, stop, single, autoscale and centre,
  V/div and offset per channel, the time base, and the trigger level, slope
  and source. The phone uses the same server as the served page, so the two
  can take turns.
- **The APK is in this release**: `DGscope-1.15-android.apk`, beside the
  Windows executable, with its own SHA-256. It needs Android 8.0 or later.
- The code is valid for two minutes and for one phone. After five wrong
  guesses the code is dead, so it cannot be guessed.
- The phone and the PC must be on the same network. The traffic is not
  encrypted; use your own network, not a guest network.
- The app is new: it ran on an Android emulator against the virtual meter. It
  has not run on a real phone with a real meter yet.

Everything else is unchanged from 1.14.

## DGscope 1.14 – 2026-12-09

DGscope 1.14 lets the ZT703S and ZT706S be driven from a phone and from AI
tools, on one small server inside the app:

- **Systeem -> Server** starts a server on the local network. The dialog shows
  the address, a six-digit pairing code and the clients that are connected.
- The phone page works in any browser on the same network: live waveform of both
  channels, the measurements, and the same controls as the app (channel, time
  base, trigger, run and stop).
- The MCP endpoint at `/mcp` exposes the meter to AI tools with nine tools:
  device status, settings, waveform capture, measurements, a screenshot and the
  four main controls. The screenshot tool returns the screen as it is on the
  desktop.
- A client can only join with the pairing code, and the code is valid for two
  minutes and for one client. After five wrong guesses the code is dead, so a
  six-digit code cannot be guessed inside its life.
- The server listens on `127.0.0.1` without a token. A bind to the local network
  requires the token that pairing gives.
- Frames go to the clients through the pump thread, so a busy phone or a slow
  socket never holds up the screen. The newest writer wins: a client that writes
  keeps the meter for three seconds.
- `make mcp-stand` runs the MCP server and the phone page against a simulated
  meter, for testing without hardware.

Everything else is unchanged from 1.13.

## DGscope 1.13 – 2026-12-09

DGscope 1.13 gives every key the same flat look:

- The keys in the top bar, the side panel and the function row lost the dark
  lip under the bottom edge. Each key is now one flat plate with a single
  1 px border and a 7 px radius.
- The keys are 34 x 28 px with a 15 px icon, so the icon sits in the middle.
- The LED moved to the top right corner and is smaller: 5 px, with a dark ring
  so it stays visible on the flat face.
- AUTO keeps its red face and the instrument keys keep their blue face. Hover,
  pressed and on states are flat too.
- The port and buffer pickers in the top bar share the same flat face.
- Every colour theme keeps the new keys readable.

Everything else is unchanged from 1.12.

## DGscope 1.12 – 2026-12-09

DGscope 1.12 brings the OpenOSC 0.23 readouts that belong in the desktop app;
no firmware update is needed for these:

- The spectrum shows total harmonic distortion: the percentage and the highest
  harmonic it could measure (H2 to H5), beside the channel peak.
- AC voltage on the multimeter also shows its level in dBm at 50 ohm, next to
  the frequency when the meter reports one.
- The multimeter digits turn red above 60 V DC or 30 V AC, and a warning chip
  appears. These are the meter's own default limits.
- A change to V/div, time/div, position, coupling, probe, channel on/off or
  trigger level shows a short pop-up over the trace.
- Holding a position arrow repeats about twice per second, like the meter's own
  keys, instead of eight times.
- Auto can keep each channel's 0 V line where it is. The option is on the
  Grafiek tab and is off by default.
- The frame request waits longer at slow timebases, so firmware 0.23.13 and
  later no longer look like a dead link.

Everything else is unchanged from 1.11.

## DGscope 1.11 – 2026-12-09

DGscope 1.11 gives the side panel more room; no firmware update is needed:

- The icon buttons in the side panel are smaller: 34 x 25 pixels with a 14
  pixel icon. The channel cards, the trigger card and the system row no longer
  look packed.
- The three position buttons in a channel card form one group with 2 pixels
  between them, and an 8 pixel gap to the position value.
- The system row uses the same sizes and gaps. The colours of the Start/Stop,
  Generator, Multimeter and Auto buttons stay the same.
- Every icon button takes its size, icon size and gaps from `theme.h`, so the
  toolbar and the function row follow the same rhythm.

Everything else is unchanged from 1.10.

## DGscope 1.10 – 2026-12-09

DGscope 1.10 finds the meter's port by itself; no firmware update is needed:

- The app scans the serial ports and always starts on the last port in the
  list, so a meter that gets a new number is found without picking it.
- A port that stays silent is dropped after four seconds and the next one is
  tried, instead of waiting minutes on the wrong link. The port that answered
  is remembered and tried first on the next connect.
- The port picker stays usable while connected: pick another port and the app
  closes the old link and opens the new one.
- The rescan button is gone. A click on the picker, or Down, Up, Space or F4 on
  it, refreshes the list before it opens.

Everything else is unchanged from 1.9.

## DGscope 1.9 – 2026-12-08

DGscope 1.9 is a small spacing fix on top of 1.8; no firmware update is
needed:

- The audio row in the system card now has two extra pixels of room below the
  Generator, Multimeter and Spectrum buttons.

Everything else is unchanged from 1.8.

## DGscope 1.8 – 2026-12-08

DGscope 1.8 returns to the single-row toolbar; no firmware update is needed:

- The two-row card layout from 1.7 is withdrawn. The toolbar is one row again,
  with the measurement controls on the left and the link and window controls on
  the right.
- The audio switch is a single speaker button: click it to turn the sound on or
  off. The menu arrow and the second speaker button are gone.
- Channel and volume now sit in the system card, directly under the Generator,
  Multimeter and Spectrum buttons.
- The window has a minimum width of 1600 px, so the toolbar fits on a Full HD
  screen and the COM and connect controls no longer overlap.

Everything else is unchanged from 1.6.

## DGscope 1.7 – 2026-12-08

DGscope 1.7 gives the toolbar room to breathe; no firmware update is needed:

- The toolbar now has two compact rows of cards in the same style as the side
  panel: **Acquisition**, **Trigger**, **Display**, **Markers**, **Window**,
  **Analysis**, **Audio**, **Connection** and **Tools**.
- Stop/start, single, auto scale, center, force and S-Trigger moved from the
  system row into the card where they belong, so the toolbar no longer runs
  into the COM and connect controls and the window keeps a sane minimum width.
- The speaker is a plain on/off switch again, without the menu arrow. Channel
  and volume sit behind a separate settings button in the Audio card, and the
  buttons that open a side panel page now show a red LED while it is open.

Everything else is unchanged from 1.6.

## DGscope 1.6 – 2026-12-08

DGscope 1.6 cleans up the audio and eye controls added in 1.5; no firmware
update is needed:

- The **Audio** button in the toolbar now holds the channel and volume menu
  behind its arrow. The duplicate speaker button in the system row is gone, so
  **AUTO** no longer overlaps it.
- The **Eye** switch has moved to the toolbar's logic group, next to
  **Logic levels** and **Ripple**, and keeps its green checked state and LED.
- The system row is back to **Stop**, **Single**, **Generator**,
  **Multimeter**, **Spectrum** and **AUTO**.

Everything else is unchanged from 1.5.

## DGscope 1.5 – 2026-12-08

DGscope 1.5 is a small toolbar polish on top of 1.4; no firmware update is
needed:

- The **Audio** switch now has a divider between it and **S-Trigger**, so the
  speaker sits in its own group with the trace controls instead of running
  into the trigger buttons.

Everything else is unchanged from 1.4.

## DGscope 1.4 – 2026-12-08

DGscope 1.4 follows 1.3 with two fixes to what you see while probing; no
firmware update is needed:

- The **Audio** switch is now in the toolbar, between **Rimpel** and
  **S-Trigger**. A speaker with sound waves means it is playing, a crossed
  speaker means it is muted, and the green button shows it is on. Pressing it
  only starts or stops the sound.
- The channel and volume settings stay in the **SYSTEEM** row behind their own
  button, so both keep their place. They are still remembered between runs.
- The eye diagram keeps both rails visible when the folded trace is scaled to
  the panel; the lower rail used to disappear on wide panels.

The new controls are translated in Dutch and English.

## DGscope 1.3 – 2026-12-08

DGscope 1.3 adds four analysis views that run on the PC; no firmware update is
needed:

- The **Spectrum** page can show a **waterfall** under the spectrum: the last
  seconds of traces scroll down in the channel colours. The **Waterval**
  checkbox turns it on and off, and the history keeps its place while you
  switch pages.
- The analysis panel has a third page, **Eye**. It folds the selected channel
  on its bit period into an eye diagram, with a jitter histogram underneath.
  The period can be set in µs or derived from the rising edges; a stable signal
  shows an open eye and the histogram counts the edge jitter.
- The REF trace can gate a **mask**. Enable **Masker**, set the tolerance in mV,
  and the trace is compared with the reference band. The plot shows PASS or the
  percentage of samples outside the band, and a capture from the meter's files
  can be loaded as the mask with **Als masker gebruiken**.
- The toolbar now has an **Audio** button with a channel and volume menu. It
  plays the selected channel through the sound card, so you can listen to a
  signal while probing. Audio starts off and the choice is remembered.

The four features have regression tests, and the new controls are translated
in Dutch and English.

## DGscope 1.2 – 2026-12-08

DGscope 1.2 turns the timebase knob the way the meter does:

- Clicking the left half of the **Tijd/div** knob now makes the timebase
  faster and the right half slower, like the meter's Left and Right buttons.
  Dragging up and the scroll wheel keep working as before, both faster.
- The knob's tooltip says which side does what, in Dutch and English.
- No firmware change is needed; the analysis runs on the PC.

## DGscope 1.1 – 2026-12-08

DGscope 1.1 is the first update on the stable line. It fixes a few things in
the acquisition loop and makes the update notice follow the version number:

- Dragging in the overview strip keeps the frame where you drop it. A frame
  fetched while the meter still had the previous window was placed with the
  new one, so the box could jump to either end of the strip.
- The acquisition restarts after the link resynchronises. Before, one lost
  reply could stop the trace for good while the periodic refresh kept the
  watchdog quiet.
- A CSV save that cannot write (disk full, volume gone) says so instead of
  reporting the row count.
- Input that never ends and a PRE answer with nan or inf are dropped instead
  of growing the buffer or reaching the drawing code.
- The in-app update notice compares release versions, so 1.1 is offered to 1.0
  and later releases follow in order.
- No firmware change is needed; the analysis runs on the PC.

## DGscope 1.0 – 2026-12-08

DGscope 1.0 is the first stable release and the start of the 1.x line. It
carries everything from the beta line through Beta 1.37, now under a version
that no longer says beta:

- The window title, status bar, information page and problem report all show
  **DGscope 1.0**; the beta label is gone.
- The 1/0 badges keep the readability floor from Beta 1.37: the per-pulse
  labels stay off while the periods are too tight, and return when you zoom in
  or widen the window.
- The in-app update notice follows the stable 1.x line from 1.0 onward;
  older beta builds are not offered this release automatically.
- The Windows package ships as a normal release instead of a pre-release, with
  the executable named `DGscope-1.0-windows-x64.exe`.
- No firmware change is needed; the analysis runs on the PC.

## Beta 1.37 – 2026-12-08

Beta 1.36 labelled every pulse of a square wave, which turned the overlay into
a solid band once a screen held more than a few dozen periods. Beta 1.37 gives
the 1/0 labels a readability floor:

- The per-pulse **1** and **0** stay off while the periods are packed too
  tightly to read them, instead of piling up into an unreadable strip. Zoom in,
  lower the timebase or widen the window and they come back.
- The floor is the badge width plus a small air gap, so it follows the window:
  about 37 periods fit on the default window and about 56 on a maximised
  1920-wide screen. Past that, 40 or 80 periods look the same as 37: a clean
  waveform without labels.
- Each channel is judged on its own pulse spacing, and a flat or floating line
  keeps its single **?** at any timebase.
- The **1/0** tooltip and the README now explain when the labels stay away.
- No firmware change is needed; the analysis runs on the PC.

## Beta 1.36 – 2026-12-08

Beta 1.35 applied one TTL threshold to every channel, so a clean 1.8 V logic
high on CH2 was labelled **?** even though its own levels were stable. Beta
1.36 takes the 1 and 0 from each channel's own plateaus:

- A digital square gets **1** above every high pulse and **0** below every low
  pulse, in the channel colour, for 1.8 V, 3.3 V and 5 V logic alike.
- CH2 no longer shares a detector threshold with CH1; each channel is
  classified and placed against its own levels and its own zero line.
- **?** remains for a floating, analog or otherwise ambiguous line, at the
  voltage where it actually sits.
- The documentation screenshots now run CH1 at 1 kHz and CH2 at 1.6 kHz, so
  the 1/0 badges of both channels stay readable next to each other.
- The scope and multimeter settings pages follow the meter's mode: only the
  relevant page is offered and it opens automatically.
- No firmware change is needed; the analysis runs on the PC.

## Beta 1.35 – 2026-12-08

The **1/0** analyser now labels every plateau of a digital line instead of
marking only one level in the middle of the plot:

- **1** sits above the centre of every high pulse and **0** below the centre
  of every low pulse, in the channel colour.
- A signal that looks digital but is not TTL keeps the same per-pulse
  positions and shows **?** instead of a 1 or 0.
- A floating or analog line gets a single **?** at the voltage it actually
  sits at, not pinned to the top of the plot.
- The badges are compact and avoid overlap, so both channels stay readable;
  the separate CH1/CH2 label above the plot is gone.
- The analyser only labels plateaus from the current frame once its verdict
  is stable, so a mode or signal change does not leave stale 1/0 marks.
- No firmware change is needed; the analysis runs on the PC.

## Beta 1.34 – 2026-12-07

The scope view now has a **Rimpel** button directly after **1/0**. It finds a
periodic supply ripple on the visible capture and overlays the measurement:

- Two dashed horizontal markers show the robust upper and lower edges, with a
  shaded band between them. The Vpp and ripple frequency appear in a badge in
  the lower-right corner.
- The edges come from the median top and bottom of every complete period, so a
  single spike does not become the Vpp.
- **?** appears when no stable ripple is found, when there are fewer than three
  cycles, when the signal reaches the screen limits (clipping), or when the
  ripple is smaller than four ADC steps.
- Works per channel, in the channel colour; with both channels visible the
  badges are labelled CH1 and CH2.
- The check runs on the current capture, appears at once when you enable it,
  and keeps its result while the scope is stopped. Turning the button off
  removes the markers. The setting is remembered.
- No firmware change is needed; the analysis runs on the PC.

## Beta 1.33 – 2026-12-07

The scope view now has a **1/0** button after the marker controls. It reads
the visible signal as a logic line and overlays the result on the plot:

- **1** at the top and **0** at the bottom for a clean TTL square wave.
- **?** when the signal looks digital but the levels are not TTL, or when no
  stable logic levels are found.
- Works per channel: with both channels visible the badges are labelled CH1
  and CH2 and drawn in the channel colour.
- TTL is checked against VIL 0.8 V, VIH 2.0 V and a 1.2 V separation, with a
  3σ noise margin. A 1.8 V signal, RS-232, an AC-coupled line or a noisy
  signal therefore shows **?**.
- The check runs on the current capture, appears at once when you enable it,
  and keeps its verdict while the scope is stopped. Turning the button off
  removes the badges. The setting is remembered.

## Beta 1.32 – 2026-12-07

### New in Beta 1.32

- **The port rescan button keeps its place in the toolbar.** While a meter is
  connected the port picker is locked, but the rescan button beside it no
  longer dims to the flat disabled face: it keeps the same gradient, border
  and hover as the other toolbar buttons. A rescan leaves the selected port
  in place, so the next connection still starts from the port you chose.

## Beta 1.31 – 2026-12-07

- **Compact port and buffer pickers.** The toolbar's serial-port and
  record-depth pickers now size themselves to the widest value they show:
  five characters for the port (`WIFI`, `COM10`) and four for the buffer
  (`512K`). The depth reads `64K` instead of `64K punten`, and an empty
  buffer shows `--`. Both pickers use the toolbar buttons' gradient, border
  and hover, so they sit in the bar instead of reading as two dark form
  fields. The HORIZONTAL card's depth picker uses the same short labels.

## Beta 1.30 – 2026-12-07

- **Couple the virtual probes to the generator.** The virtual settings page
  now has a generator-coupling card for CH1 and CH2, independently or together.
  A coupled probe follows the generator's waveform, frequency, duty cycle,
  level and output state, including arbitrary waveforms and the LOW, HIGH and
  CUST output profiles; an output that is switched off leaves the probe flat.
  The generator page itself is unchanged. Coupling disables only the manual
  signal fields for that probe, and uncoupling restores their previous values.
  With CH1 coupled, the multimeter's V DC, V AC and frequency readout follow the
  generator; the spectrum analyzer uses the same coupled probe frames. A
  connected hardware meter still takes priority, blocks the virtual meter and
  disables the coupling choices.
- **Regression coverage.** Added tests for CH1, CH2 and both channels, manual
  settings restoration, the multimeter readings, generator changes while
  coupled, the virtual dialog state, and hardware priority.
## Beta 1.29 – 2026-12-07

- **Restore instrument themes.** The theme editor can now put the meter back on
  its built-in appearance or roll back one custom write. Before the first custom
  theme is saved, DGscope records the original display settings in
  `settings.json.dgscope`; **Built-in theme** restores that preference and
  **Previous state** restores `settings.json` and `theme.json` from their `.bak`
  files. Both actions report what they changed and leave the files readable
  after a failed write.
- **Newer OpenOSC releases are announced.** Once a day, a connected ZT703S or
  ZT706S is checked against the latest OpenOSC release for its model. A notice
  in the status bar opens firmware maintenance on the ZT703S or the OpenOSC
  release page on the ZT706S. Right-click to hide that version or stop checking;
  pre-release builds are only offered when the meter itself is already running
  a pre-release.
- **The virtual meter also serves the multimeter and generator.** The simulated
  link now switches between SCOP, DMM and GEN. V DC, V AC and the frequency
  readout follow CH1, while the other DMM functions show stable values and
  support range, auto, hold, relative measurement, temperature and statistics.
  The generator exposes its waveform, frequency, duty cycle, profile, DAC levels,
  drive, output and arbitrary waveform, including binary ARB uploads; its output
  is not fed back into the simulated scope channels.

## Beta 1.28 – 2026-12-07

- The multimeter page shows a **level bar** beside the readout instead of a
  centred bar with a negative half. The readout already carries the sign, so
  the bar runs from zero to the selected range in four tints of the theme's
  accent colour, at the same height as the digits.
- The four tints keep their contrast on the light themes as well: the empty end
  of the scale is washed in more strongly on **Wit** and **Warm licht**, so no
  band disappears there. Both light themes now have a multimeter screenshot in
  the documentation.
- Every measurement in the bar can show **statistics and a trend** from its
  context menu: a ten second average, minimum, maximum and deviation with a
  sparkline, plus **CSV logging** of the reading to a file. The options are
  remembered per measurement.

## Beta 1.27 – 2026-12-06

- An empty scope now says what to do. When no frames arrive and no virtual
  meter is running, the plot explains that there is no signal and offers a
  **Start virtual meter** button, so the app demonstrates itself even when the
  meter is switched off.
- **Copy waveform (PNG)** copies the plot, including the grid, markers and
  readouts, to the clipboard. It is available in the plot's context menu, on
  the Capture page and on **Ctrl+Shift+C**.
- The virtual meter gained **triangle** and **sawtooth** waves and a **phase**
  control per channel, next to sine and square. The screenshots and the
  simulated measurements follow the selected shape.
- The daily beta check now records a successful check only after GitHub has
  answered. Starting the app offline no longer postpones the next attempt by
  a day.

## Beta 1.26 – 2026-12-06

- The **Virtual** button now shows a CPU chip instead of a square wave. The
  chip reads as a simulated instrument rather than a signal, which was unclear
  in the toolbar.
- The button keeps its place next to **Device menus**, its tooltip and its
  status LED; only the icon changed.

## Beta 1.25 – 2026-12-06

- The **Virtual** button moved from the connection controls to the device
  settings group in the toolbar, directly before **Device menus**. Both act on
  the instrument rather than on the link, so they now sit together.
- The button keeps its square-wave icon, status LED, tooltip and dialog; only
  its place in the toolbar changed.

## Beta 1.24 – 2026-12-06

- The Virtual meter dialog has one close button again. The extra button in the
  footer is gone, leaving a single **Close** in the title bar and the
  start/stop action at the bottom right.
- Every numeric field in the dialog (amplitude, frequency and DC level) now
  has visible up and down step buttons in all themes, including the dark
  ones. The buttons repeat while held, and the native, barely visible arrows
  are disabled.
- The step buttons are announced as **Increase** and **Decrease** in English
  and **Verhogen** and **Verlagen** in Dutch.

## Beta 1.23 – 2026-12-06

- The toolbar has a new **Virtual** button. With no instrument connected it
  starts a simulated ZT703S, so the scope, overview and spectrum fill with
  live traces instead of staying empty.
- Each channel has its own sine or square wave with amplitude, frequency and
  DC level, plus the AC or DC coupling the meter reports. Changes apply
  immediately and both sources are remembered between sessions.
- The plot carries a **SIMULATION** tag and an amber virtual link chip, and
  the measurement bar's readouts and frequency counter follow the simulated
  signal. Only the scope functions are available while the virtual meter
  runs; Disconnect stops it.
- Channel 1, Channel 2 and Horizontal card headings now carry the same
  coloured square as their rotary knobs, so every heading matches its dial.
- The Virtual dialog is available in Dutch and English.

## Beta 1.22 – 2026-12-06

- The system page now has **Connection check**. It verifies the selected
  port, meter identity, firmware, mode, 200 MHz clock and live frames with
  read-only queries, reuses an online link or opens the selected port, and
  shows a pass, warning or failure for every step. The result can be copied
  or the check run again without changing meter settings.
- The device information page has a **Report a problem** button. It opens a
  diagnostic report with the app, Windows, Qt, port, meter and firmware
  details, but no measurements or SCPI traffic. The report can be copied or
  pasted into a GitHub issue; the repository now also has bug and feature
  request forms.
- The app version now comes from one source and is embedded in the Windows
  executable's VERSIONINFO, so the title bar, status bar, device information
  page and Windows file properties show the same beta and build.
- The connection check and feedback screens are available in Dutch and
  English. Capture and meter settings are unchanged.

## Beta 1.21 – 2026-12-06

- Windows 7 is no longer built or published. DGscope now ships one Windows
  package: the standalone 64-bit executable for Windows 10 and 11. The last
  Windows 7 zip, its release tags and the old Windows 7 CI artifacts have
  been removed from GitHub.
- The legacy `build_win7.sh` script remains in the source tree for local,
  unsupported builds only; the release workflow, download links and README
  no longer refer to it.
- All front-page screenshots were regenerated from the new build.

## Beta 1.20 – 2026-12-06

- The capture memory depth can now be picked from the toolbar, in a dropdown
  left of the port selector. It offers 64K, 128K, 256K and 512K points with
  one channel enabled and 32K, 64K, 128K and 256K with two, matching the
  meter's memory budget.
- The dropdown uses the port selector's style, follows the ACQ:MDEP read-back
  and is disabled while no scope is connected or another meter function is
  active. The HORIZONTAL card keeps its own picker; both show the same depth.
- All front-page screenshots were regenerated from the new build.

## Beta 1.19 – 2026-12-05

- The half accent rings around the CH1, CH2 and trigger knobs have been
  removed, along with the ring that flashed around a dial while it turned.
  The pointers keep their channel colour, so the knobs stay easy to tell
  apart.
- All front-page screenshots were regenerated from the new build.

## Beta 1.18 – 2026-12-05

- The coloured rings around the CH1, CH2 and trigger knobs keep their channel
  colour even before a meter is connected. Beta 1.17 only painted the ring
  while the dial was enabled, so a freshly started window showed plain knobs.
  The rings are dimmed, not hidden, while the control is disabled.
- No other application changes.

## Beta 1.17 – 2026-12-05

- Release preparation is now one command: `make release BETA=1.18` bumps the
  build number, updates the README download links, regenerates the front-page
  screenshots, prepends `CHANGELOG.md`, commits and pushes the `release-` tag.
  The tag workflow builds both Windows packages and publishes
  `beta-…-windows` and `beta-…-windows7` with their assets and checksums.
- The GitHub front page and the release notes now show the complete DGscope
  window, including the trigger knob, channel LCDs, measurement bar and status
  bar, rendered from a simulated meter state.
- No application code changed in this build.

DGscope is published as Windows beta builds. The app version shown in the
status bar is noted with every release.

## Beta 1.16 – 2026-12-05

- The channel V/div dials keep the same half accent ring as the trigger knob,
  drawn in the channel's own colour: yellow for CH1 and blue for CH2.
- The trigger stays orange, and the timebase dial still flashes its ring only
  while it turns.

## Beta 1.15 – 2026-12-05

- The control panel screenshots are now rendered by `make panel-shot` from a
  simulated meter state instead of being captured and cropped by hand.
- The application itself is unchanged since Beta 1.14.

## Beta 1.14 – 2026-12-05

- The V/div and position displays of a switched-off channel now go blank
  instead of showing dimmed stale values.
- The channel controls stay usable while the channel is off.

## Beta 1.13 – 2026-12-05

- The settings tab follows the meter's current mode, so the matching page opens
  when the meter switches between scope, multimeter and generator.
