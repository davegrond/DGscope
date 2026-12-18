# Embedded IC data

chips.json is a separately licensed CC BY-SA 4.0 data collection with the KiCad exception applying only to the KiCad material. See LICENSE.txt for sources and terms. The application code is MIT. Source tags K and C indicate KiCad and ChipDB respectively. R denotes RetroLib and D denotes additional package layouts entered for DGscope. Some KiCad gate labels are supplemented from ChipDB.

Rebuild with Python 3 and PyYAML. Extract the symbols directory from [Debian kicad-symbols 9.0.2-1](https://deb.debian.org/debian/pool/main/k/kicad-symbols/kicad-symbols_9.0.2-1_all.deb) (SHA-256 5d6e29aa05d55cb968916ec03ac5fd596eac1e4a9bed9abd86ea3bada5ae3592) and the YAML files from [ChipDB](https://github.com/74hc595/chipdb/tree/d1545dc07a3718f9240b66aadaf4a692cf2c68c9). Extract [RetroLib 3.0.0 by Nicholas Parks Young](https://github.com/Alarm-Siren/6502-kicad-library/tree/b14debde2c6265eccf7fe188cb9ef0449b4b915a) (CC BY-SA 4.0). Run `python tools/import_ic.py path/to/symbols path/to/chipdb path/to/retro/symbols` from the repository root.

Each row contains part, package, description, datasheet URL, pin labels in numeric order starting at one, library and source tag. Only complete consecutive pin sets for supported two-row footprints and 44-, 52-, 68- and 84-pin PLCC packages are included. A footprint filter can supply a representative package. Some symbols use functional input/output labels where the source has unnamed pins. Always confirm the exact part, package, orientation and ratings with the manufacturer. URLs are references, may change, and do not imply endorsement.

## Controllers and headers

The separate CC BY-SA 4.0 collection in `controllers.json` is compiled into the same executable. See LICENSE.txt for the sources and exception. Rebuild from the repository root with Python 3 and `sexpdata`, the Debian KiCad 10.0.8-1 symbol and footprint trees and [Espressif libraries](https://github.com/espressif/kicad-libraries/tree/d5b68fd9269c639b3a60681e00b91df33b4db4a3).

```sh
python tools/import_controllers.py path/to/symbols path/to/footprints path/to/kicad-libraries
```

Rows contain model, layout, description, reference URL, pin labels, family, source and top-view pad coordinates in minimum-pitch units. K and E include variants adapted from the indicated libraries. D identifies manually mapped headers. Pin order corresponds to the label array. Board header positions can be diagram indices. Some boards expose additional test points or connectors outside the drawing. Chip counts include a separately numbered exposed pad when present. Bus labels are selected functions, subject to pin multiplexing and firmware.

## Checking links

Run `python tools/check_ic_links.py` from the repository root to probe each unique URL once. This optional network check writes `build/ic-audit.jsonl` and never runs during application startup or a release. Each row lists the original URL, result, HTTP status or error, and redirect destination. A PDF signature confirms reachability only. Check the exact device, revision and package separately.

Review HTML responses (`review`) and access errors (`unknown`) manually. Recheck HTTP 404/410 (`missing`) before disabling a link. To test replacement candidates, pass `--input build/candidates.json --output build/results.jsonl` with a JSON array of URLs. Record reviewed replacements by part in `links.json`. An empty value suppresses an obsolete direct link and leaves distributor search available. Rebuild the catalogue with the importer above.

## Retro systems

The board index in `ui/icboards.h` associates parts with representative machines. Board revisions and regional models can use different parts. Clock values refer to the named test point. An IC in multiple machines can have different timing in each.

The additional pin assignments in `tools/import_ic.py` reference the [C64 PLA study](https://skoe.de/docs/c64-dissected/pla/c64_pla_dissected_a4ss.pdf), [C64 service manual](https://8bitclub.com/wp-content/uploads/2024/06/C64-C64C_Service_Manual_314001-03_1992_Mar.pdf), [A500 technical manual](https://amiga.net.au/files/Tech_Amiga/Commodore_Amiga_500_Technical_Manual.pdf), [A500 schematic](https://amigawiki.org/dnl/schematics/A500_R6.pdf), [Agnus pinout](https://www.amigawiki.org/doku.php?id=de:parts:agnus_pinout), [Spectrum ULA](https://sinclair.wiki.zxnet.co.uk/wiki/ZX_Spectrum_ULA) and [800XL service manual](https://hardwarecomputerist.atariverse.com/media/pdf/manual/Atari%20800XL%20-%20Service%20%28Rev.%202%29.pdf). See also the [MSX technical handbook](https://map.grauw.nl/resources/system/msxtech.pdf) and [Apple II troubleshooting guide](https://vintageapple.org/apple_ii/pdf/Apple_II_Plus_IIe_Troubleshooting_%26_Repair_Guide_1984.pdf).

The tab-separated source `retro.tsv` supplies one or more part numbers, package, description, reference URL and physical pin labels. The importer validates the link, pin count and uniqueness. Sources include the [Zilog peripherals manual](https://media.digikey.com/pdf/Data%20Sheets/ZiLOG%20PDFs/Z80%20Family%20CPU%20Peripherals.pdf), [Signetics TTL book](https://bitsavers.trailing-edge.com/components/signetics/_dataBooks/1978_Signetics_TTL_Data_Manual.pdf), [memory reference](https://files.serialport.org/media/BBS_Magazine/vtda.org/books/Electronics/TP%20-%20Memory%20Integrated%20Circuits%20-%201993.pdf), [MSX2 VDP manual](https://www.dinoboards.com.au/assets/video-v9958/yamaha_v9938.pdf), [Spectrum RAM guide](https://sinclair.wiki.zxnet.co.uk/wiki/DRAMS) and [Amiga Lisa specification](https://www.amigawiki.org/lib/exe/fetch.php?media=de%3Aparts%3Aaa_lisa_specification.pdf). Package variants need separate checks. In particular 8375 here denotes the A500+/A600 layout.

Board positions are a partial index. Sources include the [C64 250407 parts list](https://myretrostore.co.uk/wp-content/uploads/2020/11/C64_Service_Manual_314001-02_1985_Sep.pdf#page=25), [250425 list](https://myretrostore.co.uk/wp-content/uploads/2020/11/C64_Service_Manual_314001-02_1985_Sep.pdf#page=35), [VIC-20 reference](https://www.vic-20.it/wp-content/uploads/2023/04/VQRH08.pdf#page=105), [Plus/4 service manual](https://retro-bobbel.de/zimmers/cbm/schematics/computers/plus4/Plus_4_Service_Manual_314001-04_%281984_Oct%29.pdf#page=10), [1571 parts list](https://funet.silverdr.com/schematics/drives/new/1571/manual/17.html), [1581 parts and J1](https://markfixesstuff.com/wp-content/uploads/2026/11/Commodore-1581-Disk-Drive-Service-Manual-314982-01.pdf#page=15), [A600 revision 2](https://www.amigawiki.org/dnl/schematics/A600_R2.pdf), [A1200 revision 2](https://amigawiki.org/dnl/schematics/A1200_R2.pdf), [Atari VCS](https://markfixesstuff.com/wp-content/uploads/2026/11/Atari-2600-2600A-Field-Service-Manual.pdf#page=41), [Atari 130XE](https://blog.3b2.sk/igi/Data/Atari/800XE/xefsm.pdf#page=13), [BBC Micro parts list](https://acorn.huininga.nl/pub/docs/manuals/Crown/Troubleshooting%20The%20BBC%20Micro/TroubleShootingBBCMicro.pdf#page=76) and [Acorn Electron service manual](https://chrisacorns.computinghistory.org.uk/docs/Acorn/Manuals/Acorn_ElectronSM.pdf).

## Board references added in 2.47

Profiles group selected parts across regional variants. Always check the assembly and package. Position searches refer to the indexed revision. A missing result does not imply a missing component on the board.

- [C64C 250469](https://www.opencbm.org/doc/c64/hardware_reference_and_repair_guide/pcb/250469.html), [VIC-20 324003](https://myoldcomputer.nl/technical-info/mainboards/commodore-vic-20/board-324003-vic-20/) and [C128 service manual, PCB 310379 rev. 6](https://retro-bobbel.de/zimmers/cbm/schematics/computers/c128/servicemanuals/Commodore_128_128D_Service_Manual_314001-08_%281987_Nov%29_Alt_Ver.pdf#page=67).
- [A1200 revision 2](https://amigawiki.org/dnl/schematics/A1200_R2.pdf) sheets 5–8 include the separate PLCC signal and supply connections for Paula and the CIAs. The PL suffix in the database identifies this package.
- [Atari ST Internals](https://www.atarimania.com/documents/Atari-ST-Internals.pdf#page=21) covers the original ST custom chips and MFP. [STE board reference](https://retrotechwiki.com/Atari_STE_Troubleshooting_Guide) covers the later layout.
- [Spectrum 128 service manual](https://spectrumforeveryone.com/wp-content/uploads/2017/11/ZX-Spectrum-128-Service-Manual.pdf#page=37), [CPC464 service manual](https://www.valoroso.it/file-share/documenti-manuali/Amstrad-CPC464-service-manual.pdf#page=13) and [Apple IIe repair guide](https://mirrors.apple2.org.za/ftp.apple.asimov.net/documentation/hardware/machines/Apple%20IIe%20Repair%20Guide%20-%20Double%20Density.pdf).

## System documentation in 2.48

The 79 profiles cover 31 selectable system categories. The system documentation button opens an external reference for the model or its family. The reference index is in [icboards.h](../../ui/icboards.h). The selected package determines the physical pin numbers. Confirm its marking and the PCB revision before using a test plan.

- Positions for the SX-64 refer to the CPU board. Its I/O board reuses some of the same locations. C128D and DCR have separate indexes.
- The [A3000](https://www.amigawiki.org/dnl/schematics/A3000.pdf) and [A4000](https://www.amigawiki.org/dnl/schematics/A4000_Rb.pdf) have different CIA and Paula packages. Gayle and AA Gayle have distinct control lines. Their pinouts combine the control, supply, floppy and card sheets in the A600 and A1200 schematics.
- [Atari clock references](https://github.com/hatari/hatari/blob/main/src/clocks_timings.c) distinguish the PSG, ACIA and MFP bus clocks from the processor and timer clocks. The Falcon profile uses the [52-pin MFP](https://www.tautec-electronics.de/Datenblaetter/Schaltkreise/MC68901.pdf#page=47). The 400 and 800 have separate early NTSC 6502B and later SALLY profiles.
- The Philips 8235 is indexed as VG-8235. NMS 8235 is a search alias. The [8250/8255 service manual](https://markfixesstuff.com/wp-content/uploads/2026/11/Philips-NMS-8250-8255-MSX2-Service-Manual.pdf#page=36) identifies the VDP, CPU and disk controller positions. On turbo R, use the OPLL reference only on the indicated YM2413 package.
