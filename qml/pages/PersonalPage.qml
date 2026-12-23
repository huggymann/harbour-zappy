// SPDX-License-Identifier: GPL-3.0-only
// "My shows": continue watching, bookmarks and downloads, a few of each; "Show all" opens a list.
import QtQuick 2.6
import Sailfish.Silica 1.0
import harbour.zappy 1.0
import "../components"
import "../components/Format.js" as Format

Page {
    id: page

    allowedOrientations: Orientation.All

    readonly property var sections: [
        //% "Continue watching"
        { list: "continue", title: qsTrId("zappy-continue-watching"),
          //% "Shows you started appear here."
          empty: qsTrId("zappy-continue-empty") },
        //% "Bookmarks"
        { list: "bookmarks", title: qsTrId("zappy-bookmarks"),
          //% "Bookmark shows from their menu to find them here."
          empty: qsTrId("zappy-bookmarks-empty") },
        //% "Downloads"
        { list: "downloads", title: qsTrId("zappy-downloads"),
          //% "Downloaded shows play without internet."
          empty: qsTrId("zappy-downloads-empty") }
    ]

    SilicaFlickable {
        anchors.fill: parent
        contentHeight: column.height + Theme.paddingLarge

        PullDownMenu {
            MenuItem {
                text: qsTrId("zappy-settings")
                onClicked: pageStack.push(Qt.resolvedUrl("SettingsPage.qml"))
            }
        }

        Column {
            id: column
            width: parent.width

            PageHeader {
                //% "My shows"
                title: qsTrId("zappy-my-shows")
            }

            Label {
                x: Theme.horizontalPageMargin
                width: parent.width - 2 * x
                visible: downloads.waitingForWifi
                wrapMode: Text.Wrap
                color: Theme.secondaryHighlightColor
                font.pixelSize: Theme.fontSizeSmall
                //% "Downloads wait for Wi-Fi (see Settings)."
                text: qsTrId("zappy-downloads-wait-wifi")
                bottomPadding: Theme.paddingMedium
            }

            Repeater {
                model: page.sections
                delegate: Column {
                    id: sectionColumn
                    width: column.width

                    ShowListModel {
                        id: preview
                        database: db
                        list: modelData.list
                        limit: 4
                    }

                    SectionHeader { text: modelData.title }

                    Label {
                        x: Theme.horizontalPageMargin
                        width: parent.width - 2 * x
                        visible: preview.count === 0
                        wrapMode: Text.Wrap
                        color: Theme.secondaryColor
                        font.pixelSize: Theme.fontSizeSmall
                        text: modelData.empty
                        bottomPadding: Theme.paddingMedium
                    }

                    Repeater {
                        model: preview
                        delegate: ShowItem {
                            width: sectionColumn.width
                            show: model.show
                        }
                    }

                    BackgroundItem {
                        visible: preview.count >= 4
                        width: parent.width
                        onClicked: pageStack.push(Qt.resolvedUrl("ShowListPage.qml"),
                                                  { list: modelData.list, title: modelData.title })
                        Label {
                            anchors {
                                right: parent.right
                                rightMargin: Theme.horizontalPageMargin
                                verticalCenter: parent.verticalCenter
                            }
                            //% "Show all"
                            text: qsTrId("zappy-show-all")
                            color: parent.highlighted ? Theme.highlightColor : Theme.primaryColor
                        }
                    }
                }
            }

            Label {
                x: Theme.horizontalPageMargin
                width: parent.width - 2 * x
                topPadding: Theme.paddingLarge
                wrapMode: Text.Wrap
                color: Theme.secondaryColor
                font.pixelSize: Theme.fontSizeExtraSmall
                //% "Downloads are saved in %1 (%2 free)."
                text: qsTrId("zappy-downloads-folder").arg(downloads.directory.replace(/^\/home\/[^\/]+\//, "~/"))
                                                       .arg(Format.size((db.revision, downloads.freeSpace())))
            }
        }

        VerticalScrollDecorator { }
    }
}
