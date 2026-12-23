// SPDX-License-Identifier: GPL-3.0-only
// Stop playback after a while.
import QtQuick 2.6
import Sailfish.Silica 1.0
import "../components/Format.js" as Format

Page {
    id: page

    allowedOrientations: Orientation.All

    SilicaFlickable {
        anchors.fill: parent
        contentHeight: column.height

        Column {
            id: column
            width: parent.width

            PageHeader {
                //% "Sleep timer"
                title: qsTrId("zappy-sleep")
                description: app.sleepEnd > 0
                             //% "Stops in %1"
                             ? qsTrId("zappy-sleep-stops-in").arg(Format.clock(app.sleepEnd - app.now))
                             : ""
            }

            Repeater {
                model: [15, 30, 45, 60, 90, 120]
                delegate: ListItem {
                    highlighted: down || (app.sleepEnd === 0 && settings.sleepMinutes === modelData)
                    Label {
                        x: Theme.horizontalPageMargin
                        anchors.verticalCenter: parent.verticalCenter
                        text: Format.duration(modelData * 60)
                        color: highlighted ? Theme.highlightColor : Theme.primaryColor
                    }
                    onClicked: {
                        app.startSleep(modelData)
                        pageStack.pop()
                    }
                }
            }

            ListItem {
                visible: app.sleepEnd > 0
                Label {
                    x: Theme.horizontalPageMargin
                    anchors.verticalCenter: parent.verticalCenter
                    //% "Add 15 minutes"
                    text: qsTrId("zappy-sleep-add")
                }
                onClicked: {
                    app.sleepEnd += 15 * 60000
                    app.sleepWarned = false
                }
            }
            ListItem {
                visible: app.sleepEnd > 0
                Label {
                    x: Theme.horizontalPageMargin
                    anchors.verticalCenter: parent.verticalCenter
                    //% "Switch off"
                    text: qsTrId("zappy-sleep-off")
                }
                onClicked: {
                    app.sleepEnd = 0
                    pageStack.pop()
                }
            }
        }
    }
}
