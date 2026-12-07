/*
 * Stellarium Mobile
 * Prev/next selector used for telescope, eyepiece, barlow and sensor lists.
 *
 * This program is free software; you can redistribute it and/or
 * modify it under the terms of the GNU General Public License
 * as published by the Free Software Foundation; either version 2
 * of the License, or (at your option) any later version.
 */

import QtQuick 2.2
import Stellarium 1.0

Item {
    id: root

    property string label
    property string valueText
    property bool enabled: true

    // Delta is +1 or -1.
    signal step(int delta)

    width: parent ? parent.width : 0
    height: column.height

    Column {
        id: column
        width: parent.width
        spacing: 2 * rootStyle.scale

        Text {
            text: root.label
            color: "#cfd8e3"
            font.pixelSize: rootStyle.fontNormalSize
            x: rootStyle.margin + rootStyle.safeLeftMargin
        }

        Rectangle {
            width: root.width - 2 * rootStyle.margin - rootStyle.safeLeftMargin
            x: rootStyle.margin + rootStyle.safeLeftMargin
            height: Math.max(44 * rootStyle.scale, valueLabel.height + rootStyle.margin)
            radius: 3 * rootStyle.scale
            color: "#0b2c44"
            border.width: Math.max(1, 1 * rootStyle.scale)
            border.color: "#1d4b6e"
            opacity: root.enabled ? 1 : 0.5

            Text {
                id: valueLabel
                anchors {
                    left: previous.right
                    right: next.left
                    verticalCenter: parent.verticalCenter
                    leftMargin: rootStyle.margin
                    rightMargin: rootStyle.margin
                }
                text: root.valueText
                color: "white"
                font.pixelSize: rootStyle.fontNormalSize
                elide: Text.ElideRight
                horizontalAlignment: Text.AlignHCenter
            }

            Item {
                id: previous
                width: 44 * rootStyle.scale
                height: parent.height
                anchors.left: parent.left
                enabled: root.enabled

                Text {
                    anchors.centerIn: parent
                    text: "‹"
                    color: "white"
                    font.pixelSize: 26 * rootStyle.scale
                }

                MouseArea {
                    anchors.fill: parent
                    onClicked: root.step(-1)
                }
            }

            Item {
                id: next
                width: 44 * rootStyle.scale
                height: parent.height
                anchors.right: parent.right
                enabled: root.enabled

                Text {
                    anchors.centerIn: parent
                    text: "›"
                    color: "white"
                    font.pixelSize: 26 * rootStyle.scale
                }

                MouseArea {
                    anchors.fill: parent
                    onClicked: root.step(1)
                }
            }
        }
    }
}
