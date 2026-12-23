# 0005 — Downloads in the app, into ~/Videos/Zappy

Date: 2026-12-23 · Status: accepted

- Harbour allows no background services, so downloads run in the app process while it is open
  (minimised is fine: Sailfish keeps it running). `Nemo.KeepAlive` `KeepAlive.enabled` keeps the
  CPU awake while a download runs.
- Files go to `~/Videos/Zappy/` (Sailjail permission `Videos`), so the Sailfish Gallery/Videos
  app sees them too. Name: `<topic> - <title> (<quality>).mp4`, sanitized.
- Downloads write to `<name>.part` and use HTTP `Range` to resume after a crash, a lost network
  or an app restart; renamed when complete.
- Only progressive files (`.mp4`); HLS-only shows (`.m3u8`) cannot be downloaded (as in Zapp).
- Setting "Downloads only on Wi-Fi" (default on): downloads wait while on mobile data.
- One download at a time, the rest queued (keeps bandwidth for the running one, like Zapp's
  WorkManager queue).
- Notifications (`Nemo.Notifications`) when a download finishes or fails.
