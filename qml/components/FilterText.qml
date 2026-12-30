// SPDX-License-Identifier: GPL-3.0-only
// One line that says what the Mediathek filter keeps ("ARD, ZDF · at least 30 min").
pragma Singleton
import QtQuick 2.6
import "Format.js" as Format

QtObject {
    function describe(f) {
        var parts = []
        if (f.channels && f.channels.length > 0) {
            var names = []
            for (var i = 0; i < f.channels.length && i < 3; ++i)
                names.push(Format.channelName(f.channels[i]))
            if (f.channels.length > 3)
                names.push("…")
            parts.push(names.join(", "))
        }
        if (f.minDuration > 0 && f.maxDuration > 0)
            //% "%1–%2 min"
            parts.push(qsTrId("zappy-filter-between").arg(f.minDuration).arg(f.maxDuration))
        else if (f.minDuration > 0)
            //% "at least %1 min"
            parts.push(qsTrId("zappy-filter-min").arg(f.minDuration))
        else if (f.maxDuration > 0)
            //% "at most %1 min"
            parts.push(qsTrId("zappy-filter-max").arg(f.maxDuration))
        if (f.future)
            //: Filter summary: shows online before their TV date are listed too
            //% "with online-first shows"
            parts.push(qsTrId("zappy-filter-with-future"))
        return parts.join(" · ")
    }
}
