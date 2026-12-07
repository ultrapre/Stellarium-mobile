/*
 * Stellarium Mobile
 * Meteor shower list with the current activity and the next peaks.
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
    title: qsTr("Meteor showers")
    width: rootStyle.niceMenuWidth

    property var showers: []
    property var activeShowers: []
    property var upcomingShowers: []

    function refresh() {
        var data = (typeof meteorMgr !== "undefined") ? meteorMgr.getMeteorShowers() : []
        var active = []
        var upcoming = []
        for (var i = 0; i < data.length; ++i) {
            if (data[i].active)
                active.push(data[i])
            else if (data[i].daysToPeak >= 0 && upcoming.length < 25)
                upcoming.push(data[i])
        }
        showers = data
        activeShowers = active
        upcomingShowers = upcoming
    }

    function fmtRa(hours) {
        var h = Math.floor(hours)
        var m = Math.round((hours - h) * 60)
        if (m === 60) {
            h += 1
            m = 0
        }
        return h + "h " + (m < 10 ? "0" + m : m) + "m"
    }

    function fmtAlt(value) {
        return (value === undefined) ? "—" : value.toFixed(0) + "°"
    }

    function detailLine(shower) {
        if (shower.active) {
            if (!shower.peakDate || shower.peakDate.length === 0)
                return qsTr("Active · all year · ZHR %1").arg(shower.zhr)
            return qsTr("Active · peak %1 · ZHR %2")
                    .arg(shower.peakDate)
                    .arg(shower.zhr)
        }
        return qsTr("Peak %1 · in %2 days · ZHR %3")
                .arg(shower.peakDate)
                .arg(Math.max(0, Math.round(shower.daysToPeak)))
                .arg(shower.zhr)
    }

    function radiantLine(shower) {
        return qsTr("Radiant RA %1 · Dec %2° · now %3 up")
                .arg(fmtRa(shower.raHours))
                .arg(shower.decDeg.toFixed(0))
                .arg(fmtAlt(shower.radiantAltitude))
    }

    Component.onCompleted: refresh()

    Timer {
        interval: 300000
        repeat: true
        running: true
        onTriggered: page.refresh()
    }

    Component {
        id: showerRow

        Item {
            width: flick.width
            height: rowColumn.height + 2 * rootStyle.margin

            Rectangle {
                anchors.fill: parent
                color: "#0b2c44"
                opacity: rowMouse.pressed ? 0.9 : 0.0
            }

            Column {
                id: rowColumn
                x: rootStyle.margin + rootStyle.safeLeftMargin
                y: rootStyle.margin
                width: parent.width - 2 * rootStyle.margin - rootStyle.safeLeftMargin
                spacing: rootStyle.margin * 0.25

                Text {
                    width: parent.width
                    text: modelData.name
                    color: modelData.active ? "#bcdcff" : "#ffffff"
                    font.pixelSize: rootStyle.fontNormalSize
                    font.bold: true
                    elide: Text.ElideRight
                }

                Text {
                    width: parent.width
                    text: page.detailLine(modelData)
                    color: "#8fc1ff"
                    font.pixelSize: rootStyle.fontSmallSize
                    elide: Text.ElideRight
                }

                Text {
                    width: parent.width
                    text: page.radiantLine(modelData)
                    color: "#d7e6f5"
                    font.pixelSize: rootStyle.fontSmallSize
                    elide: Text.ElideRight
                }

                Text {
                    width: parent.width
                    visible: modelData.parent && modelData.parent.length > 0
                    text: qsTr("Parent body: %1 · %2 km/s")
                          .arg(modelData.parent)
                          .arg(modelData.speed)
                    color: "#7f93a8"
                    font.pixelSize: rootStyle.fontSmallSize
                    elide: Text.ElideRight
                }
            }

            Rectangle {
                anchors.bottom: parent.bottom
                width: parent.width
                height: Math.max(1, 1 * rootStyle.scale)
                color: "#1d4b6e"
            }

            MouseArea {
                id: rowMouse
                anchors.fill: parent
            }
        }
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

            Text {
                width: parent.width - 2 * rootStyle.margin - rootStyle.safeLeftMargin
                x: rootStyle.margin + rootStyle.safeLeftMargin
                topPadding: rootStyle.margin
                color: "#cfd8e3"
                font.pixelSize: rootStyle.fontSmallSize
                wrapMode: Text.WordWrap
                text: qsTr("Activity is derived from the solar longitude. The radiant altitude is computed for the current location.")
            }

            StelSectionHeader {
                title: qsTr("Active now")
            }

            Text {
                x: rootStyle.margin + rootStyle.safeLeftMargin
                width: parent.width - 2 * rootStyle.margin - rootStyle.safeLeftMargin
                visible: page.activeShowers.length === 0
                text: qsTr("No major meteor shower is active at the moment.")
                color: "#cfd8e3"
                font.pixelSize: rootStyle.fontSmallSize
                wrapMode: Text.WordWrap
            }

            Repeater {
                model: page.activeShowers
                delegate: showerRow
            }

            StelSectionHeader {
                title: qsTr("Upcoming peaks")
                topMargin: rootStyle.margin * 1.5
            }

            Repeater {
                model: page.upcomingShowers
                delegate: showerRow
            }

            Text {
                width: parent.width - 2 * rootStyle.margin - rootStyle.safeLeftMargin
                x: rootStyle.margin + rootStyle.safeLeftMargin
                text: qsTr("Peak dates are approximate and refer to the local date.")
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
