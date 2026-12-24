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

QString liveStartUri(const QByteArray &media)
{
    QStringList uris;
    for (const QByteArray &raw : media.split('\n')) {
        const QByteArray line = raw.trimmed();
        if (!line.isEmpty() && !line.startsWith('#'))
            uris << QString::fromUtf8(line);
    }
    return uris.size() >= 3 ? uris.at(uris.size() - 3) : (uris.isEmpty() ? QString() : uris.first());
}

qint64 segmentClock(const QByteArray &head)
{
    const auto *d = reinterpret_cast<const unsigned char *>(head.constData());
    const int size = head.size();
    if (size >= 188 && d[0] == 0x47) {
        for (int i = 0; i + 188 <= size; i += 188) {
            const unsigned char *p = d + i;
            if (p[0] != 0x47)
                return -1;
            const int afc = (p[3] >> 4) & 3;
            // Adaptation field with the PCR flag.
            if ((afc == 2 || afc == 3) && p[4] >= 7 && (p[5] & 0x10)) {
                return (qint64(p[6]) << 25) | (qint64(p[7]) << 17) | (qint64(p[8]) << 9)
                        | (qint64(p[9]) << 1) | (p[10] >> 7);
            }
        }
        return -1;
    }
    static const QByteArray owner("com.apple.streaming.transportStreamTimestamp");
    const int at = head.indexOf(owner);
    if (at < 0 || at + owner.size() + 9 > size)
        return -1;
    const unsigned char *t = d + at + owner.size() + 1; // after the owner's terminating 0
    qint64 v = 0;
    for (int i = 0; i < 8; ++i)
        v = (v << 8) | t[i];
    return v & ((qint64(1) << 33) - 1);
}

int audioDelayMs(const QByteArray &videoHead, const QByteArray &audioHead)
{
    const qint64 v = segmentClock(videoHead);
    const qint64 a = segmentClock(audioHead);
    if (v < 0 || a < 0)
        return 0;
    const qint64 wrap = qint64(1) << 33;
    qint64 diff = (a - v) % wrap;
    if (diff > wrap / 2)
        diff -= wrap;
    else if (diff < -wrap / 2)
        diff += wrap;
    const qint64 ms = diff / 90;
    return qAbs(ms) > 10000 ? 0 : int(ms);
}

bool isLive(const QByteArray &media)
{
    return !media.contains("#EXT-X-ENDLIST");
}

int targetDuration(const QByteArray &media)
{
    const QRegularExpression re(QStringLiteral("#EXT-X-TARGETDURATION:\\s*(\\d+)"));
    const auto m = re.match(QString::fromUtf8(media));
    return m.hasMatch() ? m.captured(1).toInt() : 0;
}

namespace {
QDateTime programDate(const QString &line)
{
    QDateTime t = QDateTime::fromString(line.mid(line.indexOf(QLatin1Char(':')) + 1).trimmed(), Qt::ISODate);
    return t.isValid() ? t.toUTC() : t;
}
} // namespace

QDateTime liveEdge(const QByteArray &media)
{
    QDateTime start;
    double duration = 0;
    const QStringList lines = QString::fromUtf8(media).split(QRegularExpression(QStringLiteral("\r?\n")));
    for (const QString &raw : lines) {
        const QString line = raw.trimmed();
        if (line.startsWith(QLatin1String("#EXT-X-PROGRAM-DATE-TIME:"))) {
            start = programDate(line);
            duration = 0;
        } else if (line.startsWith(QLatin1String("#EXTINF:"))) {
            duration += line.mid(8).section(QLatin1Char(','), 0, 0).toDouble();
        }
    }
    return start.isValid() ? start.addMSecs(qRound64(duration * 1000)) : QDateTime();
}

