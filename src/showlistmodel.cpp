// SPDX-License-Identifier: GPL-3.0-only
#include "showlistmodel.h"

#include "database.h"

#include <QTimer>

ShowListModel::ShowListModel(QObject *parent)
    : QAbstractListModel(parent)
    , m_pending(new QTimer(this))
{
    // Many changes in a row (download progress, position saves) give one reload.
    m_pending->setSingleShot(true);
    m_pending->setInterval(200);
    connect(m_pending, &QTimer::timeout, this, &ShowListModel::reload);
}

void ShowListModel::setDatabase(Database *db)
{
    if (db == m_db)
        return;
    if (m_db)
        m_db->disconnect(this);
    m_db = db;
    if (m_db)
        connect(m_db, &Database::changed, m_pending, static_cast<void (QTimer::*)()>(&QTimer::start));
    emit databaseChanged();
    reload();
}

void ShowListModel::setList(const QString &list)
{
    if (list == m_list)
        return;
    m_list = list;
    emit listChanged();
    reload();
}

void ShowListModel::setLimit(int limit)
{
    if (limit == m_limit)
        return;
    m_limit = limit;
    emit limitChanged();
    reload();
}

void ShowListModel::reload()
{
    const QVariantList rows = m_db && !m_list.isEmpty() ? m_db->shows(m_list, m_limit) : QVariantList();
    bool sameIds = rows.size() == m_rows.size();
    for (int i = 0; sameIds && i < rows.size(); ++i)
        sameIds = rows.at(i).toMap().value(QStringLiteral("id")) == m_rows.at(i).toMap().value(QStringLiteral("id"));
    if (sameIds) {
        for (int i = 0; i < rows.size(); ++i) {
            if (rows.at(i) != m_rows.at(i)) {
                m_rows[i] = rows.at(i);
                emit dataChanged(index(i), index(i));
            }
        }
        return;
    }
    beginResetModel();
    m_rows = rows;
    endResetModel();
    emit countChanged();
}

int ShowListModel::rowCount(const QModelIndex &parent) const
{
    return parent.isValid() ? 0 : m_rows.size();
}

QVariant ShowListModel::data(const QModelIndex &index, int role) const
{
    if (!index.isValid() || index.row() >= m_rows.size())
        return QVariant();
    const QVariantMap show = m_rows.at(index.row()).toMap();
    switch (role) {
    case ShowRole: {
        QVariantMap s = show;
        s.remove(QStringLiteral("state"));
        return s;
    }
    case StateRole: return show.value(QStringLiteral("state"));
    case IdRole: return show.value(QStringLiteral("id"));
    case TitleRole: return show.value(QStringLiteral("title"));
    case TopicRole: return show.value(QStringLiteral("topic"));
    case ChannelRole: return show.value(QStringLiteral("channel"));
    }
    return QVariant();
}

QHash<int, QByteArray> ShowListModel::roleNames() const
{
    return {{ShowRole, "show"}, {StateRole, "showState"}, {IdRole, "showId"},
            {TitleRole, "title"}, {TopicRole, "topic"}, {ChannelRole, "channel"}};
}

QVariantMap ShowListModel::get(int row) const
{
    if (row < 0 || row >= m_rows.size())
        return QVariantMap();
    QVariantMap s = m_rows.at(row).toMap();
    s.remove(QStringLiteral("state"));
    return s;
}
