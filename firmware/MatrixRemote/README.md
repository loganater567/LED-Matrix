# Matrix Remote: local-control milestone

Uses the same bundled Waveshare driver and corrected GPIO/color mapping as MatrixHardwareTest. The original hardware-test sketch remains unchanged.

Target: ESP32-S3 N16R8, Arduino ESP32 core 3.3.12, 16 MB flash, OPI PSRAM, `app3M_fat9M_16MB` partition scheme. Panel: Waveshare 96x48 V2, SM5368 ABC decoder. Display defaults **off**, brightness 8%, on first boot. After setup, applied settings persist through power loss.

## Setup
1. Upload with external panel supply disconnected. Do not enable the panel while relying on PC USB power.
2. Read serial at 115200. Firmware prints `Matrix-Setup-xxxx`, a random 16-character setup password/pairing key, and readiness.
3. Join that setup Wi-Fi on your phone (stay connected despite no internet). Open `http://192.168.4.1`, and enter home **2.4 GHz** SSID/password. Credentials stay in ESP32 NVS, not the repository.
4. Successful connection closes setup Wi-Fi. Serial prints `HOME IP`. Rejoin home Wi-Fi on the phone.
5. In Android Settings, enter HOME IP and the pairing key, then **Connect / read scoreboard**. This reads persisted device settings into the phone without turning on the panel.
6. Disconnect USB before connecting external 5 V. Then enable the display in the app and tap **Send to scoreboard**. Avoid simultaneous USB/external supply until isolation of this exact board is verified.

Wi-Fi reconnects automatically. After 30 seconds without home Wi-Fi the protected setup AP returns, allowing credentials to be changed. mDNS advertises `matrix-scoreboard.local`; a private IPv4 address is the reliable fallback.

## Local API v1
All API calls require `X-Matrix-Key` with the device-generated key. Plain HTTP is used only on trusted home Wi-Fi; no port forwarding. App rejects public IPs and redirects. The Wi-Fi provisioning routes only accept requests on the setup AP interface.

- `GET /api/state`: identifies `device=matrix-remote`, `api=1`, `sample=true`, `ready`, and current settings.
- `POST /api/settings`: form-encoded complete settings, validated before applying. Reply is the saved device state. Fields: `on` 0/1, `brightness` 0–100, `game` 0–2, `layout` 0 Classic/1 Compact/2 Team Spotlight, `mode` 0 One game/1 Favorite teams/2 Rotate games, `interval` 10/20/30/60 seconds, `games` bitmask 0–7, `favorites` comma-separated team abbreviations (empty allowed).
- Missing/wrong key: 401. Invalid fields: 400, no changes. Unknown route: 404.

Rotation and rendering run on the ESP32 without a connected phone. No flash writes occur on rotation ticks. Settings writes happen only on Apply. The app requires explicit Send and reports acknowledgements/timeouts rather than assuming a write succeeded. Connect/read overwrites local drafts with actual device settings.

## Scope and verification

December 3, 2026: compiled on core 3.3.12 (976,518 bytes), uploaded to the ESP32-S3 on COM5 with flash hashes verified. Serial `INFO` confirmed `MATRIX READY: yes`. Home Wi-Fi provisioning succeeded. The local API passed authenticated read, wrong-key rejection (401), invalid-brightness rejection (400), and saving/read-back of display-off settings at 8% brightness. Phone-to-board integration and physical display verification are still pending. The new Android 0.3-local APK also compiled successfully; installation is pending reconnection of the phone. Do not store the pairing key or home credentials in this repository.
Scores remain labeled SAMPLE: PHI/DAL, KC/BUF, DET/GB. No live NFL feed yet. Team Spotlight uses colored borders and abbreviations on the panel; bundled full-resolution logos currently appear only in the phone preview. Animations are not implemented.

Hardware acceptance: authenticate, reject a wrong key and invalid settings, read/apply settings with display off over USB, switch to external power, turn on at low brightness, rotate favorite games after closing the app, and verify saved settings after a power cycle. Compilation alone does not verify panel output or Wi-Fi behavior.
