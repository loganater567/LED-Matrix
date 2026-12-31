# Score celebration queue

The firmware now has a first pass of 12 celebrations at 96 × 48 pixels. The app checklist controls live rotation and lets the owner test the checked effects in order. The scenes below are the design ideas for refining the first pass after viewing them on the panel.

1. **Confetti burst:** a football flies through the uprights, then the scoring team and points appear over team-color confetti. The sequence lasts 4.5 seconds.
2. **End-zone dive:** a pixel runner dives over a striped goal line, then the team abbreviation and points land on screen.
3. **Logo payoff:** team-color fragments assemble into the logo, which holds beside the points.
4. **Stadium wave:** rows of pixel fans rise in waves behind a wide `SCORE!` banner.
5. **Team-color bands:** team-color bands flow steadily around the score card.
6. **Fireworks:** two rising trails expand into team-color rings above the team abbreviation.
7. **Goalpost kick:** a ball arcs through the uprights and the points light up. Reserve this one for a confirmed kick if the feed later supports play types.
8. **Victory flag:** a team-color flag unfurls from its pole and reveals the abbreviation and points.
9. **Score wheel:** scoreboard digits roll upward and settle on the new score with a short border sweep.
10. **Star trail:** a small trail of stars circles the score card.
11. **Stadium lights:** two spotlights sweep inward and cross behind the scoring team's logo and points.
12. **Rocket run:** a ball streaks diagonally on a comet trail, then the trail breaks into a shower of pixels.

# Future consideration — Commercial scoreboard edition

Parked for later. The current priority is Dynamic Mode.

If we decide to sell units, request an NFL schedules and live scores quote from [SportsDataIO](https://sportsdata.io/contact-us) and compare with [Sportradar](https://developer.sportradar.com/football/reference/nfl-overview). Ask for a small U.S. run of consumer-owned LED scoreboards and written permission to display scores, kickoff times, game status, quarter, and clock on the devices. Ask about the season minimum, latency, attribution, caching, and what happens when the agreement ends.

Possible architecture: one hosted service fetches and caches the licensed feed, keeps the provider key server-side, and sends only the display fields to ESP32 units over HTTPS. Phone controls stay on home Wi-Fi. Hosting does not grant data rights. Review team logo permissions separately or use original graphics. Verify finished hardware compliance before taking orders.

# Project checkpoint - 2026-12-01

## Assembled PCB and enclosure
- User reports the manufactured PCB has arrived and has been soldered. Original front/back photos are saved in `docs/build/2026-12-01/`.
- Photos show the ESP32 module, socketed-buffer locations, decoupling capacitors, HUB75 header, fuse holder, and underside screw terminals. Buffer sockets and fuse holder appear empty in these photos. Photos alone do not establish electrical continuity, polarity, solder integrity, or readiness to power up.
- New-board power-up and display testing have not yet been reported. Resume hardware validation before advancing scoreboard firmware; prior movement-related perfboard flicker remains historical evidence, not a validated result for this PCB.
- SolidWorks enclosure assembly, frame, backplate, clamp bar, PCB model, and existing STL exports are now saved in `hardware/enclosure/`. User reports the CAD features and exports complete; a friend is handling print material/process.
- Enclosure includes USB access, power-cable exit, clamp, PCB mounting posts, and wall-mount keyholes. Physical fit remains unverified. See enclosure README for file mapping and export/dependency caveats.
- Fasteners: M3 for PCB and clamp; M4 wall-mount keyholes. Clamp boss holes were planned as 2.5 mm diameter x 6 mm deep, tapped by hand M3 x 0.5 for approximately 4 mm usable thread. Clamp bar clearance holes are 3.4 mm diameter.

The records below are historical checkpoints; this section supersedes their assembly/enclosure status.

---

# Project checkpoint - 2026-11-12

## Current PCB state
- Routed two-layer, 84 x 57.5 mm carrier PCB, nominal 1.6 mm thickness; B.Cu GND zone and four 3.2 mm mounting holes.
- Main input/fuse/panel paths use 3 mm copper; short controller supply branches use 0.5 mm. Signals use 0.25 or 0.5 mm. Plan 1 oz external copper; track heating estimate is not a load test or certification of fuse coordination.
- C2/C3 are now 100 nF ceramics near the buffers. YD-ESP32-S3 dev-board symbol, footprint, and STEP model are included in project-local libraries.
- Latest checked saved PCB: zero unconnected items and one silkscreen-clearance warning between the positive marking and Panel Power outline. See hardware/checks/PCB-DRC-2026-11-12.rpt. No copper-clearance or thermal errors reported by enabled checks.
- User reports physical-fit checks look good. User confirmed PCB ordered on 2026-11-12 after reviewing JLCPCB options. Final order quantity, copper weight, finish, cost, and delivery date were not provided; real-board power/load testing remains pending.
- J3 pin 2 is INPUT +5 V; J3 pin 1 GND. J2 pin 1 is fused panel +5 V; J2 pin 2 GND. Verify printed polarity before wiring.
- User confirmed ordered 2026-11-12: Keystone 3568 holder, 5 A MINI fuse, two Phoenix 1715721 terminals. See PARTS.md for quantities and order links.

## Schematic/PCB synchronization limitation
The saved schematic still has older footprint assignments (including tiny SMD R1/C2/C3) while the PCB uses through-hole replacements. PCB references J2/J3/F1 have also been changed to Panel Power/Power In/Fuse, while the schematic retains J2/J3/F1. This upload preserves the user's saved files without altering the live design. Reconcile these differences before using Update PCB from Schematic with footprint replacement enabled; it could revert the corrected footprints. Standard reference designators plus separate descriptive silkscreen text are preferable.

## Manufacturing preview
`manufacturing/2026-11-12-preview/` and its ZIP contain Gerbers and separate plated/non-plated drill files. These are a preview checkpoint, not a claim of completed manufacturing validation. Confirm the quote uses FR-4, 2 layers, 1.6 mm, 1 oz copper, and no assembly/stencil. Review manufacturer preview and confirm final labels/polarity, fit, power paths, and copper specification before purchase.

Firmware, phone UI, live NFL integration, avatar assets, and enclosure work remain at the earlier stages described below. Historical perfboard visualizations are not PCB fabrication guides.

---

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

## Historical repository limitations (superseded by November 12 checkpoint)
KiCad and PDF files remain unfinished historical designs. PCB file is an empty starting board. Dev-board symbol and footprints need review before layout.

HTML guide records rotated U4/U5 and J1 notch away from ESP32. Its earlier capacitor value and pending D/E wording are superseded by this document; it is not a fabrication schematic.

Raw build photos/video remain local because some include unrelated personal documents/screens. Relevant test observations are recorded above.

## Earlier next-work record
Update schematic to actual hardware; measure dev-board footprint; verify connector numbering/dimensions; review grounding, power, decoupling and antenna clearance; ERC, PCB layout and DRC before fabrication. No UI, sports-data integration or enclosure CAD implemented yet.
