# Zappy (harbour-zappy) — standing brief

Native Sailfish OS app for German public television: live streams of the public broadcasters,
the Mediathek (MediathekViewWeb), downloads, bookmarks and continue watching. Follows the
feature set of the Android app [Zapp](https://github.com/mediathekview/zapp) (MIT), rebuilt
from scratch with Silica. Not affiliated with Zapp, MediathekView or any broadcaster.
Plan, stages and the feature map: `docs/PLAN.md`; decisions: `docs/decisions/`.

## Working rules

- Builds and tests only through Docker: `scripts/sdk-build.sh`, `scripts/test.sh`,
  `scripts/validate-rpm.sh`, `scripts/check-package.sh` (docs/build.md).
- Test phone: Xperia 10 III (aarch64), Sailfish OS 5.1. A change to playback is tested there,
  including switching channels many times in a row (docs/testing.md).
- One package for the Jolla Store and Chum (ADR 0006): only Harbour-allowed libraries and QML
  imports; `rpmvalidation` must pass. No background service.
- No phone IP, password or token in the repository, in git config or in a package
  (`check-package.sh` looks).
- Every user-visible text: `qsTrId("zappy-…")` with `//%` English, then
  `scripts/update-translations.sh` and the German in `translations/harbour-zappy-de.ts`.
  Every new QML component goes into `qml/components/qmldir`.
- Channel tiles are colour and name only; no broadcaster logos (ADR 0004).

## Stack

| Layer | Where |
|---|---|
| Qt 5.6 / C++14: HTTP, network state, settings, channel and Mediathek models, SQLite, HLS resolver, subtitles, downloads | `src/` |
| QML + Silica; the player and its logic live in `qml/harbour-zappy.qml` | `qml/` |
| RPM via `mb2` in the coderus SDK image, pinned by digest | `rpm/`, `harbour-zappy.pro`, `scripts/` |

## Facts that cost time to find

- Playback: QtMultimedia → GStreamer playbin (SFOS 5.1) or **playbin3** (SFOS 5.2: Jolla's
  qtmultimedia 9d789544; uridecodebin3 → urisourcebin → decodebin3) with Android's
  hardware decoders (`droidvdec`). Zappy writes a filtered master playlist to the cache: one
  variant, one audio rendition, absolute URIs (ADR 0002). Several variants → adaptive switching
  → `droidvdec` rebuilds the codec → MediaCodec aborts the app (SIGABRT, exit 134). Audio goes
  through `avdec_aac` (`GST_PLUGIN_FEATURE_RANK=droidadec:NONE`, set in `main.cpp`).
- APIs (ADR 0003): `https://api.zapp.mediathekview.de/v1/channelInfoList` and
  `/v1/shows/{id}` for the programme; MediathekViewWeb `POST https://mediathekviewweb.de/api/query`
  with `Content-Type: text/plain`, `future: false`. Timestamps are UTC seconds.
- Buffer and live start (ADR 0007): GObject hook on `GstBin::element-added` sets decodebin's
  buffer (30 s); `HlsResolver` relays live media playlists so playback starts ~30 s behind the
  edge, video and audio cut at the same `PROGRAM-DATE-TIME`. `SOUP_FORCE_HTTP1=1` (`main.cpp`),
  else libsoup 3 pulls MP4s over HTTP/2 at full line speed. The relay runs live over **http**:
  https segments crashed in GStreamer's TLS (gioopenssl `SSL_read`, ~1 start in 3).
  Mediathek MP4s: playbin overwrites uridecodebin's buffer props, so the hook sets the
  `queue2` inside it directly (600 s, bytes from file size ÷ length: queue2 counts bytes).
  playbin3: urisourcebin only adds a queue2 (before parsebin) with `ring-buffer-max-size` > 0;
  the hook sets that on urisourcebin and the queue2 like uridecodebin's. Test on both versions.
- A/V: tsdemux would stamp video from the PCR (PTS − PCR varies 0.6–2 s per segment on ARD),
  audio comes from its ID3 time. `PlayerTuning` sets `ignore-pcr` on tsdemux (base class
  property, not on tsdemux's doc page): video from its PTS, like ExoPlayer. `ZAPPY_PCR=1` = old
  measured `av-offset`.
- Seeking: droidvdec rebuilds its codec on every seek; ~1 seek in 100 aborts (exit 134), a
  pause first doesn't help. `app.seek`/`app.seekBy` merge seeks within 1 s. Mediathek files
  seek inside queue2's ring buffer (temp file in the cache) without a new request.
- SQLite runs WAL with `synchronous = NORMAL`: a synced commit blocked the GUI thread up to
  ~190 ms and the picture stuttered. Use the probe `ZAPPY_FRAME_PROBE=1` for stutter.
- Channel switch: pause, stop 300 ms later (`gentleStop`); droidvdec still aborts rarely on
  teardown (exit 134). Settings offer the software decoder (`avdec_h264`, leaks ~18 MB/switch).
- Sailfish's video renderer ignores `fillMode`, reports no `sourceRect` and fits the decoder's
  padded height (1080 → 1088): `PlayerPage.qml` sizes and stretches the `VideoOutput` itself.
- Subtitles: EBU-TT files carry a 10-hour tape offset; `Subtitles::parse` removes it.
- Sailjail: `OrganizationName=org.zappy`, `ApplicationName=harbour-zappy` (must match
  `main.cpp`); writable: `~/.config|.cache|.local/share/org.zappy/harbour-zappy`, `~/Videos`.
- Qt's log goes to the journal, not stderr: `devel-su journalctl -f`.
- Theme icons that don't exist on 5.1: `icon-s-play`, `icon-m-30s-forward`.
