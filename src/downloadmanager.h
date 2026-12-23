// SPDX-License-Identifier: GPL-3.0-only
// Downloads of Mediathek shows into ~/Videos/Zappy, one at a time, resumable
// (docs/decisions/0005-downloads.md). State lives in the database.
#ifndef ZAPPY_DOWNLOADMANAGER_H
#define ZAPPY_DOWNLOADMANAGER_H

#include <QElapsedTimer>
#include <QFile>
#include <QObject>
#include <QPointer>
#include <QVariantMap>

class Database;
class Network;
class Settings;
class QNetworkReply;

class DownloadManager : public QObject
{
    Q_OBJECT
    // A download is running (keeps the CPU awake in QML).
    Q_PROPERTY(bool active READ active NOTIFY activeChanged)
    // Downloads wait for Wi-Fi.
    Q_PROPERTY(bool waitingForWifi READ waitingForWifi NOTIFY activeChanged)
    Q_PROPERTY(QString directory READ directory CONSTANT)
public:
    DownloadManager(Database *db, Network *network, Settings *settings, QObject *parent = nullptr);

    bool active() const { return !m_reply.isNull(); }
    bool waitingForWifi() const;
    QString directory() const;

    // quality: "low", "medium" or "high".
    Q_INVOKABLE void start(const QVariantMap &show, const QString &quality);
    Q_INVOKABLE void cancel(const QString &id);
    // Deletes the file and forgets the download.
    Q_INVOKABLE void remove(const QString &id);
    Q_INVOKABLE void retry(const QString &id);
    // The local file, if the show is downloaded and the file still there.
    Q_INVOKABLE QString localFile(const QString &id) const;
    Q_INVOKABLE QString localSubtitle(const QString &id) const;
    Q_INVOKABLE qint64 freeSpace() const;

signals:
    void activeChanged();
    void finished(const QString &id, const QString &title);
    void failed(const QString &id, const QString &title, const QString &error);

private:
    void next();
    void begin(const QString &id);
    void onReadyRead();
    void onFinished();
    void fetchSubtitle(const QString &id, const QVariantMap &show, const QString &videoPath);
    void stopCurrent();
    QString uniquePath(const QString &base, const QString &ext) const;

    Database *m_db;
    Network *m_network;
    Settings *m_settings;
    QPointer<QNetworkReply> m_reply;
    QString m_currentId;
    QFile m_file;
    qint64 m_offset = 0;
    qint64 m_total = 0;
    QElapsedTimer m_lastSave;
};

#endif
