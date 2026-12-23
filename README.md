<img src="icons/172x172/harbour-zappy.png" width="96" alt="Zappy's icon: a white TV with a play triangle on an orange square">

# Zappy

**German public television on Sailfish OS.** Live channels and the Mediathek of ARD, ZDF, arte,
3sat and the regional broadcasters: native, free, no account.

[![CI](https://github.com/huggymann/harbour-zappy/actions/workflows/ci.yml/badge.svg)](https://github.com/huggymann/harbour-zappy/actions/workflows/ci.yml)
[![Release](https://img.shields.io/github/v/release/huggymann/harbour-zappy?label=release)](https://github.com/huggymann/harbour-zappy/releases/latest)
[![Sailfish OS 5.1+](https://img.shields.io/badge/Sailfish%20OS-5.1%2B-1b9ac2)](#install)
[![License: GPL-3.0](https://img.shields.io/badge/license-GPL--3.0-blue)](LICENSE)

<picture>
  <source media="(prefers-color-scheme: dark)" srcset="docs/assets/ai-generated-white.svg">
  <img alt="AI generated" src="docs/assets/ai-generated-black.svg" height="40">
</picture>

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

## Screenshots

<table>
<tr>
<td><img src="docs/screenshots/live.png" width="220" alt="The live channels as coloured tiles with the current programme"></td>
<td><img src="docs/screenshots/mediathek.png" width="220" alt="The Mediathek: newest shows by day, with a search field"></td>
<td><img src="docs/screenshots/show.png" width="220" alt="A show's page: continue watching, quality, download, description"></td>
</tr>
</table>

## Install

Zappy needs Sailfish OS 5.1 or newer.

- **Jolla Store / SailfishOS:Chum**: coming; Zappy is built to the rules of both.
- **By hand**: download the RPM for your phone from the
  [releases](https://github.com/huggymann/harbour-zappy/releases/latest): `aarch64` for the
  Xperia 10 II and newer, `armv7hl` for older phones. Allow untrusted software (Settings →
  Untrusted software), then open the file from the browser's downloads or the file manager. In
  the terminal: `devel-su pkcon install-local harbour-zappy-<version>-1.aarch64.rpm`.

## Features

**Live**
- Das Erste, ZDF, arte, 3sat, KiKA, phoenix, tagesschau24, ARD-alpha, ZDFinfo, ZDFneo, ONE,
  the regional channels (BR, HR, MDR, NDR, rbb, Radio Bremen, SR, SWR, WDR) and the Bundestag's
  two channels
- What's on now and next, with the programme's description
- Channel order and hidden channels of your own choice

**Player**
- Hardware-decoded video, full screen in landscape (or turning with the phone)
- Previous/next channel; ±10 s and seeking in shows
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
  without a connection

**My shows**: continue watching, bookmarks and downloads in one place.

**Settings**: start page (Live, Mediathek, My shows), qualities, download quality, downloads on
Wi-Fi only, search history, player orientation, playing on in the background, subtitles,
language (system, Deutsch, English).

### Compared with Zapp

What Zapp has and Zappy doesn't, and why: picture-in-picture (Sailfish has none; the cover keeps
playing instead), launcher shortcuts per channel and voice search (not on Sailfish), Android TV.
Live streams play in one fixed quality instead of adapting to the connection: the phone's
hardware decoder crashes the app when the resolution changes mid-stream
([ADR 0002](docs/decisions/0002-playback.md)). Choose a lower quality if a channel stutters.

## FAQ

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

## Disclaimer

- **Made with AI.** Developed with [Claude Code](https://claude.com/claude-code) (Anthropic),
  directed and tested on a phone by a human maintainer.
- **No warranty.** You use Zappy at your own risk (sections 15 and 16 of the [license](LICENSE)).
- **Unofficial.** Not affiliated with, endorsed or supported by Zapp, MediathekView or any
  broadcaster. All programmes, names and streams belong to their broadcasters; Zappy only plays
  what they publish for free. Please report problems [here](https://github.com/huggymann/harbour-zappy/issues),
  not to them.

## Contributing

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

## Credits

- **[Zapp](https://github.com/mediathekview/zapp)** by [cemrich](https://github.com/cemrich) and
  contributors (MIT): the idea and the feature set, the channel list (`data/channels.json`) and
  the programme service
- **[MediathekView](https://mediathekview.de)** and
  **[MediathekViewWeb](https://mediathekviewweb.de)**: the Mediathek's index and its search
- **[Jolla](https://jolla.com) and Sailfish OS**: Silica, the theme icons, and Jolla's apps as the
  model for the UI
- **[Qt](https://www.qt.io/)** and **[GStreamer](https://gstreamer.freedesktop.org/)**
- The **"AI generated" label** is the European Commission's icon for AI-generated content

## License

[GPL-3.0-only](LICENSE). Zapp's licence for the channel list is in
[THIRD-PARTY-NOTICES.txt](THIRD-PARTY-NOTICES.txt); the package installs both in
`/usr/share/harbour-zappy/licenses`.
