#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-only
# Build installable RPMs with Docker only (no Sailfish SDK installer): mb2 in Jolla's platform
# SDK (coderus image, pinned by digest) on a private copy of the tree. RPMs land in ./RPMS.
#
# Usage: scripts/sdk-build.sh [aarch64|armv7hl|i486 ...]   (default: aarch64, the Xperia 10 III)
set -eu
. "$(dirname "$0")/sdk-image.sh"
ROOT=$(cd "$(dirname "$0")/.." && pwd)
ARCHES=${*:-aarch64}
OUT=$ROOT/RPMS

mkdir -p "$OUT"
for ARCH in $ARCHES; do
  # As the SDK user (its sb2 targets belong to it); RPMs come back as a tar on stdout so nothing
  # in the source tree is written with the container's uid.
  docker run --rm -i -e ARCH="$ARCH" -e SFOS="$SFOS" -v "$ROOT:/src:ro" "$IMAGE" sh -euc '
      B=$HOME/build
      mkdir -p $B
      (cd /src && tar cf - --exclude=./RPMS --exclude=./.git --exclude=./tests/build .) | tar xf - -C $B
      cd $B && mb2 -t SailfishOS-$SFOS-$ARCH build </dev/null >&2
      tar cf - -C $B/RPMS .' | tar xf - -C "$OUT"
done
ls -1 "$OUT"/*.rpm
