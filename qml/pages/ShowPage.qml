// SPDX-License-Identifier: GPL-3.0-only
// One Mediathek show: what it is, play (or continue), quality, download, bookmark, share.
import QtQuick 2.6
import Sailfish.Silica 1.0
import "../components"
import "../components/Format.js" as Format

Page {
    id: page

    property var show
    // Opened from the player: "play" just goes back.
    property bool fromPlayer: false
    // db.revision: any change; showChanged: this show's download progress.
    property int progressTick: 0
    readonly property var info: (db.revision, progressTick, show ? db.state(show.id) : ({}))
    Connections {
        target: db
        onShowChanged: if (page.show && id === page.show.id) page.progressTick++
    }
    readonly property bool downloaded: info.dlStatus === 3
    readonly property bool downloadBusy: info.dlStatus === 1 || info.dlStatus === 2 || info.dlStatus === 5
    readonly property bool downloadFailed: info.dlStatus === 4
    readonly property var qualities: {
        var q = []
        if (show && show.videoHd) q.push("high")
        if (show && show.video) q.push("medium")
        if (show && show.videoLow) q.push("low")
        return q
    }
    property string quality: show ? app.qualityFor(show) : "medium"
    // Downloads have their own quality: preset from Settings (or like playback), per show.
    readonly property var downloadQualities: show ? downloads.qualities(show) : []
    property string downloadQuality: show ? downloads.pick(show, settings.downloadQuality || quality) : ""

    function qualityName(q) {
        return q === "high" ? qsTrId("zappy-quality-high")
             : q === "low" ? qsTrId("zappy-quality-low") : qsTrId("zappy-quality-medium")
    }

    function play(fromStart) {
        if (fromPlayer && app.isShow && app.current.show.id === show.id) {
            pageStack.pop()
            return
        }
        app.playShow(show, quality, fromStart ? 0 : undefined)
        app.openPlayer()
    }

    allowedOrientations: Orientation.All

    SilicaFlickable {
        anchors.fill: parent
        contentHeight: column.height + Theme.paddingLarge

        PullDownMenu {
            MenuItem {
                visible: !!page.show && !!page.show.website
                //% "Open website"
                text: qsTrId("zappy-open-website")
                onClicked: Qt.openUrlExternally(page.show.website)
            }
            MenuItem {
                //% "Share link"
                text: qsTrId("zappy-share")
                onClicked: app.shareLink(page.show.website || app.videoUrl(page.show, page.quality), page.show.title)
            }
            MenuItem {
                visible: page.info.position > 0
                //% "Mark as unwatched"
                text: qsTrId("zappy-mark-unwatched")
                onClicked: db.clearPosition(page.show.id)
            }
            MenuItem {
                text: page.info.bookmarked ? qsTrId("zappy-bookmark-remove") : qsTrId("zappy-bookmark")
                onClicked: db.setBookmarked(page.show, !page.info.bookmarked)
            }
        }

        Column {
            id: column
            width: parent.width
            spacing: Theme.paddingMedium

            PageHeader {
                title: page.show ? page.show.topic : ""
                description: page.show ? Format.channelName(page.show.channel) : ""
            }

            Label {
                x: Theme.horizontalPageMargin
                width: parent.width - 2 * x
                wrapMode: Text.Wrap
                color: Theme.highlightColor
                font.pixelSize: Theme.fontSizeLarge
                text: page.show ? page.show.title : ""
            }

            Flow {
                x: Theme.horizontalPageMargin
                width: parent.width - 2 * x
                spacing: Theme.paddingMedium

                ChannelBadge { channel: page.show ? page.show.channel : "" }
                Label {
                    text: page.show ? Format.showDate(page.show.timestamp) : ""
                    color: Theme.secondaryHighlightColor
                    font.pixelSize: Theme.fontSizeSmall
                }
                Label {
                    text: page.show ? Format.duration(page.show.duration) : ""
                    color: Theme.secondaryHighlightColor
                    font.pixelSize: Theme.fontSizeSmall
                }
                Icon {
                    visible: !!page.info.bookmarked
                    source: "image://theme/icon-s-favorite"
                    color: Theme.highlightColor
                }
                Label {
                    visible: !!page.show && !!page.show.subtitle
                    //% "Subtitles"
                    text: "· " + qsTrId("zappy-subtitles")
                    color: Theme.secondaryHighlightColor
                    font.pixelSize: Theme.fontSizeSmall
                }
            }

            // Watched so far
            ProgressBar {
                width: parent.width
                visible: page.info.progress > 0
                minimumValue: 0
                maximumValue: 1
                value: page.info.progress || 0
                //% "Watched %1 of %2"
                label: qsTrId("zappy-watched").arg(Format.clock(page.info.position)).arg(Format.clock(page.info.length))
            }

            Item { width: 1; height: Theme.paddingSmall }

            ButtonLayout {
                Button {
                    text: page.info.position > 0 && page.info.progress < 0.95
                          //% "Continue"
                          ? qsTrId("zappy-continue")
                          //% "Play"
                          : qsTrId("zappy-play")
                    onClicked: page.play(false)
                }
                Button {
                    visible: page.info.position > 0
                    text: qsTrId("zappy-play-from-start")
                    onClicked: page.play(true)
                }
            }

            ComboBox {
                id: qualityCombo
                visible: !page.downloaded && page.qualities.length > 1
                //% "Playback quality"
                label: qsTrId("zappy-quality-play")
                currentIndex: Math.max(0, page.qualities.indexOf(page.quality))
                menu: ContextMenu {
                    Repeater {
                        model: page.qualities
                        MenuItem {
                            text: page.qualityName(modelData)
                            onClicked: page.quality = modelData
                        }
                    }
                }
            }

            Label {
                x: Theme.horizontalPageMargin
                width: parent.width - 2 * x
                visible: page.downloaded
                wrapMode: Text.Wrap
                color: Theme.secondaryHighlightColor
                font.pixelSize: Theme.fontSizeSmall
                //% "Downloaded (%1, %2) – plays without internet"
                text: qsTrId("zappy-downloaded-info").arg(page.qualityName(page.info.dlQuality)).arg(Format.size(page.info.dlTotal))
            }

            // Downloads
            ProgressBar {
                width: parent.width
                visible: page.downloadBusy
                minimumValue: 0
                maximumValue: 1
                indeterminate: page.info.dlStatus === 1 || page.info.dlTotal <= 0
                value: page.info.dlProgress || 0
                label: page.info.dlStatus === 5
                       //% "Waiting for Wi-Fi"
                       ? qsTrId("zappy-download-waiting-wifi")
                       : page.info.dlStatus === 1
                         //% "Waiting"
                         ? qsTrId("zappy-download-queued")
                         //% "Downloading: %1 of %2"
                         : qsTrId("zappy-download-progress").arg(Format.size(page.info.dlBytes)).arg(Format.size(page.info.dlTotal))
            }
            Label {
                x: Theme.horizontalPageMargin
                width: parent.width - 2 * x
                visible: page.downloadFailed
                wrapMode: Text.Wrap
                color: Theme.errorColor
                font.pixelSize: Theme.fontSizeSmall
                //% "Download failed: %1"
                text: qsTrId("zappy-download-failed-reason").arg(page.info.dlError || "")
            }

            ComboBox {
                visible: !page.downloaded && !page.downloadBusy && !page.downloadFailed
                         && page.downloadQualities.length > 1
                //% "Download quality"
                label: qsTrId("zappy-download-quality")
                currentIndex: Math.max(0, page.downloadQualities.indexOf(page.downloadQuality))
                menu: ContextMenu {
                    Repeater {
                        model: page.downloadQualities
                        MenuItem {
                            text: page.qualityName(modelData)
                            onClicked: page.downloadQuality = modelData
                        }
                    }
                }
            }

            ButtonLayout {
                Button {
                    visible: !page.downloaded && !page.downloadBusy && !page.downloadFailed
                             && page.downloadQualities.length > 0
                    //% "Download"
                    text: qsTrId("zappy-download")
                    onClicked: downloads.start(page.show, page.downloadQuality)
                }
                Button {
                    visible: page.downloadFailed
                    text: qsTrId("zappy-retry")
                    onClicked: downloads.retry(page.show.id)
                }
                Button {
                    visible: page.downloadBusy || page.downloadFailed
                    //% "Cancel download"
                    text: qsTrId("zappy-download-cancel")
                    onClicked: downloads.cancel(page.show.id)
                }
                Button {
                    visible: page.downloaded
                    //% "Delete download"
                    text: qsTrId("zappy-download-delete")
                    onClicked: Remorse.popupAction(page, page.deletedText,
                                                   function() { downloads.remove(page.show.id) })
                }
            }

            Label {
                x: Theme.horizontalPageMargin
                width: parent.width - 2 * x
                visible: !!page.show && !page.downloaded && !page.downloadBusy
                         && page.downloadQualities.length === 0
                wrapMode: Text.Wrap
                color: Theme.secondaryColor
                font.pixelSize: Theme.fontSizeExtraSmall
                //% "This show is only available as a stream and cannot be downloaded."
                text: qsTrId("zappy-stream-only")
            }

            SectionHeader {
                visible: descriptionLabel.text !== ""
                //% "Description"
                text: qsTrId("zappy-description")
            }

            Label {
                id: descriptionLabel
                x: Theme.horizontalPageMargin
                width: parent.width - 2 * x
                wrapMode: Text.Wrap
                textFormat: Text.PlainText
                color: Theme.primaryColor
                font.pixelSize: Theme.fontSizeSmall
                text: page.show ? (page.show.description || "") : ""
            }
        }

        VerticalScrollDecorator { }
    }

    //% "Deleting download"
    readonly property string deletedText: qsTrId("zappy-download-deleted")
}
