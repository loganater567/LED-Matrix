# LED Matrix - project snapshot

Updated 2026-11-05.

## Contents

- `README.md`: requirements, architecture, and firmware plan.
- `PARTS.md`: selected parts, links, and historical price estimates.
- `hardware/kicad/`: current editable KiCad project, schematic, and PCB file.
- `docs/schematics/`: original schematic PDF revisions, preserved unchanged.
- `docs/layout/perfboard-placement.fragment.html`: interactive component-placement source for the Codex conversation renderer. This is an HTML fragment, not a standalone webpage.

## Current state

All selected hardware has arrived. The project is at the perfboard placement and wiring-planning stage. Firmware and enclosure CAD have not yet been created in these project files. The PCB file is an empty starting board, not a finished layout.

The schematic is a work in progress, not validated for construction or fabrication. The WROOM symbol is a guide for a complete ESP32-S3 development board, not a standalone module power circuit. Physical pin mappings, panel revision, HUB75 orientation, fuse selection, and power distribution remain to be verified. Symbol footprints also need review before PCB layout; placeholder footprints must not be used for fabrication.

The perfboard plan is based on the seller's 70 x 90 mm board photo, the ESP32 product photo, and socket/header specifications. It is not a hole-by-hole wiring map. ESP32 dimensions and the sizes of owned capacitors require a physical dry fit. Buffer sockets use 2.54 mm pin pitch and 7.62 mm row spacing. The 16-pin ribbon header has a 27.98 mm body length. Keep panel current off small perfboard pads and separate from the ESP32 supply path.

## Next work

1. Dry-fit components and confirm the delivered panel revision and pin labels.
2. Finalize the schematic and power protection; review electrical-rule results.
3. Test the ESP32 and display, then implement Wi-Fi and sports data retrieval.
4. Complete the soldered prototype before designing the final PCB and enclosure.

Historical PDF revisions are retained for design history. Local KiCad preferences, automatic backups, unrelated workspace files, and downloaded seller photos are excluded from this snapshot.
