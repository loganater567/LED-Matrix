# Parts list

Updated 2026-11-05. User confirmed all selected parts received. Panel ordered from Amazon; direct Waveshare shipping was quoted at $28. Prices below remain planning estimates, not confirmed receipt totals. Items previously deferred or pending are not assumed ordered without an identified part.

| Status | Part | Qty | Unit price | Total | Notes |
|---|---|---:|---:|---:|---|
| Received | Waveshare RGB-Matrix-P2.5-96x48-F, Amazon B0BRBDNT4L | 1 | $42.79 | $42.79 | Replaces two P3 panels; 240 x 120 mm, 96 x 48, P2.5, flexible, 1/24 scan, 5 V / 4 A |
| Received | ALITOVE 5 V / 15 A / 75 W supply, ASIN B01LXN7MN3 | 1 | $24.99 reference | $24.99 reference | Manufacturer price; Amazon checkout price unverified |
| Received | AITRIP ESP32-S3-DevKitC-1-N16R8, ASIN B0CGYXJB6Y | 1 pack (3 boards; use 1) | $18.99 / pack | $18.99 | Amazon price reported by user; advertised 16 MB flash / 8 MB PSRAM |
| Received | Texas Instruments SN74AHCT245N, Mouser 595-SN74AHCT245N | 10 chips | $0.794 | $7.94 | PDIP-20 through-hole; use 2, keep 8 spares; quantity-10 pricing |
| Deferred / not on purchase list | 0.1 uF (100 nF / 104) ceramic capacitors, rated 10 V or higher | 2 | TBD | TBD | Preferred local buffer decoupling; user prefers trying owned electrolytics first. Revisit after testing; not an equivalent substitution |
| Prototype trial using owned stock | Cylindrical polarized capacitors, likely aluminum electrolytic | 2 provisionally | $0 additional | $0 | Set aside 1-10 uF, rated at least 10 V if available; actual values not confirmed. Place close to each buffer VCC/GND, positive to 5 V. Reliability unverified; assess display and Wi-Fi together and investigate supply/signal integrity if needed |
| Received | TE 1-2199298-6 DIP-20 sockets, Mouser 571-1-2199298-6 | 2 | $0.52 | $1.04 | 7.62 mm row spacing, through-hole |
| Received | Wurth 61201621621 HUB75 header, Mouser 710-61201621621 | 1 | $0.63 | $0.63 | Shrouded male 2 x 8, 2.54 mm pitch, through-hole |
| Received | ALLECIN 58-piece perfboard/header/terminal kit, ASIN B0CKZ7GFSK | 1 kit | $13.99 | $13.99 | Price reported by user; replaces PAD2 standalone board; includes 7 x 9 cm boards and male/female headers |
| Pending | Power input connector, distribution wiring, fuse/holder | TBD | TBD | TBD | Match supply plug and actual current; inspect owned wire and kit terminals before selecting |
| Candidate | GGIPOWY DC5525 female power pigtails, ASIN B0FD9DTDN4 | 1 three-pack (use 1) | $9.99 / pack | $9.99 | User-reported price; advertised 16 AWG, 0.8 ft, 15 A; verify polarity, voltage drop and heating during testing |
| Owned | Assorted wire, 10-22 AWG | As needed | $0 additional | $0 | User confirmed range; choose gauge by branch current and length |

Selected kit: https://www.amazon.com/dp/B0CKZ7GFSK . Do not also budget the standalone PAD2 board.
Selected sockets: https://www.mouser.com/ProductDetail/TE-Connectivity/1-2199298-6?qs=fK8dlpkaUMvuMXpJTs4GlA%3D%3D
Selected HUB75 header: https://www.mouser.com/ProductDetail/Wurth-Elektronik/61201621621?qs=ZtY9WdtwX55qFf4n3EFuaA%3D%3D

Panel: https://www.amazon.com/dp/B0BRBDNT4L

Selected-parts estimated subtotal: $110.37. Panel price $42.79 reported by user. Remaining from $150: $39.63 before shipping/tax, tariffs and remaining parts. Supply price remains a manufacturer reference price. Selected items confirmed ordered on 2026-10-31; actual checkout totals not recorded.

With the $9.99 power-pigtail candidate, projected subtotal is $120.36; remaining is $29.64, before shipping/tax, tariffs, fuse/holder and printing. Candidate: https://www.amazon.com/dp/B0FD9DTDN4 . Previously put on hold after finding included power accessories; purchase status not specifically confirmed.

Buffers selected as quantity 10 (not a separately packaged kit): https://www.mouser.com/en/ProductDetail/Texas-Instruments/SN74AHCT245N?qs=dQtLEVC3WoaJCroya2tnJw%3D%3D . Listed quantity-10 price checked 2026-10-29; excludes delivery, tax and any tariffs.

Controller selected by user: https://www.amazon.com/dp/B0CGYXJB6Y . Confirm actual board pinout, PSRAM and dimensions before firmware pin assignment and PCB footprint selection.

## Power supply research
- ALITOVE 5 V / 10 A / 50 W, Amazon ASIN B0852HL336: https://www.amazon.com/dp/B0852HL336
  Manufacturer reference price $21.99: https://alitove.com/products/alitove-5v-10a-power-supply
  Manufacturer recommends no more than 80% loading (40 W); both panels at their combined 40 W rating plus the ESP32 exceed that guidance. Conditional candidate for reduced, measured load; not the preferred full-load choice.
- ALITOVE 5 V / 15 A / 75 W, Amazon ASIN B01LXN7MN3: https://www.amazon.com/dp/B01LXN7MN3
  Selected by user on 2026-10-29.
  Manufacturer reference price $24.99: https://alitove.com/products/alitove-5v-15a-power-supply
  Preferred of these two on published ratings: manufacturer recommends up to 60 W loading, covering 40 W of panels plus controller. Center-positive 5.5 x 2.5 mm plug. Verify mating connector current rating for the actual load.

Amazon listing links were found, but current Amazon checkout prices, delivery and seller were not reliably extracted. Manufacturer prices above are not Amazon quotes. No independent quality or certification validation performed.

Panel change: single-panel demand is rated <=20 W rather than the old 40 W panel total. Selected 15 A supply remains usable but oversized. Historical two-panel comparisons below are superseded. Revision-specific ESP32 example: https://docs.waveshare.com/RGB-Matrix-Px-96x48/ESP32/Arduino .





## PCB power terminal selected 2026-11-11

| Part | Manufacturer part number | Use | Quantity | Status |
|---|---|---|---|---|
| Phoenix Contact MKDS 1,5/2-5,08 screw terminal, 2 positions, 5.08 mm pitch, 17.5 A nominal | 1715721 | J3: +5 V input and GND | 1 | Selected; not ordered; price TBD |

The same part is an option for J2 panel-power output; order 2 total if using it for both J2 and J3.

Manufacturer: https://www.phoenixcontact.com/gb/products/1715721

KiCad footprint: `TerminalBlock_Phoenix:TerminalBlock_Phoenix_MKDS-1,5-2-5.08_1x02_P5.08mm_Horizontal`.

Assign pin 1 to +5 V and pin 2 to GND. J3 +5 V feeds the onboard fuse; J2 +5 V is fed after the fuse. Purchase cost is not included in historical totals above.

