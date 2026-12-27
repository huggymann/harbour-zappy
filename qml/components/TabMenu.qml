// SPDX-License-Identifier: GPL-3.0-only
// The pulley menu of the three tabs (Live, Mediathek, My shows): the same entries on each,
// a tab's own entries follow below them.
import QtQuick 2.6
import Sailfish.Silica 1.0

PullDownMenu {
    MenuItem {
        //% "About Zappy"
        text: qsTrId("zappy-about")
        onClicked: pageStack.push(Qt.resolvedUrl("../pages/AboutPage.qml"))
    }
    MenuItem {
        //% "Settings"
        text: qsTrId("zappy-settings")
        onClicked: pageStack.push(Qt.resolvedUrl("../pages/SettingsPage.qml"))
    }
    MenuItem {
        visible: !!app.current
        //% "Back to the player"
        text: qsTrId("zappy-back-to-player")
        onClicked: app.openPlayer()
    }
}
