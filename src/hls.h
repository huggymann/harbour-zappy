// SPDX-License-Identifier: GPL-3.0-only
// HLS master playlists: read the variants, and write a copy capped at a video height
// (docs/decisions/0002-playback.md).
#ifndef ZAPPY_HLS_H
#define ZAPPY_HLS_H

#include <QByteArray>
#include <QList>
#include <QUrl>

namespace Hls {

struct Variant {
    QUrl url;
    qint64 bandwidth = 0;
    int width = 0;
    int height = 0;
};

bool isMaster(const QByteArray &playlist);
QList<Variant> variants(const QByteArray &playlist, const QUrl &base);

// The playlist with only the variants up to maxHeight (0 = all), audio renditions kept,
// one audio rendition per group (the default), I-frame and subtitle renditions dropped, all URIs absolute. When no variant is that small,
// the smallest one stays. Returns an empty array when the playlist has no variants.
QByteArray capped(const QByteArray &playlist, const QUrl &base, int maxHeight);

} // namespace Hls

#endif
