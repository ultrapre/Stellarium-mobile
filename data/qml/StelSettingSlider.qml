/*
 * Stellarium Mobile
 * Labelled slider bound to a double entry in the Stellarium config.
 *
 * This program is free software; you can redistribute it and/or
 * modify it under the terms of the GNU General Public License
 * as published by the Free Software Foundation; either version 2
 * of the License, or (at your option) any later version.
 */

import QtQuick 2.2
import QtQuick.Controls 2.5
import QtQuick.Layouts 1.12
import Stellarium 1.0

Item {
    id: root

    property string label
    property string setting
    property real from: 0
    property real to: 10
    property real stepSize: 0
    property real value: setting ? stellarium.getDoubleSetting(setting) : 0
    property int decimals: 1
    property bool autoUpdateSky: true
    property bool live: false

    // Emitted after the user moved the slider (the config has been written).
    signal userMoved(real value)

    width: parent ? parent.width : 0
    implicitHeight: column.implicitHeight + rootStyle.margin

    function valueToText(v) {
        var p = Math.pow(10, root.decimals)
        return (Math.round(v * p) / p).toString()
    }

    Column {
        id: column
        width: parent.width
        spacing: 2 * rootStyle.scale

        Item {
            width: parent.width
            height: Math.max(labelText.implicitHeight, valueText.implicitHeight)

            Text {
                id: labelText
                anchors {
                    left: parent.left
                    leftMargin: rootStyle.margin + rootStyle.safeLeftMargin
                    verticalCenter: parent.verticalCenter
                }
                text: root.label
                color: "#cfd8e3"
                font.pixelSize: rootStyle.fontNormalSize
            }

            Text {
                id: valueText
                anchors {
                    right: parent.right
                    rightMargin: rootStyle.margin
                    verticalCenter: parent.verticalCenter
                }
                text: root.valueToText(root.value)
                color: "white"
                font.pixelSize: rootStyle.fontNormalSize
                font.bold: true
            }
        }

        Slider {
            id: slider
            width: parent.width - 2 * rootStyle.margin
            x: rootStyle.margin
            from: root.from
            to: root.to
            stepSize: root.stepSize
            value: root.value
            live: root.live

            background: Rectangle {
                x: slider.leftPadding
                y: slider.topPadding + slider.availableHeight / 2 - height / 2
                width: slider.availableWidth
                height: Math.max(3, 4 * rootStyle.scale)
                radius: height / 2
                color: "#33475e"

                Rectangle {
                    width: slider.visualPosition * parent.width
                    height: parent.height
                    radius: height / 2
                    color: "#4fa3ff"
                }
            }

            handle: Rectangle {
                x: slider.leftPadding + slider.visualPosition * (slider.availableWidth - width)
                y: slider.topPadding + slider.availableHeight / 2 - height / 2
                width: 24 * rootStyle.scale
                height: 24 * rootStyle.scale
                radius: width / 2
                color: slider.pressed ? "#bcdcff" : "white"
                border.color: "#4fa3ff"
                border.width: Math.max(1, 1 * rootStyle.scale)
            }

            onMoved: {
                root.value = value
                if (root.setting)
                    stellarium.writeDoubleSetting(root.setting, value)
                if (root.autoUpdateSky)
                    stellarium.updateSkyView()
                root.userMoved(value)
            }
        }
    }
}
