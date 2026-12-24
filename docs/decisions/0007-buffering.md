# 0007 — Buffering, live start offset, HTTP/1.1, picture width

Date: 2026-12-24 · Status: accepted

## Context

Checked on the Xperia 10 III (SFOS 5.1, GStreamer 1.26, libsoup 3.6) while looking at
picture quality:

- **Decoding is fine.** `droidvdec` (MediaCodec) decodes H.264 High 1080p50 into
  `DroidMediaQueueBuffer` memory, `droideglsink` shows it without a copy; no late frames in
  40 s of Das Erste 1080p50. On Wi-Fi Zappy plays the best variant; on mobile data the default
  cap is 360p.
- **Almost no buffer.** Qt 5.6 sets only playbin's VIDEO|AUDIO flags, so decodebin's multiqueue
  runs without `use-buffering` and with a few buffers once playing; Qt exposes no buffer
  settings. Live streams can't buffer more than the distance to the live edge anyway, and
  the legacy `hlsdemux` starts three segments before it (6–27 s; ARD: 6 s). It ignores
  `EXT-X-START`, and Qt reports live HLS as not seekable.
- **Mediathek MP4 at full line speed.** libsoup 3 over HTTP/2 keeps receiving while
  `souphttpsrc` doesn't read: a 5 Mbit/s Tatort came in at ~5 MB/s for as long as it played
  (measured on `wlan0`; GStreamer itself read 0.4 MB/s). With libsoup 2.4 or HTTP/1.1, TCP's
  flow control holds it to the bitrate. Live segments are short, so live wasn't affected.
- **Live playlists are big.** ARD's media playlists hold 2 h of 2 s segments (470 KB);
  hlsdemux downloads them uncompressed every target duration. With gzip: 30 KB.
- **Sound ahead of the picture by a segment.** Video and audio renditions are separate
  playlists; hlsdemux starts each three segments before *its* end, and the two can differ by
  one segment depending on when they were fetched (measured: first video segment 08:12:30,
  first audio segment 08:12:32). hlsdemux doesn't line them up; the sink then drops late frames.
- **Picture 0.7–2.2 % too narrow.** The decoders pad heights to a multiple of 16 (1080 → 1088,
  360 → 368) and Sailfish's video renderer (`gstvideotexturebackend`) fits that padded size;
  it reports no `sourceRect` and ignores `fillMode`. Measured: 1906 px instead of 1920 at
  1080p, 1878 at 360p, 1920 at 720p.
- Harbour allows `libglib-2.0` and `libgobject-2.0`, not GStreamer or libsoup.

## Decision

- **30 s buffer** (`src/playertuning.cpp`): a GObject emission hook on `GstBin::element-added`
  sets `use-buffering`, 30 s and 48 MB on uridecodebin/decodebin; playback starts or resumes
  at 3 s (decodebin `high-percent` 10, `low-percent` 1). Only GObject calls, no GStreamer link.
  Installed when the first stream starts (GStreamer's types exist only after QtMultimedia
  created its player).
- **HTTP/1.1** for GStreamer: `SOUP_FORCE_HTTP1=1` in `main.cpp` (read by libsoup 3).
- **Live relay** (`HlsResolver`): for live streams Zappy fetches the chosen variant's media
  playlist and its audio playlist itself (gzip), writes them to the cache and points the master
  there. The first copies end 30 s − 3 target durations before the live edge, both cut at the
  same `EXT-X-PROGRAM-DATE-TIME` (else by duration), so playback starts ~30 s behind live with
  video and audio on the same segment; once data flows (`started()`), every refresh (each target
  duration) writes the current window. The copies keep the newest 15 min, so a pause continues
  where it stopped. Paused: no refresh. Playlists with `#EXT-X-ENDLIST` play as before.
- **Picture size** set in `PlayerPage.qml`: the `VideoOutput` item is sized to 16:9 (fit, or
  fill when zoomed by a double tap) and stretched horizontally by padded ÷ real height; the
  real height comes from the HLS variant or a `WxH` in an MP4's address.

## Consequences

- Live TV runs ~30 s behind the broadcast (Zapp's ExoPlayer: a few seconds).
- Up to ~25 MB more memory while playing; measured 176 MB after 40 channel switches.
- Zapping isn't slower: playback starts at 3 s of buffer, as before at preroll.
- Mobile data: a Mediathek show costs its bitrate, not the line speed; live playlists cost
  30 KB instead of 470 KB per refresh.
- Local downloads and MP4 addresses without a size get no width correction (1080p: 0.7 %).
- Development switches: `ZAPPY_BUFFER_OFF`, `ZAPPY_BUFFER_S`, `ZAPPY_BUFFER_START_S`,
  `ZAPPY_BUFFER_MB` (docs/testing.md).
