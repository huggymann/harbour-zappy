# Testing

## Unit tests

`scripts/test.sh` builds `tests/tst_zappy.cpp` against the sources in `src/` inside the SDK
(i486 target, `QT_QPA_PLATFORM=offscreen`) and runs it. It covers:

- the HLS master filter (ARD and ZDF style playlists, the cap, one variant and one audio
  rendition, absolute URIs),
- subtitle parsing (EBU-TT with its 10-hour tape offset, TTML, WebVTT, time formats) and the
  cue lookup,
- the mapping of Zapp's and MediathekViewWeb's JSON, the MediathekViewWeb query,
- the SQLite database (bookmarks, positions, history, downloads).

CI runs them on every push.

## On a phone

Developer mode with SSH on. Install with `scripts/deploy.sh <phone-ip>` (asks for the
developer-mode password on the phone), or copy the RPM and run
`devel-su pkcon install-local harbour-zappy-….aarch64.rpm`.

Zappy logs through Qt to the journal: `devel-su journalctl -f | grep -i zappy`. GStreamer's
own log: start Zappy from the terminal with `GST_DEBUG=2` (or `droid*:4,*:2` for the hardware
codecs).

Starting it from SSH needs the session's display:

```sh
export XDG_RUNTIME_DIR=/run/user/100000 WAYLAND_DISPLAY=../../display/wayland-0 QT_QPA_PLATFORM=wayland
sailjail -p harbour-zappy.desktop /usr/bin/harbour-zappy
```

### Development hooks

Environment variables that take Zappy straight to a state, for testing and screenshots. They do
nothing unless set.

| Variable | Effect |
|---|---|
| `ZAPPY_AUTOPLAY=<channel id>` | plays that live channel (`das_erste`, `zdf`, `arte`, …, see `data/channels.json`) and opens the player |
| `ZAPPY_PAGE=<Page>.qml` | opens that page from `qml/pages/` |
| `ZAPPY_SEARCH=<text>` | searches the Mediathek for it |
| `ZAPPY_OPEN_FIRST=play\|download\|download-play[-middle]\|show` | with `ZAPPY_SEARCH`: plays the first result, downloads it (low quality), downloads it and plays it from the growing file 8 s later (`-middle`: from halfway, which goes to the network), or opens its page |
| `ZAPPY_ZOOM=1` | the player starts zoomed (picture fills the screen) |
| `ZAPPY_BUFFER_OFF=1` | no 30 s buffer and no live relay: GStreamer's defaults, as in 0.2.0 (ADR 0007) |
| `ZAPPY_RELAY_OFF=1` | 30 s buffer, but no live relay: live starts where hlsdemux starts, no audio delay |
| `ZAPPY_HTTP2=1` | GStreamer may use HTTP/2 (no `SOUP_FORCE_HTTP1`) |
| `ZAPPY_PCR=1` | tsdemux times video from the PCR again, with the measured audio delay (0.3.0) |
| `ZAPPY_VIDEO_DECODER=software\|hardware` | overrides the video decoder setting |
| `ZAPPY_AVDEC_DR=1` | software decoder with direct rendering (more memory per switch) |
| `ZAPPY_KEEP_CONTROLS=1` | the player's controls stay visible (screenshots) |
| `ZAPPY_DL_QUALITY=high\|medium\|low` | quality of the `ZAPPY_OPEN_FIRST` download modes (low) |
| `ZAPPY_FRAME_PROBE=1` | logs every 5 s how long the GUI thread was blocked (stutter) |
| `ZAPPY_DL_SAVE_MS` | how often a download saves its progress (1000) |
| `ZAPPY_VOD_BUFFER_S`, `ZAPPY_VOD_BUFFER_MB` | Mediathek buffer (600 s, 384 MB) |
| `ZAPPY_VOD_RING_MB` | Mediathek ring buffer in the cache (512 MB; 0 = a jump drops the buffer) |
| `ZAPPY_HARD_STOP=1` | a channel switch stops the player at once, without the pause |
| `ZAPPY_BUFFER_S`, `ZAPPY_BUFFER_START_S`, `ZAPPY_BUFFER_MB` | buffer length (30), seconds before playback starts (3), MB per stream (48) |

### Zapping

Switching channels in a row is the test that found the worst bug so far (ADR 0002): with
`ZAPPY_AUTOPLAY` set, send MPRIS `Next` over D-Bus every few seconds and check that the process
is still there:

```sh
N=$(dbus-send --session --dest=org.freedesktop.DBus --print-reply /org/freedesktop/DBus \
    org.freedesktop.DBus.ListNames | grep -o 'org.mpris.MediaPlayer2.harbour-zappy[^"]*')
for i in $(seq 1 30); do
  dbus-send --session --print-reply --dest=$N /org/mpris/MediaPlayer2 org.mpris.MediaPlayer2.Player.Next >/dev/null
  sleep 3
done
```

### Checked by hand (Xperia 10 III, Sailfish OS 5.1, 2026-12-23)

- Live: Das Erste, ZDF, arte, 3sat play; 75 channel switches in a row, 2–8 s apart; memory stays
  around 130–175 MB.
- Lock screen controls and the cover: play/pause, next channel; MPRIS shows channel and show.
- Mediathek: newest shows, search "tatort", show page, play with subtitles, continue watching
  after a restart.
- Download "tagesschau in 100 Sekunden" (low quality) into `~/Videos/Zappy`, play it offline.
- German and English UI.

### Checked by hand (2026-12-24, ADR 0007)

- Hardware decoding: `GST_DEBUG=droidvdec:5` shows `create codec of type video/avc: 1920x1080`,
  output in `DroidMediaQueueBuffer` memory to `droideglsink`.
