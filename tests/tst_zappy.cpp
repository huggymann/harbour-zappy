// SPDX-License-Identifier: GPL-3.0-only
#include <QJsonArray>
#include <QJsonObject>
#include <QSignalSpy>
#include <QTemporaryDir>
#include <QtTest>

#include "channelmodel.h"
#include "database.h"
#include "hls.h"
#include "hlsresolver.h"
#include "mediathekmodel.h"
#include "showutil.h"
#include "subtitles.h"

class TestZappy : public QObject
{
    Q_OBJECT

private slots:
    // --- HLS ---------------------------------------------------------------------------
    void hlsArdStyleMaster()
    {
        // Das Erste (2026-12-23): relative variant URIs, three audio renditions, subtitles.
        const QByteArray master =
            "#EXTM3U\n#EXT-X-VERSION:4\n#EXT-X-INDEPENDENT-SEGMENTS\n"
            "#EXT-X-STREAM-INF:BANDWIDTH=2147200,RESOLUTION=640x360,AUDIO=\"program_audio\",SUBTITLES=\"subs\"\n"
            "master360p1200.m3u8\n"
            "#EXT-X-I-FRAME-STREAM-INF:BANDWIDTH=1003200,RESOLUTION=640x360,URI=\"master360p1200_I-Frame.m3u8\"\n"
            "#EXT-X-STREAM-INF:BANDWIDTH=8500800,RESOLUTION=1920x1080,AUDIO=\"program_audio\",SUBTITLES=\"subs\"\n"
            "master1080p5000.m3u8\n"
            "#EXT-X-STREAM-INF:BANDWIDTH=5491200,RESOLUTION=1280x720,AUDIO=\"program_audio\",SUBTITLES=\"subs\"\n"
            "master720p3200.m3u8\n"
            "#EXT-X-MEDIA:TYPE=AUDIO,LANGUAGE=\"de\",NAME=\"Deutsch\",DEFAULT=YES,GROUP-ID=\"program_audio\",URI=\"masteraudio1.m3u8\"\n"
            "#EXT-X-MEDIA:TYPE=AUDIO,LANGUAGE=\"de\",NAME=\"Klare Sprache\",DEFAULT=NO,GROUP-ID=\"program_audio\",URI=\"masteraudio2.m3u8\"\n"
            "#EXT-X-MEDIA:TYPE=SUBTITLES,NAME=\"Deutsch\",GROUP-ID=\"subs\",URI=\"mastersubs.m3u8\"\n";
        const QUrl base(QStringLiteral("https://example.org/live/hls/de/master.m3u8"));

        const auto vs = Hls::variants(master, base);
        QCOMPARE(vs.size(), 3);
        QCOMPARE(vs.at(1).height, 1080);
        QCOMPARE(vs.at(1).url.toString(), QStringLiteral("https://example.org/live/hls/de/master1080p5000.m3u8"));

        const QString capped = QString::fromUtf8(Hls::capped(master, base, 720));
        QVERIFY(capped.startsWith(QLatin1String("#EXTM3U\n")));
        QVERIFY(capped.contains(QLatin1String("https://example.org/live/hls/de/master720p3200.m3u8")));
        QVERIFY(!capped.contains(QLatin1String("master360p1200.m3u8")));
        QCOMPARE(capped.count(QStringLiteral("#EXT-X-STREAM-INF")), 1);
        QVERIFY(!capped.contains(QLatin1String("1080p")));
        QVERIFY(!capped.contains(QLatin1String("I-FRAME")));
        QVERIFY(!capped.contains(QLatin1String("SUBTITLES")));
        QVERIFY(capped.contains(QLatin1String("URI=\"https://example.org/live/hls/de/masteraudio1.m3u8\"")));
        QVERIFY(!capped.contains(QLatin1String("Klare Sprache")));
    }

