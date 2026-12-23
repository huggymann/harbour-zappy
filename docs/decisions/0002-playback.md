# 0002 — Playback: QtMultimedia, own HLS variant choice

Date: 2026-12-23 · Status: accepted

## Context

Live streams are HLS (`master.m3u8` with variants from ~270p to 1080p). Mediathek videos are
progressive MP4 in up to three qualities, some HLS. Zapp uses ExoPlayer with a track selector
that caps the bitrate per network type.

On the phone (SFOS 5.1): qt5-qtmultimedia 5.6 with the gstmediaplayer plugin, GStreamer 1.26
with `hls`/`adaptivedemux2`, `soup`, `droid` (hardware decoders), `ttmlsubs`, and the
`gstvideotexturebackend` for zero-copy video in QML.

## Decision

- `QtMultimedia` `MediaPlayer` + `VideoOutput` in QML (allowed in Harbour, hardware decoding).
- Quality is a **cap** (best / up to 720p / 540p / 360p; on mobile data also "ask first").
  C++ `HlsResolver` downloads the master playlist and writes a filtered copy into the app's
  cache with **exactly one** `#EXT-X-STREAM-INF` variant (the highest resolution within the
  cap, else the smallest) and one audio rendition of that variant's group (the DEFAULT one);
  I-frame and subtitle renditions are dropped, every URI is made absolute. The player gets
  that `file://` playlist. Playing the variant URL directly does not work: ARD and ZDF carry
  the sound in separate audio renditions (checked
  2026-12-23). If the master cannot be fetched or parsed, the original URL plays.
  Mediathek: the cap picks `url_video_hd`, `url_video` or `url_video_low`; the show page also
  lets the user choose.
- Subtitles: our own parser (TTML/EBU-TT-D and WebVTT) into cues; QML shows the cue for the
  player position. QtMultimedia 5.6 has no subtitle API.
- Background: Sailfish keeps a minimised app running; audio continues. MPRIS (`Amber.Mpris`)
  for lock screen/headset; the cover shows the channel/show and has play/pause + next.
- `Nemo.KeepAlive` `DisplayBlanking.preventBlanking` while video plays in the foreground.

- No adaptive bitrate switching. With several variants, hlsdemux switches resolution in the
  first seconds of every channel; `droidvdec` then tears down and rebuilds Android's hardware
  video codec while frames are still held by the video sink, and MediaCodec's `codec_looper`
  thread aborts the app ("kWhatError:STOPPING following kWhatError:STOPPING", SIGABRT, exit
  134; found with gdb on the Xperia 10 III, 2026-12-23; two `droidvdec` instances were alive
  at the time). With one variant, 75 channel switches in a row (2–8 s apart) passed. The cost
  is that the stream won't step down on a weak connection; the user picks a lower cap instead.
- Audio is decoded in software (`avdec_aac` from gstreamer1.0-libav, part of Sailfish's base
  system); `main.cpp` sets `GST_PLUGIN_FEATURE_RANK=droidadec:NONE` when libav is present.
  AAC costs little CPU, and it takes the second hardware codec out of the same teardown
  path. Video stays on the hardware decoder.

## Rejected

- mpv / libVLC: not on the Harbour list, would have to be bundled (size, licences, Chum-only).
- Letting GStreamer adapt always: fine on Wi-Fi, but users on mobile data want a cap (Zapp's
  main network setting).
