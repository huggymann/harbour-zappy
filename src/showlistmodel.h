// SPDX-License-Identifier: GPL-3.0-only
// One of the personal lists (bookmarks, continue watching, downloads), kept in step with the
// database. Rows are updated in place when only their state changes (download progress).
#ifndef ZAPPY_SHOWLISTMODEL_H
#define ZAPPY_SHOWLISTMODEL_H

#include <QAbstractListModel>
#include <QPointer>
#include <QVariantList>

#include "database.h"

class QTimer;

class ShowListModel : public QAbstractListModel
{
    Q_OBJECT
    Q_PROPERTY(Database *database READ database WRITE setDatabase NOTIFY databaseChanged)
    Q_PROPERTY(QString list READ list WRITE setList NOTIFY listChanged)
    Q_PROPERTY(int limit READ limit WRITE setLimit NOTIFY limitChanged)
    Q_PROPERTY(int count READ count NOTIFY countChanged)
public:
    enum Role { ShowRole = Qt::UserRole + 1, StateRole, IdRole, TitleRole, TopicRole, ChannelRole };

    explicit ShowListModel(QObject *parent = nullptr);

    int rowCount(const QModelIndex &parent = QModelIndex()) const override;
    QVariant data(const QModelIndex &index, int role) const override;
    QHash<int, QByteArray> roleNames() const override;

    Database *database() const { return m_db; }
    void setDatabase(Database *db);
    QString list() const { return m_list; }
    void setList(const QString &list);
    int limit() const { return m_limit; }
    void setLimit(int limit);
    int count() const { return m_rows.size(); }

    Q_INVOKABLE QVariantMap get(int row) const;
    Q_INVOKABLE void reload();

signals:
    void databaseChanged();
    void listChanged();
    void limitChanged();
    void countChanged();

private:
    QPointer<Database> m_db;
    QString m_list;
    int m_limit = -1;
    QVariantList m_rows;
    QTimer *m_pending;
};

#endif
