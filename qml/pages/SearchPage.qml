// SPDX-License-Identifier: GPL-3.0-only
// Search the Mediathek by title and topic. Without text: the search history.
import QtQuick 2.6
import Sailfish.Silica 1.0
import harbour.zappy 1.0
import "../components"

Page {
    id: page

    // The Mediathek page's filter (channels, durations); changed here, used there too.
    // The search always finds shows online before their TV date: they are labelled.
    property QtObject filter: QtObject {
        property var channels: []
        property int minDuration: 0
        property int maxDuration: 0
    }
    property string submitted: ""
    property Item searchFieldItem
    property bool openedFirst: false
    readonly property string typed: searchFieldItem ? searchFieldItem.text.trim() : ""
    readonly property bool showHistory: submitted === "" || typed !== submitted

    allowedOrientations: Orientation.All

    function search(text) {
        var q = text.trim()
        if (q === "")
            return
        searchFieldItem.text = q
        submitted = q
        if (settings.searchHistory)
            db.addSearch(q)
        results.query = q
        results.reload()
        searchFieldItem.focus = false
    }

    MediathekModel {
        id: results
        onCountChanged: if (dev.openFirst && count > 0 && page.status === PageStatus.Active && !page.openedFirst) {
            page.openedFirst = true
            if (dev.openFirst === "play") {
                app.playShow(get(0), "", undefined)
                app.openPlayer()
            } else if (dev.openFirst === "download-play" || dev.openFirst === "download-play-middle") {
                // Download, then play while it runs (playing from the growing file).
                var first = get(0)
                downloads.start(first, dev.downloadQuality || "low")
                devPlayTimer.show = first
                devPlayTimer.start()
            } else {
                if (dev.openFirst === "download")
                    downloads.start(get(0), "low")
                pageStack.push(Qt.resolvedUrl("ShowPage.qml"), { show: get(0) })
            }
        }
        channels: page.filter ? page.filter.channels : []

        minDuration: page.filter ? page.filter.minDuration : 0
        maxDuration: page.filter ? page.filter.maxDuration : 0
        future: true
    }

    Timer {
        id: devPlayTimer
        property var show
        interval: 8000
        onTriggered: {
            // -middle: start halfway, past what is on disk, to see the switch to the network.
            app.playShow(show, "", dev.openFirst === "download-play-middle" ? (show.duration || 0) * 500 : 0)
            app.openPlayer()
        }
    }

    ListModel { id: history }

    function updateHistory() {
        history.clear()
        if (!settings.searchHistory)
            return
        var items = db.searches(typed, 20)
        for (var i = 0; i < items.length; ++i)
            history.append({ query: items[i] })
    }

    Connections {
        target: db
        onChanged: page.updateHistory()
    }

    SilicaListView {
        id: list
        anchors.fill: parent
        model: page.showHistory ? history : results
        currentIndex: -1

        header: Column {
            width: list.width

            SearchField {
                id: searchField
                width: parent.width
                //% "Title or topic"
                placeholderText: qsTrId("zappy-search-field")
                focus: true
                inputMethodHints: Qt.ImhNoPredictiveText
                EnterKey.iconSource: "image://theme/icon-m-enter-accept"
                EnterKey.enabled: text.trim() !== ""
                EnterKey.onClicked: page.search(text)
                onTextChanged: page.updateHistory()
                Component.onCompleted: {
                    page.searchFieldItem = searchField
                    page.updateHistory()
                    if (dev.search)
                        page.search(dev.search)
                }
            }

            BackgroundItem {
                width: parent.width
                height: Theme.itemSizeSmall
                onClicked: {
                    var dialog = pageStack.push(Qt.resolvedUrl("FilterDialog.qml"), {
                        channels: page.filter.channels, minDuration: page.filter.minDuration,
                        maxDuration: page.filter.maxDuration
                    })
                    dialog.accepted.connect(function() {
                        page.filter.channels = dialog.channels
                        page.filter.minDuration = dialog.minDuration
                        page.filter.maxDuration = dialog.maxDuration
                        if (page.submitted !== "")
                            results.reload()
                    })
                }
                Icon {
                    id: filterIcon
                    x: Theme.horizontalPageMargin
                    anchors.verticalCenter: parent.verticalCenter
                    source: "image://theme/icon-m-levels"
                    color: Theme.secondaryColor
                }
                Label {
                    anchors {
                        left: filterIcon.right
                        leftMargin: Theme.paddingMedium
                        right: parent.right
                        rightMargin: Theme.horizontalPageMargin
                        verticalCenter: parent.verticalCenter
                    }
                    truncationMode: TruncationMode.Fade
                    color: Theme.secondaryColor
                    font.pixelSize: Theme.fontSizeSmall
                    text: page.filter && FilterText.describe(page.filter) !== ""
                          //% "Filter: %1"
                          ? qsTrId("zappy-filter-current").arg(FilterText.describe(page.filter))
                          //% "Filter: all channels, any length"
                          : qsTrId("zappy-filter-none")
                }
            }

            SectionHeader {
                visible: page.showHistory && history.count > 0
                //% "Recent searches"
                text: qsTrId("zappy-recent-searches")
            }
            SectionHeader {
                visible: !page.showHistory && results.totalResults > 0
                //% "%n results"
                text: qsTrId("zappy-results", results.totalResults)
            }
        }

        delegate: page.showHistory ? historyDelegate : showDelegate

        Component {
            id: historyDelegate
            ListItem {
                id: historyItem
                onClicked: page.search(model.query)
                menu: Component {
                    ContextMenu {
                        MenuItem {
                            //% "Remove from history"
                            text: qsTrId("zappy-history-remove")
                            onClicked: db.removeSearch(model.query)
                        }
                    }
                }
                Icon {
                    id: clockIcon
                    x: Theme.horizontalPageMargin
                    anchors.verticalCenter: parent.verticalCenter
                    source: "image://theme/icon-m-history"
                    color: Theme.secondaryColor
                }
                Label {
                    anchors {
                        left: clockIcon.right
                        leftMargin: Theme.paddingMedium
                        right: parent.right
                        rightMargin: Theme.horizontalPageMargin
                        verticalCenter: parent.verticalCenter
                    }
                    text: model.query
                    truncationMode: TruncationMode.Fade
                    color: historyItem.highlighted ? Theme.highlightColor : Theme.primaryColor
                }
            }
        }

        Component {
            id: showDelegate
            ShowItem {
                show: model.show
                Component.onCompleted: if (index >= results.count - 5) results.loadMore()
            }
        }

        PushUpMenu {
            visible: page.showHistory && history.count > 0
            MenuItem {
                //% "Clear search history"
                text: qsTrId("zappy-history-clear")
                onClicked: Remorse.popupAction(page, page.clearedText, function() { db.clearSearches() })
            }
        }

        footer: Item {
            width: list.width
            height: !page.showHistory && results.loading ? Theme.itemSizeLarge : Theme.paddingLarge
            BusyIndicator {
                anchors.centerIn: parent
                running: !page.showHistory && results.loading
            }
        }

        ViewPlaceholder {
            enabled: !page.showHistory && !results.loading && results.count === 0
            text: results.error !== ""
                  ? qsTrId("zappy-mediathek-error")
                  : qsTrId("zappy-no-shows")
            //% "Try other words or fewer filters"
            hintText: results.error === "" ? qsTrId("zappy-search-hint") : ""
        }

        VerticalScrollDecorator { }
    }

    //% "Search history cleared"
    readonly property string clearedText: qsTrId("zappy-history-cleared")
}
