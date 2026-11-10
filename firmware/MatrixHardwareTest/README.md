# Matrix hardware test

Open `MatrixHardwareTest.ino` in Arduino IDE. Keep the adjacent driver files and `platforms` directory together.

Target: AITRIP ESP32-S3 N16R8; Waveshare RGB-Matrix-P2.5-96x48-F, 24S-A1 / V2.

Arduino settings: ESP32S3 Dev Module, 16 MB flash, OPI PSRAM. User has Espressif core 3.3.12 and Adafruit GFX installed. Driver sources were copied unchanged from the user's Waveshare `arduino_v3.3.7/01_SimpleTestShapes` package; the original test compiled successfully on 3.3.12.

GPIO mapping: R1=4, G1=5, B1=6, R2=7, G2=8, B2=9, A=10, B=11, C=12, CLK=15, LAT=16, OE=17. D/E disabled (-1); J1 pins 8 and 12 remain open. The V2 decoder is SM5368, clock is 16 MHz, brightness is 20/255.

The original test compiled on core 3.3.12 and uploaded successfully. First-boot video shows readable text/borders and reversed red/blue colors. The revised sketch swaps logical r1/b1 and r2/b2 assignments (r1=6, b1=4, r2=9, b2=7); physical wiring stays unchanged. This color correction still needs upload and hardware verification. Do not use the vendor sketch's default GPIO mapping.

Expected sequence: labeled red, green, blue screens (2 seconds each); white border with TL/TR/BL/BR labels (4 seconds); a green line scans all 48 rows. Serial logging is 115200 baud. If red and blue are exchanged, report that before changing physical wires; software color mapping may need adjustment for this panel.

Before uploading, settle the USB/external-5V power arrangement for the actual dev board; do not assume its two power sources are isolated. Connect/disconnect the panel ribbon only with power off.

