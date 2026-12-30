// SPDX-License-Identifier: GPL-3.0-only
// The newest shows of all Mediathek channels (or the filtered ones), with search on top.
import QtQuick 2.6
import Sailfish.Silica 1.0
import harbour.zappy 1.0
import "../components"
import "../components/Format.js" as Format

Page {
    id: page

    allowedOrientations: Orientation.All

    onStatusChanged: {
        if (status === PageStatus.Active && !canNavigateForward)
            pageStack.pushAttached(Qt.resolvedUrl("PersonalPage.qml"))
    }

    MediathekModel {
        id: shows
        channels: filter.channels
        minDuration: filter.minDuration
        maxDuration: filter.maxDuration
        future: filter.future
        Component.onCompleted: reload()
    }

    QtObject {
        id: filter
        property var channels: []
        property int minDuration: 0
        property int maxDuration: 0
        property bool future: false
    }

    function applyFilter(f) {
        filter.channels = f.channels
        filter.minDuration = f.minDuration
        filter.maxDuration = f.maxDuration
        filter.future = f.future
        shows.reload()
    }

    SilicaListView {
        id: list
        anchors.fill: parent
        model: shows

        header: Column {
            width: list.width

            PageHeader {
                //% "Mediathek"
                title: qsTrId("zappy-mediathek")
                description: FilterText.describe(filter)
            }

            BackgroundItem {
                width: parent.width
                height: Theme.itemSizeMedium
                onClicked: pageStack.push(Qt.resolvedUrl("SearchPage.qml"), { filter: filter })

                Rectangle {
                    anchors {
                        fill: parent
                        leftMargin: Theme.horizontalPageMargin
                        rightMargin: Theme.horizontalPageMargin
                        topMargin: Theme.paddingSmall
                        bottomMargin: Theme.paddingSmall
                    }
                    radius: height / 2
                    color: Theme.rgba(Theme.primaryColor, 0.08)

                    Icon {
                        id: searchIcon
                        anchors {
                            left: parent.left
                            leftMargin: Theme.paddingLarge
                            verticalCenter: parent.verticalCenter
                        }
                        source: "image://theme/icon-m-search"
                        color: Theme.secondaryColor
                    }
                    Label {
                        anchors {
                            left: searchIcon.right
                            leftMargin: Theme.paddingMedium
                            verticalCenter: parent.verticalCenter
                        }
                        //% "Search the Mediathek"
                        text: qsTrId("zappy-search-placeholder")
                        color: Theme.secondaryColor
                    }
                }
            }
        }

        TabMenu {
            busy: shows.loading
            MenuItem {
                //% "Filter"
                text: qsTrId("zappy-filter")
                onClicked: {
                    var dialog = pageStack.push(Qt.resolvedUrl("FilterDialog.qml"), {
                        channels: filter.channels, minDuration: filter.minDuration, maxDuration: filter.maxDuration,
                        future: filter.future, showFuture: true
                    })
                    dialog.accepted.connect(function() { page.applyFilter(dialog) })
                }
            }
            MenuItem {
                //% "Refresh"
                text: qsTrId("zappy-refresh")
                onClicked: shows.reload()
            }
        }

        section {
            property: "day"
            delegate: SectionHeader { text: Format.day(section) }
        }

        delegate: ShowItem {
            show: model.show
            Component.onCompleted: if (index >= shows.count - 5) shows.loadMore()
        }

        footer: Item {
            width: list.width
            height: shows.loading && shows.count > 0 ? Theme.itemSizeLarge : Theme.paddingLarge
            BusyIndicator {
                anchors.centerIn: parent
                running: shows.loading && shows.count > 0
            }
        }

        BusyIndicator {
            parent: list.contentItem
            y: list.headerItem ? list.headerItem.height + Theme.itemSizeHuge : 0
            anchors.horizontalCenter: parent.horizontalCenter
            size: BusyIndicatorSize.Large
            running: shows.loading && shows.count === 0
        }

        ViewPlaceholder {
            enabled: !shows.loading && shows.count === 0
            text: shows.error !== ""
                  //% "The Mediathek cannot be reached"
                  ? qsTrId("zappy-mediathek-error")
                  //% "No shows found"
                  : qsTrId("zappy-no-shows")
            hintText: shows.error !== ""
                      //% "Pull down to try again"
                      ? qsTrId("zappy-pull-to-retry")
                      : ""
        }

        VerticalScrollDecorator { }
    }
}
