// SPDX-License-Identifier: GPL-3.0-only
#include "subtitles.h"

#include "http.h"

#include <QFile>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QRegularExpression>
#include <QStringList>
#include <QUrl>
#include <QXmlStreamReader>
#include <algorithm>

namespace Subtitles {

qint64 parseTime(const QString &input, double frameRate, double tickRate)
{
    const QString s = input.trimmed();
    if (s.isEmpty())
        return -1;
    static const QRegularExpression clock(
        QStringLiteral("^(?:(\\d+):)?(\\d{1,2}):(\\d{1,2})(?:([.,])(\\d+)|:(\\d+(?:\\.\\d+)?))?$"));
    auto m = clock.match(s);
    if (m.hasMatch()) {
        const qint64 h = m.captured(1).toLongLong();
        const qint64 min = m.captured(2).toLongLong();
        const qint64 sec = m.captured(3).toLongLong();
        qint64 ms = ((h * 60 + min) * 60 + sec) * 1000;
        if (!m.captured(5).isEmpty())
            ms += qRound(QStringLiteral("0.%1").arg(m.captured(5)).toDouble() * 1000);
        else if (!m.captured(6).isEmpty())
            ms += qRound(m.captured(6).toDouble() / (frameRate > 0 ? frameRate : 25.0) * 1000);
        return ms;
    }
    static const QRegularExpression offset(QStringLiteral("^(\\d+(?:\\.\\d+)?)(h|m|s|ms|f|t)$"));
    m = offset.match(s);
    if (m.hasMatch()) {
        const double v = m.captured(1).toDouble();
        const QString unit = m.captured(2);
        if (unit == QLatin1String("h"))
            return qRound64(v * 3600000);
        if (unit == QLatin1String("m"))
            return qRound64(v * 60000);
        if (unit == QLatin1String("s"))
            return qRound64(v * 1000);
        if (unit == QLatin1String("ms"))
            return qRound64(v);
        if (unit == QLatin1String("f"))
            return qRound64(v / (frameRate > 0 ? frameRate : 25.0) * 1000);
        if (unit == QLatin1String("t"))
            return tickRate > 0 ? qRound64(v / tickRate * 1000) : -1;
    }
    return -1;
}

namespace {

QString tidy(QString text)
{
    QStringList lines = text.split(QLatin1Char('\n'));
    for (QString &l : lines)
        l = l.simplified();
    lines.removeAll(QString());
    return lines.join(QLatin1Char('\n'));
}

// Broadcasters often start their timecode at 10:00:00 (EBU tape convention); Mediathek videos
// start at 0. Shift everything when the first cue starts after 9:59:00.
void removeTapeOffset(QVector<Cue> &cues)
{
    if (cues.isEmpty())
        return;
    const qint64 tenHours = 10LL * 3600 * 1000;
    if (cues.first().start >= tenHours - 60000) {
        for (Cue &c : cues) {
            c.start = qMax<qint64>(0, c.start - tenHours);
            c.end = qMax<qint64>(0, c.end - tenHours);
        }
    }
}

void sortCues(QVector<Cue> &cues)
{
    std::stable_sort(cues.begin(), cues.end(), [](const Cue &a, const Cue &b) { return a.start < b.start; });
}

} // namespace

QVector<Cue> parseTtml(const QByteArray &data)
{
    QVector<Cue> cues;
    QXmlStreamReader xml(data);
    double frameRate = 25.0;
    double tickRate = 0.0;
    int depthInP = 0;
    Cue current;
    while (!xml.atEnd()) {
        xml.readNext();
        if (xml.isStartElement()) {
            const QStringRef name = xml.name();
            if (name == QLatin1String("tt")) {
                for (const QXmlStreamAttribute &a : xml.attributes()) {
                    if (a.name() == QLatin1String("frameRate"))
                        frameRate = a.value().toDouble();
                    else if (a.name() == QLatin1String("tickRate"))
                        tickRate = a.value().toDouble();
                }
                if (tickRate <= 0)
                    tickRate = frameRate > 0 ? frameRate : 1;
            } else if (name == QLatin1String("p") && depthInP == 0) {
                const auto attrs = xml.attributes();
                current = Cue();
                current.start = parseTime(attrs.value(QStringLiteral("begin")).toString(), frameRate, tickRate);
                current.end = parseTime(attrs.value(QStringLiteral("end")).toString(), frameRate, tickRate);
                if (current.end < 0) {
                    const qint64 dur = parseTime(attrs.value(QStringLiteral("dur")).toString(), frameRate, tickRate);
                    if (dur >= 0 && current.start >= 0)
                        current.end = current.start + dur;
                }
                depthInP = 1;
            } else if (depthInP > 0) {
                ++depthInP;
                if (name == QLatin1String("br"))
                    current.text += QLatin1Char('\n');
            }
        } else if (xml.isEndElement()) {
            if (depthInP == 1 && xml.name() == QLatin1String("p")) {
                current.text = tidy(current.text);
                if (current.start >= 0 && current.end > current.start && !current.text.isEmpty())
                    cues.append(current);
                depthInP = 0;
            } else if (depthInP > 1) {
                --depthInP;
            }
        } else if (xml.isCharacters() && depthInP > 0) {
            // Line breaks inside the XML source are layout, not text.
            QString t = xml.text().toString();
            t.replace(QLatin1Char('\n'), QLatin1Char(' '));
            current.text += t;
        }
    }
    sortCues(cues);
    removeTapeOffset(cues);
    return cues;
}

QVector<Cue> parseVtt(const QByteArray &data)
{
    QVector<Cue> cues;
    const QStringList lines = QString::fromUtf8(data).split(QRegularExpression(QStringLiteral("\r?\n")));
    static const QRegularExpression timing(QStringLiteral("^\\s*(\\S+)\\s+-->\\s+(\\S+)"));
    static const QRegularExpression tags(QStringLiteral("<[^>]*>"));
    for (int i = 0; i < lines.size(); ++i) {
        const auto m = timing.match(lines.at(i));
        if (!m.hasMatch())
            continue;
        Cue c;
        c.start = parseTime(m.captured(1));
        c.end = parseTime(m.captured(2));
        QStringList text;
        for (++i; i < lines.size() && !lines.at(i).trimmed().isEmpty(); ++i) {
            QString l = lines.at(i);
            l.remove(tags);
            l.replace(QLatin1String("&amp;"), QLatin1String("&"))
                .replace(QLatin1String("&lt;"), QLatin1String("<"))
                .replace(QLatin1String("&gt;"), QLatin1String(">"))
                .replace(QLatin1String("&nbsp;"), QLatin1String(" "));
            text << l;
        }
        c.text = tidy(text.join(QLatin1Char('\n')));
        if (c.start >= 0 && c.end > c.start && !c.text.isEmpty())
            cues.append(c);
    }
    sortCues(cues);
    return cues;
}

QVector<Cue> parse(const QByteArray &data)
{
    const QByteArray head = data.left(512).trimmed();
    if (head.startsWith("WEBVTT") || head.startsWith("\xEF\xBB\xBFWEBVTT"))
        return parseVtt(data);
    if (head.startsWith('<'))
        return parseTtml(data);
    // SRT looks like VTT without the header (comma decimals are accepted).
    return parseVtt(data);
}

} // namespace Subtitles

