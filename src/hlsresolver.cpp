// SPDX-License-Identifier: GPL-3.0-only
#include "hlsresolver.h"

#include "hls.h"
#include "http.h"

#include <QDebug>
#include <QDir>
#include <QFile>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QRegularExpression>
#include <QSaveFile>
#include <QStandardPaths>

namespace {
// What the relay keeps of the live window: enough to pause for a while and continue where
// playback was (the broadcasters keep 30 minutes to 3 hours).
const double KeepSeconds = 15 * 60;
} // namespace

HlsResolver::HlsResolver(QObject *parent)
    : QObject(parent)
{
    // Old playlists from earlier runs.
    QDir dir(QStandardPaths::writableLocation(QStandardPaths::CacheLocation));
    for (const QString &f : dir.entryList(QStringList() << QStringLiteral("stream-*.m3u8"), QDir::Files))
        dir.remove(f);
    m_refresh.setSingleShot(true);
    connect(&m_refresh, &QTimer::timeout, this, [this]() {
        if (m_relayId >= 0)
            for (int i = 0; i < m_tracks.size(); ++i)
                fetch(m_relayId, i, false);
    });
}

QString HlsResolver::cacheFile(int id, const QString &suffix) const
{
    const QString dir = QStandardPaths::writableLocation(QStandardPaths::CacheLocation);
    QDir().mkpath(dir);
    return QStringLiteral("%1/stream-%2%3.m3u8").arg(dir).arg(id).arg(suffix);
}

void HlsResolver::removeFiles(int id)
{
    for (const QString &suffix : {QString(), QStringLiteral("-0"), QStringLiteral("-1")})
        QFile::remove(cacheFile(id, suffix));
}

