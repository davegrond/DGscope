# Embedded IC data

chips.json is a separately licensed CC BY-SA 4.0 data collection with the KiCad exception applying only to the KiCad material. See LICENSE.txt for sources and terms. The application code is MIT. Source tags K and C indicate KiCad and ChipDB respectively. R denotes RetroLib and D denotes additional package layouts entered for DGscope. Some KiCad gate labels are supplemented from ChipDB.

Rebuild with Python 3 and PyYAML. Extract the symbols directory from [Debian kicad-symbols 9.0.2-1](https://deb.debian.org/debian/pool/main/k/kicad-symbols/kicad-symbols_9.0.2-1_all.deb) (SHA-256 5d6e29aa05d55cb968916ec03ac5fd596eac1e4a9bed9abd86ea3bada5ae3592) and the YAML files from [ChipDB](https://github.com/74hc595/chipdb/tree/d1545dc07a3718f9240b66aadaf4a692cf2c68c9). Extract [RetroLib 3.0.0 by Nicholas Parks Young](https://github.com/Alarm-Siren/6502-kicad-library/tree/b14debde2c6265eccf7fe188cb9ef0449b4b915a) (CC BY-SA 4.0). Run `python tools/import_ic.py path/to/symbols path/to/chipdb path/to/retro/symbols` from the repository root.

Each row contains part, package, description, datasheet URL, pin labels in numeric order starting at one, library and source tag. Only complete consecutive pin sets for supported two-row footprints and the 84-pin PLCC used by Fat Agnus are included. A footprint filter can supply a representative package. Some symbols use functional input/output labels where the source has unnamed pins. Always confirm the exact part, package, orientation and ratings with the manufacturer. URLs are references, may change, and do not imply endorsement.

## Checking links

Run `python tools/check_ic_links.py` from the repository root to probe each unique URL once. This optional network check writes `build/ic-audit.jsonl` and never runs during application startup or a release. Each row lists the original URL, result, HTTP status or error, and redirect destination. A PDF signature confirms reachability only. Check the exact device, revision and package separately.

Review HTML responses (`review`) and access errors (`unknown`) manually. Recheck HTTP 404/410 (`missing`) before disabling a link. To test replacement candidates, pass `--input build/candidates.json --output build/results.jsonl` with a JSON array of URLs. Record reviewed replacements by part in `links.json`. An empty value suppresses an obsolete direct link and leaves distributor search available. Rebuild the catalogue with the importer above.

## Retro systems

The board index in `ui/icboards.h` associates parts with representative machines. Board revisions and regional models can use different parts. Clock values refer to the named test point. An IC in multiple machines can have different timing in each.

The additional pin assignments in `tools/import_ic.py` reference the [C64 PLA study](https://skoe.de/docs/c64-dissected/pla/c64_pla_dissected_a4ss.pdf), [C64 service manual](https://8bitclub.com/wp-content/uploads/2024/06/C64-C64C_Service_Manual_314001-03_1992_Mar.pdf), [A500 technical manual](https://amiga.net.au/files/Tech_Amiga/Commodore_Amiga_500_Technical_Manual.pdf), [A500 schematic](https://amigawiki.org/dnl/schematics/A500_R6.pdf), [Agnus pinout](https://www.amigawiki.org/doku.php?id=de:parts:agnus_pinout), [Spectrum ULA](https://sinclair.wiki.zxnet.co.uk/wiki/ZX_Spectrum_ULA) and [800XL service manual](https://hardwarecomputerist.atariverse.com/media/pdf/manual/Atari%20800XL%20-%20Service%20%28Rev.%202%29.pdf). See also the [MSX technical handbook](https://map.grauw.nl/resources/system/msxtech.pdf) and [Apple II troubleshooting guide](https://vintageapple.org/apple_ii/pdf/Apple_II_Plus_IIe_Troubleshooting_%26_Repair_Guide_1984.pdf).
