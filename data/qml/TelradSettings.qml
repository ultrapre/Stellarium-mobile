/*
 * Stellarium Mobile
 * Telrad sight configuration page.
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
    title: qsTr("Telrad sight")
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

            Text {
                width: parent.width - 2 * rootStyle.margin
                x: rootStyle.margin
                text: qsTr("The Telrad sight draws concentric circles around the centre of the view, matching a real Telrad finder.")
                color: "#cfd8e3"
                font.pixelSize: rootStyle.fontSmallSize
                wrapMode: Text.WordWrap
            }

            StelSectionHeader {
                title: qsTr("Sight")
            }

            StelToggleRow {
                label: qsTr("Show Telrad sight")
                value: oculars.enableTelrad
                onToggled: oculars.enableTelrad = value
            }

            StelToggleRow {
                label: qsTr("Automatically zoom to fit the rings")
                value: oculars.flagScalingFOVForTelrad
                onToggled: oculars.flagScalingFOVForTelrad = value
            }

            StelSectionHeader {
                title: qsTr("Ring diameters")
            }

            StelSettingSlider {
                label: qsTr("Inner ring (°)")
                from: 0
                to: 12
                stepSize: 0.1
                value: oculars.getTelradRingFov(0)
                autoUpdateSky: false
                onUserMoved: oculars.setTelradRingFov(0, value)
            }

            StelSettingSlider {
                label: qsTr("Middle ring (°)")
                from: 0
                to: 12
                stepSize: 0.1
                value: oculars.getTelradRingFov(1)
                autoUpdateSky: false
                onUserMoved: oculars.setTelradRingFov(1, value)
            }

            StelSettingSlider {
                label: qsTr("Outer ring (°)")
                from: 0
                to: 12
                stepSize: 0.1
                value: oculars.getTelradRingFov(2)
                autoUpdateSky: false
                onUserMoved: oculars.setTelradRingFov(2, value)
            }

            Item {
                width: parent.width
                height: rootStyle.margin
            }
        }
    }
}
