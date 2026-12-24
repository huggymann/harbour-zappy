// SPDX-License-Identifier: GPL-3.0-only
// Turns a stream URL into the URL the player gets: for HLS masters a capped copy in the cache
// (docs/decisions/0002-playback.md), otherwise the URL itself. For live streams it also relays
// the media playlists through the cache, so that playback starts further behind the live edge
// and the player can buffer ahead (docs/decisions/0007-buffering.md).
#ifndef ZAPPY_HLSRESOLVER_H
#define ZAPPY_HLSRESOLVER_H

#include <QDateTime>
#include <QList>
#include <QObject>
#include <QPointer>
#include <QTimer>
#include <QUrl>

class QNetworkReply;

class HlsResolver : public QObject
{
    Q_OBJECT
public:
    explicit HlsResolver(QObject *parent = nullptr);

    // Seconds behind the live edge to start live streams at (the player's buffer); 0 = relay off.
    void setLiveDelay(int seconds) { m_liveDelay = seconds; }

    // Answers with resolved(id, playUrl). maxHeight: 0 = all variants.
    Q_INVOKABLE int resolve(const QString &url, int maxHeight);
    Q_INVOKABLE void cancel();
    // The player has read the playlists (data flows): from now on the relay writes the live
    // edge too.
    Q_INVOKABLE void started(int id);
    // Whether the relay keeps the playlists up to date (off while paused).
    Q_INVOKABLE void setActive(bool active);

    // The picture height in a stream's address ("…_1920x1080-50p…"), 0 if none.
    static int heightInUrl(const QString &url);

signals:
    // videoHeight: of the picture as sent, 0 if unknown (docs/decisions/0007-buffering.md: the
    // player needs it to undo the decoders' padding).
    // audioDelayMs: how far to delay the sound to match the picture (Hls::audioDelayMs).
    void resolved(int id, const QString &playUrl, int videoHeight, int audioDelayMs);

private:
    struct Track {
        QUrl remote;   // media playlist
        QString file;  // its copy in the cache
        QPointer<QNetworkReply> reply;
        QByteArray body; // first fetch, until all tracks are there
        QUrl base;
        bool audio = false;
        QString startUri; // where hlsdemux starts in the first window
        QByteArray head;  // its first bytes, for the audio delay
        double drop = 0;  // the first window's cut, kept until the player has read it
    };

    void finish(QNetworkReply *reply, int id, const QUrl &url, int maxHeight);
    void startRelay(int id, QByteArray master);
    void fetch(int id, int track, bool first);
    void tracksDone(int id, bool first);
    bool writeTrack(Track &track, const QByteArray &body, const QUrl &base,
                    const QDateTime &endBefore = QDateTime());
    // Writes the window of a media playlist; returns its target duration, 0 on failure.
    // Runs on a worker thread for refreshes.
    static int writeWindow(const QString &file, const QByteArray &body, const QUrl &base, double drop,
                           const QDateTime &endBefore, QString *startUri = nullptr);
    void measureDelay(int id, const QString &play);
    void finishResolve(int id, const QString &play, int audioDelayMs);
    void stopRelay();
    QString cacheFile(int id, const QString &suffix = QString()) const;
    void removeFiles(int id);

    QPointer<QNetworkReply> m_reply;
    int m_next = 0;
    int m_liveDelay = 0;

    // Relay
    int m_relayId = -1;
    QList<Track> m_tracks;
    QByteArray m_master;
    int m_height = 0;
    int m_pending = 0;
    int m_failed = 0;
    bool m_started = false;
    bool m_active = true;
    QTimer m_refresh;
    QDateTime m_cut;
};

#endif
