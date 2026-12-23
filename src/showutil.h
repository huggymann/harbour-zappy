// SPDX-License-Identifier: GPL-3.0-only
// A Mediathek show as QML sees it: a QVariantMap with fixed keys (see fromApi()).
#ifndef ZAPPY_SHOWUTIL_H
#define ZAPPY_SHOWUTIL_H

#include <QJsonObject>
#include <QString>
#include <QStringList>
#include <QVariantMap>

namespace ShowUtil {

// Keys: id, topic, title, description, channel, timestamp (s, UTC), duration (s), size (bytes),
// website, subtitle, videoLow, video, videoHd.
QVariantMap fromApi(const QJsonObject &o);
// "low", "medium", "high" → URL, falling back to the next available one.
QString videoUrl(const QVariantMap &show, const QString &quality);
// The best quality not above maxHeight (0 = best): "high", "medium" or "low".
QString qualityForCap(const QVariantMap &show, int maxHeight);
bool isDownloadable(const QString &url);
// The qualities ("high", "medium", "low") whose own file can be downloaded, best first.
QStringList downloadQualities(const QVariantMap &show);
// preferred if it can be downloaded, else the next lower one, else the next higher one;
// "" if nothing can be downloaded.
QString downloadQuality(const QVariantMap &show, const QString &preferred);
// The URL of exactly that quality ("" if the show has none).
QString exactVideoUrl(const QVariantMap &show, const QString &quality);
// "<topic> - <title> (<quality>)" without characters file systems or players dislike.
QString fileBaseName(const QVariantMap &show, const QString &quality);

} // namespace ShowUtil

#endif
