// SPDX-License-Identifier: GPL-3.0-only
// Cover: the channel or show that plays (in the channel's colour), play/pause and next channel.
import QtQuick 2.6
import Sailfish.Silica 1.0
import "../components/Format.js" as Format

CoverBackground {
    id: cover

    readonly property var channel: app.isLive ? (app.programRevision, app.channelNow()) : null
    readonly property var show: app.isShow ? app.current.show : null
    readonly property string tint: channel ? channel.color : show ? Format.channelColor(show.channel) : ""

    Rectangle {
        anchors.fill: parent
        visible: cover.tint !== ""
        color: cover.tint
        opacity: 0.55
    }

    Column {
        anchors {
            left: parent.left
            right: parent.right
            top: parent.top
            margins: Theme.paddingLarge
        }
        spacing: Theme.paddingSmall
        visible: !!app.current

        Label {
            width: parent.width
            font.pixelSize: Theme.fontSizeLarge
            font.bold: true
            truncationMode: TruncationMode.Fade
            color: Theme.primaryColor
            text: cover.channel ? cover.channel.name : cover.show ? Format.channelName(cover.show.channel) : ""
        }
        Label {
            width: parent.width
            wrapMode: Text.Wrap
            maximumLineCount: 4
            elide: Text.ElideRight
            color: Theme.highlightColor
            font.pixelSize: Theme.fontSizeSmall
            text: cover.channel ? (cover.channel.showTitle || "") : cover.show ? cover.show.title : ""
        }
        Label {
            width: parent.width
            visible: app.sleepEnd > 0
            color: Theme.secondaryColor
            font.pixelSize: Theme.fontSizeExtraSmall
            text: "⏾ " + Format.clock(app.sleepEnd - app.now)
        }
    }

    Column {
        anchors.centerIn: parent
        width: parent.width - 2 * Theme.paddingLarge
        spacing: Theme.paddingMedium
        visible: !app.current

        Image {
            anchors.horizontalCenter: parent.horizontalCenter
            source: "/usr/share/icons/hicolor/128x128/apps/harbour-zappy.png"
            width: Theme.iconSizeLarge
            height: width
            sourceSize { width: width; height: height }
        }
        Label {
            width: parent.width
            horizontalAlignment: Text.AlignHCenter
            text: "Zappy"
            color: Theme.highlightColor
        }
    }

    CoverActionList {
        enabled: !!app.current
        CoverAction {
            iconSource: app.playing ? "image://theme/icon-cover-pause" : "image://theme/icon-cover-play"
            onTriggered: app.togglePlay()
        }
        CoverAction {
            iconSource: "image://theme/icon-cover-next"
            onTriggered: app.isLive ? app.zap(1) : app.player.seek(app.player.position + 10000)
        }
    }
}
