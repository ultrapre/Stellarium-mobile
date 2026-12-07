/*
 * Stellarium Mobile
 * Daily almanac for the current date and location: sun and moon rise,
 * transit and set, twilight times, day/night length and moon phase.
 *
 * This program is free software; you can redistribute it and/or
 * modify it under the terms of the GNU General Public License
 * as published by the Free Software Foundation; either version 2
 * of the License, or (at your option) any later version.
 */

import QtQuick 2.6
import Stellarium 1.0

StelDialog {
    id: page
    title: qsTr("Almanac")
    width: rootStyle.niceMenuWidth

    property var data: ({})
    property var sunRows: []
    property var moonRows: []
    property var twilightRows: []
    property var miscRows: []
    property string refreshedAt: ""

    function rowTime(value) {
        return (value === undefined || value === null || value.length === 0) ? "—" : value
    }

    function fmtAlt(value) {
        return (value === undefined) ? "—" : value.toFixed(1) + "°"
    }

    function fmtAz(value) {
        return (value === undefined) ? "—" : value.toFixed(0) + "°"
    }

    function fmtDuration(hours) {
        if (hours === undefined)
            return "—"
        var total = Math.round(hours * 60)
        var h = Math.floor(total / 60)
        var m = total % 60
        return h + "h " + (m < 10 ? "0" + m : m) + "m"
    }

    function phaseName() {
        if (data.moonIllumination === undefined)
            return "—"
        var illum = data.moonIllumination
        if (illum < 0.02)
            return qsTr("New Moon")
        if (illum > 0.98)
            return qsTr("Full Moon")
        if (data.moonWaxing)
            return illum < 0.5 ? qsTr("Waxing crescent") : qsTr("Waxing gibbous")
        return illum < 0.5 ? qsTr("Waning crescent") : qsTr("Waning gibbous")
    }

    function refresh() {
        data = stellarium.getAlmanac()
        if (!data || !data.sun) {
            sunRows = []
            moonRows = []
            twilightRows = []
            miscRows = []
            return
        }

        var sun = data.sun
        var moon = data.moon
        var twilight = data.twilight

        sunRows = [
            { label: qsTr("Rise"), value: rowTime(sun.rise) },
            { label: qsTr("Transit"), value: rowTime(sun.transit) + " · " + qsTr("max %1").arg(fmtAlt(sun.maxAltitude)) },
            { label: qsTr("Set"), value: rowTime(sun.set) },
            { label: qsTr("Transit azimuth"), value: fmtAz(sun.transitAzimuth) }
        ]

        moonRows = [
            { label: qsTr("Rise"), value: rowTime(moon.rise) },
            { label: qsTr("Transit"), value: rowTime(moon.transit) + " · " + qsTr("max %1").arg(fmtAlt(moon.maxAltitude)) },
            { label: qsTr("Set"), value: rowTime(moon.set) },
            { label: qsTr("Phase"), value: phaseName() },
            { label: qsTr("Illumination"), value: (data.moonIllumination * 100).toFixed(0) + "%" }
        ]

        twilightRows = [
            { label: qsTr("Civil dawn"), value: rowTime(twilight.civilDawn) },
            { label: qsTr("Civil dusk"), value: rowTime(twilight.civilDusk) },
            { label: qsTr("Nautical dawn"), value: rowTime(twilight.nauticalDawn) },
            { label: qsTr("Nautical dusk"), value: rowTime(twilight.nauticalDusk) },
            { label: qsTr("Astronomical dawn"), value: rowTime(twilight.astronomicalDawn) },
            { label: qsTr("Astronomical dusk"), value: rowTime(twilight.astronomicalDusk) }
        ]

        miscRows = [
            { label: qsTr("Day length"), value: fmtDuration(data.dayLengthHours) },
            { label: qsTr("Astronomical night"), value: fmtDuration(data.nightLengthHours) },
            { label: qsTr("Equation of time"), value: rowTime(data.equationOfTime) }
        ]

        refreshedAt = Qt.formatTime(new Date(), "hh:mm")
    }

    Component {
        id: rowDelegate

        Item {
            width: flick.width
            height: rowLabel.height + rootStyle.margin

            Text {
                id: rowLabel
                x: rootStyle.margin + rootStyle.safeLeftMargin
                y: rootStyle.margin * 0.5
                width: parent.width * 0.55
                text: modelData.label
                color: "#d7e6f5"
                font.pixelSize: rootStyle.fontNormalSize
                elide: Text.ElideRight
            }

            Text {
                x: rowLabel.x + rowLabel.width
                y: rowLabel.y
                width: parent.width - rowLabel.x - rowLabel.width - rootStyle.margin
                horizontalAlignment: Text.AlignRight
                text: modelData.value
                color: "#8fc1ff"
                font.pixelSize: rootStyle.fontNormalSize
                elide: Text.ElideRight
            }

            Rectangle {
                anchors.bottom: parent.bottom
                width: parent.width
                height: Math.max(1, 1 * rootStyle.scale)
                color: "#1d4b6e"
            }
        }
    }

    Component.onCompleted: refresh()

    Timer {
        interval: 60000
        repeat: true
        running: true
        onTriggered: page.refresh()
    }

    Flickable {
        id: flick
        width: parent.width
        height: Math.min(body.height, rootStyle.maxMenuHeight)
        clip: true
        contentWidth: width
        contentHeight: body.height
        flickableDirection: Flickable.VerticalFlick

        Column {
            id: body
            width: flick.width
            spacing: rootStyle.margin * 0.5

            Item {
                width: parent.width
                height: rootStyle.margin
            }

            Text {
                x: rootStyle.margin + rootStyle.safeLeftMargin
                width: parent.width - 2 * rootStyle.margin - rootStyle.safeLeftMargin
                text: data.date ? (data.date + " · " + data.location) : ""
                color: "#ffffff"
                font.pixelSize: rootStyle.fontNormalSize
                font.bold: true
                elide: Text.ElideRight
            }

            StelSectionHeader {
                title: qsTr("Sun")
                topMargin: rootStyle.margin
            }

            Repeater {
                model: page.sunRows
                delegate: rowDelegate
            }

            StelSectionHeader {
                title: qsTr("Moon")
                topMargin: rootStyle.margin
            }

            Repeater {
                model: page.moonRows
                delegate: rowDelegate
            }

            StelSectionHeader {
                title: qsTr("Twilight")
                topMargin: rootStyle.margin
            }

            Repeater {
                model: page.twilightRows
                delegate: rowDelegate
            }

            StelSectionHeader {
                title: qsTr("Day and night")
                topMargin: rootStyle.margin
            }

            Repeater {
                model: page.miscRows
                delegate: rowDelegate
            }

            Text {
                x: rootStyle.margin + rootStyle.safeLeftMargin
                width: parent.width - 2 * rootStyle.margin - rootStyle.safeLeftMargin
                text: qsTr("Times are local. Updated %1.").arg(refreshedAt)
                color: "#7f93a8"
                font.pixelSize: rootStyle.fontSmallSize
                wrapMode: Text.WordWrap
            }

            Item {
                width: parent.width
                height: rootStyle.margin
            }
        }
    }
}
