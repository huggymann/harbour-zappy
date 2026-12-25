// SPDX-License-Identifier: GPL-3.0-only
// GLib first: Qt's "signals" macro must not see GObject's headers.
#include <glib-object.h>
#include <cstring>

#include "playertuning.h"

#include <QDebug>
#include <QtGlobal>

namespace {

const gint64 Second = 1000000000LL;

struct Config {
    int seconds = 30;       // how much the pipeline may hold ahead of playback
    int startSeconds = 3;   // buffered before playback starts or resumes after running dry
    int megabytes = 48;     // per stream: 30 s of an 8.5 Mbit/s 1080p50 variant need ~32 MB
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
    c.startSeconds = qMin(c.startSeconds, c.seconds);
    return c;
}

bool hasProperty(gpointer object, const char *name)
{
    return g_object_class_find_property(G_OBJECT_GET_CLASS(object), name) != nullptr;
}

GObject *playbin = nullptr; // weak
gint64 audioDelay = 0;      // ns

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

    // Qt's playbin adds a uridecodebin for every source.
    if (std::strcmp(type, "GstURIDecodeBin") == 0 && G_VALUE_HOLDS_OBJECT(&params[0])) {
        GObject *bin = G_OBJECT(g_value_get_object(&params[0]));
        if (bin && std::strcmp(G_OBJECT_TYPE_NAME(bin), "GstPlayBin") == 0)
            trackPlaybin(bin);
    }
    if (std::strcmp(type, "GstTSDemux") == 0 && ignorePcr() && hasProperty(element, "ignore-pcr"))
        g_object_set(element, "ignore-pcr", TRUE, NULL);
    if (std::strcmp(type, "avdec_h264") == 0 && hasProperty(element, "direct-rendering")
        && !qEnvironmentVariableIsSet("ZAPPY_AVDEC_DR"))
        g_object_set(element, "direct-rendering", FALSE, NULL);
    if (qEnvironmentVariableIsSet("ZAPPY_BUFFER_OFF"))
        return TRUE;

    if (std::strcmp(type, "GstURIDecodeBin") == 0 && hasProperty(element, "buffer-duration")) {
        // Qt doesn't set playbin's BUFFERING flag: without use-buffering decodebin keeps
        // its multiqueue at a few buffers once playing.
        g_object_set(element, "use-buffering", TRUE, "buffer-duration", duration,
                     "buffer-size", bytes, NULL);
    } else if (std::strcmp(type, "GstDecodeBin") == 0 && hasProperty(element, "max-size-time")) {
        g_object_set(element, "use-buffering", TRUE, "max-size-time", static_cast<guint64>(duration),
                     "max-size-bytes", static_cast<guint>(bytes), NULL);
        if (hasProperty(element, "high-percent"))
            g_object_set(element, "low-percent", 1, "high-percent", high, NULL);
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
    qInfo() << "Player buffer:" << c.seconds << "s, playback starts after" << c.startSeconds << "s";
    return true;
}

