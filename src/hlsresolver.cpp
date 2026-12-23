// SPDX-License-Identifier: GPL-3.0-only
#include "hlsresolver.h"

#include "hls.h"
#include "http.h"

#include <QDebug>
#include <QDir>
#include <QFile>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QStandardPaths>

HlsResolver::HlsResolver(QObject *parent)
    : QObject(parent)
{
    // Old playlists from earlier runs.
    QDir dir(QStandardPaths::writableLocation(QStandardPaths::CacheLocation));
    for (const QString &f : dir.entryList(QStringList() << QStringLiteral("stream-*.m3u8"), QDir::Files))
        dir.remove(f);
}

QString HlsResolver::cacheFile(int id) const
{
    const QString dir = QStandardPaths::writableLocation(QStandardPaths::CacheLocation);
    QDir().mkpath(dir);
    return QStringLiteral("%1/stream-%2.m3u8").arg(dir).arg(id);
}

int HlsResolver::resolve(const QString &url, int maxHeight)
{
    cancel();
    const int id = ++m_next;
    const QUrl u(url);
    if (u.isLocalFile() || !u.path().endsWith(QLatin1String(".m3u8"))) {
        QMetaObject::invokeMethod(this, "resolved", Qt::QueuedConnection, Q_ARG(int, id), Q_ARG(QString, url));
        return id;
    }
    QNetworkReply *reply = Http::manager()->get(Http::request(u));
    Http::setTimeout(reply, 8000);
    m_reply = reply;
    connect(reply, &QNetworkReply::finished, this, [=]() { finish(reply, id, u, maxHeight); });
    return id;
}

void HlsResolver::cancel()
{
    if (m_reply) {
        QNetworkReply *r = m_reply;
        m_reply = nullptr;
        r->disconnect(this);
        r->abort();
        r->deleteLater();
    }
}

void HlsResolver::finish(QNetworkReply *reply, int id, const QUrl &url, int maxHeight)
{
    reply->deleteLater();
    if (m_reply == reply)
        m_reply = nullptr;
    QString play = url.toString();
    if (reply->error() == QNetworkReply::NoError) {
        // Relative URIs are relative to where the playlist really came from.
        const QUrl base = reply->url().isValid() ? reply->url() : url;
        const QByteArray body = reply->readAll();
        if (Hls::isMaster(body)) {
            const QByteArray out = Hls::capped(body, base, maxHeight);
            QFile f(cacheFile(id));
            if (!out.isEmpty() && f.open(QIODevice::WriteOnly | QIODevice::Truncate) && f.write(out) == out.size()) {
                f.close();
                play = QUrl::fromLocalFile(f.fileName()).toString();
                QFile::remove(cacheFile(id - 1));
            }
        }
    } else {
        qWarning() << "HLS master not loaded, playing the original address:" << reply->errorString();
    }
    emit resolved(id, play);
}
