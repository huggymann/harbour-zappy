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
- Playing a show whose download is running (since 0.3.1) plays the growing `.part` file when
  its `moov` box sits complete at the start (`DownloadManager::partialFile`; ARD, tagesschau,
  ZDF and arte files checked, some BR files put `moov` at the end and stream as before).
  Playback keeps 20 s behind what is on disk (estimated from the share downloaded and the
  length); closer, on a seek or resume past it, when the download stops, or at a false end of
  file, it goes on from the network at the same position. The rename to `.mp4` at the end
  doesn't disturb it: the player keeps the open file. Saves the second download of the same
  show; Zapp streams in this case.
