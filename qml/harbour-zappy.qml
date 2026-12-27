// SPDX-License-Identifier: GPL-3.0-only
import QtQuick 2.6
import Sailfish.Silica 1.0
import QtMultimedia 5.6
import Nemo.KeepAlive 1.2
import Nemo.Notifications 1.0
import Sailfish.Share 1.0
import "pages"
import "components"
import "components/Format.js" as Format

ApplicationWindow {
    id: app

    // What plays: null, {kind: "live", channelId, name, color} or {kind: "show", show, quality}.
    property var current: null
    readonly property bool isLive: !!current && current.kind === "live"
    readonly property bool isShow: !!current && current.kind === "show"
    readonly property alias player: player
    readonly property bool playing: player.playbackState === MediaPlayer.PlayingState
    property string playError: ""
    // Mobile data with "ask first": the user said "play anyway" this session.
    property bool mobileAllowed: false
    readonly property int qualityCap: network.mobile ? settings.qualityMobile : settings.qualityWifi
    readonly property bool blockedOnMobile: network.mobile && settings.qualityMobile < 0 && !mobileAllowed
    property int resolveId: -1
    // Height of the picture as sent (0 = unknown), see PlayerPage's VideoOutput.
    property int videoHeight: 0
    property real pendingSeek: 0
    // Sleep timer: end time in ms since epoch, 0 = off.
    property real sleepEnd: 0
    property real now: Date.now()
    // Rises when a channel's running show changes (bindings on channelNow()).
    property int programRevision: 0

    function channelNow() {
        return isLive ? channels.get(channels.indexOf(current.channelId)) : null
    }

    function playChannel(channelId) {
        var row = channels.indexOf(channelId)
        var c = row >= 0 ? channels.get(row) : allChannels.get(allChannels.indexOf(channelId))
        if (!c || !c.channelId)
            return
        saveShowPosition()
        current = { kind: "live", channelId: c.channelId, name: c.name, color: c.color }
        allChannels.refreshProgram(c.channelId, false)
        start(c.streamUrl)
    }

    // Next/previous visible channel (step +1 / -1).
    function zap(step) {
        if (!isLive || channels.count === 0)
            return
        var row = channels.indexOf(current.channelId)
        row = (row + step + channels.count) % channels.count
        playChannel(channels.get(row).channelId)
    }

    // quality: "low", "medium", "high" or "" (from the quality cap). network: don't play from
    // a download that is still running (the user picked a quality, or the download fell behind).
    function playShow(show, quality, startMs, network) {
        if (!show || !show.id)
            return
        saveShowPosition()
        var local = downloads.localFile(show.id)
        var partial = local || network ? "" : downloads.partialFile(show.id)
        var q = quality || qualityFor(show)
        var from = startMs !== undefined ? startMs : resumePosition(show.id)
        // Resuming past what is on disk: from the network.
        if (partial && !partialCoversShow(show, from, 0))
            partial = ""
        current = { kind: "show", show: show, quality: local ? "local" : partial ? "partial" : q }
        pendingSeek = from
        start(local || partial || videoUrl(show, q))
    }

    // Playing a running download (current.quality "partial") stays this far behind what is on
    // disk; closer, or past it, playback goes on from the network at the same position.
    readonly property int partialMarginMs: 20000
    readonly property bool playingPartial: isShow && current.quality === "partial"

    // Whether position ms is safely on disk. Length: the player's, else the show's (seconds).
    function partialCoversShow(show, ms, length) {
        var f = downloads.downloadedFraction(show.id)
        if (f >= 1)
            return true
        if (f < 0)
            return false
        if (length <= 0)
            length = (show.duration || 0) * 1000
        if (length <= 0)
            return ms < partialMarginMs
        return ms + partialMarginMs < f * length
    }

    function partialCovers(ms) {
        return partialCoversShow(current.show, ms, player.duration)
    }

    function leavePartial(ms) {
        console.info("Download behind playback: going on from the network at", ms)
        playShow(current.show, "", ms, true)
    }

    // Up to where a show is loaded (ms), for the bar in the player; -1 = unknown. A running
    // download: what is on disk; a local file: all of it; streamed: position + the buffer.
    function bufferedPosition() {
        if (!isShow || player.duration <= 0)
            return -1
        if (current.quality === "local")
            return player.duration
        if (playingPartial) {
            var f = downloads.downloadedFraction(current.show.id)
            return f < 0 ? -1 : f * player.duration
        }
        var ahead = playerTuning.bufferedMs(player.duration)
        return ahead < 0 ? -1 : Math.min(player.duration, player.position + ahead)
    }

    // Every seek of a show goes through here.
    // Seeks close together are merged into one: the hardware decoder (droidvdec) rebuilds its
    // codec on every seek (drain, stop, new codec), and about 1 seek in 100 MediaCodec aborts
    // the app (exit 134), 3 s apart as 1.2 s; pausing first didn't help. Fewer seeks, fewer
    // crashes: the first goes out at once, those within seekGapMs after it become one seek to
    // the last target (8 taps on +10 s: 2-3 seeks).
    readonly property int seekGapMs: 1000
    property real seekPending: -1   // target waiting for the gap
    property real seekTarget: -1    // last target sent while the gap runs

    function seek(ms) {
        ms = Math.max(0, player.duration > 0 ? Math.min(ms, player.duration) : ms)
        if (seekGap.running) {
            seekPending = ms
            return
        }
        sendSeek(ms)
    }

    // Relative seek (±10 s): counts from a target still on its way, so taps add up.
    function seekBy(ms) {
        var from = seekPending >= 0 ? seekPending : seekGap.running && seekTarget >= 0 ? seekTarget
                                                                                    : player.position
        seek(from + ms)
    }

    function sendSeek(ms) {
        seekTarget = ms
        seekGap.restart()
        if (playingPartial && !partialCovers(ms))
            leavePartial(ms)
        else
            player.seek(ms)
    }

    // ZAPPY_FRAME_PROBE=1: how long the GUI thread (which hands the video frames to the
    // screen) was blocked, every 5 s in the journal.
    Timer {
        running: dev.frameProbe
        interval: 16
        repeat: true
        property real last: 0
        property real since: 0
        property real maxGap: 0
        property int stalls: 0
        onTriggered: {
            var now = Date.now()
            if (last > 0) {
                maxGap = Math.max(maxGap, now - last)
                if (now - last > 50)
                    stalls++
            }
            last = now
            if (since === 0)
                since = now
            if (now - since >= 5000) {
                console.info("GUI thread: longest gap " + maxGap + " ms, gaps over 50 ms: " + stalls)
                maxGap = 0
                stalls = 0
                since = now
            }
        }
    }

    Timer {
        id: seekGap
        interval: app.seekGapMs
        onTriggered: {
            if (app.seekPending >= 0) {
                var ms = app.seekPending
                app.seekPending = -1
                app.sendSeek(ms)
            } else {
                app.seekTarget = -1
            }
        }
    }

    function resumePosition(id) {
        var st = db.state(id)
        // Watched to the end: start again from the beginning.
        if (st.length > 0 && st.position >= st.length * 0.95)
            return 0
        return Math.max(0, st.position - 3000)
    }

    function videoUrl(show, q) {
        if (q === "high" && show.videoHd)
            return show.videoHd
        if (q === "low" && show.videoLow)
            return show.videoLow
        return show.video || show.videoHd || show.videoLow
    }

    function qualityFor(show) {
        var cap = qualityCap
        if (cap <= 0 || cap > 720)
            return show.videoHd ? "high" : "medium"
        if (cap >= 720)
            return "medium"
        return show.videoLow ? "low" : "medium"
    }

    function start(url) {
        playError = ""
        if (blockedOnMobile) {
            hls.cancel()
            stopTimer.stop()
            pendingUrl = ""
            player.stop()
            return
        }
        var cap = qualityCap < 0 ? 360 : qualityCap
        playerTuning.install()
        gentleStop()
        resolveId = hls.resolve(url, cap)
    }

    // Stopping a playing pipeline at once tears down Android's hardware video decoder while it
    // is still busy (droidvdec drains it on PAUSED → READY) and MediaCodec aborts the app now
    // and then (SIGABRT, exit 134). Pausing first and stopping a moment later lets it settle.
    // ZAPPY_HARD_STOP=1 stops at once (dev.hardStop).
    property string pendingUrl: ""
    function gentleStop() {
        pendingUrl = ""
        seekGap.stop()
        seekPending = -1
        seekTarget = -1
        if (player.playbackState === MediaPlayer.PlayingState && !dev.hardStop) {
            player.pause()
            stopTimer.restart()
        } else if (!stopTimer.running) {
            player.stop()
            player.source = ""
        }
    }

    Timer {
        id: stopTimer
        interval: 300
        onTriggered: {
            player.stop()
            player.source = ""
            if (app.pendingUrl !== "") {
                player.source = app.pendingUrl
                app.pendingUrl = ""
                player.play()
            }
        }
    }

    function retry() {
        if (isLive)
            playChannel(current.channelId)
        else if (isShow)
            playShow(current.show, current.quality === "local" || current.quality === "partial" ? "" : current.quality, player.position)
    }

    function allowMobile() {
        mobileAllowed = true
        retry()
    }

    function togglePlay() {
        if (playing)
            player.pause()
        else if (player.source != "")
            player.play()
        else
            retry()
    }

    function saveShowPosition() {
        if (isShow && player.duration > 0 && player.position > 0)
            db.savePosition(current.show, player.position, player.duration)
    }

    function stop() {
        saveShowPosition()
        hls.cancel()
        resolveId = -1
        stopTimer.stop()
        pendingUrl = ""
        seekGap.stop()
        seekPending = -1
        seekTarget = -1
        player.stop()
        player.source = ""
        current = null
        sleepEnd = 0
    }

    function openPlayer() {
        var top = pageStack.currentPage
        if (top && top.isPlayer)
            return
        pageStack.push(Qt.resolvedUrl("pages/PlayerPage.qml"))
    }

    function startSleep(minutes) {
        settings.sleepMinutes = minutes
        sleepEnd = Date.now() + minutes * 60000
        sleepWarned = false
    }
    property bool sleepWarned: false

    function shareText() {
        if (isLive) {
            var c = channelNow()
            return c ? c.streamUrl : ""
        }
        return isShow ? videoUrl(current.show, current.quality === "local" || current.quality === "partial" ? "high" : current.quality) : ""
    }

    // The system share sheet (e-mail, messages, Bluetooth, clipboard, …).
    function shareLink(link, title) {
        if (!link)
            return
        shareAction.title = title || "Zappy"
        shareAction.resources = [{ "type": "text/x-url", "linkTitle": title || link, "status": link }]
        shareAction.mimeType = "text/x-url"
        shareAction.trigger()
    }

    ShareAction { id: shareAction }

    initialPage: Component { LivePage { } }
    cover: Qt.resolvedUrl("cover/CoverPage.qml")
    allowedOrientations: defaultAllowedOrientations
    _defaultPageOrientations: defaultAllowedOrientations

    Component.onCompleted: {
        allChannels.refreshPrograms()
        if (dev.autoplay) {
            playChannel(dev.autoplay)
            openPlayer()
        } else if (dev.page || dev.search) {
            pageStack.push(Qt.resolvedUrl("pages/" + (dev.page || "SearchPage.qml")), {}, PageStackAction.Immediate)
        } else if (settings.startPage === "mediathek" || settings.startPage === "personal")
            startPageTimer.start()
    }

    // The attached pages exist once the Live page is active: then go there.
    Timer {
        id: startPageTimer
        interval: 50
        repeat: true
        property int tries: 0
        property int steps: 0
        onTriggered: {
            if (++tries > 60) { stop(); return }
            if (pageStack.busy || !pageStack.nextPage())
                return
            pageStack.navigateForward(PageStackAction.Immediate)
            if (++steps >= (settings.startPage === "personal" ? 2 : 1))
                stop()
        }
    }

    Connections {
        target: hls
        onResolved: {
            if (id !== app.resolveId)
                return
            app.videoHeight = videoHeight
            playerTuning.setAudioDelay(audioDelayMs)
            playerTuning.setMedia(playUrl, app.isShow ? (app.current.show.duration || 0) * 1000 : 0)
            if (stopTimer.running) {
                app.pendingUrl = playUrl
                return
            }
            player.source = playUrl
            player.play()
        }
    }

    Connections {
        target: allChannels
        onProgramChanged: app.programRevision++
    }

    Connections {
        target: network
        onMobileChanged: {
            // Wi-Fi gone while a live stream plays with a different cap: restart with the new cap.
            if (app.isLive && settings.qualityWifi !== settings.qualityMobile)
                app.retry()
        }
    }

    MediaPlayer {
        id: player
        autoLoad: true
        onError: {
            if (error === MediaPlayer.NoError)
                return
            console.warn("Playback error", error, errorString)
            app.playError = errorString || "error"
        }
        onStatusChanged: {
            if (app.pendingSeek > 0 && (status === MediaPlayer.Buffered || status === MediaPlayer.Loaded) && seekable) {
                seek(app.pendingSeek)
                app.pendingSeek = 0
            }
            if (status === MediaPlayer.EndOfMedia && app.playingPartial
                    && downloads.downloadedFraction(app.current.show.id) < 1) {
                // The end of what was on disk, not of the show.
                app.leavePartial(position)
                return
            }
            if (status === MediaPlayer.EndOfMedia && app.isShow) {
                db.savePosition(app.current.show, duration, duration)
            }
        }
        onPlaybackStateChanged: hls.setActive(playbackState !== MediaPlayer.PausedState)
        // Data flows: the player has read the live playlists (HlsResolver::started).
        onBufferProgressChanged: if (bufferProgress > 0) hls.started(app.resolveId)
        onSeekableChanged: {
            if (seekable && app.pendingSeek > 0) {
                seek(app.pendingSeek)
                app.pendingSeek = 0
            }
        }
    }

    Timer {
        interval: 1000
        repeat: true
        running: app.playingPartial && app.playing
        onTriggered: {
            if (!app.partialCovers(player.position))
                app.leavePartial(player.position)
        }
    }

    // Playback position of Mediathek shows, for "continue watching".
    Timer {
        interval: 5000
        repeat: true
        running: app.isShow && app.playing
        onTriggered: app.saveShowPosition()
    }

    // Clock for progress bars and the sleep timer.
    Timer {
        interval: 1000
        repeat: true
        running: app.sleepEnd > 0 || app.isLive
        onTriggered: {
            app.now = Date.now()
            if (app.sleepEnd <= 0)
                return
            var left = app.sleepEnd - app.now
            if (left <= 0) {
                app.sleepEnd = 0
                player.pause()
                app.saveShowPosition()
            } else if (left < 30000 && !app.sleepWarned) {
                app.sleepWarned = true
                //% "Sleep timer: playback stops in 30 seconds"
                sleepNotice.previewSummary = qsTrId("zappy-sleep-almost")
                sleepNotice.publish()
            }
        }
    }

    // In the background: keep playing (sound) or pause, as set.
    Connections {
        target: Qt.application
        onStateChanged: {
            if (Qt.application.state !== Qt.ApplicationActive) {
                app.saveShowPosition()
                if (!settings.backgroundPlayback && app.playing)
                    player.pause()
            }
        }
    }

    DisplayBlanking {
        preventBlanking: app.playing && Qt.application.state === Qt.ApplicationActive
    }

    // Downloads continue with the screen off.
    KeepAlive {
        enabled: downloads.active
    }

    Notification {
        id: sleepNotice
        appName: "Zappy"
        isTransient: true
    }

    Notification {
        id: downloadNotice
        appName: "Zappy"
        appIcon: "harbour-zappy"
    }

    Connections {
        target: downloads
        onFinished: {
            //% "Download finished"
            downloadNotice.summary = qsTrId("zappy-download-finished")
            downloadNotice.body = title
            downloadNotice.previewSummary = downloadNotice.summary
            downloadNotice.previewBody = title
            downloadNotice.replacesId = 0
            downloadNotice.publish()
        }
        onFailed: {
            //% "Download failed"
            downloadNotice.summary = qsTrId("zappy-download-failed")
            downloadNotice.body = title + (error ? " (" + error + ")" : "")
            downloadNotice.previewSummary = downloadNotice.summary
            downloadNotice.previewBody = downloadNotice.body
            downloadNotice.replacesId = 0
            downloadNotice.publish()
        }
    }

    MediaControls { }
}
