// SPDX-License-Identifier: GPL-3.0-only
#include <QDir>
#include <QFile>
#include <QGuiApplication>
#include <QQmlContext>
#include <QQmlEngine>
#include <QQuickView>
#include <QScopedPointer>
#include <QSettings>
#include <QtQml>

#include <sailfishapp.h>

#include "channelmodel.h"
#include "database.h"
#include "downloadmanager.h"
#include "hlsresolver.h"
#include "mediathekmodel.h"
#include "network.h"
#include "playertuning.h"
#include "settings.h"
#include "showlistmodel.h"
#include "subtitles.h"

namespace {
// Settings → Language: set the locale before SailfishApp loads the translations for it.
// (QStandardPaths needs the application object, which must not exist yet.)
void applyLanguage()
{
    const QString file = QDir::homePath() + QStringLiteral("/.config/org.zappy/harbour-zappy/settings.ini");
    const QString lang = QSettings(file, QSettings::IniFormat).value(QStringLiteral("ui/language")).toString();
    if (lang == QLatin1String("de")) {
        qputenv("LANG", "de_DE.UTF-8");
        qputenv("LC_ALL", "de_DE.UTF-8");
    } else if (lang == QLatin1String("en")) {
        qputenv("LANG", "en_GB.UTF-8");
        qputenv("LC_ALL", "en_GB.UTF-8");
    }
}
// Audio through the software AAC decoder of gstreamer1.0-libav (part of Sailfish's base system)
// instead of Android's hardware one (droidadec): switching channels while droidadec flushes
// makes Android's MediaCodec abort the process ("codec_looper", SIGABRT; seen on the
// Xperia 10 III, SFOS 5.1). Video keeps the hardware decoder unless the user picked the
// software one in the settings (player/videoDecoder = software, or ZAPPY_VIDEO_DECODER):
// then droidvdec is ranked out and decodebin takes libav's avdec_h264.
// docs/decisions/0002-playback.md
void chooseDecoders()
{
    if (!qEnvironmentVariableIsEmpty("GST_PLUGIN_FEATURE_RANK"))
        return;
    if (!QFile::exists(QStringLiteral("/usr/lib64/gstreamer-1.0/libgstlibav.so"))
        && !QFile::exists(QStringLiteral("/usr/lib/gstreamer-1.0/libgstlibav.so")))
        return;
    QString video = QString::fromUtf8(qgetenv("ZAPPY_VIDEO_DECODER"));
    if (video.isEmpty()) {
        const QString file = QDir::homePath() + QStringLiteral("/.config/org.zappy/harbour-zappy/settings.ini");
        video = QSettings(file, QSettings::IniFormat).value(QStringLiteral("player/videoDecoder")).toString();
    }
    if (video == QLatin1String("software")) {
        qputenv("GST_PLUGIN_FEATURE_RANK", "droidadec:NONE,droidvdec:NONE");
        qInfo("Video decoder: software (avdec_h264)");
    } else {
        qputenv("GST_PLUGIN_FEATURE_RANK", "droidadec:NONE");
    }
}
// libsoup 3, which GStreamer's souphttpsrc uses, keeps receiving over HTTP/2 when the player
// stops reading: a Mediathek MP4 then comes in at full line speed (5 MB/s on Wi-Fi for a
// 5 Mbit/s file, seen on the Xperia 10 III) instead of at playback speed. Over HTTP/1.1, TCP's
// flow control applies. docs/decisions/0007-buffering.md
void preferHttp1()
{
    if (qEnvironmentVariableIsEmpty("SOUP_FORCE_HTTP1") && !qEnvironmentVariableIsSet("ZAPPY_HTTP2"))
        qputenv("SOUP_FORCE_HTTP1", "1");
}
} // namespace

