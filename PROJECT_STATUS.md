# Project checkpoint — 2026-11-10

## Hardware test
Prototype boots and displays the hardware test. Arduino ESP32 core 3.3.12 compiled the original sketch successfully (317293 bytes flash, 23440 bytes static RAM); upload succeeded after manual download mode.

First-boot video shows readable text, border and row scanning. Red/blue were reversed. The current sketch swaps both logical R/B pairs; correction has not yet been explicitly confirmed on hardware. Green was correct.

Whole-screen flickering worsens with movement. Meter voltage looked stable, but short dips and signal integrity issues remain possible. An intermittent connection is suspected, not proven. User chose PCB design next; a PCB is not a guaranteed cure for all flickering.

## Current electrical decisions
- Waveshare P2.5 96x48, rear 24S-A1, V2 / SM5368, ABC-only row control. J1 pins 8 and 12 remain open.
- AITRIP ESP32-S3 N16R8 dev board: 16 MB flash, OPI PSRAM.
- Two socketed SN74AHCT245N: pins 1 and 20 to +5 V; pins 19 and 10 to GND.
- C1/C2 replaced with owned 104 (100 nF) nonpolar ceramics; confirm inventory voltage rating.
- Omit GPIO13/14 wires to U4 pins 3/4. PCB must ground unused inputs 3,4,8,9; outputs 17,16,12,11 remain open. All prototype input ground ties are not confirmed.
- 10 kOhm pull-up from 3.3 V to GPIO17 / buffer OE signal input junction.
- Inline fuse holder installed; recommended 5 A fuse, actual installed rating not visually verified.
- Separate panel power connector; no +5 V through J1. Common ground. Review connector ratings, power distribution and USB/external-5V isolation for PCB.

## Repository limitations
KiCad and PDF files remain unfinished historical designs. PCB file is an empty starting board. Dev-board symbol and footprints need review before layout.

HTML guide records rotated U4/U5 and J1 notch away from ESP32. Its earlier capacitor value and pending D/E wording are superseded by this document; it is not a fabrication schematic.

Raw build photos/video remain local because some include unrelated personal documents/screens. Relevant test observations are recorded above.

## Next work
Update schematic to actual hardware; measure dev-board footprint; verify connector numbering/dimensions; review grounding, power, decoupling and antenna clearance; ERC, PCB layout and DRC before fabrication. No UI, sports-data integration or enclosure CAD implemented yet.