QByteArray window(const QByteArray &media, const QUrl &base, double keepSeconds, double dropSeconds,
                  int minSegments, const QDateTime &endBefore)
{
    struct Segment {
        QStringList tags;
        QString uri;
        double duration = 0;
        bool discontinuity = false;
        QString key; // the EXT-X-KEY / EXT-X-MAP in force for this segment
        QString map;
        QDateTime start;
    };
    // Tags of the playlist as a whole; every other tag belongs to the segment after it.
    static const QStringList headerTags {
        QStringLiteral("#EXTM3U"), QStringLiteral("#EXT-X-VERSION"), QStringLiteral("#EXT-X-TARGETDURATION"),
        QStringLiteral("#EXT-X-PLAYLIST-TYPE"), QStringLiteral("#EXT-X-INDEPENDENT-SEGMENTS"),
        QStringLiteral("#EXT-X-START"), QStringLiteral("#EXT-X-ALLOW-CACHE"),
        QStringLiteral("#EXT-X-SERVER-CONTROL"), QStringLiteral("#EXT-X-PART-INF"),
    };
    auto tagName = [](const QString &line) {
        const int colon = line.indexOf(QLatin1Char(':'));
        return colon < 0 ? line : line.left(colon);
    };

    QStringList header;
    qint64 sequence = 0;
    qint64 discontinuitySequence = 0;
    QList<Segment> segments;
    Segment pending;
    QString key;
    QString map;
    QDateTime next; // start of the next segment, from the last date and the durations since
    const QStringList lines = QString::fromUtf8(media).split(QRegularExpression(QStringLiteral("\r?\n")));
    for (const QString &raw : lines) {
        const QString line = raw.trimmed();
        if (line.isEmpty())
            continue;
        if (!line.startsWith(QLatin1Char('#'))) {
            pending.uri = absolute(base, line);
            pending.key = key;
            pending.map = map;
            if (!pending.start.isValid() && next.isValid())
                pending.start = next;
            if (pending.start.isValid())
                next = pending.start.addMSecs(qRound64(pending.duration * 1000));
            segments.append(pending);
            pending = Segment();
            continue;
        }
        const QString name = tagName(line);
        if (name == QLatin1String("#EXT-X-MEDIA-SEQUENCE")) {
            sequence = line.mid(name.size() + 1).toLongLong();
        } else if (name == QLatin1String("#EXT-X-DISCONTINUITY-SEQUENCE")) {
            discontinuitySequence = line.mid(name.size() + 1).toLongLong();
        } else if (name == QLatin1String("#EXT-X-ENDLIST")) {
            continue; // only live playlists are cut
        } else if (headerTags.contains(name)) {
            if (segments.isEmpty() && pending.tags.isEmpty())
                header << line;
        } else if (name == QLatin1String("#EXT-X-KEY")) {
            key = absolutizeUriAttribute(line, base);
        } else if (name == QLatin1String("#EXT-X-MAP")) {
            map = absolutizeUriAttribute(line, base);
        } else {
            if (name == QLatin1String("#EXTINF"))
                pending.duration = line.mid(name.size() + 1).section(QLatin1Char(','), 0, 0).toDouble();
            else if (name == QLatin1String("#EXT-X-DISCONTINUITY"))
                pending.discontinuity = true;
            else if (name == QLatin1String("#EXT-X-PROGRAM-DATE-TIME"))
                pending.start = programDate(line);
            pending.tags << line;
        }
    }
    if (segments.isEmpty())
        return QByteArray();

    // Newest segments to leave out, then how many of the rest to keep.
    int end = segments.size();
    if (endBefore.isValid() && segments.last().start.isValid()) {
        while (end > minSegments && segments.at(end - 1).start.isValid() && segments.at(end - 1).start >= endBefore)
            --end;
    } else {
        double dropped = 0;
        while (end > minSegments && dropped + segments.at(end - 1).duration <= dropSeconds) {
            dropped += segments.at(end - 1).duration;
            --end;
        }
    }
    int first = end;
    double kept = 0;
    while (first > 0 && (kept < keepSeconds || end - first < minSegments)) {
        --first;
        kept += segments.at(first).duration;
    }

    qint64 discontinuities = discontinuitySequence;
    for (int i = 0; i <= first; ++i) {
        if (segments.at(i).discontinuity)
            ++discontinuities;
    }

    QStringList out;
    if (header.isEmpty() || header.first() != QLatin1String("#EXTM3U"))
        out << QStringLiteral("#EXTM3U");
    out << header;
    out << QStringLiteral("#EXT-X-MEDIA-SEQUENCE:%1").arg(sequence + first);
    if (discontinuities > 0)
        out << QStringLiteral("#EXT-X-DISCONTINUITY-SEQUENCE:%1").arg(discontinuities);
    QString currentKey;
    QString currentMap;
    for (int i = first; i < end; ++i) {
        const Segment &seg = segments.at(i);
        if (seg.key != currentKey) {
            if (!seg.key.isEmpty())
                out << seg.key;
            currentKey = seg.key;
        }
        if (seg.map != currentMap) {
            if (!seg.map.isEmpty())
                out << seg.map;
            currentMap = seg.map;
        }
        for (const QString &tag : seg.tags) {
            // The first segment's discontinuity is counted in the sequence above.
            if (i == first && tag == QLatin1String("#EXT-X-DISCONTINUITY"))
                continue;
            out << tag;
        }
        out << seg.uri;
    }
    return out.join(QLatin1Char('\n')).toUtf8() + '\n';
}

} // namespace Hls
