# Changelog

All notable changes to Zappy. The format follows [Keep a Changelog](https://keepachangelog.com),
versions follow [Semantic Versioning](https://semver.org).

## [0.3.3] - 2026-12-30

- **Online-first shows** ("vorab"): shows the broadcasters put online before their TV date
  (e.g. ZDF series a week ahead) were missing. The search now always finds them; the newest
  list shows them if its filter says so (off by default: there are hundreds, weeks ahead).
  They say "Online first · on TV <date>" instead of the date.

## [0.3.2] - 2026-12-27

- **Mediathek buffer on Sailfish OS 5.2**: from 5.2 the system's Qt plays through GStreamer's
  playbin3, where Zappy's buffer settings didn't apply: no buffer, no line in the seek bar,
  and every jump loaded again. Zappy now sets up both pipelines.
- **Mediathek buffer of 10 minutes** (was 2): the line in the seek bar is now easy to see in
  a long film. The loaded part stays in a file of up to 512 MB in the app's cache (not in
  memory), removed when the player closes; jumps within it don't load again. A 1080p show at
  ~8 Mbit/s gets ~6 minutes (at most 384 MB ahead).
- Store screenshots in full resolution (1080 × 2520) and large icons in `docs/`.

## [0.3.1] - 2026-12-27

- **Sound and picture in step, steadily**: the picture is timed from its presentation time
  instead of the encoder clock (PCR), like Zapp's player does. The PCR offset that 0.3.0
  measured once at the start varies by up to 1.4 s from segment to segment, so the sound
  could be off for a whole channel.
- **Video decoder** setting (Settings → Player): hardware (default) or software. Software
  decoding uses more battery and, for now, more memory with every channel switch.
- **Play while downloading**: a show whose download is still running plays from the file
  being downloaded (most ARD, ZDF and arte shows), so it isn't loaded twice; if playback
  catches up or jumps ahead, it goes on from the network.
- **Mediathek buffer of 2 minutes**: shows load up to 120 s ahead (before, despite the
  30 s setting, only 2 MB, a few seconds of HD). The seek bar shows how far it reaches as a
  faint line, like Zapp; for a download it shows how much of the file is there.
- **Jumping in a show keeps what's loaded**: ±10 s and the seek bar jump within the buffer
  without loading again (the loaded part stays in a 256 MB file in the cache, ahead and
  behind). Several quick jumps become one.
- **No stutter while a download runs**: saving the download's progress waited for the flash
  each second and made the picture jerk; the database no longer syncs every write, and the
  lists no longer reload for each progress step.
- **Same menu on all three tabs**: About, Settings and Back to the player everywhere; the
  Mediathek adds Filter and Refresh.
- **Switching channels** pauses briefly before it stops: fewer crashes of the hardware
  decoder (40 switches in a row: 4 runs of 5 without a crash, before 2 of 6).

## [0.3.0] - 2026-12-24

- **30 seconds buffer**: Zappy loads up to 30 s ahead, so short network gaps don't stop the
  picture. Live TV starts about 30 s behind the broadcast for that, and loads over http
  (with https, GStreamer's TLS crashed under the faster start); the Mediathek and downloads
  stay on https.
- **Sound and picture in step** on live channels with separate audio: ARD channels played the
  sound 2 s early (KiKA 1.6 s, ARD alpha 0.9 s), and the two could start a segment apart.
- **Picture width**: 1080p and 360p were shown 0.7 % and 2.2 % too narrow.
- **Less mobile data**: Mediathek videos load at their bitrate instead of the full line speed
  (a 5 Mbit/s show pulled ~5 MB/s over Wi-Fi); live playlists are fetched compressed.

## [0.2.0] - 2026-12-23

- **Download quality** of its own: Settings → Network → Download quality (like playback,
  high, medium, low) presets a new "Download quality" menu on a show's page; the old menu
  there is now "Playback quality". A quality the show lacks falls back to the next lower one.

## [0.1.0] - 2026-12-23

The first version.

- **Live TV**: 30 public channels (ARD, ZDF, arte, 3sat, the regional channels, …) as
  coloured tiles with the current programme and its progress; programme details; reorder and
  hide channels
- **Player**: hardware-decoded HLS, quality cap for Wi-Fi and mobile data (or "ask first"),
  next/previous channel, landscape mode, sleep timer, share, cover with play/pause and next
  channel, lock screen and headset controls (MPRIS), keeps the screen on while playing
- **Mediathek** (MediathekViewWeb): newest shows by day, search with history, filters by
  channel and duration, subtitles, continue watching, bookmarks
- **Downloads**: in-app, resumable, Wi-Fi only if you like, notifications, saved to
  `~/Videos/Zappy` with subtitles, play offline
- **Languages**: German and English
