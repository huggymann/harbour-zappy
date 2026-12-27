// SPDX-License-Identifier: GPL-3.0-only
#include "database.h"

#include <QDateTime>
#include <QDebug>
#include <QDir>
#include <QJsonDocument>
#include <QJsonObject>
#include <QSqlError>
#include <QSqlQuery>
#include <QStandardPaths>

namespace {
// A show counts as watched to the end (not "continue watching") after this share.
const double finishedShare = 0.95;
} // namespace

Database::Database(const QString &path, QObject *parent)
    : QObject(parent)
    , m_connection(QStringLiteral("zappy-%1").arg(reinterpret_cast<quintptr>(this)))
{
    QString file = path;
    if (file.isEmpty()) {
        const QString dir = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
        QDir().mkpath(dir);
        file = dir + QStringLiteral("/zappy.sqlite");
    }
    QSqlDatabase db = QSqlDatabase::addDatabase(QStringLiteral("QSQLITE"), m_connection);
    db.setDatabaseName(file);
    if (!db.open())
        qWarning() << "Database not opened:" << db.lastError().text();
    migrate();
}

Database::~Database()
{
    {
        QSqlDatabase db = QSqlDatabase::database(m_connection, false);
        db.close();
    }
    QSqlDatabase::removeDatabase(m_connection);
}

bool Database::exec(const QString &sql, const QVariantList &args) const
{
    QSqlQuery q(QSqlDatabase::database(m_connection));
    q.prepare(sql);
    for (const QVariant &a : args)
        q.addBindValue(a);
    if (!q.exec()) {
        qWarning() << "SQL failed:" << q.lastError().text();
        return false;
    }
    return true;
}

void Database::migrate()
{
    QSqlQuery q(QSqlDatabase::database(m_connection));
    // WAL without a sync per commit: a commit waited for the flash (fsync) on the GUI thread,
    // up to ~190 ms, and the picture stuttered while a download saved its progress each second.
    // A power cut may lose the last commits, not the database.
    q.exec(QStringLiteral("PRAGMA journal_mode = WAL"));
    q.exec(QStringLiteral("PRAGMA synchronous = NORMAL"));
    q.exec(QStringLiteral("PRAGMA user_version"));
    const int version = q.next() ? q.value(0).toInt() : 0;
    if (version < 1) {
        exec(QStringLiteral(
            "CREATE TABLE IF NOT EXISTS shows ("
            " id TEXT PRIMARY KEY, data TEXT NOT NULL,"
            " bookmarked INTEGER NOT NULL DEFAULT 0, bookmarked_at INTEGER,"
            " position INTEGER NOT NULL DEFAULT 0, length INTEGER NOT NULL DEFAULT 0, watched_at INTEGER,"
            " dl_status INTEGER NOT NULL DEFAULT 0, dl_quality TEXT, dl_path TEXT, dl_subtitle TEXT,"
            " dl_bytes INTEGER NOT NULL DEFAULT 0, dl_total INTEGER NOT NULL DEFAULT 0, dl_error TEXT,"
            " dl_at INTEGER)"));
        exec(QStringLiteral("CREATE TABLE IF NOT EXISTS searches (query TEXT PRIMARY KEY, used_at INTEGER NOT NULL)"));
        exec(QStringLiteral("PRAGMA user_version = 1"));
    }
}

void Database::touch(const QString &id)
{
    ++m_revision;
    emit showChanged(id);
    emit changed();
}

void Database::saveShow(const QVariantMap &show)
{
    const QString id = show.value(QStringLiteral("id")).toString();
    if (id.isEmpty())
        return;
    const QString json = QString::fromUtf8(QJsonDocument(QJsonObject::fromVariantMap(show)).toJson(QJsonDocument::Compact));
    exec(QStringLiteral("INSERT INTO shows (id, data) VALUES (?, ?) ON CONFLICT(id) DO UPDATE SET data = excluded.data"),
         QVariantList() << id << json);
}

// A row nobody needs any more (no bookmark, no position, no download) goes away.
void Database::cleanup(const QString &id)
{
    exec(QStringLiteral("DELETE FROM shows WHERE id = ? AND bookmarked = 0 AND position = 0 AND dl_status = 0"),
         QVariantList() << id);
}

