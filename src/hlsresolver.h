// SPDX-License-Identifier: GPL-3.0-only
// Turns a stream URL into the URL the player gets: for HLS masters a capped copy in the cache
// (docs/decisions/0002-playback.md), otherwise the URL itself.
#ifndef ZAPPY_HLSRESOLVER_H
#define ZAPPY_HLSRESOLVER_H

#include <QObject>
#include <QPointer>
#include <QUrl>

class QNetworkReply;

class HlsResolver : public QObject
{
    Q_OBJECT
public:
    explicit HlsResolver(QObject *parent = nullptr);

    // Answers with resolved(id, playUrl). maxHeight: 0 = all variants.
    Q_INVOKABLE int resolve(const QString &url, int maxHeight);
    Q_INVOKABLE void cancel();

signals:
    void resolved(int id, const QString &playUrl);

private:
    void finish(QNetworkReply *reply, int id, const QUrl &url, int maxHeight);
    QString cacheFile(int id) const;

    QPointer<QNetworkReply> m_reply;
    int m_next = 0;
};

#endif
