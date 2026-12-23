// SPDX-License-Identifier: GPL-3.0-only
import QtQuick 2.6
import Sailfish.Silica 1.0

Page {
    id: page

    allowedOrientations: Orientation.All

    readonly property var faq: [
        {
            //% "A channel does not play – what can I do?"
            q: qsTrId("zappy-faq-noplay-q"),
            //% "Some channels and many shows can only be watched from Germany (geo-blocking). The connection may also be too slow or blocked. Try a lower quality in the player's menu, or share the link and open it in another player."
            a: qsTrId("zappy-faq-noplay-a")
        },
        {
            //% "Why is there no programme information for some channels?"
            q: qsTrId("zappy-faq-program-q"),
            //% "Most channels have no public programme interface. Zappy uses the same service as the Android app Zapp, which reads the channels' websites; that breaks now and then."
            a: qsTrId("zappy-faq-program-a")
        },
        {
            //% "Why are RTL, ProSieben and others missing?"
            q: qsTrId("zappy-faq-private-q"),
            //% "Zappy only shows the public broadcasters. Private channels may not be streamed for free."
            a: qsTrId("zappy-faq-private-a")
        },
        {
            //% "Why are shows missing or shown twice in the Mediathek?"
            q: qsTrId("zappy-faq-mediathek-q"),
            //% "The Mediathek comes from MediathekViewWeb, which collects the broadcasters' Mediatheks. Shows uploaded by several channels appear once per channel; shows the collector misses are missing here too."
            a: qsTrId("zappy-faq-mediathek-a")
        },
        {
            //% "Where are my downloads, and do they keep working?"
            q: qsTrId("zappy-faq-downloads-q"),
            //% "In Videos/Zappy, so the Gallery shows them too. Downloads run while Zappy is open (also minimised). Broadcasters remove shows after a while; downloaded files stay. Downloading is for private use only."
            a: qsTrId("zappy-faq-downloads-a")
        },
        {
            //% "How do I change the quality?"
            q: qsTrId("zappy-faq-quality-q"),
            //% "Settings → Network sets the highest quality for Wi-Fi and for mobile data; Zappy plays the best stream up to that. If a channel stutters, choose a lower quality: in the player, pull down → Quality."
            a: qsTrId("zappy-faq-quality-a")
        }
    ]

    SilicaFlickable {
        anchors.fill: parent
        contentHeight: column.height + Theme.paddingLarge

        Column {
            id: column
            width: parent.width
            spacing: Theme.paddingMedium

            PageHeader {
                //% "About Zappy"
                title: qsTrId("zappy-about")
            }

            Image {
                anchors.horizontalCenter: parent.horizontalCenter
                source: "/usr/share/icons/hicolor/172x172/apps/harbour-zappy.png"
                width: Theme.iconSizeExtraLarge
                height: width
                sourceSize { width: width; height: height }
            }

            Label {
                anchors.horizontalCenter: parent.horizontalCenter
                //% "Version %1"
                text: "Zappy · " + qsTrId("zappy-version").arg(appVersion)
                color: Theme.highlightColor
            }

            Label {
                x: Theme.horizontalPageMargin
                width: parent.width - 2 * x
                wrapMode: Text.Wrap
                horizontalAlignment: Text.AlignHCenter
                color: Theme.secondaryHighlightColor
                font.pixelSize: Theme.fontSizeSmall
                //% "German public television on Sailfish OS: live channels and the Mediathek. Inspired by the Android app Zapp. Not affiliated with MediathekView, Zapp or any broadcaster; all programmes belong to their broadcasters."
                text: qsTrId("zappy-about-text")
            }

            ButtonLayout {
                Button {
                    //% "Source code"
                    text: qsTrId("zappy-source-code")
                    onClicked: Qt.openUrlExternally("https://github.com/huggymann/harbour-zappy")
                }
                Button {
                    //% "Report a problem"
                    text: qsTrId("zappy-report")
                    onClicked: Qt.openUrlExternally("https://github.com/huggymann/harbour-zappy/issues")
                }
            }

            SectionHeader {
                //% "Questions and answers"
                text: qsTrId("zappy-faq")
            }

            Repeater {
                model: page.faq
                delegate: Column {
                    id: entry
                    property bool open: false
                    width: column.width

                    BackgroundItem {
                        width: parent.width
                        height: question.height + 2 * Theme.paddingMedium
                        onClicked: entry.open = !entry.open
                        Label {
                            id: question
                            x: Theme.horizontalPageMargin
                            anchors.verticalCenter: parent.verticalCenter
                            width: parent.width - 2 * x - arrow.width
                            wrapMode: Text.Wrap
                            text: modelData.q
                            color: parent.highlighted || entry.open ? Theme.highlightColor : Theme.primaryColor
                        }
                        Icon {
                            id: arrow
                            anchors {
                                right: parent.right
                                rightMargin: Theme.horizontalPageMargin
                                verticalCenter: parent.verticalCenter
                            }
                            source: entry.open ? "image://theme/icon-m-up" : "image://theme/icon-m-down"
                        }
                    }
                    Label {
                        x: Theme.horizontalPageMargin
                        width: parent.width - 2 * x
                        visible: entry.open
                        wrapMode: Text.Wrap
                        color: Theme.secondaryHighlightColor
                        font.pixelSize: Theme.fontSizeSmall
                        text: modelData.a
                        bottomPadding: Theme.paddingMedium
                    }
                }
            }

            SectionHeader {
                //% "Thanks"
                text: qsTrId("zappy-thanks")
            }

            Label {
                x: Theme.horizontalPageMargin
                width: parent.width - 2 * x
                wrapMode: Text.Wrap
                color: Theme.secondaryColor
                font.pixelSize: Theme.fontSizeExtraSmall
                //% "Channel list and the programme service: Zapp by cemrich and contributors (MIT licence). Mediathek: MediathekViewWeb. Zappy is free software under the GNU GPL version 3."
                text: qsTrId("zappy-credits")
            }
        }

        VerticalScrollDecorator { }
    }
}
