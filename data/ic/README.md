# Embedded IC data

chips.json is a separately licensed CC BY-SA 4.0 data collection with the KiCad exception applying only to the KiCad material. See LICENSE.txt for sources and terms. The application code is MIT. Source tags K and C indicate KiCad and ChipDB respectively. R denotes RetroLib and D denotes additional DIP layouts entered for DGscope. Some KiCad gate labels are supplemented from ChipDB.

Rebuild with Python 3 and PyYAML. Extract the symbols directory from [Debian kicad-symbols 9.0.2-1](https://deb.debian.org/debian/pool/main/k/kicad-symbols/kicad-symbols_9.0.2-1_all.deb) (SHA-256 5d6e29aa05d55cb968916ec03ac5fd596eac1e4a9bed9abd86ea3bada5ae3592) and the YAML files from [ChipDB](https://github.com/74hc595/chipdb/tree/d1545dc07a3718f9240b66aadaf4a692cf2c68c9). Extract [RetroLib 3.0.0 by Nicholas Parks Young](https://github.com/Alarm-Siren/6502-kicad-library/tree/b14debde2c6265eccf7fe188cb9ef0449b4b915a) (CC BY-SA 4.0). Run `python tools/import_ic.py path/to/symbols path/to/chipdb path/to/retro/symbols` from the repository root.

Each row contains part, package, description, datasheet URL, pin labels in numeric order starting at one, library and source tag. Only complete consecutive pin sets for supported two-row footprints are included. A footprint filter can supply a representative package. Some symbols use functional input/output labels where the source has unnamed pins. Always confirm the exact part, package, orientation and ratings with the manufacturer. URLs are references, may change, and do not imply endorsement.

## Checking links

Run `python tools/check_ic_links.py` from the repository root to probe each unique URL once. This optional network check writes `build/ic-audit.jsonl` and never runs during application startup or a release. Each row lists the original URL, result, HTTP status or error, and redirect destination. A PDF signature confirms reachability only. Check the exact device, revision and package separately.

Review HTML responses (`review`) and access errors (`unknown`) manually. Recheck HTTP 404/410 (`missing`) before disabling a link. To test replacement candidates, pass `--input build/candidates.json --output build/results.jsonl` with a JSON array of URLs. Record reviewed replacements by part in `links.json`. An empty value suppresses an obsolete direct link and leaves distributor search available. Rebuild the catalogue with the importer above.