- Data use: `/proc/net/dev` (`wlan0`) every 2 s while playing. A 5 Mbit/s Mediathek MP4 came in
  at 5 MB/s before `SOUP_FORCE_HTTP1`, at ~0.5 MB/s after (first the 30 s buffer).
- Sound and picture: the first video and audio segment names (they carry their time) in an
  `adaptivedemux:5` log are the same with the relay; without it they were 2 s apart.
  Dropped frames (`basesink:5`, "buffer late, dropping"): only in the first seconds.
- Picture width from a lipstick screenshot (`org.nemomobile.lipstick.saveScreenshot` via
  `devel-su -p`): 1920 px for 1080p, 720p and 360p; zoomed it fills the 2520 px.
- 40 channel switches 3–8 s apart; memory 176 MB afterwards (final build: 174 MB, only the
  current channel's relay files left in the cache).
- Crash rate: 24 starts of Das Erste, each checked after 12 s: 7 crashes with https segments,
  0 over http. Cores: `core_pattern` set to a cache path via `devel-su`, restored afterwards.
- By eye on Das Erste: sound and picture in step (relay measured 2.0 s audio delay), no stutter.
- A reported offset after long runs, checked: 40 switches, then ONE for an hour with
  `GST_DEBUG=basesink:6,audiobasesink:5` written to a fifo (`GST_DEBUG_FILE`) and filtered by
  `grep -E "clock returned|buffer late|resync|discont|align"` (busybox grep, no
  `--line-buffered`). Video jitter stayed at −18 ms, no drops, no audio realignment, while the
  offset came and went: it was in the programme. The journal logs the delay the player has
  ("Audio delay on the player"). The broadcasters' content itself doesn't drift: 10 min of ONE
  audio (AAC samples vs ID3) and video (PCR vs playlist) matched to the millisecond.

2026-12-25 (Xperia 10 III, over Wi-Fi SSH; tests started with `nohup` on the phone so they
survive a dropped connection):

- A/V with `ignore-pcr`: capture of the sink monitor and six screenshots, matched against the
  broadcaster's segments: −0.04 … +0.39 s (screenshot duration limits the precision).
- 40 channel switches: `ignore-pcr` and immediate stop 4 crashes in 6 runs, PCR timing 1 in
  3, `ignore-pcr` with the gentle stop 1 in 5; software decoder 0 in 4.
- Software decoder: 3001 frames in 60 s at 1080p50, none late; ~170 % CPU (of 800 %); memory
  after each of 12 switches 165 → 364 MB (direct rendering: 210 → 615 MB, hardware: 133 → 144
  MB). `MALLOC_ARENA_MAX=2` changed nothing: a leak, not fragmentation.

2026-12-26, play while downloading (second Xperia 10 III): "Tatort" (low, 482 MB) downloading,
played 8 s later from the `.part` (filesrc, no HTTP stream), still playing after the download
finished and the file was renamed; "Polizeiruf 110" played from halfway went to the network
while the download went on. Not driven: the download falling behind during playback (on
Wi-Fi it runs far ahead).

2026-12-26, Mediathek buffer (second Xperia 10 III, `GST_DEBUG=queue2:4`): a 1715 MB HD show
held 78–84 MB in uridecodebin's `queue2` (limit 84 MB = 120 s); the line in the seek bar
stood about 2 min past the handle. Before: 2 MB.

2026-12-27 (first Xperia 10 III, reset; seeks driven over MPRIS with
`dbus-send`, the service is `org.mpris.MediaPlayer2.harbour-zappy.instanceN`):

- Ring buffer: buffer filled, then 6 × +10 s and 3 × −10 s: 0 new requests (`souphttpsrc`
  `do_seek` in `GST_DEBUG=souphttpsrc:5`), without it (`ZAPPY_VOD_RING_MB=0`) 9.
- Seek crashes (hardware decoder): random jumps until it died, 40 per round: 3 s apart 1 crash
  in 114 seeks, 1.2 s apart 1 in 102; paused before each seek 2 in 190. Bursts of 8 × +10 s
  0.3 s apart died in the 3rd to 5th burst, with seeks merged too.
- Stutter while playing a running download (high, ~7 MB/s over Wi-Fi), `ZAPPY_FRAME_PROBE=1`:
  network playback longest GUI gap ≤ 45 ms; from the `.part` gaps of 55–190 ms every few
  seconds; without the global revision per progress step fewer; without progress saves
  (`ZAPPY_DL_SAVE_MS=1000000`) one of 82 ms in 100 s; with WAL and `synchronous = NORMAL`
  ≤ 53 ms. CPU 75 % idle throughout: the GUI thread waited for the flash.
- Das Erste live after the buffer changes: starts, no ring buffer, GUI gaps ≤ 34 ms.

2026-12-27, Sailfish OS 5.2 (Xperia 10 II DualSIM, 5.2.0.22): Qt plays through
playbin3 (`GST_DEBUG=GST_ELEMENT_FACTORY:4`: playbin3, uridecodebin3, urisourcebin, parsebin,
decodebin3), 0.3.1 set no Mediathek buffer there (no queue2 at all). With the playbin3 path,
120 s: queue2 filled to its 49 MB limit; with 600 s / 512 MB ring: "buffer 600 s = 249 MB",
the cache file 365 MB after 3 min, 3 × +10 s and 5 × −10 s: one `do_seek` (before: one per
jump), no crash; the line in the seek bar ~10 min past the handle.

Not checked yet: armv7hl and i486 packages on a device or the emulator (they build and pass
the validator), downloads over mobile data, very long downloads with resume.
