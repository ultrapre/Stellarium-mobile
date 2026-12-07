/*
 * Stellarium Mobile
 * Camera / CCD sensor frame configuration page.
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
    title: qsTr("Camera / CCD")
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
                visible: !oculars.ready
                text: qsTr("No sensor configuration is available. Check that data/default_ocular.ini is deployed.")
                color: "#ffb37a"
                font.pixelSize: rootStyle.fontSmallSize
                wrapMode: Text.WordWrap
            }

            StelSectionHeader {
                title: qsTr("Sensor frame")
            }

            StelToggleRow {
                label: qsTr("Show sensor frame")
                value: oculars.enableCCD
                enabled: oculars.ready
                onToggled: oculars.enableCCD = value
            }

            StelIndexSelector {
                label: qsTr("Camera / sensor")
                enabled: oculars.ready
                valueText: {
                    var index = oculars.selectedCCDIndex
                    var names = oculars.getCCDNames()
                    return (index >= 0 && index < names.length) ? names[index] : qsTr("None")
                }
                onStep: {
                    var count = oculars.getCCDNames().length
                    if (count > 0)
                        oculars.selectedCCDIndex = (oculars.selectedCCDIndex + delta + count) % count
                }
            }

            StelSettingSlider {
                label: qsTr("Rotation (°)")
                from: 0
                to: 360
                stepSize: 1
                decimals: 0
                value: oculars.selectedCCDRotationAngle
                autoUpdateSky: false
                onUserMoved: oculars.selectedCCDRotationAngle = value
            }

            StelSectionHeader {
                title: qsTr("Display")
            }

            StelToggleRow {
                label: qsTr("Automatically zoom to fit the sensor")
                value: oculars.flagScalingFOVForCCD
                enabled: oculars.ready
                onToggled: oculars.flagScalingFOVForCCD = value
            }

            StelToggleRow {
                label: qsTr("Switch to equatorial mount while showing the frame")
                value: oculars.flagAutosetMountForCCD
                enabled: oculars.ready
                onToggled: oculars.flagAutosetMountForCCD = value
            }

            StelToggleRow {
                label: qsTr("Show crop overlay")
                value: oculars.flagShowCcdCropOverlay
                enabled: oculars.ready
                onToggled: oculars.flagShowCcdCropOverlay = value
            }

            Item {
                width: parent.width
                height: rootStyle.margin
            }
        }
    }
}
