// SPDX-License-Identifier: GPL-3.0-only
// What runs on a live channel now.
import QtQuick 2.6
import Sailfish.Silica 1.0
import "../components/Format.js" as Format

Page {
    id: page

    property string channelId
    readonly property var channel: (app.programRevision, channels.get(channels.indexOf(channelId)).channelId
                                    ? channels.get(channels.indexOf(channelId))
                                    : allChannels.get(allChannels.indexOf(channelId)))
    readonly property bool hasTime: !!channel && !!channel.endTime && !isNaN(channel.endTime.getTime())

    allowedOrientations: Orientation.All
    Component.onCompleted: allChannels.refreshProgram(channelId, true)

    SilicaFlickable {
        anchors.fill: parent
        contentHeight: column.height + Theme.paddingLarge

        PullDownMenu {
            MenuItem {
                //% "Share stream"
                text: qsTrId("zappy-share-stream")
                onClicked: app.shareLink(page.channel.streamUrl, page.channel.name)
            }
            MenuItem {
                //% "Watch"
                text: qsTrId("zappy-watch")
                onClicked: {
                    app.playChannel(page.channelId)
                    app.openPlayer()
                }
            }
        }

        Column {
            id: column
            width: parent.width
            spacing: Theme.paddingMedium

            PageHeader {
                title: page.channel ? page.channel.name : ""
                description: page.hasTime ? Format.time(page.channel.startTime) + " – " + Format.time(page.channel.endTime) : ""
            }

            Label {
                x: Theme.horizontalPageMargin
                width: parent.width - 2 * x
                wrapMode: Text.Wrap
                color: Theme.highlightColor
                font.pixelSize: Theme.fontSizeLarge
                text: page.channel && page.channel.showTitle
                      ? page.channel.showTitle
                      //% "No programme information"
                      : qsTrId("zappy-no-program")
            }
            Label {
                x: Theme.horizontalPageMargin
                width: parent.width - 2 * x
                visible: text !== ""
                wrapMode: Text.Wrap
                color: Theme.secondaryHighlightColor
                text: page.channel ? page.channel.showSubtitle || "" : ""
            }
            ProgressBar {
                width: parent.width
                visible: page.hasTime
                minimumValue: 0
                maximumValue: 1
                value: (app.now, page.channel ? Math.max(0, page.channel.progress) : 0)
                //% "%1 min left"
                label: page.hasTime ? qsTrId("zappy-minutes-left").arg(Math.max(0, Math.round((page.channel.endTime.getTime() - app.now) / 60000))) : ""
            }
            Label {
                x: Theme.horizontalPageMargin
                width: parent.width - 2 * x
                visible: text !== ""
                wrapMode: Text.Wrap
                color: Theme.primaryColor
                font.pixelSize: Theme.fontSizeSmall
                text: page.channel ? page.channel.showDescription || "" : ""
            }
        }

        VerticalScrollDecorator { }
    }
}
