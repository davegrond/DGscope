# ZOYI GUI

**A bilingual desktop oscilloscope, signal generator and multimeter for the ZOYI ZT703S and ZT706S.**

Connect your OpenOSC-equipped scopemeter over USB and work on a larger screen. This edition of ZOYI GUI puts the controls where you would expect them on a bench oscilloscope, with dedicated channel, timebase and trigger controls next to the waveform. The app supports **English and Dutch**. Use the flag button in the toolbar to switch languages.

**[Beta 1.1 for Windows 10 and 11 (64-bit .exe)](https://github.com/davegrond/zoyi_gui/releases/download/beta-1.1-windows/zoyi_gui-beta-1.1-windows-x64.exe)** · **[Beta 1.1 for Windows 7 (64-bit .zip)](https://github.com/davegrond/zoyi_gui/releases/download/beta-1.1-windows7/zoyi_gui-beta-1.1-windows7-x64.zip)** · [Release notes](https://github.com/davegrond/zoyi_gui/releases)

![Oscilloscope with automatic time and voltage markers, a waveform overview and physical-style controls](docs/beta/oscilloscope.png)

## From waveform to measurement

- **Oscilloscope.** View two channels live. Set coupling, probe attenuation, voltage scale, timebase and trigger from the side panel. Use averaging and stabilization to make repetitive signals easier to read. Inspect a full capture in the overview and place time and voltage markers by hand or automatically.
- **Signal generator.** Preview the waveform before applying it. Set the frequency in Hz, kHz or MHz, choose an output level and use presets or load a custom waveform. The green output indicator shows when the meter has confirmed that the generator is on.
- **Multimeter.** Read the large seven-segment display, scaled colour bar and measurement history. Select the measuring function directly and save readings to CSV.
- **Signal analysis.** View a frequency spectrum alongside the waveform. Follow a spectral peak and adjust the frequency span. Serial decoding and Bode sweeps depend on the features advertised by the connected OpenOSC firmware.
- **Device maintenance.** Browse supported files on the meter and preview recordings in the app. A step-by-step firmware wizard for the ZT703S displays the installed and downloaded versions and guides you through the F1 and F2 update stages.

## Screenshots

The screenshots show the Dutch interface with example measurements. English is also available in the app.

| Signal generator | Multimeter |
| --- | --- |
| [![Square-wave preview and generator settings](docs/beta/signal-generator.png)](docs/beta/signal-generator.png) | [![Large multimeter reading with colour bar and history](docs/beta/multimeter.png)](docs/beta/multimeter.png) |

**Spectrum analyzer** · The time-domain signal remains visible above the frequency plot.

[![Scope waveform and spectrum centered on a 1 kHz peak](docs/beta/spectrum-analyzer.png)](docs/beta/spectrum-analyzer.png)

## Themes

Switch themes from the toolbar and customize the two channel colours. These three styles show the same workspace in light, navy and deep dark palettes.

| Light | Dark blue | Dark mode |
| --- | --- | --- |
| [![Light theme with a white scope background](docs/beta/theme-light.png)](docs/beta/theme-light.png) | [![Dark blue theme with a navy control panel](docs/beta/theme-navy.png)](docs/beta/theme-navy.png) | [![Deep dark theme with a near-black scope background](docs/beta/theme-dark-mode.png)](docs/beta/theme-dark-mode.png) |

## Getting started

1. On the meter, enable **Settings → Files & USB → USB Remote**.
2. Connect the meter over USB, run the Windows executable and select the meter's COM port.
3. Choose English or Dutch with the flag button. Use **AUTO** to let the scope set its initial scale and trigger.

- **Windows 10 and 11:** Run the standalone 64-bit executable directly.
- **Windows 7:** Extract the entire 64-bit ZIP and start `zoyi_gui-win7.exe` in the extracted folder. Keep the Qt and MinGW DLLs and the plugin directories with the executable.

The meter needs [OpenOSC firmware](https://github.com/bve/OpenOSC/releases) with desktop SCPI support. Check the meter's high-speed clock setting if the app connects but no waveform data arrives.

## Build from source

The app is written in C++17 and uses Qt Widgets, Serial Port, Network and zlib. The downloadable beta was built and tested on Windows. The source also contains build targets for macOS and Linux.

- **Windows:** Install [MSYS2](https://www.msys2.org/). From UCRT64, run `setup_msys2.sh` once, then `make`.
- **macOS:** Install Qt with Homebrew and run `make -f Makefile.mac zip`.
- **Linux:** Install `qt6-base-dev`, `libqt6serialport6-dev` and `zlib1g-dev`, then run `make -f Makefile.linux`.

## Credits and license

This edition is a fork of [fletto2/zoyi_gui](https://github.com/fletto2/zoyi_gui) and uses [OpenOSC firmware by bve and contributors](https://github.com/bve/OpenOSC). This repository is distributed under the [MIT License](LICENSE).
