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

    // One audio rendition per group: the DEFAULT one (else the first). QtMultimedia's playbin
    // gets the legacy hlsdemux, which exposes every rendition as its own stream; the unlinked
    // extra ones ("Klare Sprache", "Audiodeskription") stop playback with a stream error.
    QStringList media;
    QStringList groups;
    for (int pass = 0; pass < 2; ++pass) {
        for (const QString &line : audio) {
            const QString group = attribute(line, QStringLiteral("GROUP-ID"));
            const bool isDefault = attribute(line, QStringLiteral("DEFAULT")) == QLatin1String("YES");
            if (groups.contains(group) || (pass == 0 && !isDefault))
                continue;
            groups << group;
            media << absolutizeUriAttribute(line, base);
        }
    }

    QList<Entry> kept;
    if (maxHeight > 0) {
        for (const Entry &e : entries) {
            // Variants without a resolution (audio-only or unknown) only stay without a cap.
            if (e.height > 0 && e.height <= maxHeight)
                kept.append(e);
        }
        if (kept.isEmpty()) {
            int smallest = -1;
            for (const Entry &e : entries)
                if (e.height > 0 && (smallest < 0 || e.height < smallest))
                    smallest = e.height;
            for (const Entry &e : entries)
                if (e.height == smallest || smallest < 0)
                    kept.append(e);
        }
    } else {
        kept = entries;
    }

    QStringList out;
    if (header.isEmpty() || header.first() != QLatin1String("#EXTM3U"))
        out << QStringLiteral("#EXTM3U");
    out << header << media;
    for (const Entry &e : kept)
        out << e.info << e.uri;
    return out.join(QLatin1Char('\n')).toUtf8() + '\n';
}

} // namespace Hls
