# NFL LED Matrix - December 3, 2026 software checkpoint

The user reports the soldered PCB and panel now work after replacing reversed buffer chips and loading the demo. The native Android app has been built and installed on a Pixel 9 Pro. Local controls and live NFL schedules are working. The panel has a Team Spotlight design with team logos. Matrix Remote now includes a Wi-Fi setup wizard.

- [Native Android app and setup](android/README.md)
- [Live firmware, logos, and Wi-Fi setup](firmware/MatrixLive/README.md)
- [December 3 preview, APK, and recovery backup](docs/build/2026-12-03/README.md)

## December 1 hardware archive

The manufactured PCB has arrived and the user reports soldering completed. The repository now includes build photos, SolidWorks enclosure files, and existing STL exports alongside the KiCad design and hardware-test firmware. New-board electrical testing and enclosure physical fit are still pending.

- [Soldered PCB photos](docs/build/2026-12-01/README.md)
- [Enclosure CAD and print exports](hardware/enclosure/README.md)

- [Parts and PCB purchase links](PARTS.md)
- [Current status and remaining verification](PROJECT_STATUS.md)
- [KiCad project](hardware/kicad/LED%20Matrix.kicad_pro)
- [Manufacturing preview ZIP](manufacturing/LED-Matrix-2026-11-12-preview.zip)
- [PCB layout revisions](docs/layout/pcb-revisions)
- [Hardware-test firmware](firmware/MatrixHardwareTest/MatrixHardwareTest.ino)
- [V1 software scope](V1_REQUIREMENTS.md)

Manufacturing exports preserve the fabrication checkpoint. The earlier perfboard prototype boots but has movement-sensitive flicker; the newly soldered PCB has not yet been reported power/load-tested. Current status supersedes the historical planning notes below.

---

## Earlier planning record

# NFL LED Matrix

## Agreed requirements
- Initial spending ceiling: $150 USD; minimize new purchases.
- Display target: 240 x 120 mm (9.45 x 4.72 inches), excluding enclosure.
- Selected panels: one Waveshare RGB-Matrix-P2.5-96x48-F flexible panel; 96 x 48 pixels. User selected this part on 2026-10-29.
- User has soldering tools, access to printing services, and assorted wire, resistors, capacitors and diodes. Exact inventory and printing charges remain unknown.
- ESP32 connects to home Wi-Fi and retrieves NFL schedules and scores using HTTPS GET.
- Display today's teams, kickoff times, current scores, game status, and animated transitions.
- Build a soldered perfboard prototype, then a KiCad carrier PCB and printed enclosure.

## Proposed architecture
ESP32-S3 development board -> 3.3 V to 5 V logic buffers -> single panel HUB75 input.
External regulated 5 V supply distributes power separately to the panel and the controller, with a common ground.
Do not route panel current through the ESP32 or small breadboard rails.
Choose supply, wire, fuse and connectors from the selected panels' maximum current specifications.

## Procurement status
All selected parts were ordered; user confirmed all parts arrived by 2026-11-05. Panel purchased from Amazon. Final receipt totals are not recorded.
- Panel: quantity 1, Waveshare RGB-Matrix-P2.5-96x48-F, Amazon B0BRBDNT4L. Price $42.79 reported by user. 240 x 120 mm, 96 x 48, P2.5, 1/24 scan, HUB75, 5 V / 4 A, <=20 W. Flexible panel needs flat backing in enclosure. Identify rear revision: 24S-A2.1 is V1; 24S-A1 is V2. Follow Waveshare revision-specific example (V2 uses SM5368 line decoder); do not assume ordinary 64x64 settings. https://www.amazon.com/dp/B0BRBDNT4L
- Selected controller: AITRIP ESP32-S3-DevKitC-1-N16R8 three-pack, Amazon ASIN B0CGYXJB6Y; use one board. Advertised 16 MB flash and 8 MB PSRAM. Pack price $18.99 reported by user; actual pin map and dimensions need confirmation. https://www.amazon.com/dp/B0CGYXJB6Y
- Selected logic buffers: 10 x TI SN74AHCT245N (PDIP-20), Mouser 595-SN74AHCT245N, $7.94 total at quantity-10 pricing. Use two, keep eight spares.
- Selected prototype hardware: ALLECIN kit ($13.99), two TE 1-2199298-6 DIP-20 sockets ($1.04 total), and one Wurth 61201621621 HUB75 header ($0.63). Power input/distribution hardware remains pending.
- Capacitor decision: trial owned cylindrical polarized capacitors first (provisionally 1-10 uF, at least 10 V, one near each buffer; values not yet confirmed). This is experimental, not equivalent to recommended 100 nF ceramic decoupling. Ceramics deferred from purchase list; revisit after testing power/signal integrity. Additional bulk capacitance to be selected during power design.
- Selected supply: ALITOVE regulated 5 V / 15 A / 75 W external adapter, Amazon ASIN B01LXN7MN3. Manufacturer recommends up to 60 W loading, covering the panel and controller. Manufacturer reference price $24.99; Amazon checkout price unverified. https://www.amazon.com/dp/B01LXN7MN3
- Selected-parts estimated subtotal: $110.37. With the candidate $9.99 input cable: $120.36, leaving $29.64 of the $150 budget. Shipping, tax, any tariffs, protection and printing remain extra. Previous two-panel total superseded. See PARTS.md.
- PCB fabrication must fit remaining funds or be deferred; design remains in scope.

## Firmware plan
- Arduino C++ with ESP32-HUB75-MatrixPanel-DMA and a JSON parser.
- Fetch date-based scoreboard data; use local timezone and preserve in-progress games across midnight.
- Initial candidate: https://site.api.espn.com/apis/site/v2/sports/football/nfl/scoreboard?dates=YYYYMMDD
- ESPN endpoint is undocumented; live response has not yet been validated in this project.
- Fetch about every 30-60 seconds during games, with timeouts and backoff; less often otherwise.
- Separate animation timing from network requests; rotate games about every 10 seconds.
- Show scheduled, live, halftime, final, postponed/cancelled, no-games, and stale-data states.
- First test uses sample data, followed by real data and simultaneous Wi-Fi/display operation.

## Build gates
1. Confirm matching panel listing, driver chips, scan mode, power requirements and delivered price.
2. Select controller and buffers; make pin table and power wiring diagram.
3. Test the single panel, including Wi-Fi requests during animations.
4. Solder and verify the prototype.
5. Capture KiCad schematic and route carrier PCB using the same controller.
6. Measure actual panel mounts, connector clearance and printer bed limits; model enclosure.

## References
- Driver and compatibility: https://github.com/mrcodetastic/ESP32-HUB75-MatrixPanel-DMA
- Selected panel: https://docs.waveshare.com/RGB-Matrix-Px-96x48
- Sports API usage example: https://learn.adafruit.com/magtag-sports-schedule-viewer/code-the-magtag-sports-schedule-viewer
- Candidate external supply ($29.95 observed 2026-10-29): https://www.adafruit.com/product/658
