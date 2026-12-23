// SPDX-License-Identifier: GPL-3.0-only
// Subtitles of Mediathek shows: TTML / EBU-TT-D (ARD, ZDF, …) and WebVTT, parsed into cues;
// SubtitleTrack gives QML the text for the player position (QtMultimedia 5.6 has no subtitles).
#ifndef ZAPPY_SUBTITLES_H
#define ZAPPY_SUBTITLES_H

#include <QByteArray>
#include <QObject>
#include <QPointer>
#include <QVector>

class QNetworkReply;

namespace Subtitles {

struct Cue {
    qint64 start = 0; // ms
    qint64 end = 0;
    QString text;
};

QVector<Cue> parse(const QByteArray &data);
QVector<Cue> parseTtml(const QByteArray &data);
QVector<Cue> parseVtt(const QByteArray &data);
// "00:01:02.500", "00:01:02:12" (frames), "62.5s", "62500ms", "1234t" (ticks) → ms; -1 if unknown.
qint64 parseTime(const QString &s, double frameRate = 25.0, double tickRate = 0.0);

} // namespace Subtitles

class SubtitleTrack : public QObject
{
    Q_OBJECT
    Q_PROPERTY(QString source READ source WRITE setSource NOTIFY sourceChanged)
    Q_PROPERTY(qint64 position READ position WRITE setPosition NOTIFY positionChanged)
    Q_PROPERTY(QString text READ text NOTIFY textChanged)
    Q_PROPERTY(bool loading READ loading NOTIFY stateChanged)
    Q_PROPERTY(bool available READ available NOTIFY stateChanged)
    Q_PROPERTY(bool failed READ failed NOTIFY stateChanged)
public:
    explicit SubtitleTrack(QObject *parent = nullptr);

    QString source() const { return m_source; }
    void setSource(const QString &source);
    qint64 position() const { return m_position; }
    void setPosition(qint64 ms);
    QString text() const { return m_text; }
    bool loading() const { return m_loading; }
    bool available() const { return !m_cues.isEmpty(); }
    bool failed() const { return m_failed; }

signals:
    void sourceChanged();
    void positionChanged();
    void textChanged();
    void stateChanged();

private:
    void load(const QByteArray &data);
    void updateText();

    QString m_source;
    qint64 m_position = 0;
    QString m_text;
    bool m_loading = false;
    bool m_failed = false;
    QVector<Subtitles::Cue> m_cues;
    QPointer<QNetworkReply> m_reply;
};

#endif
