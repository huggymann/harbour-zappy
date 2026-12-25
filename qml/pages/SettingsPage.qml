// SPDX-License-Identifier: GPL-3.0-only
import QtQuick 2.6
import Sailfish.Silica 1.0

Page {
    id: page

    allowedOrientations: Orientation.All

    readonly property var capValues: [0, 720, 540, 360]
    function capName(v) {
        return v === 0 ? qsTrId("zappy-quality-best") : v === 360 ? qsTrId("zappy-quality-360") : v + "p"
    }

    SilicaFlickable {
        anchors.fill: parent
        contentHeight: column.height + Theme.paddingLarge

        Column {
            id: column
            width: parent.width

            PageHeader {
                //% "Settings"
                title: qsTrId("zappy-settings")
            }

            SectionHeader {
                //% "General"
                text: qsTrId("zappy-settings-general")
            }

            ComboBox {
                id: languageCombo
                readonly property var values: ["", "de", "en"]
                //% "Language"
                label: qsTrId("zappy-settings-language")
                //% "Takes effect when Zappy starts the next time."
                description: languageCombo.currentIndex !== initialIndex ? qsTrId("zappy-settings-language-restart") : ""
                property int initialIndex: -1
                currentIndex: Math.max(0, values.indexOf(settings.language))
                Component.onCompleted: initialIndex = currentIndex
                menu: ContextMenu {
                    //% "Same as the phone"
                    MenuItem { text: qsTrId("zappy-settings-language-system"); onClicked: settings.language = "" }
                    MenuItem { text: "Deutsch"; onClicked: settings.language = "de" }
                    MenuItem { text: "English"; onClicked: settings.language = "en" }
                }
            }

            ComboBox {
                readonly property var values: ["live", "mediathek", "personal"]
                //% "Start page"
                label: qsTrId("zappy-settings-start-page")
                currentIndex: Math.max(0, values.indexOf(settings.startPage))
                menu: ContextMenu {
                    MenuItem { text: qsTrId("zappy-live"); onClicked: settings.startPage = "live" }
                    MenuItem { text: qsTrId("zappy-mediathek"); onClicked: settings.startPage = "mediathek" }
                    MenuItem { text: qsTrId("zappy-my-shows"); onClicked: settings.startPage = "personal" }
                }
            }

            SectionHeader {
                //% "Player"
                text: qsTrId("zappy-settings-player")
            }

            TextSwitch {
                //% "Play in landscape"
                text: qsTrId("zappy-settings-landscape")
                //% "Turn the player sideways right away. Off: it follows the phone."
                description: qsTrId("zappy-settings-landscape-desc")
                checked: settings.landscapePlayer
                onClicked: settings.landscapePlayer = checked
            }
            TextSwitch {
                //% "Keep playing in the background"
                text: qsTrId("zappy-settings-background")
                //% "The sound goes on when you leave the app (cover and lock screen control it)."
                description: qsTrId("zappy-settings-background-desc")
                checked: settings.backgroundPlayback
                onClicked: settings.backgroundPlayback = checked
            }
            ComboBox {
                id: decoderCombo
                readonly property var values: ["hardware", "software"]
                //% "Video decoder"
                label: qsTrId("zappy-settings-decoder")
                //% "Takes effect when Zappy starts the next time."
                description: currentIndex !== initialIndex ? qsTrId("zappy-settings-language-restart")
                    //% "Software decoding uses more battery and can stutter at 1080p."
                    : (currentIndex === 1 ? qsTrId("zappy-settings-decoder-software-desc") : "")
                property int initialIndex: -1
                currentIndex: Math.max(0, values.indexOf(settings.videoDecoder))
                Component.onCompleted: initialIndex = currentIndex
                menu: ContextMenu {
                    //% "Hardware (recommended)"
                    MenuItem { text: qsTrId("zappy-settings-decoder-hardware"); onClicked: settings.videoDecoder = "hardware" }
                    //% "Software"
                    MenuItem { text: qsTrId("zappy-settings-decoder-software"); onClicked: settings.videoDecoder = "software" }
                }
            }
            TextSwitch {
                //% "Subtitles"
                text: qsTrId("zappy-subtitles")
                //% "Show subtitles for Mediathek shows that have them."
                description: qsTrId("zappy-settings-subtitles-desc")
                checked: settings.subtitles
                onClicked: settings.subtitles = checked
            }

            SectionHeader {
                //% "Network"
                text: qsTrId("zappy-settings-network")
            }

            ComboBox {
                //% "Quality on Wi-Fi"
                label: qsTrId("zappy-settings-quality-wifi")
                currentIndex: Math.max(0, page.capValues.indexOf(settings.qualityWifi))
                menu: ContextMenu {
                    Repeater {
                        model: page.capValues
                        MenuItem {
                            text: page.capName(modelData)
                            onClicked: settings.qualityWifi = modelData
                        }
                    }
                }
            }
            ComboBox {
                id: mobileCombo
                readonly property var values: [-1, 0, 720, 540, 360]
                //% "Quality on mobile data"
                label: qsTrId("zappy-settings-quality-mobile")
                currentIndex: Math.max(0, values.indexOf(settings.qualityMobile))
                menu: ContextMenu {
                    Repeater {
                        model: mobileCombo.values
                        MenuItem {
                            //% "Ask before playing"
                            text: modelData < 0 ? qsTrId("zappy-quality-ask") : page.capName(modelData)
                            onClicked: settings.qualityMobile = modelData
                        }
                    }
                }
            }
            ComboBox {
                readonly property var values: ["", "high", "medium", "low"]
                //% "Download quality"
                label: qsTrId("zappy-download-quality")
                //% "Preselected on a show's page. If a show doesn't offer it, the next lower quality is downloaded."
                description: qsTrId("zappy-settings-download-quality-desc")
                currentIndex: Math.max(0, values.indexOf(settings.downloadQuality))
                menu: ContextMenu {
                    //% "Like playback"
                    MenuItem { text: qsTrId("zappy-quality-like-playback"); onClicked: settings.downloadQuality = "" }
                    MenuItem { text: qsTrId("zappy-quality-high"); onClicked: settings.downloadQuality = "high" }
                    MenuItem { text: qsTrId("zappy-quality-medium"); onClicked: settings.downloadQuality = "medium" }
                    MenuItem { text: qsTrId("zappy-quality-low"); onClicked: settings.downloadQuality = "low" }
                }
            }
            TextSwitch {
                //% "Download only on Wi-Fi"
                text: qsTrId("zappy-settings-download-wifi")
                //% "Downloads wait while the phone uses mobile data."
                description: qsTrId("zappy-settings-download-wifi-desc")
                checked: settings.downloadWifiOnly
                onClicked: settings.downloadWifiOnly = checked
            }

            SectionHeader {
                text: qsTrId("zappy-channels")
            }

            BackgroundItem {
                width: parent.width
                onClicked: pageStack.push(Qt.resolvedUrl("ChannelsPage.qml"))
                Label {
                    x: Theme.horizontalPageMargin
                    anchors.verticalCenter: parent.verticalCenter
                    //% "Choose and order channels"
                    text: qsTrId("zappy-settings-channels")
                    color: parent.highlighted ? Theme.highlightColor : Theme.primaryColor
                }
            }

            SectionHeader {
                //% "Data"
                text: qsTrId("zappy-settings-data")
            }

            TextSwitch {
                //% "Remember searches"
                text: qsTrId("zappy-settings-history")
                checked: settings.searchHistory
                onClicked: settings.searchHistory = checked
            }
            ButtonLayout {
                Button {
                    //% "Clear search history"
                    text: qsTrId("zappy-history-clear")
                    onClicked: Remorse.popupAction(page, qsTrId("zappy-history-cleared"), function() { db.clearSearches() })
                }
            }
        }

        VerticalScrollDecorator { }
    }
}
