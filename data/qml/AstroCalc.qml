/*
 * Stellarium Mobile
 * AstroCalc: compact rise/transit/set and position list for the solar system
 * and the currently selected object.
 *
 * This program is free software; you can redistribute it and/or
 * modify it under the terms of the GNU General Public License
 * as published by the Free Software Foundation; either version 2
 * of the License, or (at your option) any later version.
 */

import QtQuick 2.2
import Stellarium 1.0

StelDialog {
    id: page
    title: qsTr("AstroCalc")
    width: rootStyle.niceMenuWidth

    property var rows: []
    property var tonight: []
    property string refreshedAt: ""

    function refresh() {
        var data = stellarium.getAstroCalc()
        var visible = []
        for (var i = 0; i < data.length; ++i) {
            if (data[i].visibleTonight)
                visible.push(data[i])
        }
        visible.sort(function(a, b) { return b.bestAltTonight - a.bestAltTonight })
        rows = data
        tonight = visible
        refreshedAt = Qt.formatTime(new Date(), "hh:mm")
    }

    function fmtAlt(value) {
        return (value === undefined) ? "—" : value.toFixed(1) + "°"
    }

    function fmtAz(value) {
        return (value === undefined) ? "—" : value.toFixed(0) + "°"
    }

    function fmtMag(value) {
        if (value === undefined || value <= -50)
            return "—"
        return value.toFixed(1)
    }

    function riseSetLine(row) {
        if (row.circumpolar)
            return qsTr("Circumpolar - never sets")
        if (row.neverRises)
            return qsTr("Never rises at this latitude")
        return qsTr("Rise %1 · Transit %2 · Set %3")
                .arg(row.riseTime ? row.riseTime : "—")
                .arg(row.transitTime ? row.transitTime : "—")
                .arg(row.setTime ? row.setTime : "—")
    }

    function openObject(row) {
        var target = row.englishName && row.englishName.length > 0 ? row.englishName : row.name
        page.close()
        stellarium.gotoObject(target)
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

            StelSectionHeader {
                title: qsTr("Visible tonight")
            }

            Text {
                x: rootStyle.margin + rootStyle.safeLeftMargin
                width: parent.width - 2 * rootStyle.margin - rootStyle.safeLeftMargin
                visible: page.tonight.length === 0
                text: qsTr("No solar system object is above the horizon in the next 12 hours.")
                color: "#cfd8e3"
                font.pixelSize: rootStyle.fontSmallSize
                wrapMode: Text.WordWrap
            }

            Repeater {
                model: page.tonight

                Item {
                    width: flick.width
                    height: tonightName.height + tonightDetail.height + 2 * rootStyle.margin

                    Rectangle {
                        anchors.fill: parent
                        color: "#0b2c44"
                        opacity: tonightMouse.pressed ? 0.9 : 0.0
                    }

                    Text {
                        id: tonightName
                        x: rootStyle.margin + rootStyle.safeLeftMargin
                        y: rootStyle.margin
                        width: parent.width - 2 * rootStyle.margin - rootStyle.safeLeftMargin
                        text: modelData.name
                        color: "#ffffff"
                        font.pixelSize: rootStyle.fontNormalSize
                        font.bold: true
                        elide: Text.ElideRight
                    }

                    Text {
                        id: tonightDetail
                        x: tonightName.x
                        y: tonightName.y + tonightName.height + rootStyle.margin * 0.25
                        width: tonightName.width
                        text: qsTr("Best altitude %1° · %2 – %3")
                              .arg(modelData.bestAltTonight.toFixed(1))
                              .arg(modelData.tonightStart)
                              .arg(modelData.tonightEnd)
                        color: "#8fc1ff"
                        font.pixelSize: rootStyle.fontSmallSize
                        elide: Text.ElideRight
                    }

                    Rectangle {
                        anchors.bottom: parent.bottom
                        width: parent.width
                        height: Math.max(1, 1 * rootStyle.scale)
                        color: "#1d4b6e"
                    }

                    MouseArea {
                        id: tonightMouse
                        anchors.fill: parent
                        onClicked: page.openObject(modelData)
                    }
                }
            }

            StelSectionHeader {
                title: qsTr("Positions now")
                topMargin: rootStyle.margin * 1.5
            }

            Repeater {
                model: page.rows

                Item {
                    width: flick.width
                    height: nameText.height + lineOne.height + lineTwo.height
                            + 2 * rootStyle.margin + rootStyle.margin * 0.5

                    Rectangle {
                        anchors.fill: parent
                        color: "#0b2c44"
                        opacity: positionMouse.pressed ? 0.9 : 0.0
                    }

                    Text {
                        id: nameText
                        x: rootStyle.margin + rootStyle.safeLeftMargin
                        y: rootStyle.margin
                        width: parent.width - 2 * rootStyle.margin - rootStyle.safeLeftMargin
                        text: modelData.name + "  ·  " + qsTr("mag %1").arg(page.fmtMag(modelData.magnitude))
                        color: modelData.visibleTonight ? "#bcdcff" : "#ffffff"
                        font.pixelSize: rootStyle.fontNormalSize
                        font.bold: true
                        elide: Text.ElideRight
                    }

                    Text {
                        id: lineOne
                        x: nameText.x
                        y: nameText.y + nameText.height + rootStyle.margin * 0.25
                        width: nameText.width
                        text: qsTr("Alt %1 · Az %2 · max %3")
                              .arg(page.fmtAlt(modelData.altitude))
                              .arg(page.fmtAz(modelData.azimuth))
                              .arg(page.fmtAlt(modelData.maxAltitude))
                        color: "#d7e6f5"
                        font.pixelSize: rootStyle.fontSmallSize
                        elide: Text.ElideRight
                    }

                    Text {
                        id: lineTwo
                        x: nameText.x
                        y: lineOne.y + lineOne.height
                        width: nameText.width
                        text: page.riseSetLine(modelData)
                        color: "#8fc1ff"
                        font.pixelSize: rootStyle.fontSmallSize
                        elide: Text.ElideRight
                    }

                    Rectangle {
                        anchors.bottom: parent.bottom
                        width: parent.width
                        height: Math.max(1, 1 * rootStyle.scale)
                        color: "#1d4b6e"
                    }

                    MouseArea {
                        id: positionMouse
                        anchors.fill: parent
                        onClicked: page.openObject(modelData)
                    }
                }
            }

            Text {
                x: rootStyle.margin + rootStyle.safeLeftMargin
                width: parent.width - 2 * rootStyle.margin - rootStyle.safeLeftMargin
                text: qsTr("Tap an object to select and centre it. Updated %1.").arg(page.refreshedAt)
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
