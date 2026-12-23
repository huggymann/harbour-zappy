// SPDX-License-Identifier: GPL-3.0-only
// All shows of one personal list.
import QtQuick 2.6
import Sailfish.Silica 1.0
import harbour.zappy 1.0
import "../components"

Page {
    id: page

    property string list
    property string title

    allowedOrientations: Orientation.All

    ShowListModel {
        id: shows
        database: db
        list: page.list
    }

    SilicaListView {
        id: view
        anchors.fill: parent
        model: shows

        header: PageHeader { title: page.title }

        delegate: ShowItem { show: model.show }

        ViewPlaceholder {
            enabled: shows.count === 0
            //% "Nothing here yet"
            text: qsTrId("zappy-list-empty")
        }

        VerticalScrollDecorator { }
    }
}
