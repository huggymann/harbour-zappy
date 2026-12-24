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

bool PlayerTuning::install()
{
    if (installed)
        return true;
    if (qEnvironmentVariableIsSet("ZAPPY_BUFFER_OFF"))
        return false;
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

