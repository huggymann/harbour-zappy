// SPDX-License-Identifier: GPL-3.0-only
#include "channelmodel.h"

#include "http.h"
#include "settings.h"

#include <QColor>
#include <QDebug>
#include <QDir>
#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QStandardPaths>
#include <QTimer>

namespace {
const char *const backend = "https://api.zapp.mediathekview.de/v1/";
const qint64 retryAfterMs = 5 * 60 * 1000;  // no or failed program info: try again after 5 min
const qint64 recheckAfterMs = 60 * 1000;    // show over but backend still answers the old one

QDateTime parseIso(const QString &s)
{
    // "2026-12-23T17:50:00.000Z": Qt 5.6's ISODate reads the fraction; be safe without it.
    QDateTime d = QDateTime::fromString(s, Qt::ISODate);
    if (!d.isValid()) {
        QString t = s;
        t.remove(QRegExp(QStringLiteral("\\.\\d+")));
        d = QDateTime::fromString(t, Qt::ISODate);
    }
    return d;
}
} // namespace

ChannelModel::ChannelModel(Settings *settings, const QString &dataDir, QObject *parent)
    : QAbstractListModel(parent)
    , m_settings(settings)
    , m_dataDir(dataDir)
    , m_timer(new QTimer(this))
{
    loadBundled(dataDir + QStringLiteral("/channels.json"));
    QFile cache(cachePath());
    if (cache.open(QIODevice::ReadOnly))
        applyStreamUrls(cache.readAll());
    applyOrder();
    fetchStreamUrls();

    // Progress bars move and finished shows get replaced.
    m_timer->setInterval(30000);
    connect(m_timer, &QTimer::timeout, this, &ChannelModel::tick);
    m_timer->start();
}

QString ChannelModel::cachePath() const
{
    const QString dir = QStandardPaths::writableLocation(QStandardPaths::CacheLocation);
    QDir().mkpath(dir);
    return dir + QStringLiteral("/channelInfoList.json");
}

void ChannelModel::loadBundled(const QString &file)
{
    QFile f(file);
    if (!f.open(QIODevice::ReadOnly)) {
        qWarning() << "Channel list missing:" << file;
        return;
    }
    const QJsonArray arr = QJsonDocument::fromJson(f.readAll()).array();
    for (const QJsonValue &v : arr) {
        const QJsonObject o = v.toObject();
        Channel c;
        c.id = o.value(QStringLiteral("id")).toString();
        c.name = o.value(QStringLiteral("name")).toString();
        c.subtitle = o.value(QStringLiteral("subtitle")).toString();
        c.color = o.value(QStringLiteral("color")).toString();
        c.streamUrl = o.value(QStringLiteral("stream_url")).toString();
        if (!c.id.isEmpty())
            m_channels.append(c);
    }
}

void ChannelModel::applyStreamUrls(const QByteArray &json)
{
    const QJsonObject obj = QJsonDocument::fromJson(json).object();
    if (obj.isEmpty())
        return;
    for (int i = 0; i < m_channels.size(); ++i) {
        const QString url = obj.value(m_channels[i].id).toObject().value(QStringLiteral("streamUrl")).toString();
        if (!url.isEmpty() && url != m_channels[i].streamUrl) {
            m_channels[i].streamUrl = url;
            const QModelIndex idx = index(i);
            emit dataChanged(idx, idx, QVector<int>() << StreamUrlRole);
        }
    }
}

void ChannelModel::fetchStreamUrls()
{
    QNetworkReply *reply = Http::manager()->get(Http::request(QUrl(QString::fromLatin1(backend) + QStringLiteral("channelInfoList"))));
    Http::setTimeout(reply, 15000);
    connect(reply, &QNetworkReply::finished, this, [this, reply]() {
        reply->deleteLater();
        if (reply->error() != QNetworkReply::NoError) {
            qWarning() << "Stream addresses not refreshed:" << reply->errorString();
            return;
        }
        const QByteArray body = reply->readAll();
        if (QJsonDocument::fromJson(body).object().isEmpty())
            return;
        applyStreamUrls(body);
        QFile cache(cachePath());
        if (cache.open(QIODevice::WriteOnly | QIODevice::Truncate))
            cache.write(body);
    });
}

