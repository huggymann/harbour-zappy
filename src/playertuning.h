// SPDX-License-Identifier: GPL-3.0-only
#pragma once

#include <QObject>
#include <QUrl>

class QNetworkReply;

// Buffering of QtMultimedia's GStreamer pipeline (playbin → uridecodebin → decodebin's multiqueue;
// from Sailfish OS 5.2 playbin3 → uridecodebin3 → urisourcebin → decodebin3).
// Qt 5.6 exposes none of it, and Harbour doesn't allow linking GStreamer, so this hooks GObject's
// "element-added" signal of GstBin and sets the properties on the elements Qt creates.
// docs/decisions/0007-buffering.md
class PlayerTuning : public QObject
{
    Q_OBJECT
    Q_PROPERTY(int bufferSeconds READ bufferSeconds CONSTANT)
public:
    explicit PlayerTuning(QObject *parent = nullptr);

    int bufferSeconds() const;
    // Installs the hook once GStreamer's types exist (after QtMultimedia created its player).
    // Returns whether the hook is active.
    Q_INVOKABLE bool install();
    // Delays the sound by ms against the picture (playbin's av-offset); 0 = none. For live
    // streams with a separate audio rendition (HlsResolver::resolved).
    Q_INVOKABLE void setAudioDelay(int ms);
    // The address about to play. A progressive http(s) file (Mediathek MP4) gets the long
    // buffer (vodSeconds) in uridecodebin's queue2, and its size is fetched (HEAD) for
    // bufferedMs(). Live playlists and local files keep the 30 s setup.
    // lengthMs: the show's length if known (sizes the buffer in bytes, see setMedia()).
    Q_INVOKABLE void setMedia(const QString &url, qint64 lengthMs = 0);
    // How far ahead of the playback position the player holds data, in ms; -1 when unknown
    // (live, local files, size not known yet). From queue2's bytes and the file's mean bitrate.
    Q_INVOKABLE int bufferedMs(qint64 durationMs) const;
    int vodSeconds() const;

private:
    QUrl m_media;
    qint64 m_length = 0;
    qint64 m_size = 0;
    QNetworkReply *m_head = nullptr;
};
