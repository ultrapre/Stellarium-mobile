/*
 * Stellarium Mobile
 * Eyepiece / ocular configuration page.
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
    title: qsTr("Eyepieces")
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
                text: qsTr("The eyepiece configuration could not be loaded. Open the advanced settings page to check that data/default_ocular.ini is deployed.")
                color: "#ffb37a"
                font.pixelSize: rootStyle.fontSmallSize
                wrapMode: Text.WordWrap
            }

            StelSectionHeader {
                title: qsTr("Eyepiece view")
            }

            StelToggleRow {
                label: qsTr("Show eyepiece view")
                value: oculars.enableOcular
                enabled: oculars.ready
                onToggled: oculars.enableOcular = value
            }

            StelToggleRow {
                label: qsTr("Show crosshairs")
                value: oculars.enableCrosshairs
                enabled: oculars.ready
                onToggled: oculars.enableCrosshairs = value
            }

            StelSectionHeader {
                title: qsTr("Equipment")
            }

            StelIndexSelector {
                label: qsTr("Telescope")
                enabled: oculars.ready
                valueText: {
                    var index = oculars.selectedTelescopeIndex
                    var names = oculars.getTelescopeNames()
                    return (index >= 0 && index < names.length) ? names[index] : qsTr("None")
                }
                onStep: {
                    var count = oculars.getTelescopeNames().length
                    if (count > 0)
                        oculars.selectedTelescopeIndex = (oculars.selectedTelescopeIndex + delta + count) % count
                }
            }

            StelIndexSelector {
                label: qsTr("Eyepiece")
                enabled: oculars.ready
                valueText: {
                    var index = oculars.selectedOcularIndex
                    var names = oculars.getOcularNames()
                    return (index >= 0 && index < names.length) ? names[index] : qsTr("None")
                }
                onStep: {
                    var count = oculars.getOcularNames().length
                    if (count > 0)
                        oculars.selectedOcularIndex = (oculars.selectedOcularIndex + delta + count) % count
                }
            }

            StelIndexSelector {
                label: qsTr("Barlow / corrector")
                enabled: oculars.ready
                valueText: {
                    var index = oculars.selectedLensIndex
                    var names = oculars.getLensNames()
                    return (index >= 0 && index < names.length) ? names[index] : qsTr("None")
                }
                onStep: {
                    var count = oculars.getLensNames().length
                    if (count > 0)
                        oculars.selectedLensIndex = (oculars.selectedLensIndex + delta + count + 1) % (count + 1) - 1
                }
            }

            StelSectionHeader {
                title: qsTr("Display")
            }

            StelToggleRow {
                label: qsTr("Only zoom when an object is selected")
                value: oculars.flagRequireSelection
                enabled: oculars.ready
                onToggled: oculars.flagRequireSelection = value
            }

            StelToggleRow {
                label: qsTr("Limit stellar magnitude")
                value: oculars.flagLimitMagnitude
                enabled: oculars.ready
                onToggled: oculars.flagLimitMagnitude = value
            }

            StelToggleRow {
                label: qsTr("Hide grids and lines")
                value: oculars.flagHideGridsLines
                enabled: oculars.ready
                onToggled: oculars.flagHideGridsLines = value
            }

            StelToggleRow {
                label: qsTr("Scale image circle to eyepiece field")
                value: oculars.flagScaleImageCircle
                enabled: oculars.ready
                onToggled: oculars.flagScaleImageCircle = value
            }

            StelToggleRow {
                label: qsTr("Semi-transparent mask")
                value: oculars.flagSemiTransparency
                enabled: oculars.ready
                onToggled: oculars.flagSemiTransparency = value
            }

            StelToggleRow {
                label: qsTr("Show angles in degrees, minutes, seconds")
                value: oculars.flagDMSDegrees
                enabled: oculars.ready
                onToggled: oculars.flagDMSDegrees = value
            }

            Item {
                width: parent.width
                height: rootStyle.margin
            }
        }
    }
}
