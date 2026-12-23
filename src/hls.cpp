// SPDX-License-Identifier: GPL-3.0-only
#include "hls.h"

#include <QRegularExpression>
#include <QStringList>

namespace {

QString attribute(const QString &line, const QString &name)
{
    // NAME=value or NAME="value", attributes separated by commas outside quotes.
    const QRegularExpression re(QStringLiteral("(?:^|[:,])%1=(\"[^\"]*\"|[^,]*)").arg(name));
    const auto m = re.match(line);
    if (!m.hasMatch())
        return QString();
    QString v = m.captured(1);
    if (v.startsWith(QLatin1Char('"')) && v.endsWith(QLatin1Char('"')) && v.size() >= 2)
        v = v.mid(1, v.size() - 2);
    return v;
}

void parseResolution(const QString &res, int *w, int *h)
{
    const int x = res.indexOf(QLatin1Char('x'));
    if (x > 0) {
        *w = res.left(x).toInt();
        *h = res.mid(x + 1).toInt();
    }
}

QString absolute(const QUrl &base, const QString &uri)
{
    return base.resolved(QUrl(uri.trimmed())).toString();
}

QString absolutizeUriAttribute(const QString &line, const QUrl &base)
{
    const QRegularExpression re(QStringLiteral("URI=\"([^\"]*)\""));
    const auto m = re.match(line);
    if (!m.hasMatch())
        return line;
    QString out = line;
    out.replace(m.capturedStart(1), m.capturedLength(1), absolute(base, m.captured(1)));
    return out;
}

QString removeAttribute(QString line, const QString &name)
{
    const QRegularExpression re(QStringLiteral(",%1=(\"[^\"]*\"|[^,]*)").arg(name));
    line.remove(re);
    return line;
}

struct Entry {
    QString info;
    QString uri;
    int height = 0;
    qint64 bandwidth = 0;
};

} // namespace

namespace Hls {

bool isMaster(const QByteArray &playlist)
{
    return playlist.contains("#EXT-X-STREAM-INF");
}

QList<Variant> variants(const QByteArray &playlist, const QUrl &base)
{
    QList<Variant> out;
    const QStringList lines = QString::fromUtf8(playlist).split(QRegularExpression(QStringLiteral("\r?\n")));
    for (int i = 0; i < lines.size(); ++i) {
        const QString line = lines.at(i).trimmed();
        if (!line.startsWith(QLatin1String("#EXT-X-STREAM-INF:")))
            continue;
        Variant v;
        v.bandwidth = attribute(line, QStringLiteral("BANDWIDTH")).toLongLong();
        parseResolution(attribute(line, QStringLiteral("RESOLUTION")), &v.width, &v.height);
        for (int j = i + 1; j < lines.size(); ++j) {
            const QString next = lines.at(j).trimmed();
            if (next.isEmpty() || next.startsWith(QLatin1Char('#')))
                continue;
            v.url = QUrl(absolute(base, next));
            i = j;
            break;
        }
        if (v.url.isValid() && !v.url.isEmpty())
            out.append(v);
    }
    return out;
}

QByteArray capped(const QByteArray &playlist, const QUrl &base, int maxHeight)
{
    const QStringList lines = QString::fromUtf8(playlist).split(QRegularExpression(QStringLiteral("\r?\n")));
    QStringList header;
    QStringList audio;
    QList<Entry> entries;
    for (int i = 0; i < lines.size(); ++i) {
        const QString line = lines.at(i).trimmed();
        if (line.isEmpty())
            continue;
        if (line.startsWith(QLatin1String("#EXT-X-STREAM-INF:"))) {
            Entry e;
            int w = 0;
            parseResolution(attribute(line, QStringLiteral("RESOLUTION")), &w, &e.height);
            e.bandwidth = attribute(line, QStringLiteral("BANDWIDTH")).toLongLong();
            // Subtitles are shown by Zappy itself (or not at all for live), never by GStreamer.
            e.info = removeAttribute(line, QStringLiteral("SUBTITLES"));
            for (int j = i + 1; j < lines.size(); ++j) {
                const QString next = lines.at(j).trimmed();
                if (next.isEmpty() || next.startsWith(QLatin1Char('#')))
                    continue;
                e.uri = absolute(base, next);
                i = j;
                break;
            }
            if (!e.uri.isEmpty())
                entries.append(e);
        } else if (line.startsWith(QLatin1String("#EXT-X-MEDIA:"))) {
            if (attribute(line, QStringLiteral("TYPE")) == QLatin1String("AUDIO"))
                audio.append(line);
        } else if (line.startsWith(QLatin1String("#EXT-X-I-FRAME-STREAM-INF"))
                   || line.startsWith(QLatin1String("#EXT-X-SESSION"))) {
            continue;
        } else if (line.startsWith(QLatin1Char('#'))) {
            header.append(line);
        }
    }
    if (entries.isEmpty())
        return QByteArray();

    // Exactly one variant: the best one within the cap (else the smallest). Adaptive
    // switching changes the resolution mid-stream, which makes droidvdec tear down and
    // rebuild the hardware codec; doing that while frames are still on screen aborts the
    // app inside Android's MediaCodec ("kWhatError:STOPPING following kWhatError:STOPPING").
    auto better = [](const Entry &a, const Entry &b) {
        return a.height != b.height ? a.height > b.height : a.bandwidth > b.bandwidth;
    };
    const Entry *chosen = nullptr;
    for (const Entry &e : entries) {
        const bool fits = maxHeight <= 0 || (e.height > 0 && e.height <= maxHeight);
        if (fits && (!chosen || better(e, *chosen)))
            chosen = &e;
    }
    if (!chosen) {
        for (const Entry &e : entries) {
            if (!chosen || (e.height > 0 && (chosen->height <= 0 || e.height < chosen->height))
                || (e.height == chosen->height && e.bandwidth < chosen->bandwidth))
                chosen = &e;
        }
    }

    // One audio rendition, from the chosen variant's group: the DEFAULT one (else the first).
    // QtMultimedia's playbin gets the legacy hlsdemux, which exposes every rendition as its
    // own stream; unlinked extra ones ("Klare Sprache", "Audiodeskription") stop playback.
    const QString group = attribute(chosen->info, QStringLiteral("AUDIO"));
    QStringList media;
    if (!group.isEmpty()) {
        for (int pass = 0; pass < 2 && media.isEmpty(); ++pass) {
            for (const QString &line : audio) {
                if (attribute(line, QStringLiteral("GROUP-ID")) != group)
                    continue;
                if (pass == 0 && attribute(line, QStringLiteral("DEFAULT")) != QLatin1String("YES"))
                    continue;
                media << absolutizeUriAttribute(line, base);
                break;
            }
        }
    }
    const QList<Entry> kept { *chosen };

    QStringList out;
    if (header.isEmpty() || header.first() != QLatin1String("#EXTM3U"))
        out << QStringLiteral("#EXTM3U");
    out << header << media;
    for (const Entry &e : kept)
        out << e.info << e.uri;
    return out.join(QLatin1Char('\n')).toUtf8() + '\n';
}

} // namespace Hls
