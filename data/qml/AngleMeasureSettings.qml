/*
 * Stellarium Mobile
 * Angle Measure configuration page.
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
    title: qsTr("Angle measure")
    width: rootStyle.niceMenuWidth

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
                text: qsTr("While the tool is enabled, drag with one finger on the sky to measure the angular distance between two points. Disable it to pan the sky again.")
                color: "#cfd8e3"
                font.pixelSize: rootStyle.fontSmallSize
                wrapMode: Text.WordWrap
            }

            Rectangle {
                x: rootStyle.margin + rootStyle.safeLeftMargin
                width: parent.width - 2 * rootStyle.margin - rootStyle.safeLeftMargin
                height: resultColumn.height + 2 * rootStyle.margin
                radius: 4 * rootStyle.scale
                color: "#0a2a40"
                border.width: Math.max(1, 1 * rootStyle.scale)
                border.color: "#1d4b6e"

                Column {
                    id: resultColumn
                    x: rootStyle.margin
                    y: rootStyle.margin
                    width: parent.width - 2 * rootStyle.margin
                    spacing: 2 * rootStyle.scale

                    Text {
                        text: qsTr("Angle")
                        color: "#8fc1ff"
                        font.pixelSize: rootStyle.fontSmallSize
                    }

                    Text {
                        width: parent.width
                        text: angleMeasure.measurement.length > 0 ? angleMeasure.measurement : "—"
                        color: "#ffffff"
                        font.pixelSize: rootStyle.fontLargeSize
                        font.bold: true
                        elide: Text.ElideRight
                    }

                    Text {
                        width: parent.width
                        visible: angleMeasure.equatorialPositionAngle || angleMeasure.horizontalPositionAngle
                        text: qsTr("Position angle %1").arg(
                                  angleMeasure.positionAngle.length > 0 ? angleMeasure.positionAngle : "—")
                        color: "#d7e6f5"
                        font.pixelSize: rootStyle.fontSmallSize
                    }
                }
            }

            Rectangle {
                x: rootStyle.margin + rootStyle.safeLeftMargin
                width: parent.width - 2 * rootStyle.margin - rootStyle.safeLeftMargin
                height: 42 * rootStyle.scale
                radius: 4 * rootStyle.scale
                color: clearMouse.pressed ? "#1d4b6e" : "#0b2c44"
                border.width: Math.max(1, 1 * rootStyle.scale)
                border.color: "#1d4b6e"

                Text {
                    anchors.centerIn: parent
                    text: qsTr("Clear measurement")
                    color: "#bcdcff"
                    font.pixelSize: rootStyle.fontNormalSize
                }

                MouseArea {
                    id: clearMouse
                    anchors.fill: parent
                    onClicked: angleMeasure.clearMeasurement()
                }
            }

            StelSectionHeader {
                title: qsTr("Measurement")
            }

            StelToggleRow {
                label: qsTr("Enable angle measure")
                value: angleMeasure.enabled
                onToggled: angleMeasure.enabled = value
            }

            StelToggleRow {
                label: qsTr("Show equatorial measurement")
                value: angleMeasure.equatorial
                onToggled: angleMeasure.equatorial = value
            }

            StelToggleRow {
                label: qsTr("Show horizontal measurement")
                value: angleMeasure.horizontal
                onToggled: angleMeasure.horizontal = value
            }

            StelToggleRow {
                label: qsTr("Show position angle (equatorial)")
                value: angleMeasure.equatorialPositionAngle
                onToggled: angleMeasure.equatorialPositionAngle = value
            }

            StelToggleRow {
                label: qsTr("Show position angle (horizontal)")
                value: angleMeasure.horizontalPositionAngle
                onToggled: angleMeasure.horizontalPositionAngle = value
            }

            StelSectionHeader {
                title: qsTr("Options")
            }

            StelToggleRow {
                label: qsTr("Degrees, minutes, seconds format")
                value: angleMeasure.dmsFormat
                onToggled: angleMeasure.dmsFormat = value
            }

            StelToggleRow {
                label: qsTr("Show readout next to the cursor")
                value: angleMeasure.followCursor
                onToggled: angleMeasure.followCursor = value
            }

            StelToggleRow {
                label: qsTr("Link horizontal start point to the sky")
                value: angleMeasure.startSkylinked
                onToggled: angleMeasure.startSkylinked = value
            }

            StelToggleRow {
                label: qsTr("Link horizontal end point to the sky")
                value: angleMeasure.endSkylinked
                onToggled: angleMeasure.endSkylinked = value
            }

            StelToggleRow {
                label: qsTr("Keep panning with the left button")
                value: angleMeasure.panAndSelect
                onToggled: angleMeasure.panAndSelect = value
            }

            Item {
                width: parent.width
                height: rootStyle.margin
            }
        }
    }
}
