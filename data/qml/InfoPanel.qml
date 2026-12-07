/*
 * Stellarium
 * Copyright (C) 2013 Fabien Chereau
 *
 * This program is free software; you can redistribute it and/or
 * modify it under the terms of the GNU General Public License
 * as published by the Free Software Foundation; either version 2
 * of the License, or (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program; if not, write to the Free Software
 * Foundation, Inc., 51 Franklin Street, Suite 500, Boston, MA  02110-1335, USA.
 */

import QtQuick 2.6
import Stellarium 1.0

Item {
    id: root
    width: rootStyle.niceMenuWidth

    property bool fullInfoVisible: false
    property bool reportVisible: false
    property var report: ({})

    function refreshReport() {
        report = stellarium.getObservability()
    }

    onReportVisibleChanged: {
        if (reportVisible)
            refreshReport()
    }

    function azimuthName(az) {
        var names = [qsTr("N"), qsTr("NE"), qsTr("E"), qsTr("SE"),
                     qsTr("S"), qsTr("SW"), qsTr("W"), qsTr("NW")]
        var index = Math.round((((az % 360) + 360) % 360) / 45) % 8
        return names[index]
    }

    function darknessLabel(kind) {
        switch (kind) {
        case "day":
            return qsTr("Daylight - not observable")
        case "civil":
            return qsTr("Civil twilight")
        case "nautical":
            return qsTr("Nautical twilight")
        case "astronomical":
            return qsTr("Astronomical twilight")
        default:
            return qsTr("Night - dark sky")
        }
    }

    function reportLines() {
        var lines = []
        if (!report || !report.valid)
            return lines
        lines.push(qsTr("Altitude %1° · Azimuth %2° (%3)")
                   .arg(report.altitude.toFixed(1))
                   .arg(report.azimuth.toFixed(0))
                   .arg(root.azimuthName(report.azimuth)))
        if (report.visibleNow)
            lines.push(qsTr("Visible now"))
        if (report.circumpolar)
            lines.push(qsTr("Circumpolar - never sets"))
        else if (report.neverRises)
            lines.push(qsTr("Never rises at this latitude"))
        else
            lines.push(qsTr("Rise %1 · Transit %2 · Set %3")
                       .arg(report.riseTime)
                       .arg(report.transitTime)
                       .arg(report.setTime))
        lines.push(qsTr("Maximum altitude %1°").arg(report.maxAltitude.toFixed(1)))
        lines.push(root.darknessLabel(report.darkness))
        return lines
    }

    // Keep the report reasonably fresh while it is open, without recomputing
    // it on every frame.
    Timer {
        id: reportTimer
        interval: 30000
        repeat: true
        running: root.reportVisible && stellarium.hasSelectedObject
        onTriggered: root.refreshReport()
    }

    Rectangle {
        id: background
        anchors {
            left: parent.left
            right: parent.right
            top: parent.top
        }
        height: content.height + rootStyle.safeTopMargin
        color: "#031424"
        opacity: 0.72
    }

    Column {
        id: content
        width: parent.width
        anchors {
            left: parent.left
            right: parent.right
            top: parent.top
            topMargin: rootStyle.safeTopMargin
        }

        Item {
            id: header
            width: parent.width
            height: nameText.height + shortText.height
                    + 2 * rootStyle.margin
                    + (shortText.visible ? rootStyle.margin * 0.5 : 0)

            Text {
                id: nameText
                anchors {
                    left: parent.left
                    top: parent.top
                    leftMargin: rootStyle.margin + rootStyle.safeLeftMargin
                    topMargin: rootStyle.margin
                    right: parent.right
                    rightMargin: 40 * rootStyle.scale
                }
                visible: stellarium.hasSelectedObject
                text: stellarium.selectedObjectName ? stellarium.selectedObjectName : qsTr("Unnamed")
                color: "white"
                font.pixelSize: rootStyle.fontNormalSize
                font.weight: Font.Bold
                elide: Text.ElideRight
                onTextChanged: root.fullInfoVisible = false
            }

            Text {
                id: shortText
                anchors {
                    left: nameText.left
                    right: nameText.right
                    top: nameText.bottom
                    topMargin: rootStyle.margin * 0.5
                }
                visible: stellarium.hasSelectedObject && text.length > 0
                text: stellarium.selectedObjectShortInfo
                color: "#cfd8e3"
                font.pixelSize: rootStyle.fontSmallSize
                font.weight: Font.Light
                wrapMode: Text.WordWrap
            }

            MouseArea {
                anchors.fill: parent
                onClicked: root.fullInfoVisible = !root.fullInfoVisible
            }
        }

        Rectangle {
            width: parent.width
            height: Math.max(1, 1 * rootStyle.scale)
            color: "white"
            opacity: 0.16
        }

        Item {
            width: parent.width
            height: actions.height

            Row {
                id: actions
                height: childrenRect.height
                x: rootStyle.margin + rootStyle.safeLeftMargin
                spacing: rootStyle.margin * 0.5

                ImageButton {
                    width: 34 * rootStyle.scale
                    height: 34 * rootStyle.scale
                    source: "images/centerOnObject.png"
                    action: "actionGoto_Selected_Object"
                    visible: !stellarium.tracking
                }

                ImageButton {
                    width: 34 * rootStyle.scale
                    height: 34 * rootStyle.scale
                    source: "images/autoZoomIn.png"
                    action: "actionZoom_In_Auto"
                    visible: stellarium.tracking
                }

                ImageButton {
                    width: 34 * rootStyle.scale
                    height: 34 * rootStyle.scale
                    source: "images/autoZoomOut.png"
                    action: "actionZoom_Out_Auto"
                    visible: stellarium.tracking
                }

                Item {
                    width: observabilityToggle.width + rootStyle.margin
                    height: 34 * rootStyle.scale

                    Text {
                        id: observabilityToggle
                        anchors.verticalCenter: parent.verticalCenter
                        text: qsTr("Observability") + (root.reportVisible ? "   −" : "   +")
                        color: root.reportVisible ? "#bcdcff" : "#8fc1ff"
                        font.pixelSize: rootStyle.fontNormalSize
                        font.bold: true
                    }

                    MouseArea {
                        anchors.fill: parent
                        onClicked: root.reportVisible = !root.reportVisible
                    }
                }
            }
        }

        Text {
            id: fullInfoText
            width: content.width
            leftPadding: rootStyle.margin + rootStyle.safeLeftMargin
            rightPadding: rootStyle.margin
            topPadding: rootStyle.margin
            visible: root.fullInfoVisible
            text: root.fullInfoVisible ? stellarium.selectedObjectInfo : ""
            color: "#d7e6f5"
            font.pixelSize: rootStyle.fontSmallSize
            font.weight: Font.Light
            wrapMode: Text.WordWrap
        }

        Item {
            width: parent.width
            height: reportBox.visible ? reportBox.height + rootStyle.margin * 0.5 : 0

            Rectangle {
                id: reportBox
                x: rootStyle.margin + rootStyle.safeLeftMargin
                width: content.width - 2 * rootStyle.margin - rootStyle.safeLeftMargin
                height: reportColumn.height + 2 * rootStyle.margin
                visible: root.reportVisible && root.report && root.report.valid
                color: "#0a2a40"
                radius: 4 * rootStyle.scale
                border.width: Math.max(1, 1 * rootStyle.scale)
                border.color: "#1d4b6e"

                Column {
                    id: reportColumn
                    x: rootStyle.margin
                    y: rootStyle.margin
                    width: parent.width - 2 * rootStyle.margin
                    spacing: 3 * rootStyle.scale

                    Text {
                        width: parent.width
                        text: qsTr("Observability")
                        color: "#8fc1ff"
                        font.pixelSize: rootStyle.fontNormalSize
                        font.bold: true
                    }

                    Repeater {
                        model: root.reportLines()
                        Text {
                            width: reportColumn.width
                            text: modelData
                            color: "#e6f0fa"
                            font.pixelSize: rootStyle.fontSmallSize
                            wrapMode: Text.WordWrap
                        }
                    }
                }
            }
        }

        Item {
            width: parent.width
            height: rootStyle.margin
        }
    }

    ImageButton {
        id: closeButton
        source: "images/closeInfo.png"
        onClicked: stellarium.unselectObject()
        visible: !stellarium.tracking
        width: 34 * rootStyle.scale
        height: 34 * rootStyle.scale
        anchors {
            right: parent.right
            top: parent.top
            rightMargin: rootStyle.margin
            topMargin: rootStyle.safeTopMargin + rootStyle.margin * 0.5
        }
    }
}
