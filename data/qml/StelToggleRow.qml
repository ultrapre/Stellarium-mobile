/*
 * Stellarium Mobile
 * Check box row bound to a QML boolean property (used by the Oculars pages).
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
    property bool value: false
    property bool enabled: true

    signal toggled(bool value)

    width: parent ? parent.width : 0
    height: Math.max(46 * rootStyle.scale,
                     Math.max(box.height, labelText.implicitHeight) + 2 * rootStyle.margin * 0.75)

    Rectangle {
        anchors.fill: parent
        color: "#0b2c44"
        opacity: mouseArea.pressed && root.enabled ? 0.9 : 0
        radius: 3 * rootStyle.scale
    }

    StelCheckBox {
        id: box
        width: 26 * rootStyle.scale
        height: 26 * rootStyle.scale
        checked: root.value
        anchors {
            left: parent.left
            leftMargin: rootStyle.margin + rootStyle.safeLeftMargin
            verticalCenter: parent.verticalCenter
        }
    }

    Text {
        id: labelText
        anchors {
            left: box.right
            right: parent.right
            leftMargin: rootStyle.margin
            rightMargin: rootStyle.margin
            verticalCenter: parent.verticalCenter
        }
        text: root.label
        color: root.enabled ? "white" : "#888888"
        font.pixelSize: rootStyle.fontNormalSize
        wrapMode: Text.WordWrap
    }

    MouseArea {
        id: mouseArea
        anchors.fill: parent
        enabled: root.enabled
        onClicked: {
            root.value = !root.value
            root.toggled(root.value)
        }
    }
}
