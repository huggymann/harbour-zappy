// SPDX-License-Identifier: GPL-3.0-only
#include "downloadmanager.h"

#include "database.h"
#include "http.h"
#include "network.h"
#include "settings.h"
#include "showutil.h"

#include <QDebug>
#include <QDir>
#include <QFileInfo>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QStandardPaths>
#include <QStorageInfo>
#include <QTimer>

namespace {
const char *const partSuffix = ".part";
} // namespace

DownloadManager::DownloadManager(Database *db, Network *network, Settings *settings, QObject *parent)
    : QObject(parent)
    , m_db(db)
    , m_network(network)
    , m_settings(settings)
{
    // Downloads cut off by a crash or the app's end continue.
    for (const QString &id : m_db->downloadsWithStatus(Database::Running))
        m_db->setDownloadStatus(id, Database::Queued);
    for (const QString &id : m_db->downloadsWithStatus(Database::Waiting))
        m_db->setDownloadStatus(id, Database::Queued);
    // A downloaded file the user deleted elsewhere (Gallery, file manager) is no download any more.
    for (const QString &id : m_db->downloadsWithStatus(Database::Done)) {
        if (!QFile::exists(m_db->state(id).value(QStringLiteral("dlPath")).toString()))
            m_db->clearDownload(id);
    }
    connect(m_network, &Network::changed, this, [this]() {
        if (active() && waitingForWifi()) {
            // Mobile data now: stop and wait (the .part file stays for later).
            const QString id = m_currentId;
            stopCurrent();
            m_db->setDownloadStatus(id, Database::Waiting);
        }
        next();
        emit activeChanged();
    });
    connect(m_settings, &Settings::downloadWifiOnlyChanged, this, [this]() {
        for (const QString &id : m_db->downloadsWithStatus(Database::Waiting))
            m_db->setDownloadStatus(id, Database::Queued);
        next();
        emit activeChanged();
    });
    QTimer::singleShot(2000, this, &DownloadManager::next);
}

bool DownloadManager::waitingForWifi() const
{
    return m_settings->downloadWifiOnly() && m_network->mobile();
}

QString DownloadManager::directory() const
{
    QString base = QStandardPaths::writableLocation(QStandardPaths::MoviesLocation);
    if (base.isEmpty())
        base = QDir::homePath() + QStringLiteral("/Videos");
    return base + QStringLiteral("/Zappy");
}

qint64 DownloadManager::freeSpace() const
{
    QDir().mkpath(directory());
    return QStorageInfo(directory()).bytesAvailable();
}

QString DownloadManager::uniquePath(const QString &base, const QString &ext) const
{
    const QString dir = directory();
    QString path = QStringLiteral("%1/%2.%3").arg(dir, base, ext);
    for (int n = 2; QFile::exists(path) || QFile::exists(path + QLatin1String(partSuffix)); ++n)
        path = QStringLiteral("%1/%2 %3.%4").arg(dir, base).arg(n).arg(ext);
    return path;
}

QStringList DownloadManager::qualities(const QVariantMap &show) const
{
    return ShowUtil::downloadQualities(show);
}

QString DownloadManager::pick(const QVariantMap &show, const QString &preferred) const
{
    return ShowUtil::downloadQuality(show, preferred);
}

void DownloadManager::start(const QVariantMap &show, const QString &preferred)
{
    const QString id = show.value(QStringLiteral("id")).toString();
    const QString quality = ShowUtil::downloadQuality(show, preferred);
    const QString url = ShowUtil::exactVideoUrl(show, quality);
    if (id.isEmpty() || quality.isEmpty())
        return;
    const int status = m_db->state(id).value(QStringLiteral("dlStatus")).toInt();
    if (status == Database::Running || status == Database::Queued || status == Database::Done)
        return;
    QDir().mkpath(directory());
    QString ext = QFileInfo(QUrl(url).path()).suffix().toLower();
    if (ext.isEmpty() || ext.size() > 4)
        ext = QStringLiteral("mp4");
    m_db->saveShow(show);
    m_db->setDownload(id, Database::Queued, quality, uniquePath(ShowUtil::fileBaseName(show, quality), ext));
    next();
}

void DownloadManager::next()
{
    if (active() || !m_network->online())
        return;
    const QStringList queued = m_db->downloadsWithStatus(Database::Queued);
    if (queued.isEmpty())
        return;
    if (waitingForWifi()) {
        for (const QString &id : queued)
            m_db->setDownloadStatus(id, Database::Waiting);
        emit activeChanged();
        return;
    }
    begin(queued.first());
}

