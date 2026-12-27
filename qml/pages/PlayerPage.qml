// SPDX-License-Identifier: GPL-3.0-only
// Full-screen player for live channels and Mediathek shows. Tap shows the controls; the
// pull-down menu has programme info, sleep timer, subtitles, quality and sharing.
import QtQuick 2.6
import Sailfish.Silica 1.0
import QtMultimedia 5.6
import harbour.zappy 1.0
import "../components"
import "../components/Format.js" as Format

Page {
    id: page

    readonly property bool isPlayer: true
    readonly property var channel: app.isLive ? (app.programRevision, app.channelNow()) : null
    readonly property var show: app.isShow ? app.current.show : null
    readonly property bool busy: app.resolveId >= 0 && !app.playError && !app.blockedOnMobile
                                 && (app.player.status === MediaPlayer.Loading
                                     || app.player.status === MediaPlayer.Stalled
                                     || app.player.status === MediaPlayer.NoMedia
                                     || (app.player.status === MediaPlayer.Buffering && !app.playing))
    property bool controlsVisible: true
    property bool zoomed: dev.zoom === "1"

    allowedOrientations: settings.landscapePlayer ? Orientation.LandscapeMask : Orientation.All
    showNavigationIndicator: controlsVisible
    backgroundColor: "black"

    // Leaving the player ends playback (swipe back); minimising the app does not.
    Component.onDestruction: app.stop()

    function showControls() {
        controlsVisible = true
        hideTimer.restart()
    }

    Timer {
        id: hideTimer
        interval: 4000
        running: page.controlsVisible && app.playing && !dev.keepControls
        onTriggered: page.controlsVisible = false
    }

    SubtitleTrack {
        id: subtitles
        source: page.show && settings.subtitles
                ? (downloads.localSubtitle(page.show.id) || page.show.subtitle || "") : ""
        position: app.player.position
    }

    SilicaFlickable {
        anchors.fill: parent
        contentHeight: height

        PullDownMenu {
            visible: page.controlsVisible
            MenuItem {
                //% "Share link"
                text: qsTrId("zappy-share")
                onClicked: app.shareLink(app.shareText(),
                                         page.show ? page.show.title : (page.channel ? page.channel.name : ""))
            }
            MenuItem {
                visible: !!page.show && !!page.show.subtitle
                text: settings.subtitles
                      //% "Subtitles off"
                      ? qsTrId("zappy-subtitles-off")
                      //% "Subtitles on"
                      : qsTrId("zappy-subtitles-on")
                onClicked: settings.subtitles = !settings.subtitles
            }
            MenuItem {
                //% "Quality"
                text: qsTrId("zappy-quality")
                visible: !(app.isShow && app.current.quality === "local")
                onClicked: pageStack.push(Qt.resolvedUrl("QualityPage.qml"))
            }
            MenuItem {
                text: app.sleepEnd > 0
                      //% "Sleep timer: %1"
                      ? qsTrId("zappy-sleep-running").arg(Format.clock(app.sleepEnd - app.now))
                      //% "Sleep timer"
                      : qsTrId("zappy-sleep")
                onClicked: pageStack.push(Qt.resolvedUrl("SleepTimerPage.qml"))
            }
            MenuItem {
                //% "About this show"
                readonly property string showInfo: qsTrId("zappy-show-info")
                text: page.show ? showInfo : qsTrId("zappy-program-info")
                onClicked: {
                    if (page.show)
                        pageStack.push(Qt.resolvedUrl("ShowPage.qml"), { show: page.show, fromPlayer: true })
                    else if (page.channel)
                        pageStack.push(Qt.resolvedUrl("ProgramInfoPage.qml"), { channelId: page.channel.channelId })
                }
            }
        }

        VideoOutput {
            id: video
            // The 16:9 picture fitted into the screen, or filling it when zoomed (the rest cut
            // off). Sized here: Sailfish's video renderer reports no source size and ignores
            // fillMode.
            readonly property real aspect: 16 / 9
            readonly property bool wider: parent.width / Math.max(1, parent.height) > aspect
            readonly property bool byHeight: page.zoomed ? !wider : wider
            anchors.centerIn: parent
            width: byHeight ? parent.height * aspect : parent.width
            height: byHeight ? parent.height : parent.width / aspect
            source: app.player
            // Android's decoders hand over a picture whose height is no multiple of 16 padded
            // (1080 → 1088, 360 → 368), and the renderer fits that padded size: the picture came
            // out 0.7 % (1080p) to 2.2 % (360p) too narrow. Stretched back by the same factor.
            transform: Scale {
                origin.x: video.width / 2
                origin.y: video.height / 2
                xScale: app.videoHeight > 0 && app.videoHeight % 16 !== 0
                        ? Math.ceil(app.videoHeight / 16) * 16 / app.videoHeight : 1
            }
        }

        MouseArea {
            anchors.fill: parent
            onClicked: page.controlsVisible ? (page.controlsVisible = false) : page.showControls()
            onDoubleClicked: page.zoomed = !page.zoomed
        }

        // Subtitles
        Label {
            anchors {
                horizontalCenter: parent.horizontalCenter
                bottom: parent.bottom
                bottomMargin: page.controlsVisible ? bottomBar.height + Theme.paddingLarge : Theme.paddingLarge * 2
            }
            width: Math.min(implicitWidth, parent.width - 4 * Theme.horizontalPageMargin)
            visible: text !== ""
            text: subtitles.text
            color: "white"
            wrapMode: Text.Wrap
            horizontalAlignment: Text.AlignHCenter
            font.pixelSize: page.isLandscape ? Theme.fontSizeMedium : Theme.fontSizeSmall
            textFormat: Text.PlainText
            style: Text.Outline
            styleColor: "black"

            Rectangle {
                z: -1
                anchors {
                    fill: parent
                    margins: -Theme.paddingSmall
                }
                color: Qt.rgba(0, 0, 0, 0.55)
                radius: Theme.paddingSmall
            }
        }

        BusyIndicator {
            anchors.centerIn: parent
            size: BusyIndicatorSize.Large
            running: page.busy
        }

        // Problems: playback error or mobile data switched off.
        Column {
            anchors.centerIn: parent
            width: parent.width - 4 * Theme.horizontalPageMargin
            spacing: Theme.paddingLarge
            visible: app.playError !== "" || app.blockedOnMobile

            Label {
                width: parent.width
                horizontalAlignment: Text.AlignHCenter
                wrapMode: Text.Wrap
                color: "white"
                font.pixelSize: Theme.fontSizeLarge
                text: app.blockedOnMobile
                      //% "Streaming over mobile data is switched off"
                      ? qsTrId("zappy-mobile-blocked")
                      //% "This stream cannot be played"
                      : qsTrId("zappy-play-error")
            }
            Label {
                width: parent.width
                horizontalAlignment: Text.AlignHCenter
                wrapMode: Text.Wrap
                color: Theme.rgba("white", 0.7)
                font.pixelSize: Theme.fontSizeSmall
                text: app.blockedOnMobile
                      //% "You can change this in the settings."
                      ? qsTrId("zappy-mobile-blocked-hint")
                      //% "Some channels and shows can only be watched in Germany. The connection may also be too slow. (%1)"
                      : qsTrId("zappy-play-error-hint").arg(app.playError)
            }
            Button {
                anchors.horizontalCenter: parent.horizontalCenter
                text: app.blockedOnMobile
                      //% "Play anyway"
                      ? qsTrId("zappy-play-anyway")
                      //% "Try again"
                      : qsTrId("zappy-retry")
                onClicked: app.blockedOnMobile ? app.allowMobile() : app.retry()
            }
        }

        // Top: what is on.
        Rectangle {
            id: topBar
            anchors {
                left: parent.left
                right: parent.right
                top: parent.top
            }
            height: titleColumn.height + 2 * Theme.paddingLarge
            opacity: page.controlsVisible ? 1 : 0
            visible: opacity > 0
            Behavior on opacity { FadeAnimator { } }
            gradient: Gradient {
                GradientStop { position: 0; color: Qt.rgba(0, 0, 0, 0.75) }
                GradientStop { position: 1; color: "transparent" }
            }

            Column {
                id: titleColumn
                anchors {
                    left: parent.left
                    right: parent.right
                    top: parent.top
                    margins: Theme.paddingLarge
                    leftMargin: Theme.horizontalPageMargin * 2
                    rightMargin: Theme.horizontalPageMargin * 2
                }
                Label {
                    width: parent.width
                    color: Theme.highlightColor
                    font.pixelSize: Theme.fontSizeSmall
                    truncationMode: TruncationMode.Fade
                    text: page.channel ? page.channel.name
                                       : page.show ? Format.channelName(page.show.channel) + (page.show.topic ? " · " + page.show.topic : "") : ""
                }
                Label {
                    width: parent.width
                    color: "white"
                    font.pixelSize: Theme.fontSizeLarge
                    truncationMode: TruncationMode.Fade
                    text: page.channel ? (page.channel.showTitle || "") : page.show ? page.show.title : ""
                }
                Label {
                    width: parent.width
                    visible: text !== ""
                    color: Theme.rgba("white", 0.7)
                    font.pixelSize: Theme.fontSizeExtraSmall
                    truncationMode: TruncationMode.Fade
                    text: page.channel ? (page.channel.showSubtitle || "") : ""
                }
            }
        }

        // Middle: play/pause with channel switch (live) or jumps (shows).
        Row {
            anchors.centerIn: parent
            spacing: Theme.paddingLarge * 3
            opacity: page.controlsVisible && !page.busy && app.playError === "" && !app.blockedOnMobile ? 1 : 0
            visible: opacity > 0
            Behavior on opacity { FadeAnimator { } }

            IconButton {
                anchors.verticalCenter: parent.verticalCenter
                icon.source: app.isLive ? "image://theme/icon-m-previous" : "image://theme/icon-m-10s-back"
                onClicked: {
                    page.showControls()
                    if (app.isLive)
                        app.zap(-1)
                    else
                        app.seekBy(-10000)
                }
            }
            IconButton {
                anchors.verticalCenter: parent.verticalCenter
                icon.source: app.playing ? "image://theme/icon-l-pause" : "image://theme/icon-l-play"
                onClicked: {
                    page.showControls()
                    app.togglePlay()
                }
            }
            IconButton {
                anchors.verticalCenter: parent.verticalCenter
                icon.source: app.isLive ? "image://theme/icon-m-next" : "image://theme/icon-m-10s-forward"
                onClicked: {
                    page.showControls()
                    if (app.isLive)
                        app.zap(1)
                    else
                        app.seekBy(10000)
                }
            }
        }

        // Bottom: position (shows) or the running show's progress (live).
        Rectangle {
            id: bottomBar
            anchors {
                left: parent.left
                right: parent.right
                bottom: parent.bottom
            }
            height: bottomColumn.height + Theme.paddingLarge
            opacity: page.controlsVisible ? 1 : 0
            visible: opacity > 0
            Behavior on opacity { FadeAnimator { } }
            gradient: Gradient {
                GradientStop { position: 0; color: "transparent" }
                GradientStop { position: 1; color: Qt.rgba(0, 0, 0, 0.75) }
            }

            Column {
                id: bottomColumn
                anchors {
                    left: parent.left
                    right: parent.right
                    bottom: parent.bottom
                    bottomMargin: Theme.paddingMedium
                }

                Slider {
                    id: seekSlider
                    width: parent.width
                    visible: app.isShow
                    minimumValue: 0
                    maximumValue: Math.max(1, app.player.duration)
                    enabled: app.player.seekable
                    valueText: Format.clock(sliderValue) + " / " + Format.clock(app.player.duration)
                    onReleased: {
                        app.seek(sliderValue)
                        page.showControls()
                    }
                    onPressedChanged: if (pressed) hideTimer.stop()
                    Binding {
                        target: seekSlider
                        property: "value"
                        value: app.player.position
                        when: !seekSlider.down
                    }

                    // What is loaded ahead, like Zapp's bar: a paler glass line between the
                    // groove and the progress. Geometry of Silica's Slider (5.1): the groove is
                    // _backgroundItem, the progress _progressBarItem.
                    property real buffered: -1
                    Timer {
                        interval: 1000
                        repeat: true
                        triggeredOnStart: true
                        running: page.controlsVisible && app.isShow && Qt.application.active
                        onTriggered: seekSlider.buffered = app.bufferedPosition()
                    }
                    Rectangle {
                        id: bufLine
                        readonly property Item groove: seekSlider._backgroundItem || null
                        readonly property real share: seekSlider.buffered > 0 && seekSlider.maximumValue > 0
                                                      ? Math.min(1, seekSlider.buffered / seekSlider.maximumValue) : 0
                        // The groove item is wider than the line it paints by paddingMedium per side.
                        readonly property real lineX: groove ? groove.x + Theme.paddingMedium : 0
                        readonly property real lineWidth: groove ? groove.width - 2 * Theme.paddingMedium : 0
                        visible: groove !== null && share > 0
                        x: lineX
                        width: lineWidth * share
                        height: Math.max(2, Math.round(Theme.paddingSmall / 2))
                        radius: height / 2
                        anchors.verticalCenter: groove ? groove.verticalCenter : undefined
                        z: groove ? groove.z + 0.5 : 0
                        color: Theme.rgba(Theme.primaryColor, 0.4)
                    }
                    Component.onCompleted: {
                        // Draw the progress and the handle over the buffered line.
                        if (seekSlider._progressBarItem)
                            seekSlider._progressBarItem.z = 1
                        if (seekSlider._highlightItem)
                            seekSlider._highlightItem.z = 2
                    }
                }

                Item {
                    width: parent.width
                    height: liveRow.height + Theme.paddingMedium
                    visible: app.isLive

                    Row {
                        id: liveRow
                        anchors {
                            left: parent.left
                            right: parent.right
                            leftMargin: Theme.horizontalPageMargin * 2
                            rightMargin: Theme.horizontalPageMargin * 2
                        }
                        spacing: Theme.paddingMedium

                        Rectangle {
                            anchors.verticalCenter: parent.verticalCenter
                            width: liveLabel.width + 2 * Theme.paddingSmall
                            height: liveLabel.height
                            radius: Theme.paddingSmall / 2
                            color: "#d0021b"
                            Label {
                                id: liveLabel
                                anchors.centerIn: parent
                                //% "LIVE"
                                text: qsTrId("zappy-live-badge")
                                color: "white"
                                font.pixelSize: Theme.fontSizeTiny
                                font.bold: true
                            }
                        }
                        Label {
                            id: timeLabel
                            anchors.verticalCenter: parent.verticalCenter
                            color: "white"
                            font.pixelSize: Theme.fontSizeExtraSmall
                            visible: text !== ""
                            text: page.channel && page.channel.endTime && !isNaN(page.channel.endTime.getTime())
                                  ? Format.time(page.channel.startTime) + " – " + Format.time(page.channel.endTime) : ""
                        }
                        Item {
                            anchors.verticalCenter: parent.verticalCenter
                            width: parent.width - x
                            height: Theme.paddingSmall
                            visible: page.channel && page.channel.progress >= 0
                            Rectangle {
                                anchors.fill: parent
                                radius: height / 2
                                color: Qt.rgba(1, 1, 1, 0.3)
                            }
                            Rectangle {
                                height: parent.height
                                radius: height / 2
                                width: parent.width * (page.channel && page.channel.progress > 0 ? page.channel.progress : 0)
                                color: Theme.highlightColor
                                // Reads app.now so it moves while the page is open.
                                property real tick: app.now
                            }
                        }
                    }
                }
            }
        }
    }
}