QVariantMap Database::state(const QString &id) const
{
    QVariantMap m;
    QSqlQuery q(QSqlDatabase::database(m_connection));
    q.prepare(QStringLiteral("SELECT bookmarked, position, length, watched_at, dl_status, dl_quality, dl_path,"
                             " dl_subtitle, dl_bytes, dl_total, dl_error FROM shows WHERE id = ?"));
    q.addBindValue(id);
    const bool found = q.exec() && q.next();
    const qint64 position = found ? q.value(1).toLongLong() : 0;
    const qint64 length = found ? q.value(2).toLongLong() : 0;
    m.insert(QStringLiteral("bookmarked"), found && q.value(0).toBool());
    m.insert(QStringLiteral("position"), position);
    m.insert(QStringLiteral("length"), length);
    m.insert(QStringLiteral("progress"), length > 0 ? qBound(0.0, double(position) / length, 1.0) : 0.0);
    m.insert(QStringLiteral("watchedAt"), found ? q.value(3).toLongLong() : 0);
    m.insert(QStringLiteral("dlStatus"), found ? q.value(4).toInt() : 0);
    m.insert(QStringLiteral("dlQuality"), found ? q.value(5).toString() : QString());
    m.insert(QStringLiteral("dlPath"), found ? q.value(6).toString() : QString());
    m.insert(QStringLiteral("dlSubtitlePath"), found ? q.value(7).toString() : QString());
    const qint64 bytes = found ? q.value(8).toLongLong() : 0;
    const qint64 total = found ? q.value(9).toLongLong() : 0;
    m.insert(QStringLiteral("dlBytes"), bytes);
    m.insert(QStringLiteral("dlTotal"), total);
    m.insert(QStringLiteral("dlProgress"), total > 0 ? qBound(0.0, double(bytes) / total, 1.0) : 0.0);
    m.insert(QStringLiteral("dlError"), found ? q.value(10).toString() : QString());
    return m;
}

void Database::setBookmarked(const QVariantMap &show, bool bookmarked)
{
    const QString id = show.value(QStringLiteral("id")).toString();
    if (id.isEmpty())
        return;
    saveShow(show);
    exec(QStringLiteral("UPDATE shows SET bookmarked = ?, bookmarked_at = ? WHERE id = ?"),
         QVariantList() << (bookmarked ? 1 : 0) << QDateTime::currentMSecsSinceEpoch() << id);
    if (!bookmarked)
        cleanup(id);
    touch(id);
}

void Database::savePosition(const QVariantMap &show, qint64 positionMs, qint64 lengthMs)
{
    const QString id = show.value(QStringLiteral("id")).toString();
    if (id.isEmpty() || positionMs < 0)
        return;
    saveShow(show);
    exec(QStringLiteral("UPDATE shows SET position = ?, length = ?, watched_at = ? WHERE id = ?"),
         QVariantList() << positionMs << qMax<qint64>(0, lengthMs) << QDateTime::currentMSecsSinceEpoch() << id);
    touch(id);
}

void Database::clearPosition(const QString &id)
{
    exec(QStringLiteral("UPDATE shows SET position = 0, length = 0, watched_at = NULL WHERE id = ?"), QVariantList() << id);
    cleanup(id);
    touch(id);
}

QVariantMap Database::show(const QString &id) const
{
    QSqlQuery q(QSqlDatabase::database(m_connection));
    q.prepare(QStringLiteral("SELECT data FROM shows WHERE id = ?"));
    q.addBindValue(id);
    if (!q.exec() || !q.next())
        return QVariantMap();
    return QJsonDocument::fromJson(q.value(0).toString().toUtf8()).object().toVariantMap();
}

QVariantList Database::shows(const QString &list, int limit) const
{
    QString where;
    QString order;
    if (list == QLatin1String("bookmarks")) {
        where = QStringLiteral("bookmarked = 1");
        order = QStringLiteral("bookmarked_at DESC");
    } else if (list == QLatin1String("continue")) {
        where = QStringLiteral("position > 0 AND (length = 0 OR position < length * %1)").arg(finishedShare);
        order = QStringLiteral("watched_at DESC");
    } else if (list == QLatin1String("downloads")) {
        where = QStringLiteral("dl_status != 0");
        order = QStringLiteral("dl_at DESC");
    } else {
        return QVariantList();
    }
    QSqlQuery q(QSqlDatabase::database(m_connection));
    q.prepare(QStringLiteral("SELECT id, data FROM shows WHERE %1 ORDER BY %2 LIMIT %3").arg(where, order).arg(limit));
    QVariantList out;
    if (!q.exec())
        return out;
    while (q.next()) {
        QVariantMap show = QJsonDocument::fromJson(q.value(1).toString().toUtf8()).object().toVariantMap();
        show.insert(QStringLiteral("state"), state(q.value(0).toString()));
        out.append(show);
    }
    return out;
}

