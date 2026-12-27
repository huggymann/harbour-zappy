# 0007 — Buffering, live start offset, HTTP/1.1, A/V offset, picture width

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
- **Sound ahead of the picture by up to 2 s, also in 0.2.0.** The legacy hlsdemux/tsdemux
  stamps a video segment from its first PCR, so a frame's time is segment start + (PTS − PCR);
  packed AAC audio is stamped from its ID3 timestamp, which matches the video PTS. The
  encoders put PTS − PCR at 2.0 s (ARD channels), 1.64 s (KiKA), 0.94 s (ARD alpha), 0.11 s
  (ZDF, 3sat, phoenix); arte and SR mux audio into the video and aren't affected.
- **TLS crash under load.** Starting 30 s behind the edge, GStreamer pulls the first segments
  at full speed over https; in about 1 of 3 starts this crashed the app (SIGSEGV in
  glib-networking's `SSL_read` in the libsoup 3 thread of `souphttpsrc`). The same with the
  relay's own requests over http, so it isn't Qt's OpenSSL 1.1 next to OpenSSL 3. Every
  broadcaster's CDN serves the same playlists and segments over http.
- **Picture 0.7–2.2 % too narrow.** The decoders pad heights to a multiple of 16 (1080 → 1088,
  360 → 368) and Sailfish's video renderer (`gstvideotexturebackend`) fits that padded size;
  it reports no `sourceRect` and ignores `fillMode`. Measured: 1906 px instead of 1920 at
  1080p, 1878 at 360p, 1920 at 720p.
- **Mediathek buffer was 2 MB** (found in 0.3.1). playbin sets uridecodebin's
  `buffer-duration` and `buffer-size` itself after adding it, so the `queue2` that uridecodebin
  puts behind `souphttpsrc` for an MP4 ran with its defaults: 2 MB, a few seconds of HD. And
  for a byte stream `queue2` limits by bytes only; with 128 MB and no byte limit from the
  bitrate it held ~200 s.
- **Sailfish OS 5.2 uses playbin3** (found in 0.3.2): Jolla's qtmultimedia switched to it
  (commit 9d789544, for adaptive streams). Its pipeline is playbin3 → uridecodebin3 (created
  with playbin3) → urisourcebin per source → parsebin, decodebin3. playbin3 turns
  `use-buffering` off with Qt's flags, and urisourcebin adds a `queue2` only for a ring
  buffer; the 0.3.1 hook looked for uridecodebin and found nothing, so Mediathek shows had no
  buffer on 5.2.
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
  Refreshes are cut on a worker thread (QtConcurrent; ~30 ms for a 3600-segment playlist on
  the phone made the picture stutter on the GUI thread).
- **Live over http**: the relay fetches its playlists over http and writes segment addresses
  as http. 24 starts: no crash (https: 7 of 24). Mediathek videos and downloads stay https.
- **Picture timed from its PTS** (since 0.3.1, replaces the audio delay): `PlayerTuning` sets
  `ignore-pcr` on every `tsdemux` (a property of its base class `mpegtsbase`, since
  GStreamer 1.18). tsdemux then takes the first PTS as its base, as ExoPlayer does for HLS
  (Zapp), and picture and sound meet as the broadcaster sends them: audio ID3 − video PTS
  was 4–20 ms at every segment start for an hour (Das Erste, ONE), while PTS − PCR moved
  between 0.6 and 2.0 s (Das Erste) and 1.5 and 2.0 s (ONE). The 0.3.0 correction measured
  PTS − PCR once on the start segment and set it as playbin's `av-offset`; it is still
  measured and logged, and `ZAPPY_PCR=1` brings that correction back. Checked at the
  phone's output (screen and sound capture against the broadcast): −0.04 … +0.39 s.
- **Mediathek: 10 min ahead** (120 s in 0.3.1, 600 s since 0.3.2, so the line in the seek bar
  shows in a long film): the hook keeps the `queue2` inside uridecodebin
  and sets its limits directly: `max-size-time` 600 s, `max-size-bytes` = file size × 600 s ÷
  show length (a HEAD request gives the size; 4–384 MB, 384 MB until it's known), playback
  starts at 3 s of it. decodebin's own queues stay at 5 s for files. `bufferedMs()` turns the
  queue's level into time for the faint line in the seek bar; a download shows its share of
  the file. HLS (live, Mediathek playlists) keeps the 30 s.
  The queue runs as a ring buffer in a temp file in the cache (`temp-template`,
  `ring-buffer-max-size` 512 MB, also on playbin and uridecodebin, 0 for live): it keeps the
  ranges it loaded and answers a seek into them itself. Full buffer, 6 × +10 s and 3 × −10 s:
  no new request (without the ring buffer: one per jump). Stale files are removed when the
  first show plays.
  playbin3 (SFOS 5.2): the hook tracks playbin3 through its uridecodebin3, sets
  `ring-buffer-max-size` on each urisourcebin when it is added (uridecodebin3 sets its own
  values before adding it), and sets up urisourcebin's pre-parsebin `queue2` as above, with
  `use-buffering`. Without a ring buffer (`ZAPPY_VOD_RING_MB=0`) urisourcebin buffers in its
  multiqueue behind parsebin (`use-buffering`, 600 s) and the seek bar shows no line. Live
  streams keep playbin3's own setup there (the 30 s decodebin settings don't apply).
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
- Live TV is unencrypted: the network sees the channel (with https it saw the broadcaster's
  host name). Public broadcasts, nothing to log in to.
- Two small range requests more per live start (~70 KB).
- A Mediathek show keeps up to 512 MB in a file in the app's cache while playing (the queue's
  data lives there, not in memory), removed when the player closes; a seek beyond what was
  loaded loads again; one HEAD request more per show. Up to 10 minutes are loaded ahead,
  also over mobile data.
- Development switches: `ZAPPY_BUFFER_OFF`, `ZAPPY_RELAY_OFF`, `ZAPPY_HTTP2`, `ZAPPY_BUFFER_S`,
  `ZAPPY_BUFFER_START_S`, `ZAPPY_BUFFER_MB`, `ZAPPY_VOD_BUFFER_S`, `ZAPPY_VOD_BUFFER_MB`,
  `ZAPPY_VOD_RING_MB`
  (docs/testing.md).
