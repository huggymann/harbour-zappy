<img src="icons/172x172/harbour-zappy.png" width="96" alt="Zappys Icon: ein weißer Fernseher mit Play-Dreieck auf orangem Quadrat">

# Zappy

**Öffentlich-rechtliches Fernsehen auf Sailfish OS.** Live-Sender und die Mediathek von ARD,
ZDF, arte, 3sat und den dritten Programmen: nativ, kostenlos, ohne Konto.

[![CI](https://github.com/huggymann/harbour-zappy/actions/workflows/ci.yml/badge.svg)](https://github.com/huggymann/harbour-zappy/actions/workflows/ci.yml)
[![Release](https://img.shields.io/github/v/release/huggymann/harbour-zappy?label=release)](https://github.com/huggymann/harbour-zappy/releases/latest)
[![Sailfish OS 5.1+](https://img.shields.io/badge/Sailfish%20OS-5.1%2B-1b9ac2)](#installation)
[![License: GPL-3.0](https://img.shields.io/badge/license-GPL--3.0-blue)](LICENSE)

<picture>
  <source media="(prefers-color-scheme: dark)" srcset="docs/assets/ai-generated-white.svg">
  <img alt="AI generated" src="docs/assets/ai-generated-black.svg" height="40">
</picture>

🇬🇧 **[English version below](#english)**

- 📺 **30 Live-Sender**, jeder als Kachel mit der laufenden Sendung und wie weit sie ist
- 🔎 **Die ganze Mediathek**: neueste Sendungen, Suche, Filter, Untertitel, Weiterschauen
- ⬇️ **Downloads** zum Offline-Schauen, auf Wunsch nur im WLAN
- 🐟 **Gemacht für Sailfish**: Silica-Oberfläche, Cover-Steuerung, Sperrbildschirm und Headset
- 🇩🇪🇬🇧 **Deutsch und Englisch**

Zappy orientiert sich an der Android-App [Zapp](https://github.com/mediathekview/zapp) und nutzt
dieselben offenen Dienste, für Sailfish OS von Grund auf neu gebaut.

> [!IMPORTANT]
> Zappy ist **mit KI entwickelt**, kommt **ohne Gewährleistung** und gehört **weder zu Zapp noch
> zu MediathekView oder einem Sender**. Siehe [Haftungsausschluss](#haftungsausschluss).

## Bildschirmfotos

<table>
<tr>
<td><img src="docs/screenshots/live.png" width="220" alt="Die Live-Sender als farbige Kacheln mit der laufenden Sendung"></td>
<td><img src="docs/screenshots/mediathek.png" width="220" alt="Die Mediathek: neueste Sendungen nach Tag, mit Suchfeld"></td>
<td><img src="docs/screenshots/show.png" width="220" alt="Seite einer Sendung: Weiterschauen, Qualität, Download, Beschreibung"></td>
</tr>
</table>

## Installation

Zappy braucht Sailfish OS 5.1 oder neuer.

- **Jolla Store / SailfishOS:Chum**: kommt; Zappy hält die Regeln von beiden ein.
- **Von Hand**: die RPM für dein Telefon von den
  [Releases](https://github.com/huggymann/harbour-zappy/releases/latest) laden: `aarch64` für
  das Xperia 10 II und neuer, `armv7hl` für ältere Telefone. Nicht vertrauenswürdige Software
  erlauben (Einstellungen → Nicht vertrauenswürdige Software), dann die Datei aus den Downloads
  des Browsers oder im Dateimanager öffnen. Im Terminal:
  `devel-su pkcon install-local harbour-zappy-<version>-1.aarch64.rpm`.

## Funktionen

**Live**
- Das Erste, ZDF, arte, 3sat, KiKA, phoenix, tagesschau24, ARD-alpha, ZDFinfo, ZDFneo, ONE,
  die dritten Programme (BR, HR, MDR, NDR, rbb, Radio Bremen, SR, SWR, WDR) und die beiden
  Kanäle des Bundestags
- Was jetzt und als Nächstes läuft, mit der Beschreibung der Sendung
- Eigene Reihenfolge der Sender, Sender ausblenden

**Player**
- Video über den Hardware-Decoder, Vollbild im Querformat (oder mit dem Telefon drehend)
- Vorheriger/nächster Sender; ±10 s und Spulen in Sendungen
- Mediathek: 10 Minuten Puffer, als dezente Linie in der Zeitleiste
- Qualität: eine Grenze für WLAN und eine für mobile Daten, oder „vorher fragen“ bei mobilen Daten
- Untertitel in Mediathek-Sendungen
- Sleep-Timer, Teilen, Sendungsinfo
- Spielt minimiert weiter; das Cover zeigt den Sender und hat Play/Pause und nächsten Sender;
  Sperrbildschirm- und Kopfhörertasten funktionieren (MPRIS)
- Der Bildschirm bleibt an, solange ein Video läuft

**Mediathek** (von [MediathekViewWeb](https://mediathekviewweb.de))
- Neueste Sendungen nach Tag, lädt beim Scrollen nach
- Suche mit Verlauf; Filter nach Sender und Länge
- Eine Seite pro Sendung: Beschreibung, Qualität, Website, Teilen, Lesezeichen
- Weiterschauen: Zappy merkt sich, wo du aufgehört hast, auch nach einem Neustart

**Downloads**
- Eigene Qualität (Standard in den Einstellungen, pro Sendung änderbar); Fortschritt,
  Abbrechen, Wiederholen, Fortsetzen nach einer Unterbrechung
- Auf Wunsch nur im WLAN; eine Benachrichtigung, wenn fertig
- Gespeichert in `Videos/Zappy` mit den Untertiteln, die Galerie findet sie also auch; von dort
  ohne Verbindung abspielbar, schon während der Download läuft

**Meine Sendungen**: Weiterschauen, Lesezeichen und Downloads an einem Ort.

**Einstellungen**: Startseite (Live, Mediathek, Meine Sendungen), Qualitäten, Download-Qualität,
Downloads nur im WLAN, Suchverlauf, Ausrichtung des Players, Weiterspielen im Hintergrund,
Untertitel, Video-Decoder, Sprache (System, Deutsch, English).

### Im Vergleich mit Zapp

Was Zapp hat und Zappy nicht, und warum: Bild-in-Bild (gibt es auf Sailfish nicht; stattdessen
spielt das Cover weiter), Starter-Verknüpfungen pro Sender und Sprachsuche (nicht auf
Sailfish), Android TV. Live-Streams laufen in einer festen Qualität statt sich der Verbindung
anzupassen: der Hardware-Decoder des Telefons bringt die App zum Absturz, wenn sich die
Auflösung mitten im Stream ändert ([ADR 0002](docs/decisions/0002-playback.md)). Wenn ein Sender
ruckelt, wähle eine niedrigere Qualität.

## Häufige Fragen

<details>
<summary><b>Ein Sender spielt nicht.</b></summary>

Manche Sender und viele Sendungen sind nur in Deutschland abrufbar (Geoblocking). Vielleicht
ist auch die Verbindung zu langsam: im Player nach unten ziehen → Qualität, und eine niedrigere
wählen. Bei mobilen Daten fragt Zappy je nach Einstellung vorher.

</details>

<details>
<summary><b>Warum fehlt bei manchen Sendern das Programm?</b></summary>

Die meisten Sender haben keine öffentliche Programmschnittstelle. Zappy nutzt denselben Dienst
wie Zapp, der die Websites der Sender ausliest; das bricht ab und zu.

</details>

<details>
<summary><b>Warum fehlen RTL, ProSieben und andere?</b></summary>

Zappy zeigt nur die öffentlich-rechtlichen Sender. Private Sender lassen sich nicht kostenlos
streamen.

</details>

<details>
<summary><b>Warum fehlen Sendungen in der Mediathek oder stehen doppelt drin?</b></summary>

Die Mediathek kommt von MediathekViewWeb, das die Mediatheken der Sender sammelt. Eine Sendung,
die mehrere Sender veröffentlichen, erscheint einmal pro Sender; was der Sammler nicht findet,
fehlt auch hier.

</details>

<details>
<summary><b>Wo sind meine Downloads, und wie lange bleiben sie?</b></summary>

In `Videos/Zappy`. Downloads laufen, solange Zappy offen ist (auch minimiert). Die Sender nehmen
Sendungen nach einer Weile offline; heruntergeladene Dateien bleiben. Downloads sind für den
privaten Gebrauch.

</details>

<details>
<summary><b>Womit verbindet sich Zappy?</b></summary>

`api.zapp.mediathekview.de` (Senderliste und Programm, der Dienst von Zapp),
`mediathekviewweb.de` (Mediathek-Suche) und die Streaming-Server der Sender. Sonst nichts: kein
Konto, keine Statistik, keine Werbung. Lesezeichen, Positionen und Suchverlauf bleiben auf dem
Telefon.

</details>

## Haftungsausschluss

- **Mit KI entwickelt.** Entwickelt mit [Claude Code](https://claude.com/claude-code) (Anthropic),
  gesteuert und auf dem Telefon getestet von einem Menschen.
- **Keine Gewährleistung.** Die Nutzung erfolgt auf eigene Gefahr (Abschnitte 15 und 16 der
  [Lizenz](LICENSE)).
- **Inoffiziell.** Nicht verbunden mit, unterstützt oder betreut von Zapp, MediathekView oder
  einem Sender. Alle Sendungen, Namen und Streams gehören den Sendern; Zappy spielt nur ab, was
  sie kostenlos veröffentlichen. Probleme bitte [hier](https://github.com/huggymann/harbour-zappy/issues)
  melden, nicht bei ihnen.

## Mitmachen

Fehlermeldungen und Pull Requests sind in den
[Issues](https://github.com/huggymann/harbour-zappy/issues) willkommen. Übersetzungen:
`translations/`, siehe [docs/build.md](docs/build.md#translations).

Alles, was der KI gesagt wurde und was sie herausgefunden hat, steht im Repository (auf
Englisch): [CLAUDE.md](CLAUDE.md) ist das Briefing, [docs/PLAN.md](docs/PLAN.md) der Plan und
die Funktionsübersicht, [docs/decisions/](docs/decisions) die Entscheidungen,
[docs/testing.md](docs/testing.md) wie getestet wurde, [docs/release.md](docs/release.md) wie es
auf GitHub, in den Jolla Store und nach Chum kommt.

Gebaut wird nur mit Docker ([Details](docs/build.md)):

```sh
git clone https://github.com/huggymann/harbour-zappy
cd harbour-zappy
scripts/test.sh                 # Unit-Tests
scripts/sdk-build.sh aarch64    # RPM in RPMS/
scripts/validate-rpm.sh RPMS/harbour-zappy-*.aarch64.rpm
```

## Danksagung

- **[Zapp](https://github.com/mediathekview/zapp)** von [cemrich](https://github.com/cemrich) und
  Mitwirkenden (MIT): die Idee und der Funktionsumfang, die Senderliste (`data/channels.json`)
  und der Programmdienst
- **[MediathekView](https://mediathekview.de)** und
  **[MediathekViewWeb](https://mediathekviewweb.de)**: der Index der Mediathek und seine Suche
- **[Jolla](https://jolla.com) und Sailfish OS**: Silica, die Theme-Icons und Jollas Apps als
  Vorbild für die Oberfläche
- **[Qt](https://www.qt.io/)** und **[GStreamer](https://gstreamer.freedesktop.org/)**
- Das **„AI generated“-Label** ist das Icon der Europäischen Kommission für KI-generierte Inhalte

## Lizenz

[GPL-3.0-only](LICENSE). Die Lizenz von Zapp für die Senderliste steht in
[THIRD-PARTY-NOTICES.txt](THIRD-PARTY-NOTICES.txt); das Paket installiert beide nach
`/usr/share/harbour-zappy/licenses`.

---

## English

**German public television on Sailfish OS.** Live channels and the Mediathek of ARD, ZDF, arte,
3sat and the regional broadcasters: native, free, no account.

- 📺 **30 live channels**, each a tile with what's on now and how far along it is
- 🔎 **The whole Mediathek**: newest shows, search, filters, subtitles, continue watching
- ⬇️ **Downloads** to watch offline, Wi-Fi only if you like
- 🐟 **Made for Sailfish**: Silica UI, cover controls, lock screen and headset controls
- 🇩🇪🇬🇧 **German and English**

Zappy follows the Android app [Zapp](https://github.com/mediathekview/zapp) and uses the same
open services, rebuilt from scratch for Sailfish OS.

> [!IMPORTANT]
> Zappy is **made with AI**, **comes with no warranty**, and is **not affiliated with Zapp,
> MediathekView or any broadcaster**. See the [disclaimer](#disclaimer).

### Screenshots

<table>
<tr>
<td><img src="docs/screenshots/live.png" width="220" alt="The live channels as coloured tiles with the current programme"></td>
<td><img src="docs/screenshots/mediathek.png" width="220" alt="The Mediathek: newest shows by day, with a search field"></td>
<td><img src="docs/screenshots/show.png" width="220" alt="A show's page: continue watching, quality, download, description"></td>
</tr>
</table>

### Install

Zappy needs Sailfish OS 5.1 or newer.

- **Jolla Store / SailfishOS:Chum**: coming; Zappy is built to the rules of both.
- **By hand**: download the RPM for your phone from the
  [releases](https://github.com/huggymann/harbour-zappy/releases/latest): `aarch64` for the
  Xperia 10 II and newer, `armv7hl` for older phones. Allow untrusted software (Settings →
  Untrusted software), then open the file from the browser's downloads or the file manager. In
  the terminal: `devel-su pkcon install-local harbour-zappy-<version>-1.aarch64.rpm`.

### Features

**Live**
- Das Erste, ZDF, arte, 3sat, KiKA, phoenix, tagesschau24, ARD-alpha, ZDFinfo, ZDFneo, ONE,
  the regional channels (BR, HR, MDR, NDR, rbb, Radio Bremen, SR, SWR, WDR) and the Bundestag's
  two channels
- What's on now and next, with the programme's description
- Channel order and hidden channels of your own choice

**Player**
- Hardware-decoded video, full screen in landscape (or turning with the phone)
- Previous/next channel; ±10 s and seeking in shows
- Mediathek: a 10-minute buffer, shown as a subtle line in the seek bar
- Quality: a limit for Wi-Fi and one for mobile data, or "ask first" on mobile data
- Subtitles in Mediathek shows
- Sleep timer, share, programme info
- Keeps playing when minimised; the cover shows the channel and has play/pause and next channel;
  lock screen and headphone buttons work (MPRIS)
- The screen stays on while a video plays

**Mediathek** (from [MediathekViewWeb](https://mediathekviewweb.de))
- Newest shows by day, loading more as you scroll
- Search with history; filters by channel and length
- A page per show: description, quality, website, share, bookmark
- Continue watching: Zappy remembers where you stopped, also after a restart

**Downloads**
- Their own quality (a default in Settings, changeable per show); progress, cancel, retry,
  resume after an interruption
- Wi-Fi only if you like; a notification when done
- Saved to `Videos/Zappy` with the subtitles, so the Gallery finds them too; played from there
  without a connection, even while the download is still running

**My shows**: continue watching, bookmarks and downloads in one place.

**Settings**: start page (Live, Mediathek, My shows), qualities, download quality, downloads on
Wi-Fi only, search history, player orientation, playing on in the background, subtitles,
video decoder, language (system, Deutsch, English).

#### Compared with Zapp

What Zapp has and Zappy doesn't, and why: picture-in-picture (Sailfish has none; the cover keeps
playing instead), launcher shortcuts per channel and voice search (not on Sailfish), Android TV.
Live streams play in one fixed quality instead of adapting to the connection: the phone's
hardware decoder crashes the app when the resolution changes mid-stream
([ADR 0002](docs/decisions/0002-playback.md)). Choose a lower quality if a channel stutters.

### FAQ

<details>
<summary><b>A channel doesn't play.</b></summary>

Some channels and many shows can only be watched from Germany (geo-blocking). The connection
may also be too slow: pull down in the player → Quality, and choose a lower one. On mobile data,
Settings may be set to ask first.

</details>

<details>
<summary><b>Why is there no programme information for some channels?</b></summary>

Most channels have no public programme interface. Zappy uses the same service as Zapp, which
reads the channels' websites; that breaks now and then.

</details>

<details>
<summary><b>Why are RTL, ProSieben and others missing?</b></summary>

Zappy shows the public broadcasters only. Private channels can't be streamed for free.

</details>

<details>
<summary><b>Why are shows missing or listed twice in the Mediathek?</b></summary>

The Mediathek comes from MediathekViewWeb, which collects the broadcasters' Mediatheks. A show
that several channels publish appears once per channel; a show the collector misses is missing
here too.

</details>

<details>
<summary><b>Where are my downloads, and how long do they last?</b></summary>

In `Videos/Zappy`. Downloads run while Zappy is open (also minimised). Broadcasters take shows
down after a while; files you downloaded stay. Downloads are for private use.

</details>

<details>
<summary><b>What does Zappy connect to?</b></summary>

`api.zapp.mediathekview.de` (channel list and programme, the service Zapp uses),
`mediathekviewweb.de` (Mediathek search) and the broadcasters' streaming servers. Nothing else:
no account, no analytics, no ads. Bookmarks, positions and search history stay on the phone.

</details>

### Disclaimer

- **Made with AI.** Developed with [Claude Code](https://claude.com/claude-code) (Anthropic),
  directed and tested on a phone by a human maintainer.
- **No warranty.** You use Zappy at your own risk (sections 15 and 16 of the [license](LICENSE)).
- **Unofficial.** Not affiliated with, endorsed or supported by Zapp, MediathekView or any
  broadcaster. All programmes, names and streams belong to their broadcasters; Zappy only plays
  what they publish for free. Please report problems [here](https://github.com/huggymann/harbour-zappy/issues),
  not to them.

### Contributing

Bug reports and pull requests are welcome in the
[issues](https://github.com/huggymann/harbour-zappy/issues). Translations: `translations/`, see
[docs/build.md](docs/build.md#translations).

Everything the AI was told and found out is in the repository: [CLAUDE.md](CLAUDE.md) is the
standing brief, [docs/PLAN.md](docs/PLAN.md) the plan and the feature map,
[docs/decisions/](docs/decisions) the decisions, [docs/testing.md](docs/testing.md) how it was
tested, [docs/release.md](docs/release.md) how it gets to GitHub, the Jolla Store and Chum.

Build with Docker only ([details](docs/build.md)):

```sh
git clone https://github.com/huggymann/harbour-zappy
cd harbour-zappy
scripts/test.sh                 # unit tests
scripts/sdk-build.sh aarch64    # RPM in RPMS/
scripts/validate-rpm.sh RPMS/harbour-zappy-*.aarch64.rpm
```

### Credits

- **[Zapp](https://github.com/mediathekview/zapp)** by [cemrich](https://github.com/cemrich) and
  contributors (MIT): the idea and the feature set, the channel list (`data/channels.json`) and
  the programme service
- **[MediathekView](https://mediathekview.de)** and
  **[MediathekViewWeb](https://mediathekviewweb.de)**: the Mediathek's index and its search
- **[Jolla](https://jolla.com) and Sailfish OS**: Silica, the theme icons, and Jolla's apps as the
  model for the UI
- **[Qt](https://www.qt.io/)** and **[GStreamer](https://gstreamer.freedesktop.org/)**
- The **"AI generated" label** is the European Commission's icon for AI-generated content

### License

[GPL-3.0-only](LICENSE). Zapp's licence for the channel list is in
[THIRD-PARTY-NOTICES.txt](THIRD-PARTY-NOTICES.txt); the package installs both in
`/usr/share/harbour-zappy/licenses`.
