// SPDX-License-Identifier: GPL-3.0-only
// MPRIS: lock screen, events view, headset and Bluetooth buttons control the player.
import QtQuick 2.6
import QtMultimedia 5.6
import Amber.Mpris 1.0
import "Format.js" as Format

MprisPlayer {
    id: mpris

    readonly property bool here: !!app.current

    serviceName: "harbour-zappy"
    identity: "Zappy"
    desktopEntry: "harbour-zappy"
    supportedUriSchemes: []
    supportedMimeTypes: []

    // Read once by MPRIS clients: always on.
    canControl: true
    canPlay: here && !app.playing
    canPause: here && app.playing
    // Live: next/previous channel. Shows: jump 10 s.
    canGoNext: here
    canGoPrevious: here
    canSeek: here && app.isShow && app.player.seekable

    playbackStatus: !here ? Mpris.Stopped : app.playing ? Mpris.Playing : Mpris.Paused

    function updateMeta() {
        var c = app.isLive ? app.channelNow() : null
        if (app.isLive) {
            metaData.title = c && c.showTitle ? c.showTitle : app.current.name
            metaData.contributingArtist = app.current.name
            metaData.duration = 0
        } else if (app.isShow) {
            metaData.title = app.current.show.title
            metaData.contributingArtist = Format.channelName(app.current.show.channel)
                    + (app.current.show.topic ? " · " + app.current.show.topic : "")
            metaData.duration = app.player.duration
        } else {
            metaData.title = ""
            metaData.contributingArtist = ""
        }
    }

    property Connections appSync: Connections {
        target: app
        onCurrentChanged: mpris.updateMeta()
    }
    property Connections programSync: Connections {
        target: allChannels
        onProgramChanged: if (app.isLive && id === app.current.channelId) mpris.updateMeta()
    }
    property Connections durationSync: Connections {
        target: app.player
        onDurationChanged: mpris.updateMeta()
    }

    onPositionRequested: position = app.player.position
    onPlayRequested: app.togglePlay()
    onPauseRequested: app.player.pause()
    onPlayPauseRequested: app.togglePlay()
    onStopRequested: app.player.pause()
    onNextRequested: app.isLive ? app.zap(1) : app.player.seek(app.player.position + 10000)
    onPreviousRequested: app.isLive ? app.zap(-1) : app.player.seek(Math.max(0, app.player.position - 10000))
    onSeekRequested: {
        var p = Math.max(0, app.player.position + offset)
        app.player.seek(p)
        seeked(p)
    }
    onSetPositionRequested: {
        app.player.seek(position)
        seeked(position)
    }
}
