# harbour-zappy — plan

Zappy is a native Sailfish OS app for German public television: live streams of 30
public broadcasters (ARD, ZDF, arte, 3sat, the regional ARD channels, …), the shared Mediathek
of the public broadcasters (search, stream, download) and personal lists (bookmarks, continue
watching, downloads). It follows the feature set of the Android app
[Zapp](https://github.com/mediathekview/zapp) (MIT, part of MediathekView), rebuilt from scratch
for Sailfish with Silica. It is not affiliated with Zapp, MediathekView or any broadcaster.

Target: Sailfish OS 5.1+ (Qt 5.6.3), Xperia 10 III (aarch64) as the test phone; packages for
aarch64, armv7hl and i486. Distribution: Jolla Store (Harbour) **and** SailfishOS:Chum, from one
spec, without a Store and a Chum flavour.

References: `harbor-spotime` and `harbour-threesea` (the maintainer's other Sailfish apps) for
build, Docker, CI, release, Chum and Silica conventions. Patterns only, no code copied.

## 1. What Zapp does → what Zappy does

Feature inventory from Zapp's source (`mediathekview/zapp`, Nov 2026).

| Zapp (Android) | Source of data | Zappy (Sailfish) | Stage |
|---|---|---|---|
| Live tab: grid of ~30 channels with logo, current show, progress | bundled `channels.json`; `api.zapp.mediathekview.de/v1/shows/{id}` | Channel grid (portrait 2 columns, landscape 4), channel colour tile with name, current show and progress bar | 1 |
| Fresh stream URLs from the backend | `…/v1/channelInfoList` | Same, cached on disk, bundled list as fallback | 1 |
| Live player: fullscreen, controls, program info sheet | HLS master playlists | Player page (landscape by default), tap shows controls, pull-down menu, program info | 1 |
| Quick channel switching | — | Previous/next channel buttons in the player, next channel from the cover and the lock screen | 1 |
| Adaptive streaming, quality per network (Wi-Fi / mobile, "disabled on mobile") | HLS variants | Own HLS master filter: a quality cap per network (best, 720p, 540p, 360p; mobile: also "ask first"), one variant (ADR 0002) | 1, 5 |
| Background playback + media notification | ExoPlayer service | Sailfish keeps running apps alive: audio continues when minimised; cover with actions; MPRIS for lock screen and headset | 1 |
| Keep screen on while playing | — | `Nemo.KeepAlive` DisplayBlanking | 1 |
| Share stream / show | Android intent | `Sailfish.Share` (link), copy link, open in browser | 1, 2 |
| Mediathek tab: newest shows, paged, date separators | `mediathekviewweb.de/api/query` | Paged list (30 per page), section by day, pull to refresh | 2 |
| Search (title/topic), channel and duration filter chips, search history | same API | Search page with filters (channels, min/max duration), history stored locally, deletable | 2, 3 |
| Show detail: topic, title, channel, date, duration, description, play, quality, subtitles, website | API fields `url_video(_low/_hd)`, `url_subtitle`, `url_website` | Detail page with the same, quality selector, subtitle switch | 2 |
| Subtitles (TTML / WebVTT) | `url_subtitle` | Own TTML/EBU-TT/WebVTT parser, overlay in the player | 2 |
| Bookmarks | Room DB | SQLite (`QtSql`) | 3 |
| Continue watching (resume position, progress in lists, mark as unwatched) | Room DB | SQLite, position saved every few seconds and on exit | 3 |
| Downloads: quality choice, progress, cancel, delete, Wi-Fi only, retry, notifications | WorkManager, MediaStore | In-app download manager (QNetworkAccessManager, HTTP range resume) into `~/Videos/Zappy`, progress in the list, notifications via `Nemo.Notifications`, Wi-Fi-only setting | 4 |
| Play downloaded show offline | — | Player uses the local file when downloaded | 4 |
| Sleep timer | — | Player menu: 15/30/45/60/90 min, "almost over" notice, extend | 5 |
| Settings: start tab, stream quality (Wi-Fi / mobile), downloads on Wi-Fi only, search history on/off, landscape lock, channel selection and order | SharedPreferences | Settings page (QSettings in the app's config dir), channel selection page (show/hide, move) | 5 |
| About, FAQ, changelog | raw markdown | About page with FAQ, licences, credits | 5 |
| Dark/light theme, dynamic colours | Material | Follows the Sailfish ambience (Silica Theme) — nothing to do | — |
| Picture-in-picture | Android | Sailfish has none. Instead: the **cover shows the running live channel/show** and keeps playing; cover actions play/pause and next channel | 1 |
| App shortcuts per channel | Android | Not available on Sailfish (no launcher shortcuts for Harbour apps) | — |
| Chromecast | not in Zapp either | — | — |
| Android TV UI | — | Not applicable | — |
| Voice search | Android | Not applicable | — |

## 2. Architecture (decisions in `docs/decisions/`)

```
QML (Silica pages, cover)                 qml/
   │  context properties / QML types
C++ (Qt 5.6, C++14)                       src/
   ├─ ChannelRepository   channels, stream URLs, program info (Zapp backend)
   ├─ MediathekModel      paged query model (MediathekViewWeb)
   ├─ HlsResolver         master playlist → variant for the quality setting
   ├─ SubtitleModel       TTML / WebVTT → cues
   ├─ Database            SQLite: shows, bookmarks, positions, downloads, search history
   ├─ ShowListModel       bookmarks / continue watching / downloads lists
   ├─ DownloadManager     queue, progress, resume, Wi-Fi only
   └─ Network             online, Wi-Fi or mobile data
QtMultimedia MediaPlayer → GStreamer (hlsdemux2, droid hardware decoding)
```

- ADR 0001: Qt/C++ + QML, no Rust core (unlike spotime/threesea).
- ADR 0002: Playback through QtMultimedia; quality by choosing the HLS variant ourselves.
- ADR 0003: Data sources: Zapp's backend and MediathekViewWeb, same as Zapp; own User-Agent.
- ADR 0004: Channel tiles in channel colour with the name, no broadcaster logos.
- ADR 0005: Downloads in-app, only while the app runs, into `~/Videos/Zappy`.
- ADR 0006: One package for Harbour and Chum.
- ADR 0007: 30 s buffer via a GObject hook, live relay ~30 s behind the edge, HTTP/1.1, picture width.

## 3. Repository layout

```
harbour-zappy.pro  harbour-zappy.desktop  LICENSE  README.md  CHANGELOG via spec %changelog
src/            C++ sources
qml/            harbour-zappy.qml, pages/, components/, cover/
data/           channels.json (from Zapp, MIT, see THIRD-PARTY-NOTICES)
translations/   harbour-zappy.ts (English source via //%), harbour-zappy-de.ts
icons/          86/108/128/172 px (scripts/make-icons.py)
rpm/            harbour-zappy.spec
scripts/        sdk-build.sh, deploy.sh, validate-rpm.sh, check-package.sh, release-version.sh
docs/           PLAN.md, decisions/, build.md, release.md, chum.md, harbour.md
.github/        CI (3 architectures + rpmvalidation), release workflow
```

## 4. Stages

Each stage ends with an aarch64 RPM installed on the Xperia 10 III, checked there (logs over
SSH), committed and pushed.

| Stage | Content | Done when | Status (2026-12-23) |
|---|---|---|---|
| 0 | Skeleton: .pro, spec, desktop (Sailjail), icons, Docker build for 3 arches, deploy script, `rpmvalidation` passes | App starts on the phone, validator passes | done |
| 1 | Live TV: channel repository + backend refresh, program info, channel grid, player (HLS, variant choice, controls, prev/next channel, landscape, keep screen on), cover with actions, MPRIS | Das Erste, ZDF, arte play on the phone; lock screen controls work | done; zap crash fixed (ADR 0002) |
| 2 | Mediathek: list, paging, sections, search with filters, detail page, quality choice, play VOD with seek, subtitles, share/website | Search "tatort", play in HD with subtitles | done |
| 3 | Personal: SQLite, bookmarks, continue watching with resume, search history | Resume after app restart | done |
| 4 | Downloads: manager, quality choice, progress, cancel/delete, Wi-Fi only, notifications, offline play | Download a show, play it in flight mode | done (tested on Wi-Fi) |
| 5 | Settings (start page, qualities, Wi-Fi only, history, landscape, channel selection/order), sleep timer, About/FAQ | All settings take effect | done (not every setting checked on the phone) |
| 6 | Release: German + English, README, CI, release workflow, Chum metadata, Harbour checklist, first version | Tag, RPMs on GitHub | ready: everything but the tag (docs/release.md) |

## 5. Rules (Store and Chum)

- Package name `harbour-zappy`; binary, desktop file, icons and `/usr/share/harbour-zappy` use it.
- Only libraries and QML imports in Jolla's allowed lists (checked with `rpmvalidation`, which is
  in the SDK image): Qt5Core/Gui/Qml/Quick/Network/Sql/Multimedia, Sailfish.Silica,
  Sailfish.Share, QtMultimedia 5.6, Nemo.KeepAlive, Nemo.Notifications, Nemo.Configuration,
  Amber.Mpris.
- Sailjail: `Permissions=Internet;Audio;Videos`, `OrganizationName=org.zappy`,
  `ApplicationName=harbour-zappy`.
- No background service, no daemon; work only while the app runs.
- Icons 86, 108, 128, 172 px.
- **Languages: German and English** (maintainer's request, 2026-12-23). `qsTrId` IDs with the
  English text as `//%` source, a complete German catalogue; the app follows the phone's
  language, and Settings → Language can force Deutsch or English (applies after restart).
- Chum: builds from source on OBS (plain qmake, no network needed at build time), metadata in
  the spec's `%description` under `%if 0%{?_chum}`.
- Disclosure: unofficial, not affiliated; written with AI assistance (Chum `AIRating`).
