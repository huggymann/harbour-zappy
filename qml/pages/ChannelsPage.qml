// SPDX-License-Identifier: GPL-3.0-only
// Which live channels show, and in which order (long press to move).
import QtQuick 2.6
import Sailfish.Silica 1.0

Page {
    id: page

    allowedOrientations: Orientation.All

    SilicaListView {
        id: list
        anchors.fill: parent
        model: allChannels

        header: Column {
            width: list.width
            PageHeader {
                //% "Channels"
                title: qsTrId("zappy-channels")
            }
            Label {
                x: Theme.horizontalPageMargin
                width: parent.width - 2 * x
                wrapMode: Text.Wrap
                color: Theme.secondaryHighlightColor
                font.pixelSize: Theme.fontSizeSmall
                //% "Untick channels you do not watch. Long press a channel to move it."
                text: qsTrId("zappy-channels-help")
                bottomPadding: Theme.paddingLarge
            }
        }

        PullDownMenu {
            MenuItem {
                //% "Reset order and show all"
                text: qsTrId("zappy-channels-reset")
                onClicked: allChannels.resetOrder()
            }
        }

        delegate: ListItem {
            id: row
            contentHeight: Theme.itemSizeMedium
            menu: Component {
                ContextMenu {
                    MenuItem {
                        visible: index > 0
                        //% "Move to the top"
                        text: qsTrId("zappy-move-top")
                        onClicked: allChannels.move(index, 0)
                    }
                    MenuItem {
                        visible: index > 0
                        //% "Move up"
                        text: qsTrId("zappy-move-up")
                        onClicked: allChannels.move(index, index - 1)
                    }
                    MenuItem {
                        visible: index < list.count - 1
                        //% "Move down"
                        text: qsTrId("zappy-move-down")
                        onClicked: allChannels.move(index, index + 1)
                    }
                    MenuItem {
                        visible: index < list.count - 1
                        //% "Move to the bottom"
                        text: qsTrId("zappy-move-bottom")
                        onClicked: allChannels.move(index, list.count - 1)
                    }
                }
            }

            Rectangle {
                id: swatch
                x: Theme.horizontalPageMargin
                anchors.verticalCenter: parent.verticalCenter
                width: Theme.iconSizeMedium
                height: width
                radius: Theme.paddingSmall
                color: model.color
                opacity: model.hidden ? 0.4 : 1
            }

            Label {
                anchors {
                    left: swatch.right
                    leftMargin: Theme.paddingLarge
                    right: toggle.left
                    verticalCenter: parent.verticalCenter
                }
                text: model.name
                truncationMode: TruncationMode.Fade
                color: row.highlighted ? Theme.highlightColor
                                       : model.hidden ? Theme.secondaryColor : Theme.primaryColor
            }

            Switch {
                id: toggle
                anchors {
                    right: parent.right
                    rightMargin: Theme.horizontalPageMargin - Theme.paddingLarge
                    verticalCenter: parent.verticalCenter
                }
                checked: !model.hidden
                onClicked: allChannels.setHidden(model.channelId, !checked)
            }

            onClicked: allChannels.setHidden(model.channelId, !model.hidden)
        }

        VerticalScrollDecorator { }
    }
}