void ChannelModel::applyOrder()
{
    const QStringList order = m_settings->channelOrder();
    const QStringList hidden = m_settings->hiddenChannels();
    QVector<Channel> sorted;
    for (const QString &id : order) {
        for (int i = 0; i < m_channels.size(); ++i) {
            if (m_channels[i].id == id) {
                sorted.append(m_channels.takeAt(i));
                break;
            }
        }
    }
    // Channels the user has not placed yet (new ones) keep the bundled order at the end.
    sorted += m_channels;
    for (Channel &c : sorted)
        c.hidden = hidden.contains(c.id);
    m_channels = sorted;
}

void ChannelModel::saveOrder()
{
    QStringList order;
    QStringList hidden;
    for (const Channel &c : m_channels) {
        order << c.id;
        if (c.hidden)
            hidden << c.id;
    }
    m_settings->setChannelOrder(order);
    m_settings->setHiddenChannels(hidden);
}

int ChannelModel::rowCount(const QModelIndex &parent) const
{
    return parent.isValid() ? 0 : m_channels.size();
}

QVariant ChannelModel::data(const QModelIndex &index, int role) const
{
    if (!index.isValid() || index.row() >= m_channels.size())
        return QVariant();
    const Channel &c = m_channels.at(index.row());
    switch (role) {
    case IdRole: return c.id;
    case NameRole: return c.name;
    case SubtitleRole: return c.subtitle;
    case ColorRole: return c.color;
    case TextColorRole: return textColorFor(c.color);
    case StreamUrlRole: return c.streamUrl;
    case ShowTitleRole: return c.showTitle;
    case ShowSubtitleRole: return c.showSubtitle;
    case ShowDescriptionRole: return c.showDescription;
    case StartTimeRole: return c.start;
    case EndTimeRole: return c.end;
    case ProgressRole: {
        if (!c.start.isValid() || !c.end.isValid() || c.end <= c.start)
            return -1.0;
        const double total = c.start.msecsTo(c.end);
        const double done = c.start.msecsTo(QDateTime::currentDateTimeUtc());
        return qBound(0.0, done / total, 1.0);
    }
    case HiddenRole: return c.hidden;
    }
    return QVariant();
}

QHash<int, QByteArray> ChannelModel::roleNames() const
{
    return {
        {IdRole, "channelId"}, {NameRole, "name"}, {SubtitleRole, "subtitle"}, {ColorRole, "color"},
        {TextColorRole, "textColor"}, {StreamUrlRole, "streamUrl"}, {ShowTitleRole, "showTitle"},
        {ShowSubtitleRole, "showSubtitle"}, {ShowDescriptionRole, "showDescription"},
        {StartTimeRole, "startTime"}, {EndTimeRole, "endTime"}, {ProgressRole, "progress"},
        {HiddenRole, "hidden"},
    };
}

QVariantMap ChannelModel::get(int row) const
{
    QVariantMap m;
    if (row < 0 || row >= m_channels.size())
        return m;
    const QHash<int, QByteArray> roles = roleNames();
    for (auto it = roles.constBegin(); it != roles.constEnd(); ++it)
        m.insert(QString::fromLatin1(it.value()), data(index(row), it.key()));
    return m;
}

int ChannelModel::indexOf(const QString &id) const
{
    for (int i = 0; i < m_channels.size(); ++i)
        if (m_channels[i].id == id)
            return i;
    return -1;
}

void ChannelModel::refreshPrograms()
{
    for (const Channel &c : m_channels)
        if (!c.hidden)
            refreshProgram(c.id);
}

void ChannelModel::refreshProgram(const QString &id, bool force)
{
    const int row = indexOf(id);
    if (row < 0)
        return;
    Channel &c = m_channels[row];
    const qint64 now = QDateTime::currentMSecsSinceEpoch();
    if (c.fetching)
        return;
    if (!force && c.fetchedAt > 0) {
        const bool known = c.end.isValid();
        const bool over = known && c.end.toMSecsSinceEpoch() <= now;
        if (known && !over)
            return;
        if (now - c.fetchedAt < (known ? recheckAfterMs : retryAfterMs))
            return;
    }
    c.fetching = true;
    QNetworkReply *reply = Http::manager()->get(Http::request(QUrl(QString::fromLatin1(backend) + QStringLiteral("shows/") + id)));
    Http::setTimeout(reply, 15000);
    connect(reply, &QNetworkReply::finished, this, [this, reply, id]() {
        reply->deleteLater();
        const int r = indexOf(id);
        if (r < 0)
            return;
        Channel &ch = m_channels[r];
        ch.fetching = false;
        ch.fetchedAt = QDateTime::currentMSecsSinceEpoch();
        const QJsonArray shows = QJsonDocument::fromJson(reply->readAll()).object().value(QStringLiteral("shows")).toArray();
        if (reply->error() != QNetworkReply::NoError || shows.isEmpty()) {
            if (ch.showTitle.isEmpty())
                return;
            ch.showTitle.clear();
            ch.showSubtitle.clear();
            ch.showDescription.clear();
            ch.start = ch.end = QDateTime();
        } else {
            const QJsonObject s = shows.first().toObject();
            ch.showTitle = s.value(QStringLiteral("title")).toString();
            ch.showSubtitle = s.value(QStringLiteral("subtitle")).toString();
            ch.showDescription = s.value(QStringLiteral("description")).toString();
            ch.start = parseIso(s.value(QStringLiteral("startTime")).toString());
            ch.end = parseIso(s.value(QStringLiteral("endTime")).toString());
        }
        const QModelIndex idx = index(r);
        emit dataChanged(idx, idx);
        emit programChanged(id);
    });
}