    void hlsZdfStyleTwoGroups()
    {
        // ZDF: path-absolute URIs and two redundant audio groups: one rendition each.
        const QByteArray master =
            "#EXTM3U\n"
            "#EXT-X-MEDIA:TYPE=AUDIO,GROUP-ID=\"a\",NAME=\"TV Ton\",DEFAULT=YES,URI=\"/hls/a/4.m3u8\"\n"
            "#EXT-X-MEDIA:TYPE=AUDIO,GROUP-ID=\"a\",NAME=\"AD\",URI=\"/hls/a/6.m3u8\"\n"
            "#EXT-X-MEDIA:TYPE=AUDIO,GROUP-ID=\"b\",NAME=\"TV Ton\",DEFAULT=YES,URI=\"/hls/b/4.m3u8\"\n"
            "#EXT-X-STREAM-INF:BANDWIDTH=1172243,AUDIO=\"a\",RESOLUTION=640x360\n/hls/a/1.m3u8\n"
            "#EXT-X-STREAM-INF:BANDWIDTH=1172243,AUDIO=\"b\",RESOLUTION=640x360\n/hls/b/1.m3u8\n";
        const QString capped = QString::fromUtf8(Hls::capped(master, QUrl(QStringLiteral("https://zdf.example/x/master.m3u8")), 0));
        QCOMPARE(capped.count(QStringLiteral("TYPE=AUDIO")), 1);
        QCOMPARE(capped.count(QStringLiteral("#EXT-X-STREAM-INF")), 1);
        QVERIFY(capped.contains(QLatin1String("URI=\"https://zdf.example/hls/a/4.m3u8\"")));
        QVERIFY(!capped.contains(QLatin1String("/hls/a/6.m3u8")));
        QVERIFY(capped.contains(QLatin1String("\nhttps://zdf.example/hls/a/1.m3u8")));
    }

    void hlsCapBelowSmallestKeepsSmallest()
    {
        const QByteArray master = "#EXTM3U\n#EXT-X-STREAM-INF:BANDWIDTH=1,RESOLUTION=1280x720\na.m3u8\n"
                                  "#EXT-X-STREAM-INF:BANDWIDTH=2,RESOLUTION=1920x1080\nb.m3u8\n";
        const QString capped = QString::fromUtf8(Hls::capped(master, QUrl(QStringLiteral("http://h/m.m3u8")), 360));
        QVERIFY(capped.contains(QLatin1String("http://h/a.m3u8")));
        QVERIFY(!capped.contains(QLatin1String("http://h/b.m3u8")));
        QVERIFY(Hls::capped("#EXTM3U\n#EXTINF:6,\nseg.ts\n", QUrl(), 0).isEmpty());
        QVERIFY(!Hls::isMaster("#EXTM3U\n#EXTINF:6,\nseg.ts\n"));
    }

