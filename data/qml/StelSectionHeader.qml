/*
 * Stellarium Mobile
 * Small section header used by the settings panels.
 *
 * This program is free software; you can redistribute it and/or
 * modify it under the terms of the GNU General Public License
 * as published by the Free Software Foundation; either version 2
 * of the License, or (at your option) any later version.
 */

import QtQuick 2.2

Item {
    id: root
    property string title
    property int topMargin: rootStyle.margin
    property int bottomMargin: rootStyle.margin * 0.5

    width: parent ? parent.width : 0
    height: label.implicitHeight + topMargin + bottomMargin

    Text {
        id: label
        anchors {
            left: parent.left
            right: parent.right
            leftMargin: rootStyle.margin + rootStyle.safeLeftMargin
            rightMargin: rootStyle.margin
            top: parent.top
            topMargin: root.topMargin
        }
        text: root.title
        color: "#8fc1ff"
        font.pixelSize: rootStyle.fontNormalSize
        font.bold: true
        elide: Text.ElideRight
    }

    Rectangle {
        anchors {
            left: parent.left
            right: parent.right
            bottom: parent.bottom
        }
        height: Math.max(1, 1 * rootStyle.scale)
        color: "#334a66"
    }
}