void DownloadManager::begin(const QString &id)
{
    const QVariantMap show = m_db->show(id);
    const QVariantMap state = m_db->state(id);
    const QString path = state.value(QStringLiteral("dlPath")).toString();
    const QString url = ShowUtil::videoUrl(show, state.value(QStringLiteral("dlQuality")).toString());
    if (path.isEmpty() || url.isEmpty()) {
        m_db->setDownloadStatus(id, Database::Failed, QStringLiteral("no address"));
        return;
    }
    m_file.setFileName(path + QLatin1String(partSuffix));
    if (!m_file.open(QIODevice::ReadWrite)) {
        m_db->setDownloadStatus(id, Database::Failed, m_file.errorString());
        emit failed(id, show.value(QStringLiteral("title")).toString(), m_file.errorString());
        QTimer::singleShot(0, this, &DownloadManager::next);
        return;
    }
    m_offset = m_file.size();
    m_file.seek(m_offset);
    m_total = state.value(QStringLiteral("dlTotal")).toLongLong();
    QNetworkRequest req = Http::request(QUrl(url));
    if (m_offset > 0)
        req.setRawHeader("Range", QByteArray("bytes=") + QByteArray::number(m_offset) + '-');
    m_currentId = id;
    m_reply = Http::manager()->get(req);
    Http::setTimeout(m_reply, 60000);
    m_lastSave.start();
    connect(m_reply.data(), &QNetworkReply::readyRead, this, &DownloadManager::onReadyRead);
    connect(m_reply.data(), &QNetworkReply::finished, this, &DownloadManager::onFinished);
    m_db->setDownloadStatus(id, Database::Running);
    emit activeChanged();
}

void DownloadManager::onReadyRead()
{
    QNetworkReply *reply = m_reply;
    if (!reply)
        return;
    const int status = reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
    if (m_offset > 0 && status == 200) {
        // The server ignored the range: start over.
        m_offset = 0;
        m_file.resize(0);
        m_file.seek(0);
    }
    if (status != 200 && status != 206)
        return; // error body; onFinished reports it
    if (m_total <= 0 || m_file.pos() == m_offset) {
        const qint64 length = reply->header(QNetworkRequest::ContentLengthHeader).toLongLong();
        if (length > 0)
            m_total = m_offset + length;
    }
    const QByteArray chunk = reply->readAll();
    if (m_file.write(chunk) != chunk.size()) {
        const QString err = m_file.errorString();
        const QString id = m_currentId;
        stopCurrent();
        m_db->setDownloadStatus(id, Database::Failed, err);
        emit failed(id, m_db->show(id).value(QStringLiteral("title")).toString(), err);
        QTimer::singleShot(0, this, &DownloadManager::next);
        return;
    }
    static const int saveMs = [] {
        bool ok = false;
        const int v = qEnvironmentVariableIntValue("ZAPPY_DL_SAVE_MS", &ok);
        return ok && v > 0 ? v : 1000;
    }();
    if (m_lastSave.elapsed() > saveMs) {
        m_lastSave.restart();
        m_db->setDownloadProgress(m_currentId, m_file.pos(), m_total);
    }
}

void DownloadManager::onFinished()
{
    QNetworkReply *reply = m_reply;
    if (!reply)
        return;
    onReadyRead();
    if (!m_reply)
        return; // a write error ended it
    const QString id = m_currentId;
    const int status = reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
    const QNetworkReply::NetworkError error = reply->error();
    const QString errorText = reply->errorString();
    const qint64 written = m_file.pos();
    m_file.flush();
    m_file.close();
    m_reply = nullptr;
    reply->deleteLater();
    m_currentId.clear();

    const QVariantMap show = m_db->show(id);
    const QString title = show.value(QStringLiteral("title")).toString();
    const QString path = m_db->state(id).value(QStringLiteral("dlPath")).toString();
    if (error == QNetworkReply::NoError && (status == 200 || status == 206)
        && (m_total <= 0 || written >= m_total)) {
        QFile::remove(path);
        if (QFile::rename(path + QLatin1String(partSuffix), path)) {
            m_db->setDownloadProgress(id, written, written);
            m_db->setDownloadStatus(id, Database::Done);
            fetchSubtitle(id, show, path);
            emit finished(id, title);
        } else {
            m_db->setDownloadStatus(id, Database::Failed, QStringLiteral("rename failed"));
            emit failed(id, title, QStringLiteral("rename failed"));
        }
    } else if (status == 416 && m_offset > 0 && m_total > 0 && m_offset >= m_total) {
        // Everything was there already.
        QFile::rename(path + QLatin1String(partSuffix), path);
        m_db->setDownloadStatus(id, Database::Done);
        emit finished(id, title);
    } else {
        m_db->setDownloadProgress(id, written, m_total);
        const QString why = status >= 400 ? QStringLiteral("HTTP %1").arg(status) : errorText;
        m_db->setDownloadStatus(id, Database::Failed, why);
        emit failed(id, title, why);
    }
    emit activeChanged();
    QTimer::singleShot(0, this, &DownloadManager::next);
}

