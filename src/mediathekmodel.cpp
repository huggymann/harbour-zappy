// SPDX-License-Identifier: GPL-3.0-only
#include "mediathekmodel.h"

#include "http.h"
#include "showutil.h"

#include <QDateTime>
#include <QJsonArray>
#include <QJsonDocument>
#include <QNetworkAccessManager>
#include <QNetworkReply>

namespace {
const char *const endpoint = "https://mediathekviewweb.de/api/query";
const int pageSize = 30;
} // namespace

MediathekModel::MediathekModel(QObject *parent)
    : QAbstractListModel(parent)
{
}

QStringList MediathekModel::availableChannels()
{
    // The channels Zapp offers (its MediathekChannel enum); other channels in the index
    // (e.g. ARTE.FR) stay out.
    return QStringList() << QStringLiteral("ARD") << QStringLiteral("ZDF") << QStringLiteral("ARTE.DE")
                         << QStringLiteral("3Sat") << QStringLiteral("ARD-alpha") << QStringLiteral("BR")
                         << QStringLiteral("DW") << QStringLiteral("Funk.net") << QStringLiteral("HR")
                         << QStringLiteral("KiKA") << QStringLiteral("MDR") << QStringLiteral("NDR")
                         << QStringLiteral("One") << QStringLiteral("ORF") << QStringLiteral("PHOENIX")
                         << QStringLiteral("rbtv") << QStringLiteral("RBB") << QStringLiteral("SR")
                         << QStringLiteral("SRF") << QStringLiteral("SWR") << QStringLiteral("tagesschau24")
                         << QStringLiteral("WDR") << QStringLiteral("ZDF-tivi");
}

QJsonObject MediathekModel::requestBody(const QString &query, const QStringList &channels, int minMinutes,
                                        int maxMinutes, int offset, int size, bool future)
{
    QJsonArray queries;
    const QString q = query.trimmed();
    if (!q.isEmpty()) {
        queries.append(QJsonObject{{QStringLiteral("fields"), QJsonArray{QStringLiteral("title"), QStringLiteral("topic")}},
                                   {QStringLiteral("query"), q}});
    }
    // Queries on the same field are OR-ed by the API; an empty channel filter means all of ours.
    const QStringList chans = channels.isEmpty() ? availableChannels() : channels;
    for (const QString &c : chans)
        queries.append(QJsonObject{{QStringLiteral("fields"), QJsonArray{QStringLiteral("channel")}},
                                   {QStringLiteral("query"), c}});
    QJsonObject body{
        {QStringLiteral("queries"), queries},
        {QStringLiteral("sortBy"), QStringLiteral("timestamp")},
        {QStringLiteral("sortOrder"), QStringLiteral("desc")},
        // Entries dated after now: shows online before their TV date (ZDF, NDR, ARTE put
        // hundreds up to weeks ahead) and stray ones years ahead (2030 seen on 2026-12-30).
        // The search asks for them; the newest list only if its filter says so: they would
        // sit on top of it.
        {QStringLiteral("future"), future},
        {QStringLiteral("offset"), offset},
        {QStringLiteral("size"), size},
        {QStringLiteral("duration_min"), qMax(0, minMinutes) * 60},
    };
    if (maxMinutes > 0)
        body.insert(QStringLiteral("duration_max"), maxMinutes * 60);
    return body;
}

void MediathekModel::setQuery(const QString &q)
{
    if (q == m_query)
        return;
    m_query = q;
    emit queryChanged();
}

void MediathekModel::setChannels(const QStringList &c)
{
    if (c == m_channels)
        return;
    m_channels = c;
    emit channelsChanged();
}

void MediathekModel::setMinDuration(int m)
{
    if (m == m_minDuration)
        return;
    m_minDuration = m;
    emit durationChanged();
}

void MediathekModel::setMaxDuration(int m)
{
    if (m == m_maxDuration)
        return;
    m_maxDuration = m;
    emit durationChanged();
}

void MediathekModel::setFuture(bool f)
{
    if (f == m_future)
        return;
    m_future = f;
    emit futureChanged();
}

