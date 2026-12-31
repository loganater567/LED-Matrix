# Matrix Remote for Android

Native Android controller for MatrixLive firmware and its local API v2. The ESP32 fetches NFL data independently. Android shows the schedule, favorite teams, selected games, display power and brightness, and appearance settings.

## Wi-Fi setup

On an unprovisioned scoreboard, choose **Settings → Set up scoreboard Wi-Fi**. Use the unique code supplied with the board, join the temporary network through Android settings, and enter home Wi-Fi details in Matrix Remote. Then rejoin home Wi-Fi and tap **Find scoreboard**. If local name resolution fails, enter the scoreboard IP. See [firmware setup](../firmware/MatrixLive/README.md).

After editing settings, use **Send to scoreboard**. **Connect / read scoreboard** loads the saved settings from the board. Refresh updates scores while leaving drafts intact.

In **Appearance → Score Celebrations**, open **Choose animations** to check individual effects or select or clear all. **Play test on scoreboard** advances through checked effects after each accepted request and needs a paired, powered display. Use **Send to scoreboard** to save the selections for live scoring in Dynamic Mode. The test works without a live game.

## Build and verification

Open this folder in Android Studio with API 35 and JDK 17, then run `gradlew.bat assembleDebug`. The wrapper pins Gradle 8.11.1 and uses Android Gradle Plugin 8.9.2. The APK is built at `app/build/outputs/apk/debug/app-debug.apk`.

Version 0.5 built and opened its Wi-Fi setup wizard on a Pixel 9 Pro. The existing board's saved network was preserved during this check. Test fresh provisioning, wrong-password recovery, and local-name discovery before handing a unit to someone else.
