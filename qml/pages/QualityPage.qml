// SPDX-License-Identifier: GPL-3.0-only
// Quality while something plays: the cap for live streams (for the current network),
// or the file of a Mediathek show.
import QtQuick 2.6
import Sailfish.Silica 1.0

Page {
    id: page

    allowedOrientations: Orientation.All

    readonly property var liveOptions: [
        //% "Best available"
        { value: 0, text: qsTrId("zappy-quality-best") },
        { value: 720, text: "720p" },
        { value: 540, text: "540p" },
        //% "360p (saves data)"
        { value: 360, text: qsTrId("zappy-quality-360") }
    ]
    readonly property var show: app.isShow ? app.current.show : null
    readonly property var showOptions: show ? [
        //% "High"
        { value: "high", text: qsTrId("zappy-quality-high"), url: show.videoHd },
        //% "Medium"
        { value: "medium", text: qsTrId("zappy-quality-medium"), url: show.video },
        //% "Low"
        { value: "low", text: qsTrId("zappy-quality-low"), url: show.videoLow }
    ] : []

    SilicaListView {
        anchors.fill: parent
        model: app.isLive ? page.liveOptions : page.showOptions

        header: PageHeader {
            //% "Quality"
            title: qsTrId("zappy-quality")
            description: app.isLive
                         ? (network.mobile
                            //% "On mobile data"
                            ? qsTrId("zappy-on-mobile")
                            //% "On Wi-Fi"
                            : qsTrId("zappy-on-wifi"))
                         : ""
        }

        delegate: ListItem {
            readonly property bool selected: app.isLive
                                             ? modelData.value === Math.max(0, app.qualityCap)
                                             : app.current.quality === modelData.value
            visible: app.isLive || !!modelData.url
            contentHeight: visible ? Theme.itemSizeSmall : 0
            highlighted: down || selected

            Label {
                x: Theme.horizontalPageMargin
                anchors.verticalCenter: parent.verticalCenter
                text: modelData.text
                color: highlighted ? Theme.highlightColor : Theme.primaryColor
            }

            onClicked: {
                if (app.isLive) {
                    if (network.mobile)
                        settings.qualityMobile = modelData.value
                    else
                        settings.qualityWifi = modelData.value
                    app.retry()
                } else {
                    app.playShow(app.current.show, modelData.value, app.player.position, true)
                }
                pageStack.pop()
            }
        }
    }
}
