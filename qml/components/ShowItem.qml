// SPDX-License-Identifier: GPL-3.0-only
// One Mediathek show in a list: channel, topic, title, date and length; watched progress,
// bookmark and download state underneath. Long press: bookmark, download, share.
import QtQuick 2.6
import Sailfish.Silica 1.0
import "Format.js" as Format

ListItem {
    id: item

    property var show
    // From the database; re-read when anything changes there.
    // db.revision: any change; showChanged: this show's download progress.
    property int progressTick: 0
    readonly property var info: (db.revision, progressTick, show ? db.state(show.id) : ({}))
    Connections {
        target: db
        onShowChanged: if (item.show && id === item.show.id) item.progressTick++
    }
    readonly property bool downloaded: info.dlStatus === 3
    readonly property bool downloading: info.dlStatus === 1 || info.dlStatus === 2 || info.dlStatus === 5

    contentHeight: column.height + 2 * Theme.paddingMedium
    onClicked: pageStack.push(Qt.resolvedUrl("../pages/ShowPage.qml"), { show: show })

    menu: Component {
        ContextMenu {
            MenuItem {
                visible: item.info.position > 0
                //% "Play from the start"
                text: qsTrId("zappy-play-from-start")
                onClicked: {
                    app.playShow(item.show, "", 0)
                    app.openPlayer()
                }
            }
            MenuItem {
                text: item.info.bookmarked
                      //% "Remove bookmark"
                      ? qsTrId("zappy-bookmark-remove")
                      //% "Bookmark"
                      : qsTrId("zappy-bookmark")
                onClicked: db.setBookmarked(item.show, !item.info.bookmarked)
            }
            MenuItem {
                visible: item.info.position > 0
                //% "Mark as unwatched"
                text: qsTrId("zappy-mark-unwatched")
                onClicked: db.clearPosition(item.show.id)
            }
            MenuItem {
                //% "Share link"
                text: qsTrId("zappy-share")
                onClicked: app.shareLink(item.show.website || app.videoUrl(item.show, "high"), item.show.title)
            }
        }
    }

    Column {
        id: column
        x: Theme.horizontalPageMargin
        y: Theme.paddingMedium
        width: parent.width - 2 * x
        spacing: Theme.paddingSmall / 2

        Row {
            width: parent.width
            spacing: Theme.paddingSmall

            ChannelBadge {
                id: badge
                anchors.verticalCenter: parent.verticalCenter
                channel: item.show ? item.show.channel : ""
            }
            Label {
                anchors.verticalCenter: parent.verticalCenter
                width: parent.width - badge.width - meta.width - 2 * parent.spacing
                text: item.show ? item.show.topic : ""
                color: item.highlighted ? Theme.secondaryHighlightColor : Theme.secondaryColor
                font.pixelSize: Theme.fontSizeExtraSmall
                truncationMode: TruncationMode.Fade
            }
            Label {
                id: meta
                anchors.verticalCenter: parent.verticalCenter
                text: item.show ? Format.duration(item.show.duration) : ""
                color: item.highlighted ? Theme.secondaryHighlightColor : Theme.secondaryColor
                font.pixelSize: Theme.fontSizeExtraSmall
            }
        }

        Label {
            width: parent.width
            text: item.show ? item.show.title : ""
            color: item.highlighted ? Theme.highlightColor : Theme.primaryColor
            wrapMode: Text.Wrap
            maximumLineCount: 2
            elide: Text.ElideRight
        }

        Row {
            width: parent.width
            spacing: Theme.paddingMedium

            Label {
                id: dateLabel
                anchors.verticalCenter: parent.verticalCenter
                readonly property bool preview: !!item.show && item.show.timestamp * 1000 > Date.now()
                text: item.show ? Format.showDate(item.show.timestamp) : ""
                color: preview || item.highlighted ? Theme.secondaryHighlightColor : Theme.secondaryColor
                font.pixelSize: Theme.fontSizeExtraSmall
            }
            Icon {
                anchors.verticalCenter: parent.verticalCenter
                visible: !!item.info.bookmarked
                source: "image://theme/icon-s-favorite"
                color: Theme.secondaryHighlightColor
            }
            Icon {
                anchors.verticalCenter: parent.verticalCenter
                visible: item.downloaded || item.downloading
                source: "image://theme/icon-s-cloud-download"
                color: item.downloaded ? Theme.secondaryHighlightColor : Theme.secondaryColor
            }
            Label {
                anchors.verticalCenter: parent.verticalCenter
                visible: item.downloading
                text: Math.round((item.info.dlProgress || 0) * 100) + " %"
                color: Theme.secondaryColor
                font.pixelSize: Theme.fontSizeExtraSmall
            }
        }

        // How far the user has watched.
        Rectangle {
            width: parent.width
            height: Math.max(2, Theme.paddingSmall / 3)
            visible: (item.info.progress || 0) > 0
            color: Theme.rgba(Theme.primaryColor, 0.15)
            Rectangle {
                height: parent.height
                width: parent.width * (item.info.progress || 0)
                color: Theme.highlightColor
            }
        }
    }
}