SubtitleTrack::SubtitleTrack(QObject *parent)
    : QObject(parent)
{
}

void SubtitleTrack::setSource(const QString &source)
{
    if (source == m_source)
        return;
    m_source = source;
    emit sourceChanged();
    if (m_reply) {
        m_reply->disconnect(this);
        m_reply->abort();
        m_reply->deleteLater();
    }
    m_cues.clear();
    m_failed = false;
    m_loading = false;
    updateText();
    if (source.isEmpty()) {
        emit stateChanged();
        return;
    }
    const QUrl url = QUrl::fromUserInput(source);
    if (url.isLocalFile()) {
        QFile f(url.toLocalFile());
        if (f.open(QIODevice::ReadOnly))
            load(f.readAll());
        else
            m_failed = true;
        emit stateChanged();
        return;
    }
    m_loading = true;
    emit stateChanged();
    QNetworkReply *reply = Http::manager()->get(Http::request(url));
    Http::setTimeout(reply, 15000);
    m_reply = reply;
    connect(reply, &QNetworkReply::finished, this, [this, reply]() {
        reply->deleteLater();
        m_loading = false;
        if (reply->error() == QNetworkReply::NoError)
            load(reply->readAll());
        else
            m_failed = true;
        emit stateChanged();
    });
}

void SubtitleTrack::load(const QByteArray &data)
{
    m_cues = Subtitles::parse(data);
    m_failed = m_cues.isEmpty();
    updateText();
}

void SubtitleTrack::setPosition(qint64 ms)
{
    if (ms == m_position)
        return;
    m_position = ms;
    emit positionChanged();
    updateText();
}

void SubtitleTrack::updateText()
{
    QString text;
    // Last cue that starts at or before the position; overlapping cues are joined.
    auto it = std::upper_bound(m_cues.constBegin(), m_cues.constEnd(), m_position,
                               [](qint64 pos, const Subtitles::Cue &c) { return pos < c.start; });
    QStringList parts;
    for (int back = 0; it != m_cues.constBegin() && back < 4; ++back) {
        --it;
        if (it->end > m_position)
            parts.prepend(it->text);
    }
    text = parts.join(QLatin1Char('\n'));
    if (text != m_text) {
        m_text = text;
        emit textChanged();
    }
}
