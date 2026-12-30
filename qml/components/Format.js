// SPDX-License-Identifier: GPL-3.0-only
// Text for durations, dates and sizes, and how Mediathek channels look.
.pragma library

// 5307 → "1 h 28 min"; 300 → "5 min"; 42 → "42 s"
function duration(seconds) {
    var s = Math.max(0, Math.round(seconds || 0))
    if (s < 60)
        //% "%1 s"
        return qsTrId("zappy-duration-seconds").arg(s)
    var m = Math.round(s / 60)
    if (m < 60)
        //% "%1 min"
        return qsTrId("zappy-duration-minutes").arg(m)
    var h = Math.floor(m / 60)
    m = m % 60
    //% "%1 h %2 min"
    return m > 0 ? qsTrId("zappy-duration-hours-minutes").arg(h).arg(m)
                   //% "%1 h"
                 : qsTrId("zappy-duration-hours").arg(h)
}

// Player clock: 75000 → "1:15", 3725000 → "1:02:05"
function clock(ms) {
    var t = Math.max(0, Math.floor((ms || 0) / 1000))
    var h = Math.floor(t / 3600), m = Math.floor((t % 3600) / 60), s = t % 60
    var mm = h > 0 && m < 10 ? "0" + m : "" + m
    var ss = s < 10 ? "0" + s : "" + s
    return h > 0 ? h + ":" + mm + ":" + ss : mm + ":" + ss
}

function sameDay(a, b) {
    return a.getFullYear() === b.getFullYear() && a.getMonth() === b.getMonth() && a.getDate() === b.getDate()
}

// "yyyy-MM-dd" section → "Today", "Yesterday", "Tomorrow" or "Monday, 21 December"
function day(isoDay) {
    if (!isoDay)
        return ""
    var p = isoDay.split("-")
    var d = new Date(parseInt(p[0], 10), parseInt(p[1], 10) - 1, parseInt(p[2], 10))
    var now = new Date()
    var yesterday = new Date(now.getFullYear(), now.getMonth(), now.getDate() - 1)
    var tomorrow = new Date(now.getFullYear(), now.getMonth(), now.getDate() + 1)
    if (sameDay(d, now))
        //% "Today"
        return qsTrId("zappy-day-today")
    if (sameDay(d, yesterday))
        //% "Yesterday"
        return qsTrId("zappy-day-yesterday")
    if (sameDay(d, tomorrow))
        //% "Tomorrow"
        return qsTrId("zappy-day-tomorrow")
    //: Date format of day sections (Qt date format), this year
    //% "dddd, d MMMM"
    var thisYear = qsTrId("zappy-day-format")
    //: Date format of day sections (Qt date format), other years
    //% "dddd, d MMMM yyyy"
    var otherYear = qsTrId("zappy-day-format-year")
    return Qt.formatDate(d, d.getFullYear() === now.getFullYear() ? thisYear : otherYear)
}

function time(date) {
    return date ? Qt.formatTime(date, "hh:mm") : ""
}

// Unix seconds → "21.12.2026, 20:15" / "21/12/2026, 20:15"
function dateTime(seconds) {
    if (!seconds)
        return ""
    var d = new Date(seconds * 1000)
    //: Short date of a show (Qt date format)
    //% "dd/MM/yyyy"
    return Qt.formatDate(d, qsTrId("zappy-date-short")) + ", " + Qt.formatTime(d, "hh:mm")
}

// A show's date; one dated after now is online before its TV date:
// "Online first · on TV 05/01/2027, 20:15"
function showDate(seconds) {
    if (!seconds)
        return ""
    if (seconds * 1000 > Date.now())
        //: A show online before it is on TV; %1 = its TV date and time
        //% "Online first · on TV %1"
        return qsTrId("zappy-date-preview").arg(dateTime(seconds))
    return dateTime(seconds)
}

function size(bytes) {
    var b = bytes || 0
    if (b >= 1e9)
        return (b / 1e9).toFixed(1) + " GB"
    if (b >= 1e6)
        return Math.round(b / 1e6) + " MB"
    if (b >= 1e3)
        return Math.round(b / 1e3) + " kB"
    return b + " B"
}

var names = {
    "ARTE.DE": "ARTE", "3Sat": "3sat", "Funk.net": "funk", "rbtv": "Radio Bremen",
    "ZDF-tivi": "ZDFtivi", "PHOENIX": "phoenix", "One": "ONE", "DW": "DW"
}

function channelName(id) {
    return names[id] || id || ""
}

var colors = {
    "ARD": "#001A4B", "ZDF": "#FA7D19", "ARTE.DE": "#FA481C", "3Sat": "#E40A22",
    "ARD-alpha": "#00A0D6", "BR": "#0079C1", "DW": "#05141F", "Funk.net": "#000000",
    "HR": "#005CA9", "KiKA": "#015B63", "MDR": "#0063AF", "NDR": "#1C4D9E", "One": "#AC2E8A",
    "ORF": "#C8102E", "PHOENIX": "#00687C", "rbtv": "#009A44", "RBB": "#E3051B", "SR": "#00519E",
    "SRF": "#AF001E", "SWR": "#0B2240", "tagesschau24": "#001A4B", "WDR": "#00345E",
    "ZDF-tivi": "#FF8D00"
}

function channelColor(id) {
    return colors[id] || "#555555"
}

// White or dark text on a channel colour.
function textOn(color) {
    var c = ("" + color).replace("#", "")
    if (c.length !== 6)
        return "#ffffff"
    var r = parseInt(c.substr(0, 2), 16) / 255, g = parseInt(c.substr(2, 2), 16) / 255,
        b = parseInt(c.substr(4, 2), 16) / 255
    return 0.2126 * r + 0.7152 * g + 0.0722 * b > 0.6 ? "#1a1a1a" : "#ffffff"
}
