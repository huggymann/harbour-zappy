// SPDX-License-Identifier: GPL-3.0-only
// The user's settings, in ~/.config/org.zappy/harbour-zappy/settings.ini (inside Sailjail's
// allowed config dir; QSettings' default file next to that dir would not be writable).
#ifndef ZAPPY_SETTINGS_H
#define ZAPPY_SETTINGS_H

#include <QObject>
#include <QSettings>
#include <QStringList>

#define ZAPPY_SETTING(Type, name, setter, key, def)                                            \
public:                                                                                        \
    Type name() const { return m_settings.value(QStringLiteral(key), def).value<Type>(); }    \
    void setter(const Type &v)                                                                 \
    {                                                                                          \
        if (name() == v)                                                                       \
            return;                                                                            \
        m_settings.setValue(QStringLiteral(key), QVariant::fromValue(v));                      \
        emit name##Changed();                                                                  \
    }

class Settings : public QObject
{
    Q_OBJECT
    // "" follows the phone, "de" or "en" (applies on next start).
    Q_PROPERTY(QString language READ language WRITE setLanguage NOTIFY languageChanged)
    // "live", "mediathek" or "personal".
    Q_PROPERTY(QString startPage READ startPage WRITE setStartPage NOTIFY startPageChanged)
    // Video height cap: 0 = best, 720, 540, 360; mobile also -1 = ask before playing.
    Q_PROPERTY(int qualityWifi READ qualityWifi WRITE setQualityWifi NOTIFY qualityWifiChanged)
    Q_PROPERTY(int qualityMobile READ qualityMobile WRITE setQualityMobile NOTIFY qualityMobileChanged)
    // Preset of a show page's download quality: "" = like playback, "high", "medium" or "low".
    Q_PROPERTY(QString downloadQuality READ downloadQuality WRITE setDownloadQuality NOTIFY downloadQualityChanged)
    Q_PROPERTY(bool downloadWifiOnly READ downloadWifiOnly WRITE setDownloadWifiOnly NOTIFY downloadWifiOnlyChanged)
    Q_PROPERTY(bool searchHistory READ searchHistory WRITE setSearchHistory NOTIFY searchHistoryChanged)
    Q_PROPERTY(bool landscapePlayer READ landscapePlayer WRITE setLandscapePlayer NOTIFY landscapePlayerChanged)
    Q_PROPERTY(bool backgroundPlayback READ backgroundPlayback WRITE setBackgroundPlayback NOTIFY backgroundPlaybackChanged)
    Q_PROPERTY(QString videoDecoder READ videoDecoder WRITE setVideoDecoder NOTIFY videoDecoderChanged)
    Q_PROPERTY(bool subtitles READ subtitles WRITE setSubtitles NOTIFY subtitlesChanged)
    Q_PROPERTY(int sleepMinutes READ sleepMinutes WRITE setSleepMinutes NOTIFY sleepMinutesChanged)
    Q_PROPERTY(QStringList channelOrder READ channelOrder WRITE setChannelOrder NOTIFY channelOrderChanged)
    Q_PROPERTY(QStringList hiddenChannels READ hiddenChannels WRITE setHiddenChannels NOTIFY hiddenChannelsChanged)

    ZAPPY_SETTING(QString, language, setLanguage, "ui/language", QString())
    ZAPPY_SETTING(QString, startPage, setStartPage, "ui/startPage", QStringLiteral("live"))
    ZAPPY_SETTING(int, qualityWifi, setQualityWifi, "network/qualityWifi", 0)
    ZAPPY_SETTING(int, qualityMobile, setQualityMobile, "network/qualityMobile", 360)
    ZAPPY_SETTING(QString, downloadQuality, setDownloadQuality, "downloads/quality", QString())
    ZAPPY_SETTING(bool, downloadWifiOnly, setDownloadWifiOnly, "network/downloadWifiOnly", true)
    ZAPPY_SETTING(bool, searchHistory, setSearchHistory, "data/searchHistory", true)
    ZAPPY_SETTING(bool, landscapePlayer, setLandscapePlayer, "player/landscape", true)
    ZAPPY_SETTING(bool, backgroundPlayback, setBackgroundPlayback, "player/background", true)
    ZAPPY_SETTING(bool, subtitles, setSubtitles, "player/subtitles", false)
    // "hardware" (droidvdec) or "software" (avdec_h264); read by main.cpp at start.
    ZAPPY_SETTING(QString, videoDecoder, setVideoDecoder, "player/videoDecoder", QStringLiteral("hardware"))
    ZAPPY_SETTING(int, sleepMinutes, setSleepMinutes, "player/sleepMinutes", 30)
    ZAPPY_SETTING(QStringList, channelOrder, setChannelOrder, "channels/order", QStringList())
    ZAPPY_SETTING(QStringList, hiddenChannels, setHiddenChannels, "channels/hidden", QStringList())

public:
    explicit Settings(QObject *parent = nullptr);
    static QString filePath();

signals:
    void languageChanged();
    void startPageChanged();
    void qualityWifiChanged();
    void qualityMobileChanged();
    void downloadQualityChanged();
    void downloadWifiOnlyChanged();
    void searchHistoryChanged();
    void landscapePlayerChanged();
    void backgroundPlaybackChanged();
    void subtitlesChanged();
    void videoDecoderChanged();
    void sleepMinutesChanged();
    void channelOrderChanged();
    void hiddenChannelsChanged();

private:
    QSettings m_settings;
};

#undef ZAPPY_SETTING

#endif
