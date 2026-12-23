// SPDX-License-Identifier: GPL-3.0-only
// The live channels: bundled list (data/channels.json, from Zapp), stream URLs refreshed from
// Zapp's backend, the running show per channel, the user's order and hidden channels.
// ChannelModel holds all channels in the user's order; VisibleChannels filters the hidden ones.
#ifndef ZAPPY_CHANNELMODEL_H
#define ZAPPY_CHANNELMODEL_H

#include <QAbstractListModel>
#include <QDateTime>
#include <QSortFilterProxyModel>
#include <QVector>

class Settings;
class QTimer;

class ChannelModel : public QAbstractListModel
{
    Q_OBJECT
    Q_PROPERTY(int count READ rowCount NOTIFY countChanged)
public:
    enum Role {
        IdRole = Qt::UserRole + 1,
        NameRole,
        SubtitleRole,
        ColorRole,
        TextColorRole,
        StreamUrlRole,
        ShowTitleRole,
        ShowSubtitleRole,
        ShowDescriptionRole,
        StartTimeRole,
        EndTimeRole,
        ProgressRole,
        HiddenRole,
    };

    explicit ChannelModel(Settings *settings, const QString &dataDir, QObject *parent = nullptr);

    int rowCount(const QModelIndex &parent = QModelIndex()) const override;
    QVariant data(const QModelIndex &index, int role) const override;
    QHash<int, QByteArray> roleNames() const override;

    Q_INVOKABLE QVariantMap get(int row) const;
    Q_INVOKABLE int indexOf(const QString &id) const;
    // Fetches the running show of every channel whose show is over or unknown.
    Q_INVOKABLE void refreshPrograms();
    Q_INVOKABLE void refreshProgram(const QString &id, bool force = false);
    Q_INVOKABLE void move(int from, int to);
    Q_INVOKABLE void setHidden(const QString &id, bool hidden);
    Q_INVOKABLE void resetOrder();

    static QString textColorFor(const QString &background);

signals:
    void countChanged();
    void programChanged(const QString &id);

private:
    struct Channel {
        QString id, name, subtitle, color, streamUrl;
        QString showTitle, showSubtitle, showDescription;
        QDateTime start, end;
        qint64 fetchedAt = 0; // ms since epoch, 0 = never
        bool fetching = false;
        bool hidden = false;
    };

    void loadBundled(const QString &file);
    void applyStreamUrls(const QByteArray &json);
    void fetchStreamUrls();
    void applyOrder();
    void saveOrder();
    void tick();
    QString cachePath() const;

    Settings *m_settings;
    QString m_dataDir;
    QVector<Channel> m_channels;
    QTimer *m_timer;
};

class VisibleChannels : public QSortFilterProxyModel
{
    Q_OBJECT
    Q_PROPERTY(int count READ count NOTIFY countChanged)
public:
    explicit VisibleChannels(ChannelModel *source, QObject *parent = nullptr);
    int count() const { return rowCount(); }
    Q_INVOKABLE QVariantMap get(int row) const;
    Q_INVOKABLE int indexOf(const QString &id) const;

signals:
    void countChanged();

protected:
    bool filterAcceptsRow(int sourceRow, const QModelIndex &sourceParent) const override;

private:
    ChannelModel *m_source;
};

#endif
