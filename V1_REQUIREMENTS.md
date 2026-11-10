# Agreed V1 scope

- Wi-Fi phone-friendly browser UI, with controls/API reusable by a future published mobile app.
- Select favorite NFL teams and specific games; rotate selected live games.
- Assign personalized chibi/anime pixel characters by person/team.
- Choose idle, celebration and transition animations; include preview/test controls.
- Initially create character animation packs on a computer and upload through phone UI. Automated in-app photo-to-character generation is a later server feature.
- Two characters beside a scoreboard; countdown to next selected game with idle animations between games.
- Separate sports-data provider integration to allow a future user-hosted server. Provider selection, licensing and rate limits remain unresolved.
- Independent animation/network timing; offline/stale states, timezone, multiple games, score corrections and duplicate-celebration prevention.
- Proposed starting avatar size 16x24; final layout needs preview.

## Build order
1. Display test: first boot achieved, movement-sensitive flicker unresolved.
2. Phone UI prototype with sample games and character/animation selection.
3. Simulated scoreboard and placeholder chibi animations.
4. ESP32 API, saved settings and character uploads.
5. Live NFL schedules and scores.
6. Personalized art and animation polish.
7. Mobile app packaging/publication.

Immediate user-selected priority: KiCad PCB before further UI work.
