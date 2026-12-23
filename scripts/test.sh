#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-only
# Build and run the C++ unit tests (tests/) in the SDK image, on the i486 target.
set -eu
. "$(dirname "$0")/sdk-image.sh"
ROOT=$(cd "$(dirname "$0")/.." && pwd)
docker run --rm -i -e SFOS="$SFOS" -v "$ROOT:/src:ro" "$IMAGE" sh -euc '
    T=SailfishOS-$SFOS-i486
    n=1
    until sb2 -t $T -m sdk-install -R zypper --non-interactive -q in qt5-qttest-devel >/dev/null; do
        [ $n -lt 4 ] || exit 1; n=$((n + 1)); sleep 10
    done
    B=$HOME/tests && mkdir -p $B && cd $B
    (cd /src && tar cf - src tests) | tar xf -
    cd tests
    sb2 -t $T qmake tests.pro >/dev/null
    sb2 -t $T make -j4 >/dev/null 2>build.log || { cat build.log; exit 1; }
    QT_QPA_PLATFORM=offscreen sb2 -t $T ./tst_zappy'
