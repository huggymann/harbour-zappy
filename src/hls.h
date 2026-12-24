// SPDX-License-Identifier: GPL-3.0-only
// HLS master playlists: read the variants, and write a copy capped at a video height
// (docs/decisions/0002-playback.md).
#ifndef ZAPPY_HLS_H
#define ZAPPY_HLS_H

#include <QByteArray>
#include <QDateTime>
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

// Media playlists (docs/decisions/0007-buffering.md).
bool isLive(const QByteArray &media);       // no #EXT-X-ENDLIST
int targetDuration(const QByteArray &media); // seconds, 0 if missing
// A live media playlist cut to a window: without its newest dropSeconds (so that the player starts
// further behind the live edge), then only the newest keepSeconds of the rest. At least
// minSegments stay (less of the drop then). Media and discontinuity sequence numbers follow the
// cut, the last key and map before the window are carried over, all URIs become absolute.
// Returns an empty array when the playlist has no segments.
// With endBefore valid and the playlist dated (#EXT-X-PROGRAM-DATE-TIME), segments starting at
// or after that time are dropped instead: video and audio playlists then end at the same moment.
QByteArray window(const QByteArray &media, const QUrl &base, double keepSeconds, double dropSeconds,
                  int minSegments = 4, const QDateTime &endBefore = QDateTime());
// When the last segment of a dated playlist ends; invalid if undated.
QDateTime liveEdge(const QByteArray &media);
// The URI of the segment the legacy hlsdemux starts a live playlist at (three from the end).
QString liveStartUri(const QByteArray &media);

// Timestamps (90 kHz) at the start of a segment, -1 if not found. MPEG-TS: the first PCR;
// packed audio (.aac with ID3): the transportStreamTimestamp. GStreamer's legacy hlsdemux
// stamps a TS segment from its PCR and packed audio from its ID3 time, so separate audio
// renditions play ahead of the picture by the difference (ARD: ~2 s). ADR 0007.
qint64 segmentClock(const QByteArray &head);
// How far to delay the audio rendition (ms) for video and audio segment heads of the same
// moment; 0 if unknown or implausible (over 10 s).
int audioDelayMs(const QByteArray &videoHead, const QByteArray &audioHead);

} // namespace Hls

#endif
