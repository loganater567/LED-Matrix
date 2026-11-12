# Parts list

Updated 2026-11-05. User confirmed all selected parts received. Panel ordered from Amazon; direct Waveshare shipping was quoted at $28. Prices below remain planning estimates, not confirmed receipt totals. Items previously deferred or pending are not assumed ordered without an identified part.

| Status | Part | Qty | Unit price | Total | Notes |
|---|---|---:|---:|---:|---|
| Received | Waveshare RGB-Matrix-P2.5-96x48-F, Amazon B0BRBDNT4L | 1 | $42.79 | $42.79 | Replaces two P3 panels; 240 x 120 mm, 96 x 48, P2.5, flexible, 1/24 scan, 5 V / 4 A |
| Received | ALITOVE 5 V / 15 A / 75 W supply, ASIN B01LXN7MN3 | 1 | $24.99 reference | $24.99 reference | Manufacturer price; Amazon checkout price unverified |
| Received | AITRIP ESP32-S3-DevKitC-1-N16R8, ASIN B0CGYXJB6Y | 1 pack (3 boards; use 1) | $18.99 / pack | $18.99 | Amazon price reported by user; advertised 16 MB flash / 8 MB PSRAM |
| Received | Texas Instruments SN74AHCT245N, Mouser 595-SN74AHCT245N | 10 chips | $0.794 | $7.94 | PDIP-20 through-hole; use 2, keep 8 spares; quantity-10 pricing |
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






## Current PCB additions - 2026-11-12

Quantities below are for ONE assembled controller, even if ordering five bare PCBs. Prices, stock, shipping and tax must be checked at checkout; these additions are not included in the historical budget above.

| Reference | Part | Manufacturer part number | Quantity | Status / order link |
|---|---|---|---:|---|
| F1 holder | Through-hole MINI automotive blade fuse holder | Keystone 3568 | 1 | Ordered 2026-11-12; user confirmed. [DigiKey](https://www.digikey.com/en/products/detail/keystone-electronics/3568/2137306) |
| F1 fuse | 5 A, 32 V MINI blade fuse, Littelfuse 297 series | 0297005.U | 1 installed; optional spares | Ordered 2026-11-12; user confirmed. [DigiKey](https://www.digikey.com/en/products/detail/littelfuse-inc/0297005-U/3427486) |
| J2 and J3 | MKDS 1,5/2-5,08, two-position 5.08 mm screw terminal | Phoenix Contact 1715721 | 2 total | Ordered 2026-11-12; user confirmed. [Mouser](https://www.mouser.com/en/ProductDetail/Phoenix-Contact/1715721?qs=BYlwlsDsB%2FqgmKyTCSucHg%3D%3D), [DigiKey](https://www.digikey.com/en/products/detail/phoenix-contact/1715721/260631) |
| C2, C3 | 100 nF (104) nonpolar ceramic capacitors | Owned stock | 2 | User confirmed installed in prototype; verify physical lead spacing and voltage rating for PCB |

The holder takes MINI fuses, not full-size ATO or low-profile MINI. The holder and fuse are separate purchases. Keystone 3568 replaces the earlier proposed Littelfuse 178.6165 holder.

Footprints:
- F1: `Fuse:Fuseholder_Blade_Mini_Keystone_3568`
- J2/J3: `TerminalBlock_Phoenix:TerminalBlock_Phoenix_MKDS-1,5-2-5.08_1x02_P5.08mm_Horizontal`

Verified against the saved schematic netlist on 2026-11-12:
- J3 INPUT: **pin 2 = raw +5 V; pin 1 = GND**.
- F1 pin 2 = raw +5 V from J3; F1 pin 1 = fused +5 V.
- J2 PANEL OUTPUT: **pin 1 = fused +5 V; pin 2 = GND**.
- Follow pad numbers and net labels, not apparent left/right position. Earlier planning text assigning J3 pin 1 to positive is superseded.

Manufacturer references: [Keystone 3568](https://www.keyelco.com/product.cfm/product_id/306), [Littelfuse MINI 297 datasheet](https://www.littelfuse.com/assetdocs/littelfuse-datasheet-297-mini32v?assetguid=42c9dd21-a88e-4328-8e67-2f832444faf1), [Phoenix 1715721](https://www.phoenixcontact.com/gb/products/1715721).

## PCB fabrication order
User confirmed PCB ordered on 2026-11-12 after reviewing JLCPCB options. Quantity, final fabrication specifications, total price, and arrival date are not recorded. Status: ordered, not received or tested.

