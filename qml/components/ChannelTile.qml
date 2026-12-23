// SPDX-License-Identifier: GPL-3.0-only
// One live channel in the grid: the channel's colour with its name, the running show and how
// far it is (docs/decisions/0004-channel-tiles.md).
import QtQuick 2.6
import Sailfish.Silica 1.0

GridItem {
    id: tile

    readonly property bool current: app.isLive && app.current.channelId === model.channelId
    signal programInfo()

    contentHeight: height
    menu: Component {
        ContextMenu {
            MenuItem {
                //% "Programme info"
                text: qsTrId("zappy-program-info")
                onClicked: tile.programInfo()
            }
            MenuItem {
                //% "Hide channel"
                text: qsTrId("zappy-channel-hide")
                onClicked: allChannels.setHidden(model.channelId, true)
            }
        }
    }

    Rectangle {
        id: card
        anchors {
            fill: parent
            margins: Theme.paddingSmall / 2
        }
        color: model.color
        radius: Theme.paddingSmall
        border.width: tile.current ? Math.max(2, Theme.paddingSmall / 2) : 0
        border.color: Theme.highlightColor
        clip: true

        Column {
            anchors {
                left: parent.left
                right: parent.right
                top: parent.top
                margins: Theme.paddingMedium
            }
            spacing: -Theme.paddingSmall / 2

            Label {
                width: parent.width
                text: model.name
                color: model.textColor
                font.pixelSize: Theme.fontSizeLarge
                font.bold: true
                truncationMode: TruncationMode.Fade
            }
        }

        Column {
            anchors {
                left: parent.left
                right: parent.right
                bottom: progressTrack.top
                margins: Theme.paddingMedium
            }

            Label {
                width: parent.width
                visible: text !== ""
                text: model.showTitle
                color: model.textColor
                font.pixelSize: Theme.fontSizeExtraSmall
                wrapMode: Text.Wrap
                maximumLineCount: 2
                elide: Text.ElideRight
            }
            Label {
                width: parent.width
                visible: model.startTime && model.endTime && !isNaN(model.endTime.getTime())
                text: visible ? Qt.formatTime(model.startTime, "hh:mm") + " – " + Qt.formatTime(model.endTime, "hh:mm") : ""
                color: model.textColor
                opacity: 0.7
                font.pixelSize: Theme.fontSizeTiny
            }
        }

        Rectangle {
            id: progressTrack
            anchors {
                left: parent.left
                right: parent.right
                bottom: parent.bottom
            }
            height: Math.max(3, Theme.paddingSmall / 2)
            color: Qt.rgba(0, 0, 0, 0.25)
            visible: model.progress >= 0

            Rectangle {
                height: parent.height
                width: parent.width * Math.max(0, model.progress)
                color: model.textColor
                opacity: 0.85
            }
        }

    }
}