void ChannelModel::tick()
{
    if (m_channels.isEmpty())
        return;
    emit dataChanged(index(0), index(m_channels.size() - 1), QVector<int>() << ProgressRole);
    refreshPrograms();
}

void ChannelModel::move(int from, int to)
{
    if (from < 0 || to < 0 || from >= m_channels.size() || to >= m_channels.size() || from == to)
        return;
    // beginMoveRows wants the destination as "insert before" index.
    if (!beginMoveRows(QModelIndex(), from, from, QModelIndex(), to > from ? to + 1 : to))
        return;
    m_channels.move(from, to);
    endMoveRows();
    saveOrder();
}

void ChannelModel::setHidden(const QString &id, bool hidden)
{
    const int row = indexOf(id);
    if (row < 0 || m_channels[row].hidden == hidden)
        return;
    m_channels[row].hidden = hidden;
    const QModelIndex idx = index(row);
    emit dataChanged(idx, idx, QVector<int>() << HiddenRole);
    saveOrder();
    if (!hidden)
        refreshProgram(id);
}

void ChannelModel::resetOrder()
{
    beginResetModel();
    m_settings->setChannelOrder(QStringList());
    m_settings->setHiddenChannels(QStringList());
    QVector<Channel> old = m_channels;
    m_channels.clear();
    loadBundled(m_dataDir + QStringLiteral("/channels.json"));
    // Keep what we already know (stream URLs, programs).
    for (Channel &c : m_channels) {
        for (const Channel &o : old) {
            if (o.id == c.id) {
                c = o;
                c.hidden = false;
                break;
            }
        }
    }
    endResetModel();
    emit countChanged();
}

QString ChannelModel::textColorFor(const QString &background)
{
    const QColor c(background);
    if (!c.isValid())
        return QStringLiteral("#ffffff");
    // Relative luminance (sRGB approximation) decides between white and near-black text.
    const double l = 0.2126 * c.redF() + 0.7152 * c.greenF() + 0.0722 * c.blueF();
    return l > 0.6 ? QStringLiteral("#1a1a1a") : QStringLiteral("#ffffff");
}

VisibleChannels::VisibleChannels(ChannelModel *source, QObject *parent)
    : QSortFilterProxyModel(parent)
    , m_source(source)
{
    setSourceModel(source);
    setDynamicSortFilter(true);
    setFilterRole(ChannelModel::HiddenRole);
    connect(this, &QAbstractItemModel::rowsInserted, this, &VisibleChannels::countChanged);
    connect(this, &QAbstractItemModel::rowsRemoved, this, &VisibleChannels::countChanged);
    connect(this, &QAbstractItemModel::modelReset, this, &VisibleChannels::countChanged);
    connect(this, &QAbstractItemModel::layoutChanged, this, &VisibleChannels::countChanged);
}

bool VisibleChannels::filterAcceptsRow(int sourceRow, const QModelIndex &sourceParent) const
{
    return !sourceModel()->index(sourceRow, 0, sourceParent).data(ChannelModel::HiddenRole).toBool();
}

QVariantMap VisibleChannels::get(int row) const
{
    const QModelIndex src = mapToSource(index(row, 0));
    return src.isValid() ? m_source->get(src.row()) : QVariantMap();
}

int VisibleChannels::indexOf(const QString &id) const
{
    const int s = m_source->indexOf(id);
    if (s < 0)
        return -1;
    return mapFromSource(m_source->index(s)).row();
}
