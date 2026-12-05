# DGscope

**A bilingual desktop oscilloscope, signal generator and multimeter for the ZOYI ZT703S and ZT706S.**

Connect your OpenOSC-equipped scopemeter over USB and work on a larger screen. DGscope puts the controls where you would expect them on a bench oscilloscope, with dedicated channel, timebase and trigger controls next to the waveform. The app supports **English and Dutch**. Use the flag button in the toolbar to switch languages.

**[Beta 1.10 for Windows 10 and 11 (64-bit .exe)](https://github.com/davegrond/DGscope/releases/download/beta-1.10-windows/DGscope-beta-1.10-windows-x64.exe)** · **[Beta 1.10 for Windows 7 (64-bit .zip)](https://github.com/davegrond/DGscope/releases/download/beta-1.10-windows7/DGscope-beta-1.10-windows7-x64.zip)** · [Release notes](https://github.com/davegrond/DGscope/releases)

![Oscilloscope with automatic time and voltage markers, a waveform overview and physical-style controls](docs/beta/oscilloscope.png)

## New in Beta 1.9

- The channel, timebase and trigger dials now use the knurled metal rim and recessed face from the design mock-up, with a separate moving pointer and a twelve-division scale.

## New in Beta 1.8

- **Recessed display and machined dials.** The scope, overview and analysis plots share one bezel, with darker rotary caps, metallic edges and color-coded pointers.
- **Switchable trace glow.** Use the **Glow** button in the toolbar to toggle the halo around the scope, overview and spectrum traces. The blue indicator shows the setting, which is remembered between sessions.
- **Clearer measurements and controls.** Marked measurements explain clipping on hover, readout values sit closer to their labels, and the channel, timebase and trigger controls share aligned columns.
- **Reset a panel height.** Double-click the analysis divider to restore the current panel's default height.

## New in Beta 1.7

- **Visible drag handle.** Three small marks in the middle of the divider show where to resize the Spectrum, Bode and Decoder panels.

## New in Beta 1.6

- **Resizable analysis panels.** Drag the divider above Spectrum, Bode or Decoder to give the panel more or less space. DGscope remembers each panel's height between sessions.

## New in Beta 1.5

- **Active function heading.** The instrument panel identifies the open settings card above its controls. When Decoder is active, its heading points you to the controls beneath the waveform. The function icons stay in one row.
- **Save to instrument.** The Image Converter can save the selected PNG directly to the OpenOSC Recovery drive on Windows. If another image has the same name, DGscope saves the new image with a numbered suffix.
- **Windows regression tests.** GitHub Actions checks AUTO, brief trigger dropouts, dragging the overview selection, preserving PNGs when saving to the instrument, and the function heading in English and Dutch.

## Image Converter

**Image Converter** turns photos and diagrams into 320 × 240 RGB PNG files for the OpenOSC screenshot viewer on the ZT703S and ZT706S. It works offline and supports both English and Dutch.

1. Open **Instrument menus → Instrument files → Convert images**.
2. Choose one or more images. Select a file to preview it on a 320 × 240 canvas. Large images are scaled to fit without changing their proportions. Small images are centred at their original size on a black background.
3. On Windows, start the meter with **F2** held and connect the Recovery drive over USB. Click **Save to instrument** to place the PNG in `openosc/SCREENSHOTS`. You can also use **Save OpenOSC PNG** to save a local copy.
4. Safely eject the drive and restart the meter normally. Open **Settings → Files & USB → Screenshots** on the meter.

The converter supports JPEG, PNG and BMP. See the [original OpenOSC Image Converter](https://github.com/Nikonist/OpenOSC-Image-Converter) and [OpenOSC PNG format](https://github.com/bve/OpenOSC/blob/v0.23.3/src/screenshot/png.cpp) for the device format.

## Wave Sketch and instrument themes

- **Wave Sketch.** Draw a generator waveform freehand or with straight segments, edit the sample count and rate, and undo changes. Open or save OpenOSC waveform CSV files. You can also use a scope capture as a starting point. On instruments with arbitrary waveform support, **SET** transfers the waveform to the meter.
- **Instrument Theme Editor.** The pencil icon beside the app theme button opens a colour editor in the scope area. Preview the palette on the scope, multimeter, generator and menu screens. Start from a preset, edit individual colours, then open or save an OpenOSC theme JSON file.
- **Get current instrument theme.** Shut down the meter normally and restart it with **F2** held. Once Windows shows the OpenOSC recovery drive, open the editor and click **Get current instrument theme**. DGscope checks whether the meter was using the built-in appearance or a custom theme. This reads the meter over its recovery drive. The normal COM connection exposes measurement data and supported files. [OpenOSC desktop SCPI](https://github.com/bve/OpenOSC/blob/main/docs/SCPI_DESKTOP.md#files)

| Wave Sketch | Instrument Theme Editor |
| --- | --- |
| [![English waveform editor with a stepped-amplitude sine wave](docs/beta/wave-sketch.png)](docs/beta/wave-sketch.png) | [![English instrument theme editor with a live colour preview](docs/beta/instrument-theme-editor.png)](docs/beta/instrument-theme-editor.png) |

## From waveform to measurement

- **Oscilloscope.** View two channels live. Set coupling, probe attenuation, voltage scale, timebase and trigger from the side panel. Use averaging and stabilization to make repetitive signals easier to read. Inspect a full capture in the overview and place time and voltage markers by hand or automatically.
- **Signal generator.** Preview the waveform before applying it. Set the frequency in Hz, kHz or MHz, choose an output level and use presets or load a custom waveform. The green output indicator shows when the meter has confirmed that the generator is on.
- **Multimeter.** Read the large seven-segment display, scaled colour bar and measurement history. Select the measuring function directly and save readings to CSV.
- **Signal analysis.** View a frequency spectrum alongside the waveform. Follow a spectral peak and adjust the frequency span. Serial decoding and Bode sweeps depend on the features advertised by the connected OpenOSC firmware.
- **Device maintenance.** Browse supported files on the meter and preview recordings in the app. A step-by-step firmware wizard for the ZT703S displays the installed and downloaded versions and guides you through the F1 and F2 update stages.

## Screenshots

These screenshots show the English interface with example measurements. The app also includes a Dutch interface. [Browse the Dutch screenshots](docs/beta/nl)

| Signal generator | Multimeter |
| --- | --- |
| [![Square-wave preview and generator settings](docs/beta/signal-generator.png)](docs/beta/signal-generator.png) | [![Large multimeter reading with colour bar and history](docs/beta/multimeter.png)](docs/beta/multimeter.png) |

**Spectrum analyzer** · The time-domain signal remains visible above the frequency plot.

[![Scope waveform and spectrum centered on a 1 kHz peak](docs/beta/spectrum-analyzer.png)](docs/beta/spectrum-analyzer.png)

## Themes

DGscope includes **nine desktop app themes** (Standard, Black, White, Dark blue, Dark gray, Dark green, Dark purple, Warm light and Dark mode). Cycle through them from the toolbar and customize the two channel colours for each theme. The screenshot examples below show White, Dark blue and Dark mode. The separate Instrument Theme Editor edits themes for the meter's own display.

| Light | Dark blue | Dark mode |
| --- | --- | --- |
| [![Light theme with a white scope background](docs/beta/theme-light.png)](docs/beta/theme-light.png) | [![Dark blue theme with a navy control panel](docs/beta/theme-navy.png)](docs/beta/theme-navy.png) | [![Deep dark theme with a near-black scope background](docs/beta/theme-dark-mode.png)](docs/beta/theme-dark-mode.png) |

## Getting started

1. On the meter, enable **Settings → Files & USB → USB Remote**.
2. Connect the meter over USB, run the Windows executable and select the meter's COM port.
3. Choose English or Dutch with the flag button. Use **AUTO** to let the scope set its initial scale and trigger.

- **Windows 10 and 11:** Run the standalone 64-bit executable directly.
- **Windows 7:** Extract the entire 64-bit ZIP and start `DGscope.exe` in the extracted folder. Keep the Qt and MinGW DLLs and the plugin directories with the executable.

The meter needs [OpenOSC firmware](https://github.com/bve/OpenOSC/releases) with desktop SCPI support. Check the meter's high-speed clock setting if the app connects but no waveform data arrives.

## Build from source

The app is written in C++17 and uses Qt Widgets, Serial Port, Network and zlib. The downloadable beta was built and tested on Windows. The source also contains build targets for macOS and Linux.

- **Windows:** Install [MSYS2](https://www.msys2.org/). From UCRT64, run `setup_msys2.sh` once, then `make`. Run `make test` to run the Windows regression tests without a connected instrument.
- **macOS:** Install Qt with Homebrew and run `make -f Makefile.mac zip`.
- **Linux:** Install `qt6-base-dev`, `libqt6serialport6-dev` and `zlib1g-dev`, then run `make -f Makefile.linux`.

## Credits and license

DGscope is a fork of [fletto2/zoyi_gui](https://github.com/fletto2/zoyi_gui) and uses [OpenOSC firmware by bve and contributors](https://github.com/bve/OpenOSC). This repository is distributed under the [MIT License](LICENSE).