    // --- Subtitles ---------------------------------------------------------------------
    void hlsLiveWindow()
    {
        QByteArray media = "#EXTM3U\n#EXT-X-VERSION:4\n#EXT-X-TARGETDURATION:2\n#EXT-X-MEDIA-SEQUENCE:100\n"
                           "#EXT-X-DISCONTINUITY-SEQUENCE:7\n";
        for (int i = 0; i < 30; ++i) {
            if (i == 5 || i == 12)
                media += "#EXT-X-DISCONTINUITY\n";
            media += "#EXT-X-PROGRAM-DATE-TIME:2026-12-24T06:00:" + QByteArray::number(10 + i) + ".000+01:00\n";
            media += "#EXTINF:2,\nseg/" + QByteArray::number(100 + i) + ".ts\n";
        }
        QVERIFY(Hls::isLive(media));
        QCOMPARE(Hls::targetDuration(media), 2);
        const QUrl base(QStringLiteral("https://cdn.example/live/v.m3u8"));

        // 24 s off the end (12 segments), then 20 s (10 segments): segments 108..117.
        const QString w = QString::fromUtf8(Hls::window(media, base, 20, 24));
        QVERIFY(w.startsWith(QLatin1String("#EXTM3U\n#EXT-X-VERSION:4\n#EXT-X-TARGETDURATION:2\n")));
        QVERIFY(w.contains(QLatin1String("#EXT-X-MEDIA-SEQUENCE:108\n")));
        QCOMPARE(w.count(QStringLiteral("#EXTINF")), 10);
        QVERIFY(w.contains(QLatin1String("\nhttps://cdn.example/live/seg/108.ts\n")));
        QVERIFY(w.endsWith(QLatin1String("https://cdn.example/live/seg/117.ts\n")));
        // The discontinuity before 105 lies before the window, the one before 112 inside it.
        QVERIFY(w.contains(QLatin1String("#EXT-X-DISCONTINUITY-SEQUENCE:8\n")));
        QCOMPARE(w.count(QStringLiteral("#EXT-X-DISCONTINUITY\n")), 1);
        QCOMPARE(w.count(QStringLiteral("PROGRAM-DATE-TIME")), 10);

        // The first segment's own discontinuity goes into the sequence number.
        const QString w2 = QString::fromUtf8(Hls::window(media, base, 1000, 34));
        QVERIFY(w2.contains(QLatin1String("#EXT-X-MEDIA-SEQUENCE:100\n")));
        const QString w3 = QString::fromUtf8(Hls::window(media, base, 26, 10));
        QVERIFY(w3.contains(QLatin1String("#EXT-X-MEDIA-SEQUENCE:112\n")));
        QVERIFY(w3.contains(QLatin1String("#EXT-X-DISCONTINUITY-SEQUENCE:9\n")));
        QVERIFY(!w3.contains(QLatin1String("#EXT-X-DISCONTINUITY\n")));

        // A drop larger than the playlist leaves the minimum.
        const QString w4 = QString::fromUtf8(Hls::window(media, base, 4, 600));
        QCOMPARE(w4.count(QStringLiteral("#EXTINF")), 4);
        QVERIFY(w4.endsWith(QLatin1String("seg/103.ts\n")));

        // Keys and maps in force before the window are carried over.
        const QByteArray keyed = "#EXTM3U\n#EXT-X-TARGETDURATION:6\n#EXT-X-MAP:URI=\"init.mp4\"\n"
                                 "#EXT-X-KEY:METHOD=AES-128,URI=\"k1\"\n#EXTINF:6,\na.m4s\n#EXTINF:6,\nb.m4s\n"
                                 "#EXTINF:6,\nc.m4s\n#EXTINF:6,\nd.m4s\n#EXTINF:6,\ne.m4s\n";
        const QString k = QString::fromUtf8(Hls::window(keyed, base, 12, 0, 2));
        QVERIFY(k.contains(QLatin1String("#EXT-X-KEY:METHOD=AES-128,URI=\"https://cdn.example/live/k1\"\n#EXT-X-MAP:URI=\"https://cdn.example/live/init.mp4\"\n#EXTINF:6,\nhttps://cdn.example/live/d.m4s")));
        QVERIFY(k.contains(QLatin1String("#EXT-X-MEDIA-SEQUENCE:3\n")));

        // Cut at a moment: segment 100 starts 06:00:10, so 06:00:34 is segment 112 (dates every 1 s
        // in the test data but 2 s durations; the dates win).
        QCOMPARE(Hls::liveEdge(media), QDateTime::fromString(QStringLiteral("2026-12-24T05:00:41Z"), Qt::ISODate));
        const QDateTime at = QDateTime::fromString(QStringLiteral("2026-12-24T05:00:34Z"), Qt::ISODate);
        const QString w5 = QString::fromUtf8(Hls::window(media, base, 1000, 0, 4, at));
        QVERIFY(w5.endsWith(QLatin1String("seg/123.ts\n")));
        // Undated: the drop in seconds applies.
        const QByteArray undated = "#EXTM3U\n#EXT-X-TARGETDURATION:2\n#EXTINF:2,\na.ts\n#EXTINF:2,\nb.ts\n"
                                   "#EXTINF:2,\nc.ts\n#EXTINF:2,\nd.ts\n#EXTINF:2,\ne.ts\n";
        QVERIFY(!Hls::liveEdge(undated).isValid());
        QVERIFY(Hls::window(undated, base, 100, 2, 4, at).endsWith("d.ts\n"));

        QVERIFY(!Hls::isLive(media + "#EXT-X-ENDLIST\n"));
        QVERIFY(Hls::window("#EXTM3U\n", base, 10, 0).isEmpty());
    }

