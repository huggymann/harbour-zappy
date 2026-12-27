// SPDX-License-Identifier: GPL-3.0-only
// GLib first: Qt's "signals" macro must not see GObject's headers.
#include <glib-object.h>
#include <cstring>

#include "playertuning.h"

#include "http.h"

#include <QDebug>
#include <QDir>
#include <QFile>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QStandardPaths>
#include <QtGlobal>

namespace {

const gint64 Second = 1000000000LL;

struct Config {
    int seconds = 30;       // how much the pipeline may hold ahead of playback
    int startSeconds = 3;   // buffered before playback starts or resumes after running dry
    int megabytes = 48;     // per stream: 30 s of an 8.5 Mbit/s 1080p50 variant need ~32 MB
    // Mediathek files: queue2 in front of the demuxer holds this much; decodebin's multiqueue
    // behind it only vodQueueSeconds, so the bar in the player shows nearly all of it.
    // queue2 keeps its data in a file in the cache (ring buffer), not in memory.
    int vodSeconds = 600;
    int vodMegabytes = 384; // 10 min at ~5 Mbit/s; a 1080p file at ~8 Mbit/s gets ~6 min
    int vodQueueSeconds = 5;
    // The ring buffer keeps what was loaded, so a jump into the loaded part, forward or back,
    // doesn't load again. Larger than the buffer, so some of what played stays too.
    // 0 = off (a jump drops the buffer).
    int vodRingMegabytes = 512;
};

Config config()
{
    Config c;
    bool ok = false;
    int v = qEnvironmentVariableIntValue("ZAPPY_BUFFER_S", &ok);
    if (ok && v > 0)
        c.seconds = v;
    v = qEnvironmentVariableIntValue("ZAPPY_BUFFER_START_S", &ok);
    if (ok && v > 0)
        c.startSeconds = v;
    v = qEnvironmentVariableIntValue("ZAPPY_BUFFER_MB", &ok);
    if (ok && v > 0)
        c.megabytes = v;
    v = qEnvironmentVariableIntValue("ZAPPY_VOD_BUFFER_S", &ok);
    if (ok && v > 0)
        c.vodSeconds = v;
    v = qEnvironmentVariableIntValue("ZAPPY_VOD_BUFFER_MB", &ok);
    if (ok && v > 0)
        c.vodMegabytes = v;
    v = qEnvironmentVariableIntValue("ZAPPY_VOD_RING_MB", &ok);
    if (ok && v >= 0)
        c.vodRingMegabytes = v;
    c.startSeconds = qMin(c.startSeconds, c.seconds);
    return c;
}

bool hasProperty(gpointer object, const char *name)
{
    return g_object_class_find_property(G_OBJECT_GET_CLASS(object), name) != nullptr;
}

GObject *playbin = nullptr; // weak
GObject *queue2 = nullptr;  // weak: the download queue in front of the demuxer, current file
gint64 audioDelay = 0;      // ns
bool vod = false;           // a progressive http(s) file plays (PlayerTuning::setMedia)
guint vodBytes = 0;         // its buffer in bytes, once its size is known; 0 = vodMegabytes
QByteArray ringTemplate;    // queue2's temp file for the ring buffer, in the app's cache

guint64 ringBytes(const Config &c)
{
    return ringTemplate.isEmpty() ? 0 : guint64(c.vodRingMegabytes) << 20;
}

// tsdemux times the picture from the PCR (encoder clock) by default: video ends up at
// segment start + (PTS - PCR), 0.6-2.0 s late on ARD and varying from segment to segment,
// while packed audio is timed from its ID3 PTS. With ignore-pcr tsdemux times from the first
// PTS, like ExoPlayer (Zapp) does for HLS: picture and sound then meet as the broadcaster
// sends them (4-20 ms apart), with no correction. ZAPPY_PCR=1 restores the PCR timing and the
// measured av-offset correction.
bool ignorePcr()
{
    static const bool ignore = !qEnvironmentVariableIsSet("ZAPPY_PCR");
    return ignore;
}

void applyAudioDelay()
{
    // "Positive values make the audio ahead of the video": a delay is negative.
    if (playbin && hasProperty(playbin, "av-offset")) {
        g_object_set(playbin, "av-offset", -audioDelay, NULL);
        gint64 set = 0;
        g_object_get(playbin, "av-offset", &set, NULL);
        qInfo("Audio delay on the player: %lld ms", static_cast<long long>(-set / 1000000));
    }
}

void track(GObject **slot, GObject *object)
{
    if (object == *slot)
        return;
    if (*slot)
        g_object_remove_weak_pointer(*slot, reinterpret_cast<gpointer *>(slot));
    *slot = object;
    if (object)
        g_object_add_weak_pointer(object, reinterpret_cast<gpointer *>(slot));
}

void trackPlaybin(GObject *object)
{
    if (object == playbin)
        return;
    if (playbin)
        g_object_remove_weak_pointer(playbin, reinterpret_cast<gpointer *>(&playbin));
    playbin = object;
    g_object_add_weak_pointer(playbin, reinterpret_cast<gpointer *>(&playbin));
    applyAudioDelay();
}

gboolean elementAdded(GSignalInvocationHint *, guint count, const GValue *params, gpointer)
{
    if (count < 2 || !G_VALUE_HOLDS_OBJECT(&params[1]))
        return TRUE;
    GObject *element = G_OBJECT(g_value_get_object(&params[1]));
    if (!element)
        return TRUE;
    static const Config c = config();
    const char *type = G_OBJECT_TYPE_NAME(element);
    const gint64 duration = c.seconds * Second;
    const gint bytes = c.megabytes * 1024 * 1024;
    // Percent of the full buffer at which playback (re)starts.
    const gint high = qBound(1, c.startSeconds * 100 / c.seconds, 99);

    // Sailfish OS 5.1's Qt uses playbin, which adds a uridecodebin for every source. From 5.2
    // Qt uses playbin3 (sailfishos/qtmultimedia 9d789544), which adds one uridecodebin3 when
    // it is created; that adds a urisourcebin per source.
    if (G_VALUE_HOLDS_OBJECT(&params[0])) {
        GObject *bin = G_OBJECT(g_value_get_object(&params[0]));
        const char *parent = bin ? G_OBJECT_TYPE_NAME(bin) : "";
        if ((std::strcmp(type, "GstURIDecodeBin") == 0 && std::strcmp(parent, "GstPlayBin") == 0)
            || (std::strcmp(type, "GstURIDecodeBin3") == 0 && std::strcmp(parent, "GstPlayBin3") == 0))
            trackPlaybin(bin);
    }
    if (std::strcmp(type, "GstTSDemux") == 0 && ignorePcr() && hasProperty(element, "ignore-pcr"))
        g_object_set(element, "ignore-pcr", TRUE, NULL);
    if (std::strcmp(type, "avdec_h264") == 0 && hasProperty(element, "direct-rendering")
        && !qEnvironmentVariableIsSet("ZAPPY_AVDEC_DR"))
        g_object_set(element, "direct-rendering", FALSE, NULL);
    if (qEnvironmentVariableIsSet("ZAPPY_BUFFER_OFF"))
        return TRUE;

    if (std::strcmp(type, "GstQueue2") == 0 && G_VALUE_HOLDS_OBJECT(&params[0])) {
        GObject *bin = G_OBJECT(g_value_get_object(&params[0]));
        if (bin && (std::strcmp(G_OBJECT_TYPE_NAME(bin), "GstURIDecodeBin") == 0
                    || std::strcmp(G_OBJECT_TYPE_NAME(bin), "GstURISourceBin") == 0))
            track(&queue2, element);
    }
    if (std::strcmp(type, "GstURIDecodeBin") == 0 && hasProperty(element, "buffer-duration")) {
        // Qt doesn't set playbin's BUFFERING flag: without use-buffering decodebin keeps
        // its multiqueue at a few buffers once playing.
        const gint64 d = vod ? c.vodSeconds * Second : duration;
        const gint b = vod ? (vodBytes ? gint(vodBytes) : c.vodMegabytes * 1024 * 1024) : bytes;
        g_object_set(element, "use-buffering", TRUE, "buffer-duration", d, "buffer-size", b, NULL);
        if (hasProperty(element, "ring-buffer-max-size"))
            g_object_set(element, "ring-buffer-max-size", vod ? ringBytes(c) : guint64(0), NULL);
    } else if (std::strcmp(type, "GstURISourceBin") == 0 && hasProperty(element, "ring-buffer-max-size")) {
        // playbin3: uridecodebin3 sets these before it adds the urisourcebin, playbin3 with Qt's
        // flags (no BUFFERING) turns use-buffering off. A Mediathek file then gets a queue2 in
        // front of parsebin only with a ring buffer; it is set up below like uridecodebin's.
        // Without a ring buffer (ZAPPY_VOD_RING_MB=0) the multiqueue behind parsebin buffers.
        // Live streams keep playbin3's setup.
        if (vod) {
            const guint64 ring = ringBytes(c);
            g_object_set(element, "ring-buffer-max-size", ring, NULL);
            if (!ring)
                g_object_set(element, "use-buffering", TRUE,
                             "buffer-duration", static_cast<gint64>(c.vodSeconds * Second),
                             "buffer-size", gint(c.vodMegabytes) << 20, NULL);
        } else {
            g_object_set(element, "ring-buffer-max-size", guint64(0), NULL);
        }
    } else if (std::strcmp(type, "GstDecodeBin") == 0 && hasProperty(element, "max-size-time")) {
        if (vod) {
            // queue2 in front buffers (and reports buffering); the multiqueue only decouples.
            g_object_set(element, "max-size-time", static_cast<guint64>(c.vodQueueSeconds * Second),
                         "max-size-bytes", static_cast<guint>(bytes), NULL);
        } else {
            g_object_set(element, "use-buffering", TRUE, "max-size-time", static_cast<guint64>(duration),
                         "max-size-bytes", static_cast<guint>(bytes), NULL);
            if (hasProperty(element, "high-percent"))
                g_object_set(element, "low-percent", 1, "high-percent", high, NULL);
        }
    } else if (vod && std::strcmp(type, "GstQueue2") == 0 && hasProperty(element, "high-percent")) {
        // uridecodebin's download queue. playbin overwrites uridecodebin's buffer-duration and
        // buffer-size with its own after adding it, so the queue came up with GStreamer's
        // defaults (2 MB): set its limits here. Playback (re)starts at startSeconds.
        // playbin3: urisourcebin's queue2 in front of parsebin (ring buffer), added without
        // buffering; it buffers here as uridecodebin's does.
        const gint vodHigh = qBound(1, c.startSeconds * 100 / c.vodSeconds, 99);
        g_object_set(element, "max-size-time", static_cast<guint64>(c.vodSeconds * Second),
                     "max-size-bytes", vodBytes ? vodBytes : guint(c.vodMegabytes) << 20,
                     "max-size-buffers", 0u, "use-buffering", TRUE, "low-percent", 1,
                     "high-percent", vodHigh, NULL);
        // Ring buffer in a temp file (removed when the queue closes it): queue2 then keeps the
        // ranges it loaded and answers a seek into them itself instead of a new range request.
        if (ringBytes(c) && hasProperty(element, "ring-buffer-max-size")
            && hasProperty(element, "temp-template")) {
            g_object_set(element, "temp-template", ringTemplate.constData(), "temp-remove", TRUE,
                         "ring-buffer-max-size", ringBytes(c), NULL);
            qInfo("Mediathek ring buffer: %d MB in the cache", c.vodRingMegabytes);
        }
    }
    return TRUE; // keep the hook
}

bool installed = false;

} // namespace