void MediathekModel::reload()
{
    ++m_generation;
    if (m_reply) {
        m_reply->disconnect(this);
        m_reply->abort();
        m_reply->deleteLater();
        m_reply = nullptr;
    }
    beginResetModel();
    m_shows.clear();
    m_total = 0;
    endResetModel();
    emit countChanged();
    m_error.clear();
    request(0);
}

void MediathekModel::loadMore()
{
    if (loading() || !canLoadMore())
        return;
    request(m_shows.size());
}

void MediathekModel::request(int offset)
{
    QNetworkRequest req = Http::request(QUrl(QString::fromLatin1(endpoint)));
    // The API wants the JSON body as text/plain (as Zapp sends it).
    req.setHeader(QNetworkRequest::ContentTypeHeader, QStringLiteral("text/plain"));
    const QByteArray body = QJsonDocument(requestBody(m_query, m_channels, m_minDuration, m_maxDuration, offset, pageSize, m_future))
                                .toJson(QJsonDocument::Compact);
    QNetworkReply *reply = Http::manager()->post(req, body);
    Http::setTimeout(reply, 20000);
    m_reply = reply;
    const int generation = m_generation;
    emit stateChanged();
    connect(reply, &QNetworkReply::finished, this, [this, reply, generation]() {
        reply->deleteLater();
        if (generation != m_generation)
            return;
        m_reply = nullptr;
        const QJsonObject answer = QJsonDocument::fromJson(reply->readAll()).object();
        const QString apiError = answer.value(QStringLiteral("err")).toString();
        if (reply->error() != QNetworkReply::NoError || !apiError.isEmpty() || !answer.contains(QStringLiteral("result"))) {
            m_error = reply->error() != QNetworkReply::NoError ? reply->errorString()
                                                                : (apiError.isEmpty() ? QStringLiteral("invalid answer") : apiError);
            emit stateChanged();
            return;
        }
        const QJsonObject result = answer.value(QStringLiteral("result")).toObject();
        const QJsonArray results = result.value(QStringLiteral("results")).toArray();
        m_total = result.value(QStringLiteral("queryInfo")).toObject().value(QStringLiteral("totalResults")).toInt();
        if (!results.isEmpty()) {
            beginInsertRows(QModelIndex(), m_shows.size(), m_shows.size() + results.size() - 1);
            for (const QJsonValue &v : results)
                m_shows.append(ShowUtil::fromApi(v.toObject()));
            endInsertRows();
            emit countChanged();
        } else {
            m_total = m_shows.size();
        }
        emit stateChanged();
    });
}

int MediathekModel::rowCount(const QModelIndex &parent) const
{
    return parent.isValid() ? 0 : m_shows.size();
}

QVariant MediathekModel::data(const QModelIndex &index, int role) const
{
    if (!index.isValid() || index.row() >= m_shows.size())
        return QVariant();
    const QVariantMap &s = m_shows.at(index.row());
    switch (role) {
    case ShowRole: return s;
    case IdRole: return s.value(QStringLiteral("id"));
    case TopicRole: return s.value(QStringLiteral("topic"));
    case TitleRole: return s.value(QStringLiteral("title"));
    case DescriptionRole: return s.value(QStringLiteral("description"));
    case ChannelRole: return s.value(QStringLiteral("channel"));
    case TimestampRole: return s.value(QStringLiteral("timestamp"));
    case DurationRole: return s.value(QStringLiteral("duration"));
    case DayRole:
        return QDateTime::fromMSecsSinceEpoch(s.value(QStringLiteral("timestamp")).toLongLong() * 1000)
            .toLocalTime().date().toString(Qt::ISODate);
    }
    return QVariant();
}

QHash<int, QByteArray> MediathekModel::roleNames() const
{
    return {
        {ShowRole, "show"}, {IdRole, "showId"}, {TopicRole, "topic"}, {TitleRole, "title"},
        {DescriptionRole, "description"}, {ChannelRole, "channel"}, {TimestampRole, "timestamp"},
        {DurationRole, "duration"}, {DayRole, "day"},
    };
}

QVariantMap MediathekModel::get(int row) const
{
    return row >= 0 && row < m_shows.size() ? m_shows.at(row) : QVariantMap();
}