void DownloadManager::fetchSubtitle(const QString &id, const QVariantMap &show, const QString &videoPath)
{
    const QString url = show.value(QStringLiteral("subtitle")).toString();
    if (url.isEmpty())
        return;
    QNetworkReply *reply = Http::manager()->get(Http::request(QUrl(url)));
    Http::setTimeout(reply, 30000);
    connect(reply, &QNetworkReply::finished, this, [this, reply, id, videoPath]() {
        reply->deleteLater();
        if (reply->error() != QNetworkReply::NoError)
            return;
        const QByteArray data = reply->readAll();
        const bool vtt = data.left(16).contains("WEBVTT");
        QFileInfo info(videoPath);
        const QString path = info.path() + QLatin1Char('/') + info.completeBaseName() + (vtt ? QStringLiteral(".vtt") : QStringLiteral(".ttml"));
        QFile f(path);
        if (f.open(QIODevice::WriteOnly | QIODevice::Truncate) && f.write(data) == data.size())
            m_db->setDownloadSubtitle(id, path);
    });
}

void DownloadManager::stopCurrent()
{
    if (m_reply) {
        QNetworkReply *r = m_reply;
        m_reply = nullptr;
        r->disconnect(this);
        r->abort();
        r->deleteLater();
    }
    if (m_file.isOpen()) {
        m_db->setDownloadProgress(m_currentId, m_file.pos(), m_total);
        m_file.close();
    }
    m_currentId.clear();
    emit activeChanged();
}

void DownloadManager::cancel(const QString &id)
{
    const QVariantMap state = m_db->state(id);
    const QString path = state.value(QStringLiteral("dlPath")).toString();
    if (id == m_currentId)
        stopCurrent();
    if (state.value(QStringLiteral("dlStatus")).toInt() != Database::Done && !path.isEmpty())
        QFile::remove(path + QLatin1String(partSuffix));
    m_db->clearDownload(id);
    next();
}

void DownloadManager::remove(const QString &id)
{
    const QVariantMap state = m_db->state(id);
    if (id == m_currentId)
        stopCurrent();
    const QString path = state.value(QStringLiteral("dlPath")).toString();
    if (!path.isEmpty()) {
        QFile::remove(path);
        QFile::remove(path + QLatin1String(partSuffix));
    }
    const QString sub = state.value(QStringLiteral("dlSubtitlePath")).toString();
    if (!sub.isEmpty())
        QFile::remove(sub);
    m_db->clearDownload(id);
    next();
}

void DownloadManager::retry(const QString &id)
{
    const int status = m_db->state(id).value(QStringLiteral("dlStatus")).toInt();
    if (status == Database::Failed || status == Database::Waiting) {
        m_db->setDownloadStatus(id, Database::Queued);
        next();
    }
}

QString DownloadManager::localFile(const QString &id) const
{
    const QVariantMap state = m_db->state(id);
    const QString path = state.value(QStringLiteral("dlPath")).toString();
    if (state.value(QStringLiteral("dlStatus")).toInt() == Database::Done && QFile::exists(path))
        return QUrl::fromLocalFile(path).toString();
    return QString();
}

QString DownloadManager::partialFile(const QString &id) const
{
    if (id != m_currentId || m_reply.isNull() || m_total <= 0)
        return QString();
    QFile f(m_file.fileName());
    if (!f.open(QIODevice::ReadOnly))
        return QString();
    const qint64 size = f.size();
    qint64 pos = 0;
    // Top-level boxes: ftyp, maybe free/uuid, then moov before mdat.
    for (int i = 0; i < 8 && pos + 8 <= size; ++i) {
        f.seek(pos);
        const QByteArray head = f.read(16);
        if (head.size() < 8)
            return QString();
        qint64 box = (quint32(quint8(head[0])) << 24) | (quint32(quint8(head[1])) << 16)
                     | (quint32(quint8(head[2])) << 8) | quint32(quint8(head[3]));
        const QByteArray type = head.mid(4, 4);
        if (box == 1 && head.size() >= 16) {
            box = 0;
            for (int b = 8; b < 16; ++b)
                box = (box << 8) | quint8(head[b]);
        }
        if (box < 8)
            return QString();
        if (type == "moov")
            return pos + box <= size ? QUrl::fromLocalFile(f.fileName()).toString() : QString();
        if (type == "mdat")
            return QString();
        pos += box;
    }
    return QString();
}

double DownloadManager::downloadedFraction(const QString &id) const
{
    if (id == m_currentId && !m_reply.isNull())
        return m_total > 0 ? qMin(1.0, double(m_file.pos()) / double(m_total)) : 0.0;
    return localFile(id).isEmpty() ? -1.0 : 1.0;
}

QString DownloadManager::localSubtitle(const QString &id) const
{
    const QString path = m_db->state(id).value(QStringLiteral("dlSubtitlePath")).toString();
    return !path.isEmpty() && QFile::exists(path) ? QUrl::fromLocalFile(path).toString() : QString();
}
