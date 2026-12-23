// SPDX-License-Identifier: GPL-3.0-only
// Start page: the live channels. Swipe left for the Mediathek and "My shows".
import QtQuick 2.6
import Sailfish.Silica 1.0
import "../components"

Page {
    id: page

    readonly property bool isHome: true
    allowedOrientations: Orientation.All

    onStatusChanged: {
        if (status === PageStatus.Active) {
            if (!canNavigateForward)
                pageStack.pushAttached(Qt.resolvedUrl("MediathekPage.qml"))
            allChannels.refreshPrograms()
        }
    }

    SilicaGridView {
        id: grid

        readonly property int columns: page.isPortrait ? 2 : 4

        // Inset by the page margin; the header reaches back to the page's edges.
        readonly property real sideMargin: Theme.horizontalPageMargin - Theme.paddingSmall / 2
        x: sideMargin
        width: parent.width - 2 * sideMargin
        height: parent.height
        cellWidth: Math.floor(width / columns)
        cellHeight: Math.round(cellWidth * 0.72)
        model: channels

        header: Item {
            width: grid.width
            height: header.height
            PageHeader {
                id: header
                x: -grid.x
                width: page.width
                //% "Live"
                title: qsTrId("zappy-live")
                description: "Zappy"
            }
        }

        PullDownMenu {
            MenuItem {
                //% "About Zappy"
                text: qsTrId("zappy-about")
                onClicked: pageStack.push(Qt.resolvedUrl("AboutPage.qml"))
            }
            MenuItem {
                //% "Settings"
                text: qsTrId("zappy-settings")
                onClicked: pageStack.push(Qt.resolvedUrl("SettingsPage.qml"))
            }
            MenuItem {
                visible: !!app.current
                //% "Back to the player"
                text: qsTrId("zappy-back-to-player")
                onClicked: app.openPlayer()
            }
        }

        delegate: ChannelTile {
            width: grid.cellWidth
            height: grid.cellHeight
            onClicked: {
                app.playChannel(model.channelId)
                app.openPlayer()
            }
            onProgramInfo: pageStack.push(Qt.resolvedUrl("ProgramInfoPage.qml"), { channelId: model.channelId })
        }

        ViewPlaceholder {
            enabled: grid.count === 0
            //% "All channels are hidden"
            text: qsTrId("zappy-all-hidden")
            //% "Settings → Channels shows them again"
            hintText: qsTrId("zappy-all-hidden-hint")
        }

        VerticalScrollDecorator { }
    }
}