    void audioDelay()
    {
        // A TS packet with a PCR (adaptation field) of 1000.0 s, packed audio with an ID3 time of
        // 1002.0 s: the sound must wait 2 s.
        QByteArray ts(188, '\xff');
        const qint64 pcr = 90000LL * 1000;
        ts[0] = 0x47; ts[1] = 0x01; ts[2] = 0x00; ts[3] = 0x30; ts[4] = 7; ts[5] = 0x10;
        ts[6] = char(pcr >> 25); ts[7] = char(pcr >> 17); ts[8] = char(pcr >> 9); ts[9] = char(pcr >> 1);
        ts[10] = char((pcr & 1) << 7); ts[11] = 0;
        QCOMPARE(Hls::segmentClock(ts), pcr);
        const qint64 t = 90000LL * 1002;
        QByteArray aac = QByteArray("ID3\x04\x00\x00\x00\x00\x00\x3fPRIV\x00\x00\x00\x35\x00\x00", 18)
                + "com.apple.streaming.transportStreamTimestamp" + QByteArray(1, 0);
        for (int i = 7; i >= 0; --i)
            aac += char((t >> (8 * i)) & 0xff);
        QCOMPARE(Hls::segmentClock(aac), t);
        QCOMPARE(Hls::audioDelayMs(ts, aac), 2000);
        QCOMPARE(Hls::audioDelayMs(ts, QByteArray("nothing")), 0);
        // Across the 33-bit wrap.
        QByteArray late = aac;
        const qint64 small = 90000LL;
        late.chop(8);
        for (int i = 7; i >= 0; --i)
            late += char((small >> (8 * i)) & 0xff);
        QByteArray tsHigh = ts;
        const qint64 high = (qint64(1) << 33) - 90000LL;
        tsHigh[6] = char(high >> 25); tsHigh[7] = char(high >> 17); tsHigh[8] = char(high >> 9);
        tsHigh[9] = char(high >> 1); tsHigh[10] = char((high & 1) << 7);
        QCOMPARE(Hls::audioDelayMs(tsHigh, late), 2000);
        QCOMPARE(Hls::liveStartUri("#EXTM3U\n#EXTINF:2,\na\n#EXTINF:2,\nb\n#EXTINF:2,\nc\n#EXTINF:2,\nd\n"),
                 QStringLiteral("b"));
    }

    void heightInUrl()
    {
        QCOMPARE(HlsResolver::heightInUrl(QStringLiteral("https://ctv-videos.daserste.de/x/DEGSM465724_15812_sendeton_1920x1080-50p-5000kbit.mp4")), 1080);
        QCOMPARE(HlsResolver::heightInUrl(QStringLiteral("https://h/a_640x360.mp4")), 360);
        QCOMPARE(HlsResolver::heightInUrl(QStringLiteral("https://h/2026/04/19/a_3360k_p36v15.mp4")), 0);
    }

    void subtitleTimes()
    {
        QCOMPARE(Subtitles::parseTime(QStringLiteral("00:01:02.500")), qint64(62500));
        QCOMPARE(Subtitles::parseTime(QStringLiteral("01:02.5")), qint64(62500));
        QCOMPARE(Subtitles::parseTime(QStringLiteral("00:00:01:12"), 25.0), qint64(1480));
        QCOMPARE(Subtitles::parseTime(QStringLiteral("62.5s")), qint64(62500));
        QCOMPARE(Subtitles::parseTime(QStringLiteral("1500ms")), qint64(1500));
        QCOMPARE(Subtitles::parseTime(QStringLiteral("20000000t"), 25.0, 10000000.0), qint64(2000));
        QCOMPARE(Subtitles::parseTime(QStringLiteral("00:00:02,250")), qint64(2250));
        QCOMPARE(Subtitles::parseTime(QStringLiteral("nonsense")), qint64(-1));
    }

    void subtitleEbuTtWithTapeOffset()
    {
        const QByteArray ttml =
            "<?xml version=\"1.0\"?><tt xmlns=\"http://www.w3.org/ns/ttml\" xmlns:tts=\"x\"><body><div>"
            "<p begin=\"10:00:01.000\" end=\"10:00:03.000\"><span>Hallo</span><br/><span>Welt</span></p>"
            "<p begin=\"10:00:04.000\" end=\"10:00:05.000\">Zweite\n   Zeile</p>"
            "</div></body></tt>";
        const auto cues = Subtitles::parse(ttml);
        QCOMPARE(cues.size(), 2);
        QCOMPARE(cues.at(0).start, qint64(1000));
        QCOMPARE(cues.at(0).end, qint64(3000));
        QCOMPARE(cues.at(0).text, QStringLiteral("Hallo\nWelt"));
        QCOMPARE(cues.at(1).text, QStringLiteral("Zweite Zeile"));
    }

