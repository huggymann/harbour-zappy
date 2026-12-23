#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-only
# Looks inside built RPMs, in the SDK image (rpm2cpio and cpio are there):
# - the files Zappy must ship are there (binary, .desktop, the four icon sizes, QML, both
#   translations, the channel list, the licence texts);
# - nothing is installed outside the paths the Jolla Store allows for harbour-zappy;
# - the .desktop keeps its Sailjail section (OrganizationName must match main.cpp);
# - no development address or token slipped in (the dev phone's IP, a GitHub token).
# Fails, naming the file, on anything wrong.
#
# Usage: scripts/check-package.sh RPMS/harbour-zappy-0.1.0-1.aarch64.rpm ...
set -eu
. "$(dirname "$0")/sdk-image.sh"
[ $# -gt 0 ] || { echo "usage: $0 <rpm>..." >&2; exit 2; }
failed=0
for RPM in "$@"; do
  case "$RPM" in /*) ABS=$RPM ;; *) ABS=$PWD/$RPM ;; esac
  [ -f "$ABS" ] || { echo "no such file: $RPM" >&2; exit 2; }
  echo "== $(basename "$ABS")"
  docker run --rm -i -v "$ABS:/in/package.rpm:ro" "$IMAGE" sh -euc '
    D=$(mktemp -d)
    cd "$D"
    rpm2cpio /in/package.rpm | cpio -idm --quiet
    S=usr/share/harbour-zappy
    bad=0
    for f in usr/bin/harbour-zappy usr/share/applications/harbour-zappy.desktop \
             $S/qml/harbour-zappy.qml $S/qml/cover/CoverPage.qml $S/qml/components/qmldir \
             $S/translations/harbour-zappy.qm $S/translations/harbour-zappy-de.qm \
             $S/data/channels.json $S/licenses/LICENSE $S/licenses/THIRD-PARTY-NOTICES.txt; do
      [ -s "$f" ] || { echo "missing: /$f"; bad=1; }
    done
    for size in 86x86 108x108 128x128 172x172; do
      f=usr/share/icons/hicolor/$size/apps/harbour-zappy.png
      [ -s "$f" ] || { echo "missing: /$f"; bad=1; }
    done
    stray=$(find . -type f | sed "s|^\./||" | grep -v -E "^(usr/bin/harbour-zappy|usr/share/harbour-zappy/.*|usr/share/applications/harbour-zappy\.desktop|usr/share/icons/hicolor/[0-9]+x[0-9]+/apps/harbour-zappy\.png)$" || true)
    [ -z "$stray" ] || { echo "outside the allowed paths: $stray"; bad=1; }
    grep -q "^OrganizationName=org.zappy$" usr/share/applications/harbour-zappy.desktop ||
      { echo "the .desktop lost its Sailjail OrganizationName"; bad=1; }
    found=$(grep -r -l -a -E "192\.168\.[0-9]+\.[0-9]+|ghp_[A-Za-z0-9]{20}" . || true)
    [ -z "$found" ] || { echo "development address or token in: $found"; bad=1; }
    [ "$bad" = 0 ] && echo ok
    exit "$bad"' || failed=1
done
exit $failed