int HlsResolver::resolve(const QString &url, int maxHeight)
{
    cancel();
    const int id = ++m_next;
    const QUrl u(url);
    if (u.isLocalFile() || !u.path().endsWith(QLatin1String(".m3u8"))) {
        QMetaObject::invokeMethod(this, "resolved", Qt::QueuedConnection, Q_ARG(int, id), Q_ARG(QString, url),
                                  Q_ARG(int, heightInUrl(url)));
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
    stopRelay();
}

void HlsResolver::finish(QNetworkReply *reply, int id, const QUrl &url, int maxHeight)
{
    reply->deleteLater();
    if (m_reply == reply)
        m_reply = nullptr;
    if (reply->error() == QNetworkReply::NoError) {
        // Relative URIs are relative to where the playlist really came from.
        const QUrl base = reply->url().isValid() ? reply->url() : url;
        const QByteArray body = reply->readAll();
        if (Hls::isMaster(body)) {
            const QByteArray out = Hls::capped(body, base, maxHeight);
            if (!out.isEmpty()) {
                const QList<Hls::Variant> chosen = Hls::variants(out, base);
                m_height = chosen.isEmpty() ? 0 : chosen.first().height;
                startRelay(id, out);
                return;
            }
        }
    } else {
        qWarning() << "HLS master not loaded, playing the original address:" << reply->errorString();
    }
    emit resolved(id, url.toString(), heightInUrl(url.toString()));
}

int HlsResolver::heightInUrl(const QString &url)
{
    static const QRegularExpression re(QStringLiteral("[^0-9](\\d{3,4})x(\\d{3,4})[^0-9]"));
    const auto m = re.match(url);
    return m.hasMatch() ? m.captured(2).toInt() : 0;
}

void HlsResolver::startRelay(int id, QByteArray master)
{
    m_relayId = id;
    m_master = master;
    m_tracks.clear();
    m_started = false;
    m_active = true;
    // The capped master has one variant and at most one audio rendition, URIs absolute.
    const QStringList lines = QString::fromUtf8(master).split(QLatin1Char('\n'));
    for (int i = 0; i < lines.size(); ++i) {
        const QString &line = lines.at(i);
        QString uri;
        if (line.startsWith(QLatin1String("#EXT-X-MEDIA:"))) {
            const int at = line.indexOf(QLatin1String("URI=\""));
            if (at >= 0)
                uri = line.mid(at + 5, line.indexOf(QLatin1Char('"'), at + 5) - at - 5);
        } else if (!line.isEmpty() && !line.startsWith(QLatin1Char('#'))) {
            uri = line;
        }
        if (!uri.isEmpty() && m_tracks.size() < 2) {
            Track t;
            t.remote = QUrl(uri);
            t.file = cacheFile(id, QStringLiteral("-%1").arg(m_tracks.size()));
            m_tracks.append(t);
        }
    }
    if (m_liveDelay <= 0 || m_tracks.isEmpty()) {
        tracksDone(id, true);
        return;
    }
    m_pending = m_tracks.size();
    m_failed = 0;
    for (int i = 0; i < m_tracks.size(); ++i)
        fetch(id, i, true);
}

void HlsResolver::fetch(int id, int index, bool first)
{
    Track &track = m_tracks[index];
    if (track.reply)
        return;
    if (!first)
        ++m_pending;
    // Qt asks for gzip itself: the broadcasters' playlists shrink from up to 470 KB to 30 KB.
    QNetworkReply *reply = Http::manager()->get(Http::request(track.remote));
    Http::setTimeout(reply, 8000);
    track.reply = reply;
    connect(reply, &QNetworkReply::finished, this, [=]() {
        reply->deleteLater();
        if (id != m_relayId || index >= m_tracks.size())
            return;
        Track &t = m_tracks[index];
        t.reply = nullptr;
        const QUrl base = reply->url().isValid() ? reply->url() : t.remote;
        bool ok = reply->error() == QNetworkReply::NoError;
        if (ok) {
            const QByteArray body = reply->readAll();
            // A playlist with an end (a Mediathek show) is played as it is.
            if (first && !Hls::isLive(body)) {
                ok = false;
            } else if (first) {
                t.body = body;
                t.base = base;
            } else {
                ok = writeTrack(t, body, base);
            }
        }
        if (!ok)
            ++m_failed;
        if (--m_pending == 0)
            tracksDone(id, first);
    });
}

bool HlsResolver::writeTrack(Track &track, const QByteArray &body, const QUrl &base,
                             const QDateTime &endBefore)
{
    const int target = qMax(1, Hls::targetDuration(body));
    // The legacy hlsdemux starts three segments before the end of what it sees.
    const double drop = m_started ? 0 : qMax(0, m_liveDelay - 3 * target);
    const QByteArray out = Hls::window(body, base, KeepSeconds, drop, 4, m_started ? QDateTime() : endBefore);
    if (out.isEmpty())
        return false;
    QSaveFile f(track.file);
    if (!f.open(QIODevice::WriteOnly) || f.write(out) != out.size() || !f.commit())
        return false;
    m_refresh.setInterval(target * 1000);
    return true;
}

void HlsResolver::tracksDone(int id, bool first)
{
    if (!first) {
        if (m_active)
            m_refresh.start();
        return;
    }
    QByteArray master = m_master;
    bool relay = m_liveDelay > 0 && !m_tracks.isEmpty() && m_failed == 0;
    if (relay) {
        // Cut video and audio at the same moment, else hlsdemux starts them seconds apart and
        // sound and picture stay out of step. The moment: the earlier live edge minus the delay.
        QDateTime edge;
        int target = 1;
        for (const Track &t : m_tracks) {
            const QDateTime e = Hls::liveEdge(t.body);
            if (!e.isValid()) {
                edge = QDateTime();
                break;
            }
            if (!edge.isValid() || e < edge)
                edge = e;
            target = qMax(target, Hls::targetDuration(t.body));
        }
        const QDateTime endBefore = edge.isValid()
                ? edge.addSecs(-qMax(0, m_liveDelay - 3 * target)) : QDateTime();
        for (Track &t : m_tracks) {
            relay = relay && writeTrack(t, t.body, t.base, endBefore);
            t.body.clear();
        }
    }
    if (relay) {
        for (const Track &t : m_tracks)
            master.replace(t.remote.toString().toUtf8(), QUrl::fromLocalFile(t.file).toString().toUtf8());
    } else {
        m_relayId = -1;
        m_tracks.clear();
    }
    QFile f(cacheFile(id));
    if (!f.open(QIODevice::WriteOnly | QIODevice::Truncate) || f.write(master) != master.size()) {
        qWarning() << "Cannot write the playlist" << f.fileName();
        stopRelay();
        return;
    }
    f.close();
    QFile::remove(cacheFile(id - 1));
    if (relay && m_active)
        m_refresh.start();
    emit resolved(id, QUrl::fromLocalFile(f.fileName()).toString(), m_height);
}

void HlsResolver::started(int id)
{
    if (id == m_relayId)
        m_started = true;
}

void HlsResolver::setActive(bool active)
{
    if (m_active == active)
        return;
    m_active = active;
    if (m_relayId < 0)
        return;
    if (!active) {
        m_refresh.stop();
    } else {
        for (int i = 0; i < m_tracks.size(); ++i)
            fetch(m_relayId, i, false);
    }
}

void HlsResolver::stopRelay()
{
    m_refresh.stop();
    for (Track &t : m_tracks) {
        if (t.reply) {
            QNetworkReply *r = t.reply;
            t.reply = nullptr;
            r->disconnect(this);
            r->abort();
            r->deleteLater();
        }
    }
    m_tracks.clear();
    if (m_relayId >= 0)
        removeFiles(m_relayId);
    m_relayId = -1;
    m_pending = 0;
}
