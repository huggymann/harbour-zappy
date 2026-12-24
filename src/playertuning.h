// SPDX-License-Identifier: GPL-3.0-only
#pragma once

#include <QObject>

// Buffering of QtMultimedia's GStreamer pipeline (playbin → uridecodebin → decodebin's multiqueue).
// Qt 5.6 exposes none of it, and Harbour doesn't allow linking GStreamer, so this hooks GObject's
// "element-added" signal of GstBin and sets the properties on the elements Qt creates.
// docs/decisions/0007-buffering.md
class PlayerTuning : public QObject
{
    Q_OBJECT
    Q_PROPERTY(int bufferSeconds READ bufferSeconds CONSTANT)
public:
    explicit PlayerTuning(QObject *parent = nullptr);

    int bufferSeconds() const;
    // Installs the hook once GStreamer's types exist (after QtMultimedia created its player).
    // Returns whether the hook is active.
    Q_INVOKABLE bool install();
    // Delays the sound by ms against the picture (playbin's av-offset); 0 = none. For live
    // streams with a separate audio rendition (HlsResolver::resolved).
    Q_INVOKABLE void setAudioDelay(int ms);
};
