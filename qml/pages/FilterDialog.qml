// SPDX-License-Identifier: GPL-3.0-only
// Which Mediathek channels and how long shows may be; on the newest list also whether shows
// online before their TV date are listed.
import QtQuick 2.6
import Sailfish.Silica 1.0
import "../components/Format.js" as Format

Dialog {
    id: dialog

    property var channels: []
    property int minDuration: 0
    property int maxDuration: 0
    property bool future: false
    // Only the newest list has the switch; the search always finds them.
    property bool showFuture: false
    property var selected: ({})

    allowedOrientations: Orientation.All

    Component.onCompleted: {
        var s = {}
        for (var i = 0; i < channels.length; ++i)
            s[channels[i]] = true
        selected = s
    }

    onAccepted: {
        var out = []
        for (var i = 0; i < mediathekChannels.length; ++i)
            if (selected[mediathekChannels[i]])
                out.push(mediathekChannels[i])
        // All ticked is the same as none: no channel filter.
        channels = out.length === mediathekChannels.length ? [] : out
        minDuration = minCombo.values[minCombo.currentIndex]
        maxDuration = maxCombo.values[maxCombo.currentIndex]
        if (maxDuration > 0 && minDuration >= maxDuration)
            maxDuration = 0
        future = futureSwitch.checked
    }

    SilicaFlickable {
        anchors.fill: parent
        contentHeight: column.height + Theme.paddingLarge

        PullDownMenu {
            MenuItem {
                //% "Reset filter"
                text: qsTrId("zappy-filter-reset")
                onClicked: {
                    dialog.selected = {}
                    minCombo.currentIndex = 0
                    maxCombo.currentIndex = 0
                    futureSwitch.checked = false
                }
            }
        }

        Column {
            id: column
            width: parent.width

            DialogHeader {
                //% "Filter"
                title: qsTrId("zappy-filter")
                //% "Apply"
                acceptText: qsTrId("zappy-apply")
            }

            TextSwitch {
                id: futureSwitch
                visible: dialog.showFuture
                checked: dialog.future
                //% "Online-first shows"
                text: qsTrId("zappy-filter-future")
                //% "Shows that are online before their TV date, at the top of the list. The search always finds them."
                description: qsTrId("zappy-filter-future-description")
            }

            SectionHeader {
                //% "Length"
                text: qsTrId("zappy-length")
            }

            ComboBox {
                id: minCombo
                readonly property var values: [0, 5, 10, 20, 30, 45, 60, 90]
                //% "At least"
                label: qsTrId("zappy-length-min")
                currentIndex: Math.max(0, values.indexOf(dialog.minDuration))
                menu: ContextMenu {
                    Repeater {
                        model: minCombo.values
                        MenuItem {
                            //% "any"
                            text: modelData === 0 ? qsTrId("zappy-length-any") : Format.duration(modelData * 60)
                        }
                    }
                }
            }

            ComboBox {
                id: maxCombo
                readonly property var values: [0, 5, 10, 20, 30, 45, 60, 90, 120]
                //% "At most"
                label: qsTrId("zappy-length-max")
                currentIndex: Math.max(0, values.indexOf(dialog.maxDuration))
                menu: ContextMenu {
                    Repeater {
                        model: maxCombo.values
                        MenuItem {
                            text: modelData === 0 ? qsTrId("zappy-length-any") : Format.duration(modelData * 60)
                        }
                    }
                }
            }

            SectionHeader {
                //% "Channels"
                text: qsTrId("zappy-channels")
            }

            Label {
                x: Theme.horizontalPageMargin
                width: parent.width - 2 * x
                wrapMode: Text.Wrap
                color: Theme.secondaryHighlightColor
                font.pixelSize: Theme.fontSizeSmall
                //% "None ticked means all channels."
                text: qsTrId("zappy-channels-none-all")
                bottomPadding: Theme.paddingMedium
            }

            Repeater {
                model: mediathekChannels
                TextSwitch {
                    text: Format.channelName(modelData)
                    checked: !!dialog.selected[modelData]
                    onClicked: {
                        var s = dialog.selected
                        s[modelData] = checked
                        dialog.selected = s
                    }
                }
            }
        }

        VerticalScrollDecorator { }
    }
}