    void subtitleWebVtt()
    {
        const QByteArray vtt = "WEBVTT\n\n1\n00:00:01.000 --> 00:00:02.000 align:middle\n<c.yellow>Gelb</c> &amp; gut\n\n"
                               "00:01:00.000 --> 00:01:01.500\nZwei\nZeilen\n";
        const auto cues = Subtitles::parse(vtt);
        QCOMPARE(cues.size(), 2);
        QCOMPARE(cues.at(0).text, QStringLiteral("Gelb & gut"));
        QCOMPARE(cues.at(1).start, qint64(60000));
        QCOMPARE(cues.at(1).text, QStringLiteral("Zwei\nZeilen"));
    }

    void subtitleTrackText()
    {
        QTemporaryDir dir;
        const QString path = dir.path() + QStringLiteral("/s.vtt");
        QFile f(path);
        QVERIFY(f.open(QIODevice::WriteOnly));
        f.write("WEBVTT\n\n00:00:01.000 --> 00:00:02.000\nEins\n\n00:00:03.000 --> 00:00:04.000\nZwei\n");
        f.close();
        SubtitleTrack track;
        track.setSource(QUrl::fromLocalFile(path).toString());
        QVERIFY(track.available());
        track.setPosition(1500);
        QCOMPARE(track.text(), QStringLiteral("Eins"));
        track.setPosition(2500);
        QCOMPARE(track.text(), QString());
        track.setPosition(3999);
        QCOMPARE(track.text(), QStringLiteral("Zwei"));
    }

    // --- Shows and queries -------------------------------------------------------------
    void downloadQualityChoice()
    {
        QVariantMap show;
        show.insert(QStringLiteral("videoHd"), QStringLiteral("https://x/hd.mp4"));
        show.insert(QStringLiteral("video"), QStringLiteral("https://x/master.m3u8")); // stream only
        show.insert(QStringLiteral("videoLow"), QStringLiteral("https://x/low.mp4"));
        QCOMPARE(ShowUtil::downloadQualities(show), QStringList({ QStringLiteral("high"), QStringLiteral("low") }));
        QCOMPARE(ShowUtil::downloadQuality(show, QStringLiteral("high")), QStringLiteral("high"));
        // medium is a stream: the next lower one, not the bigger file
        QCOMPARE(ShowUtil::downloadQuality(show, QStringLiteral("medium")), QStringLiteral("low"));
        show.remove(QStringLiteral("videoLow"));
        // nothing lower: the next higher one
        QCOMPARE(ShowUtil::downloadQuality(show, QStringLiteral("low")), QStringLiteral("high"));
        QCOMPARE(ShowUtil::exactVideoUrl(show, QStringLiteral("high")), QStringLiteral("https://x/hd.mp4"));
        show.remove(QStringLiteral("videoHd"));
        QCOMPARE(ShowUtil::downloadQuality(show, QStringLiteral("high")), QString());
    }

    void showFromApi()
    {
        const QJsonObject o{{"id", "abc"}, {"topic", "Tatort"}, {"title", "Väterchen Frost"}, {"channel", "WDR"},
                            {"timestamp", 1797966900}, {"duration", "5307"}, {"url_video", "https://x/720.mp4"},
                            {"url_video_low", "https://x/360.mp4"}, {"url_video_hd", ""}};
        const QVariantMap s = ShowUtil::fromApi(o);
        QCOMPARE(s.value("duration").toLongLong(), qint64(5307));
        QCOMPARE(ShowUtil::videoUrl(s, "high"), QStringLiteral("https://x/720.mp4"));
        QCOMPARE(ShowUtil::videoUrl(s, "low"), QStringLiteral("https://x/360.mp4"));
        QCOMPARE(ShowUtil::qualityForCap(s, 0), QStringLiteral("medium"));
        QCOMPARE(ShowUtil::qualityForCap(s, 360), QStringLiteral("low"));
        QVERIFY(ShowUtil::isDownloadable("https://x/a.mp4"));
        QVERIFY(!ShowUtil::isDownloadable("https://x/a.m3u8"));
        QCOMPARE(ShowUtil::fileBaseName(s, "low"), QStringLiteral("Tatort - Väterchen Frost (low)"));
        QVariantMap bad = s;
        bad["title"] = QStringLiteral("a/b:c?*\"<>| ...");
        bad["topic"] = QString();
        QCOMPARE(ShowUtil::fileBaseName(bad, "high"), QStringLiteral("a-b-c------ … (high)"));
    }

