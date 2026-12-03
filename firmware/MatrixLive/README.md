# Matrix Live

ESP32-S3 firmware for the 96 × 48 Waveshare V2 panel. Build with Arduino ESP32 core 3.3.12, ArduinoJson 7.4.2, Adafruit GFX 2.0.0 and Adafruit BusIO 1.17.4. Use `esp32:esp32:esp32s3:FlashSize=16M,PSRAM=opi,PartitionScheme=app3M_fat9M_16MB`.

The ESP32 fetches the NFL schedule and scores over verified HTTPS and displays times in Eastern Time. It checks every 15 seconds for selected live games and every five minutes between games, with a check near kickoff. A failed fetch keeps the last good snapshot in RAM and marks it stale. The first fetch after a restart needs internet access and synchronized time. ESPN's public scoreboard endpoint is undocumented.

Favorite-team mode follows live games first, then each favorite team's next matchup from the current and next schedule weeks, capped at 14 days. One game and Rotate games use stable event IDs. The previous sample game selections migrate to Favorite teams mode. Flash with the same partition layout and without a full erase to retain Wi-Fi credentials and pairing.

Use Matrix Remote 0.4-live with API v2. Open Settings and tap Connect / read scoreboard, then choose games or favorites and send settings from Home. The app reads the schedule from the ESP32. See the adjacent MatrixRemote sketch README for initial Wi-Fi setup.

Team Spotlight displays team logos on the 96 × 48 panel alongside the team abbreviations and scores. All 32 logos are stored in flash as 19 × 23 RGB565 sprites. Run `Generate-TeamLogos.ps1` to regenerate `TeamLogos.h` from the existing Android logo assets if they change.

Matrix Remote 0.5 adds **Settings → Set up scoreboard Wi-Fi**. For a fresh unit, record its unique pairing code during bench setup and include it privately with the unit. The app derives the `Matrix-Setup-…` name from that code. The owner joins that temporary network from Android Wi-Fi settings, enters home Wi-Fi details in the app, rejoins home Wi-Fi, then taps **Find scoreboard**. The app first tries `matrix-scoreboard.local`. The router's connected-device list provides an IP fallback. The app sends the home password directly to the ESP32 over the setup network and never stores it in app preferences.

Use a fresh, unprovisioned unit for a handoff. This setup flow does not perform an ownership reset. A previously used unit needs its old Wi-Fi credentials and pairing key cleared before transfer.

Serial `INFO` reports network and feed status. Serial `CHECK` runs parser and game selection checks without changing saved settings. The earlier sample build remains available in the verified backup ZIP.

