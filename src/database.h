// SPDX-License-Identifier: GPL-3.0-only
// Local data in ~/.local/share/org.zappy/harbour-zappy/zappy.sqlite: shows the user touched
// (bookmark, playback position, download) and the search history.
#ifndef ZAPPY_DATABASE_H
#define ZAPPY_DATABASE_H

#include <QObject>
#include <QSqlDatabase>
#include <QStringList>
#include <QVariantList>
#include <QVariantMap>

class Database : public QObject
{
    Q_OBJECT
    // Rises with every change, so QML bindings that read show state re-evaluate.
    Q_PROPERTY(int revision READ revision NOTIFY changed)
public:
    enum DownloadStatus { None = 0, Queued = 1, Running = 2, Done = 3, Failed = 4, Waiting = 5 };
    Q_ENUM(DownloadStatus)

    explicit Database(const QString &path = QString(), QObject *parent = nullptr);
    ~Database() override;

    int revision() const { return m_revision; }

    // State of one show: bookmarked, position (ms), length (ms), progress (0..1), watchedAt,
    // dlStatus, dlQuality, dlPath, dlSubtitlePath, dlBytes, dlTotal, dlError.
    Q_INVOKABLE QVariantMap state(const QString &id) const;
    Q_INVOKABLE void setBookmarked(const QVariantMap &show, bool bookmarked);
    Q_INVOKABLE void savePosition(const QVariantMap &show, qint64 positionMs, qint64 lengthMs);
    Q_INVOKABLE void clearPosition(const QString &id);
    // "bookmarks", "continue" (started, not finished) or "downloads": show maps with "state".
    Q_INVOKABLE QVariantList shows(const QString &list, int limit = -1) const;
    Q_INVOKABLE QVariantMap show(const QString &id) const;

    Q_INVOKABLE void addSearch(const QString &query);
    Q_INVOKABLE QStringList searches(const QString &prefix = QString(), int limit = 20) const;
    Q_INVOKABLE void removeSearch(const QString &query);
    Q_INVOKABLE void clearSearches();

    // For the download manager.
    void saveShow(const QVariantMap &show);
    void setDownload(const QString &id, int status, const QString &quality, const QString &path);
    void setDownloadProgress(const QString &id, qint64 bytes, qint64 total);
    void setDownloadStatus(const QString &id, int status, const QString &error = QString());
    void setDownloadSubtitle(const QString &id, const QString &path);
    void clearDownload(const QString &id);
    QStringList downloadsWithStatus(int status) const;

signals:
    void changed();
    void showChanged(const QString &id);

private:
    void migrate();
    void touch(const QString &id);
    void cleanup(const QString &id);
    bool exec(const QString &sql, const QVariantList &args = QVariantList()) const;

    QString m_connection;
    int m_revision = 0;
};

#endif
