# Jolla Store listing

Texts and files for the submission at <https://harbour.jolla.com> (sign in with the Jolla
account → upload the RPMs → fill in the listing). Steps and the checklist: docs/release.md.

## Files

From the GitHub release `v<version>` (built and validated by CI):

- `harbour-zappy-<version>-1.aarch64.rpm`
- `harbour-zappy-<version>-1.armv7hl.rpm`
- `harbour-zappy-<version>-1.i486.rpm` (only if the store asks for the emulator/x86 build)

Icon: `icons/172x172/harbour-zappy.png` (256 px: `icons/256x256/harbour-zappy.png`; 512 and
1024 px: `docs/icon/harbour-zappy-512.png`, `-1024.png`, from `scripts/make-icons.py`).
Screenshots: `docs/screenshots/live.png`, `mediathek.png`, `show.png` (1080 × 2520, Xperia 10 II);
`player.png` (2520 × 1080, landscape: the player with the buffer line).

## Name and category

- Name: **Zappy**
- Category: Multimedia (video / TV)
- Licence: GPL-3.0-only; source: <https://github.com/huggymann/harbour-zappy>
- Support: <https://github.com/huggymann/harbour-zappy/issues>

## Summary

- English: German public TV: live and Mediathek
- Deutsch: Öffentlich-rechtliches Fernsehen: live und Mediathek

## Description (English)

Watch German public television on Sailfish OS.

Live: 30 channels of the public broadcasters (Das Erste, ZDF, arte, 3sat, KiKA, phoenix,
tagesschau24, ZDFneo, ZDFinfo, ONE, ARD-alpha and the regional channels), each
with what's on now and next.

Mediathek: the newest shows, search with filters, subtitles, continue watching where you
stopped, bookmarks.

Downloads: save shows to Videos/Zappy in the quality you choose and watch them without a
connection; Wi-Fi only if you like.

Made for Sailfish: cover with play/pause and next channel, lock screen and headset controls,
sleep timer, separate quality limits for Wi-Fi and mobile data. In German and English.

Zappy is unofficial and not affiliated with Zapp, MediathekView or any broadcaster. Some
channels and shows can only be watched from Germany. Developed with AI assistance (Claude
Code) and tested on an Xperia 10 III.

## Beschreibung (Deutsch)

Öffentlich-rechtliches Fernsehen auf Sailfish OS.

Live: 30 Sender (Das Erste, ZDF, arte, 3sat, KiKA, phoenix, tagesschau24, ZDFneo, ZDFinfo,
ONE, ARD-alpha und die dritten Programme), jeweils mit dem, was gerade und als
Nächstes läuft.

Mediathek: die neuesten Sendungen, Suche mit Filtern, Untertitel, Weiterschauen, wo du
aufgehört hast, Lesezeichen.

Downloads: Sendungen in der gewählten Qualität nach Videos/Zappy speichern und ohne
Verbindung ansehen, auf Wunsch nur im WLAN.

Gemacht für Sailfish: Cover mit Play/Pause und nächstem Sender, Steuerung über Sperrbildschirm
und Headset, Sleep-Timer, eigene Qualitätsgrenzen für WLAN und mobile Daten. Auf Deutsch und
Englisch.

Zappy ist inoffiziell und gehört weder zu Zapp noch zu MediathekView oder einem Sender.
Manche Sender und Sendungen sind nur in Deutschland abrufbar. Mit KI-Unterstützung (Claude
Code) entwickelt und auf einem Xperia 10 III getestet.

## Privacy

Zappy collects no personal data and has no account, analytics or advertising. It connects to
`api.zapp.mediathekview.de` (channel list and programme), `mediathekviewweb.de` (Mediathek
search) and the broadcasters' streaming servers. Bookmarks, playback positions and search
history stay on the phone (`~/.local/share/org.zappy/harbour-zappy`); downloads are saved to
`~/Videos/Zappy`.

## Note for the reviewers

Many German streams are geo-blocked outside Germany. For a test from abroad, these are the
most likely to work (Zappy was only tested from Germany): live **arte**, **tagesschau24**,
**phoenix** and **3sat**; in the Mediathek, search for "tagesschau" and play or download a
short show. Das Erste and ZDF may refuse some
programmes abroad; that is the broadcasters' restriction, not an error in the app.
