// SPDX-License-Identifier: GPL-3.0-only
#include "showutil.h"

#include <QRegularExpression>
#include <QUrl>

namespace ShowUtil {

namespace {
qint64 number(const QJsonValue &v)
{
    // The API sends numbers, sometimes strings ("duration": "5307") or "".
    if (v.isDouble())
        return static_cast<qint64>(v.toDouble());
    return v.toString().toLongLong();
}
} // namespace

QVariantMap fromApi(const QJsonObject &o)
{
    QVariantMap m;
    m.insert(QStringLiteral("id"), o.value(QStringLiteral("id")).toString());
    m.insert(QStringLiteral("topic"), o.value(QStringLiteral("topic")).toString());
    m.insert(QStringLiteral("title"), o.value(QStringLiteral("title")).toString());
    m.insert(QStringLiteral("description"), o.value(QStringLiteral("description")).toString());
    m.insert(QStringLiteral("channel"), o.value(QStringLiteral("channel")).toString());
    m.insert(QStringLiteral("timestamp"), number(o.value(QStringLiteral("timestamp"))));
    m.insert(QStringLiteral("duration"), number(o.value(QStringLiteral("duration"))));
    m.insert(QStringLiteral("size"), number(o.value(QStringLiteral("size"))));
    m.insert(QStringLiteral("website"), o.value(QStringLiteral("url_website")).toString());
    m.insert(QStringLiteral("subtitle"), o.value(QStringLiteral("url_subtitle")).toString());
    m.insert(QStringLiteral("videoLow"), o.value(QStringLiteral("url_video_low")).toString());
    m.insert(QStringLiteral("video"), o.value(QStringLiteral("url_video")).toString());
    m.insert(QStringLiteral("videoHd"), o.value(QStringLiteral("url_video_hd")).toString());
    return m;
}

QString videoUrl(const QVariantMap &show, const QString &quality)
{
    const QString low = show.value(QStringLiteral("videoLow")).toString();
    const QString medium = show.value(QStringLiteral("video")).toString();
    const QString high = show.value(QStringLiteral("videoHd")).toString();
    if (quality == QLatin1String("high"))
        return !high.isEmpty() ? high : medium;
    if (quality == QLatin1String("low"))
        return !low.isEmpty() ? low : medium;
    return !medium.isEmpty() ? medium : (!high.isEmpty() ? high : low);
}

QString qualityForCap(const QVariantMap &show, int maxHeight)
{
    // Typical files: low ≈ 360p, medium ≈ 540–720p, high ≈ 1080p.
    if (maxHeight <= 0 || maxHeight > 720)
        return show.value(QStringLiteral("videoHd")).toString().isEmpty() ? QStringLiteral("medium")
                                                                           : QStringLiteral("high");
    if (maxHeight >= 720)
        return QStringLiteral("medium");
    return show.value(QStringLiteral("videoLow")).toString().isEmpty() ? QStringLiteral("medium")
                                                                         : QStringLiteral("low");
}

bool isDownloadable(const QString &url)
{
    const QString path = QUrl(url).path();
    return !url.isEmpty() && !path.endsWith(QLatin1String(".m3u8")) && !path.endsWith(QLatin1String(".csmil"));
}

QString exactVideoUrl(const QVariantMap &show, const QString &quality)
{
    if (quality == QLatin1String("high"))
        return show.value(QStringLiteral("videoHd")).toString();
    if (quality == QLatin1String("medium"))
        return show.value(QStringLiteral("video")).toString();
    if (quality == QLatin1String("low"))
        return show.value(QStringLiteral("videoLow")).toString();
    return QString();
}

QStringList downloadQualities(const QVariantMap &show)
{
    QStringList out;
    for (const QString &q : { QStringLiteral("high"), QStringLiteral("medium"), QStringLiteral("low") })
        if (isDownloadable(exactVideoUrl(show, q)))
            out << q;
    return out;
}

QString downloadQuality(const QVariantMap &show, const QString &preferred)
{
    const QStringList order { QStringLiteral("high"), QStringLiteral("medium"), QStringLiteral("low") };
    const QStringList available = downloadQualities(show);
    int start = order.indexOf(preferred);
    if (start < 0)
        start = 1;
    for (int i = start; i < order.size(); ++i)
        if (available.contains(order.at(i)))
            return order.at(i);
    for (int i = start - 1; i >= 0; --i)
        if (available.contains(order.at(i)))
            return order.at(i);
    return QString();
}

QString fileBaseName(const QVariantMap &show, const QString &quality)
{
    QString topic = show.value(QStringLiteral("topic")).toString().trimmed();
    QString title = show.value(QStringLiteral("title")).toString().trimmed();
    QString name = topic.isEmpty() || title.startsWith(topic) ? title : topic + QStringLiteral(" - ") + title;
    if (name.isEmpty())
        name = QStringLiteral("Video");
    name.replace(QRegularExpression(QStringLiteral("[\\\\/:*?\"<>|%\\x00-\\x1f]")), QStringLiteral("-"));
    name.replace(QLatin1String("..."), QStringLiteral("…"));
    name = name.simplified();
    while (name.startsWith(QLatin1Char('.')))
        name.remove(0, 1);
    if (name.size() > 120)
        name = name.left(120).trimmed();
    return QStringLiteral("%1 (%2)").arg(name, quality);
}

} // namespace ShowUtil
