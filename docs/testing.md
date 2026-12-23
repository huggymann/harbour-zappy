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
| `ZAPPY_OPEN_FIRST=play\|download\|show` | with `ZAPPY_SEARCH`: plays the first result, downloads it (low quality) or opens its page |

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

Not checked yet: armv7hl and i486 packages on a device or the emulator (they build and pass
the validator), downloads over mobile data, very long downloads with resume.