void Database::addSearch(const QString &query)
{
    const QString q = query.simplified();
    if (q.isEmpty())
        return;
    exec(QStringLiteral("INSERT INTO searches (query, used_at) VALUES (?, ?) ON CONFLICT(query) DO UPDATE SET used_at = excluded.used_at"),
         QVariantList() << q << QDateTime::currentMSecsSinceEpoch());
    exec(QStringLiteral("DELETE FROM searches WHERE query NOT IN (SELECT query FROM searches ORDER BY used_at DESC LIMIT 100)"));
    ++m_revision;
    emit changed();
}

QStringList Database::searches(const QString &prefix, int limit) const
{
    QSqlQuery q(QSqlDatabase::database(m_connection));
    q.prepare(QStringLiteral("SELECT query FROM searches WHERE query LIKE ? ESCAPE '\\' ORDER BY used_at DESC LIMIT ?"));
    QString p = prefix.simplified();
    p.replace(QLatin1Char('\\'), QLatin1String("\\\\")).replace(QLatin1Char('%'), QLatin1String("\\%")).replace(QLatin1Char('_'), QLatin1String("\\_"));
    q.addBindValue(QStringLiteral("%") + p + QStringLiteral("%"));
    q.addBindValue(limit);
    QStringList out;
    if (q.exec())
        while (q.next())
            out << q.value(0).toString();
    return out;
}

void Database::removeSearch(const QString &query)
{
    exec(QStringLiteral("DELETE FROM searches WHERE query = ?"), QVariantList() << query);
    ++m_revision;
    emit changed();
}

void Database::clearSearches()
{
    exec(QStringLiteral("DELETE FROM searches"));
    ++m_revision;
    emit changed();
}

void Database::setDownload(const QString &id, int status, const QString &quality, const QString &path)
{
    exec(QStringLiteral("UPDATE shows SET dl_status = ?, dl_quality = ?, dl_path = ?, dl_bytes = 0, dl_total = 0,"
                        " dl_error = NULL, dl_at = ? WHERE id = ?"),
         QVariantList() << status << quality << path << QDateTime::currentMSecsSinceEpoch() << id);
    touch(id);
}

void Database::setDownloadProgress(const QString &id, qint64 bytes, qint64 total)
{
    exec(QStringLiteral("UPDATE shows SET dl_bytes = ?, dl_total = ? WHERE id = ?"), QVariantList() << bytes << total << id);
    // Only this show: a new revision made every show row in every list query its state again,
    // each second of a download, on the GUI thread (the picture stuttered while playing).
    emit showChanged(id);
}

void Database::setDownloadStatus(const QString &id, int status, const QString &error)
{
    exec(QStringLiteral("UPDATE shows SET dl_status = ?, dl_error = ? WHERE id = ?"),
         QVariantList() << status << (error.isEmpty() ? QVariant() : QVariant(error)) << id);
    touch(id);
}

void Database::setDownloadSubtitle(const QString &id, const QString &path)
{
    exec(QStringLiteral("UPDATE shows SET dl_subtitle = ? WHERE id = ?"), QVariantList() << path << id);
    touch(id);
}

void Database::clearDownload(const QString &id)
{
    exec(QStringLiteral("UPDATE shows SET dl_status = 0, dl_quality = NULL, dl_path = NULL, dl_subtitle = NULL,"
                        " dl_bytes = 0, dl_total = 0, dl_error = NULL, dl_at = NULL WHERE id = ?"),
         QVariantList() << id);
    cleanup(id);
    touch(id);
}

QStringList Database::downloadsWithStatus(int status) const
{
    QSqlQuery q(QSqlDatabase::database(m_connection));
    q.prepare(QStringLiteral("SELECT id FROM shows WHERE dl_status = ? ORDER BY dl_at ASC"));
    q.addBindValue(status);
    QStringList out;
    if (q.exec())
        while (q.next())
            out << q.value(0).toString();
    return out;
}