    void mediathekRequest()
    {
        const QJsonObject all = MediathekModel::requestBody(QString(), QStringList(), 0, 0, 0, 30);
        QCOMPARE(all.value("queries").toArray().size(), MediathekModel::availableChannels().size());
        QCOMPARE(all.value("future").toBool(), false);
        QVERIFY(!all.contains("duration_max"));

        const QJsonObject q = MediathekModel::requestBody(QStringLiteral(" tatort "), QStringList() << "ARD" << "ZDF", 30, 90, 60, 30);
        const QJsonArray queries = q.value("queries").toArray();
        QCOMPARE(queries.size(), 3);
        QCOMPARE(queries.at(0).toObject().value("query").toString(), QStringLiteral("tatort"));
        QCOMPARE(queries.at(0).toObject().value("fields").toArray().size(), 2);
        QCOMPARE(q.value("duration_min").toInt(), 1800);
        QCOMPARE(q.value("duration_max").toInt(), 5400);
        QCOMPARE(q.value("offset").toInt(), 60);
        QCOMPARE(q.value("future").toBool(), false);
        QCOMPARE(MediathekModel::requestBody(QStringLiteral("marie brand"), QStringList(), 0, 0, 0, 30, true)
                     .value("future").toBool(), true);
    }

    void textColor()
    {
        QCOMPARE(ChannelModel::textColorFor("#001A4B"), QStringLiteral("#ffffff"));
        QCOMPARE(ChannelModel::textColorFor("#FFE000"), QStringLiteral("#1a1a1a"));
    }

    // --- Database ----------------------------------------------------------------------
    void database()
    {
        QTemporaryDir dir;
        Database db(dir.path() + QStringLiteral("/t.sqlite"));
        QVariantMap show{{"id", "s1"}, {"title", "Eins"}, {"channel", "ARD"}};

        db.setBookmarked(show, true);
        QCOMPARE(db.shows("bookmarks").size(), 1);
        QCOMPARE(db.show("s1").value("title").toString(), QStringLiteral("Eins"));

        db.savePosition(show, 60000, 120000);
        QCOMPARE(db.state("s1").value("progress").toDouble(), 0.5);
        QCOMPARE(db.shows("continue").size(), 1);
        db.savePosition(show, 119000, 120000); // watched to the end
        QCOMPARE(db.shows("continue").size(), 0);

        db.clearPosition("s1");
        db.setBookmarked(show, false);
        QVERIFY(db.show("s1").isEmpty()); // nothing left to keep

        db.addSearch("tatort");
        db.addSearch("  Tagesschau ");
        db.addSearch("tatort");
        QCOMPARE(db.searches(), QStringList() << "tatort" << "Tagesschau");
        QCOMPARE(db.searches("tages"), QStringList() << "Tagesschau");
        QCOMPARE(db.searches("100%"), QStringList());
        db.removeSearch("tatort");
        QCOMPARE(db.searches().size(), 1);
        db.clearSearches();
        QVERIFY(db.searches().isEmpty());
    }

    void databaseDownloads()
    {
        QTemporaryDir dir;
        Database db(dir.path() + QStringLiteral("/t.sqlite"));
        QVariantMap show{{"id", "d1"}, {"title", "Zwei"}};
        db.saveShow(show);
        db.setDownload("d1", Database::Queued, "low", "/tmp/x.mp4");
        QCOMPARE(db.downloadsWithStatus(Database::Queued), QStringList() << "d1");
        db.setDownloadProgress("d1", 50, 200);
        QCOMPARE(db.state("d1").value("dlProgress").toDouble(), 0.25);
        db.setDownloadStatus("d1", Database::Done);
        QCOMPARE(db.shows("downloads").size(), 1);
        db.clearDownload("d1");
        QVERIFY(db.shows("downloads").isEmpty());
        QVERIFY(db.show("d1").isEmpty());
    }
};

QTEST_GUILESS_MAIN(TestZappy)
#include "tst_zappy.moc"
