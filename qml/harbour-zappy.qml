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

    // Every seek of a show goes through here.
    function seek(ms) {
        if (playingPartial && !partialCovers(ms))
            leavePartial(ms)
        else
            player.seek(ms)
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