int main(int argc, char *argv[])
{
    applyLanguage();
    chooseDecoders();
    preferHttp1();

    QScopedPointer<QGuiApplication> app(SailfishApp::application(argc, argv));
    // Must match the .desktop's X-Sailjail OrganizationName/ApplicationName: Sailjail only lets
    // the app write below ~/.local/share/org.zappy/harbour-zappy (and the matching config/cache).
    app->setOrganizationName(QStringLiteral("org.zappy"));
    app->setApplicationName(QStringLiteral("harbour-zappy"));
    app->setApplicationVersion(QStringLiteral(APP_VERSION));

    qmlRegisterType<MediathekModel>("harbour.zappy", 1, 0, "MediathekModel");
    qmlRegisterType<ShowListModel>("harbour.zappy", 1, 0, "ShowListModel");
    qmlRegisterType<SubtitleTrack>("harbour.zappy", 1, 0, "SubtitleTrack");
    qmlRegisterUncreatableType<Database>("harbour.zappy", 1, 0, "Database", QStringLiteral("use db"));

    Settings settings;
    Network network;
    Database db;
    ChannelModel allChannels(&settings, SailfishApp::pathTo(QStringLiteral("data")).toLocalFile());
    VisibleChannels channels(&allChannels);
    DownloadManager downloads(&db, &network, &settings);
    HlsResolver hls;
    PlayerTuning playerTuning;
    hls.setLiveDelay(qEnvironmentVariableIsSet("ZAPPY_BUFFER_OFF") || qEnvironmentVariableIsSet("ZAPPY_RELAY_OFF") ? 0 : playerTuning.bufferSeconds());

    QScopedPointer<QQuickView> view(SailfishApp::createView());
    QQmlContext *ctx = view->rootContext();
    ctx->setContextProperty(QStringLiteral("settings"), &settings);
    ctx->setContextProperty(QStringLiteral("network"), &network);
    ctx->setContextProperty(QStringLiteral("db"), &db);
    ctx->setContextProperty(QStringLiteral("allChannels"), &allChannels);
    ctx->setContextProperty(QStringLiteral("channels"), &channels);
    ctx->setContextProperty(QStringLiteral("downloads"), &downloads);
    ctx->setContextProperty(QStringLiteral("hls"), &hls);
    ctx->setContextProperty(QStringLiteral("playerTuning"), &playerTuning);
    ctx->setContextProperty(QStringLiteral("appVersion"), QStringLiteral(APP_VERSION));
    ctx->setContextProperty(QStringLiteral("mediathekChannels"), MediathekModel::availableChannels());
    // Development aids for testing on a phone over SSH (docs/testing.md).
    QVariantMap dev;
    dev.insert(QStringLiteral("autoplay"), QString::fromUtf8(qgetenv("ZAPPY_AUTOPLAY")));
    dev.insert(QStringLiteral("page"), QString::fromUtf8(qgetenv("ZAPPY_PAGE")));
    dev.insert(QStringLiteral("search"), QString::fromUtf8(qgetenv("ZAPPY_SEARCH")));
    dev.insert(QStringLiteral("openFirst"), QString::fromUtf8(qgetenv("ZAPPY_OPEN_FIRST")));
    dev.insert(QStringLiteral("zoom"), QString::fromUtf8(qgetenv("ZAPPY_ZOOM")));
    dev.insert(QStringLiteral("hardStop"), qEnvironmentVariableIsSet("ZAPPY_HARD_STOP"));
    dev.insert(QStringLiteral("keepControls"), qEnvironmentVariableIsSet("ZAPPY_KEEP_CONTROLS"));
    dev.insert(QStringLiteral("downloadQuality"), QString::fromUtf8(qgetenv("ZAPPY_DL_QUALITY")));
    dev.insert(QStringLiteral("frameProbe"), qEnvironmentVariableIsSet("ZAPPY_FRAME_PROBE"));
    ctx->setContextProperty(QStringLiteral("dev"), dev);
    view->setSource(SailfishApp::pathToMainQml());
    view->show();

    return app->exec();
}
