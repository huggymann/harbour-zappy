// SPDX-License-Identifier: GPL-3.0-only
// Shows from MediathekViewWeb (docs/decisions/0003-data-sources.md): newest first, 30 a page,
// optional search text (title and topic), channels, duration limits and shows online before
// their TV date.
#ifndef ZAPPY_MEDIATHEKMODEL_H
#define ZAPPY_MEDIATHEKMODEL_H

#include <QAbstractListModel>
#include <QJsonObject>
#include <QPointer>
#include <QStringList>
#include <QVariantMap>
#include <QVector>

class QNetworkReply;

class MediathekModel : public QAbstractListModel
{
    Q_OBJECT
    Q_PROPERTY(QString query READ query WRITE setQuery NOTIFY queryChanged)
    // Channel ids as the API names them ("ARD", "ZDF", …); empty = all known channels.
    Q_PROPERTY(QStringList channels READ channels WRITE setChannels NOTIFY channelsChanged)
    // Minutes; 0 = no limit.
    Q_PROPERTY(int minDuration READ minDuration WRITE setMinDuration NOTIFY durationChanged)
    Q_PROPERTY(int maxDuration READ maxDuration WRITE setMaxDuration NOTIFY durationChanged)
    // Also shows dated after now: online before their TV date ("vorab"), and stray entries.
    Q_PROPERTY(bool future READ future WRITE setFuture NOTIFY futureChanged)
    Q_PROPERTY(bool loading READ loading NOTIFY stateChanged)
    Q_PROPERTY(QString error READ error NOTIFY stateChanged)
    Q_PROPERTY(bool canLoadMore READ canLoadMore NOTIFY stateChanged)
    Q_PROPERTY(int totalResults READ totalResults NOTIFY stateChanged)
    Q_PROPERTY(int count READ count NOTIFY countChanged)
    Q_PROPERTY(QStringList availableChannels READ availableChannels CONSTANT)
public:
    enum Role {
        ShowRole = Qt::UserRole + 1, // the whole map
        IdRole,
        TopicRole,
        TitleRole,
        DescriptionRole,
        ChannelRole,
        TimestampRole,
        DurationRole,
        DayRole, // "yyyy-MM-dd" in local time, for sections
    };

    explicit MediathekModel(QObject *parent = nullptr);

    int rowCount(const QModelIndex &parent = QModelIndex()) const override;
    QVariant data(const QModelIndex &index, int role) const override;
    QHash<int, QByteArray> roleNames() const override;

    QString query() const { return m_query; }
    void setQuery(const QString &q);
    QStringList channels() const { return m_channels; }
    void setChannels(const QStringList &c);
    int minDuration() const { return m_minDuration; }
    void setMinDuration(int m);
    int maxDuration() const { return m_maxDuration; }
    void setMaxDuration(int m);
    bool future() const { return m_future; }
    void setFuture(bool f);
    bool loading() const { return !m_reply.isNull(); }
    QString error() const { return m_error; }
    bool canLoadMore() const { return m_shows.size() < m_total && m_error.isEmpty(); }
    int totalResults() const { return m_total; }
    int count() const { return m_shows.size(); }
    static QStringList availableChannels();

    Q_INVOKABLE void reload();
    Q_INVOKABLE void loadMore();
    Q_INVOKABLE QVariantMap get(int row) const;

    // The request body; public for the tests.
    static QJsonObject requestBody(const QString &query, const QStringList &channels, int minMinutes,
                                   int maxMinutes, int offset, int size, bool future = false);

signals:
    void queryChanged();
    void channelsChanged();
    void durationChanged();
    void futureChanged();
    void stateChanged();
    void countChanged();

private:
    void request(int offset);

    QString m_query;
    QStringList m_channels;
    int m_minDuration = 0;
    int m_maxDuration = 0;
    bool m_future = false;
    QString m_error;
    int m_total = 0;
    QVector<QVariantMap> m_shows;
    QPointer<QNetworkReply> m_reply;
    int m_generation = 0;
};

#endif