PlayerTuning::PlayerTuning(QObject *parent)
    : QObject(parent)
{
}

int PlayerTuning::bufferSeconds() const
{
    return config().seconds;
}

int PlayerTuning::vodSeconds() const
{
    return config().vodSeconds;
}

void PlayerTuning::setMedia(const QString &url, qint64 lengthMs)
{
    const QUrl u(url);
    m_media = u;
    m_length = lengthMs;
    m_size = 0;
    if (m_head) {
        m_head->abort();
        m_head = nullptr;
    }
    const bool http = u.scheme() == QLatin1String("http") || u.scheme() == QLatin1String("https");
    vod = http && !u.path().endsWith(QLatin1String(".m3u8"), Qt::CaseInsensitive);
    if (qEnvironmentVariableIsSet("ZAPPY_BUFFER_OFF"))
        vod = false;
    if (vod && ringTemplate.isEmpty() && config().vodRingMegabytes > 0) {
        QDir dir(QStandardPaths::writableLocation(QStandardPaths::CacheLocation));
        if (dir.mkpath(QStringLiteral("."))) {
            // Left over when the app ended without closing the player.
            for (const QString &name : dir.entryList({QStringLiteral("playback-??????")}, QDir::Files))
                dir.remove(name);
            ringTemplate = QFile::encodeName(dir.filePath(QStringLiteral("playback-XXXXXX")));
        }
    }
    // playbin hands this to every uridecodebin (playbin3 to uridecodebin3, which hands it to
    // every urisourcebin); live streams get none.
    if (playbin && hasProperty(playbin, "ring-buffer-max-size"))
        g_object_set(playbin, "ring-buffer-max-size", vod ? ringBytes(config()) : guint64(0), NULL);
    if (!vod)
        return;
    vodBytes = 0;
    QNetworkReply *reply = Http::manager()->head(Http::request(u));
    m_head = reply;
    connect(reply, &QNetworkReply::finished, this, [this, reply, u]() {
        reply->deleteLater();
        if (m_head == reply)
            m_head = nullptr;
        if (u != m_media || reply->error() != QNetworkReply::NoError)
            return;
        m_size = reply->header(QNetworkRequest::ContentLengthHeader).toLongLong();
        // queue2 limits a file by bytes only (it has no times for it): turn vodSeconds into
        // bytes at the file's mean bitrate, at most vodMegabytes.
        const Config c = config();
        qint64 limit = qint64(c.vodMegabytes) << 20;
        if (m_size > 0 && m_length > 0)
            limit = qBound<qint64>(4 << 20, m_size * c.vodSeconds * 1000 / m_length, limit);
        vodBytes = guint(limit);
        if (queue2)
            g_object_set(queue2, "max-size-bytes", vodBytes, NULL);
        qInfo("Mediathek file: %lld MB, buffer %d s = %u MB", static_cast<long long>(m_size >> 20),
              c.vodSeconds, vodBytes >> 20);
    });
}

int PlayerTuning::bufferedMs(qint64 durationMs) const
{
    if (!vod || !queue2 || m_size <= 0 || durationMs <= 0)
        return -1;
    guint level = 0;
    g_object_get(queue2, "current-level-bytes", &level, NULL);
    return int(qMin<qint64>(durationMs, qint64(level) * durationMs / m_size));
}

void PlayerTuning::setAudioDelay(int ms)
{
    if (ignorePcr() && ms) {
        qInfo("PTS - PCR of the start segment: %d ms (no correction: tsdemux ignores the PCR)", ms);
        ms = 0;
    }
    audioDelay = gint64(ms) * 1000000;
    applyAudioDelay();
}

bool PlayerTuning::install()
{
    if (installed)
        return true;
    const GType bin = g_type_from_name("GstBin");
    if (!bin)
        return false;
    const guint signal = g_signal_lookup("element-added", bin);
    if (!signal)
        return false;
    g_signal_add_emission_hook(signal, 0, elementAdded, nullptr, nullptr);
    installed = true;
    const Config c = config();
    qInfo() << "Player buffer:" << c.seconds << "s (Mediathek" << c.vodSeconds << "s), playback starts after" << c.startSeconds << "s";
    return true;
}

