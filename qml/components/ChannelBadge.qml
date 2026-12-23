// SPDX-License-Identifier: GPL-3.0-only
// A Mediathek channel as a small coloured label ("ARD", "ZDF", …).
import QtQuick 2.6
import Sailfish.Silica 1.0
import "Format.js" as Format

Rectangle {
    property string channel

    width: Math.max(badgeLabel.implicitWidth + 2 * Theme.paddingSmall, height * 1.6)
    height: badgeLabel.implicitHeight + Theme.paddingSmall / 2
    radius: Theme.paddingSmall / 2
    color: Format.channelColor(channel)

    Label {
        id: badgeLabel
        anchors.centerIn: parent
        text: Format.channelName(channel)
        color: Format.textOn(parent.color)
        font.pixelSize: Theme.fontSizeTiny
        font.bold: true
    }
}
