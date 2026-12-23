# Building

Everything is built with Docker in Jolla's Sailfish platform SDK
([coderus/sailfishos-platform-sdk](https://hub.docker.com/r/coderus/sailfishos-platform-sdk),
Sailfish OS 5.1.0.11), so nothing but Docker is needed on the build machine. The image is about
5 GB to download. `scripts/sdk-image.sh` pins it by digest; outside CI an older pull of the same
tag is used if it is there. `SDK_IMAGE=…` overrides the choice, `SFOS_VERSION=…` the target.

| Command | What it does |
|---|---|
| `scripts/sdk-build.sh [aarch64 armv7hl i486]` | Builds the RPMs with `mb2` (default: aarch64) into `RPMS/` |
| `scripts/validate-rpm.sh RPMS/<rpm>…` | Runs `rpmvalidation`, the Jolla Store's own check |
| `scripts/check-package.sh RPMS/<rpm>…` | Looks inside: every file is there, nothing outside the allowed paths, no dev address or token |
| `scripts/test.sh` | Builds and runs the Qt Test suite (`tests/`) on the i486 target |
| `scripts/update-translations.sh` | Refreshes `translations/*.ts` from the sources with `lupdate` |
| `scripts/deploy.sh <phone-ip>` | Copies the newest aarch64 RPM to a phone and installs it |
| `scripts/release-version.sh` | Checks that the spec, the .pro file and CHANGELOG.md agree on the version |
| `python3 scripts/make-icons.py` | Draws the app icon in all sizes |

The build runs on a private copy of the tree inside the container (the source is mounted
read-only), so nothing in the checkout is written by the container's user. One `mb2` build takes
about a minute per architecture after the first one.

`sed: read error on stdin: Is a directory` in the output comes from inside `mb2` and is harmless.

## Layout

```
src/           C++: models, network, database, HLS resolver, subtitles, downloads, main.cpp
qml/           Silica UI: harbour-zappy.qml (window and player logic), pages/, components/, cover/
translations/  harbour-zappy.ts (English, from the //% comments) and harbour-zappy-de.ts
data/          channels.json (the channel list, from Zapp)
icons/         app icons, 86–256 px
rpm/           the spec (also carries Chum's metadata)
tests/         Qt Test suite
scripts/       the commands above
docs/          plan, decisions (ADRs), build, testing, release
```

## Translations

Texts use `qsTrId("zappy-…")` with the English text in a `//%` comment, like Jolla's apps.
After changing a text, run `scripts/update-translations.sh`: new or changed texts come into
`translations/harbour-zappy-de.ts` as unfinished; translate them there (Qt Linguist or by hand).
A German text missing at release time shows in English.
