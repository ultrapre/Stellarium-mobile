/*
 * Stellarium Mobile
 * Sky-view related options.
 *
 * This program is free software; you can redistribute it and/or
 * modify it under the terms of the GNU General Public License
 * as published by the Free Software Foundation; either version 2
 * of the License, or (at your option) any later version.
 */

import QtQuick 2.2
import Stellarium 1.0

StelDialog {
    id: viewsky
    title: qsTr("Sky view")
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

            StelSectionHeader {
                title: qsTr("Sky display")
            }

            StelListItem {
                checkbox: true
                action: "actionShow_Planets_Hints"
                setting: "astro/flag_planets_hints"
                text: qsTr("Planet markers")
            }

            StelListItem {
                checkbox: true
                action: "actionShow_Ecliptic_Line"
                setting: "viewing/flag_ecliptic_line"
                text: qsTr("Ecliptic line")
            }

            StelListItem {
                checkbox: true
                action: "actionShow_Meridian_Line"
                setting: "viewing/flag_meridian_line"
                text: qsTr("Meridian line")
            }

            StelListItem {
                checkbox: true
                action: "actionShow_Equator_Line"
                setting: "viewing/flag_equator_line"
                text: qsTr("Equator line")
            }

            StelListItem {
                checkbox: true
                action: "actionShow_Horizon_Line"
                setting: "viewing/flag_horizon_line"
                text: qsTr("Horizon line")
            }

            StelListItem {
                checkbox: true
                action: "actionShow_Equatorial_J2000_Grid"
                setting: "viewing/flag_equatorial_J2000_grid"
                text: qsTr("Equatorial J2000 grid")
            }

            StelListItem {
                checkbox: true
                action: "actionShow_Ecliptic_J2000_Grid"
                setting: "viewing/flag_ecliptic_J2000_grid"
                text: qsTr("Ecliptic J2000 grid")
            }

            StelListItem {
                checkbox: true
                action: "actionShow_Galactic_Grid"
                setting: "viewing/flag_galactic_grid"
                text: qsTr("Galactic grid")
            }

            StelListItem {
                checkbox: true
                action: "actionShow_Galactic_Plane_Line"
                setting: "viewing/flag_galactic_plane_line"
                text: qsTr("Galactic plane")
            }

            StelListItem {
                checkbox: true
                action: "actionShow_Constellation_Boundaries"
                setting: "viewing/flag_constellation_boundaries"
                text: qsTr("Constellation boundaries")
            }

            StelListItem {
                checkbox: true
                action: "actionShow_Telrads"
                setting: "astro/flag_telrads"
                text: qsTr("Telrad circles")
            }

            StelSectionHeader {
                title: qsTr("Background survey")
            }

            StelListItem {
                checkbox: true
                action: "actionShow_Toast_Survey"
                setting: "astro/flag_toast_survey"
                text: qsTr("Digitized Sky Survey")
            }

            StelSectionHeader {
                title: qsTr("Projection")
            }

            // Projection selector (CORE-015): tap to cycle through the
            // projections compiled into the 0.13 projector hierarchy.
            Item {
                width: parent.width
                height: 45*rootStyle.scale

                Text {
                    anchors {
                        left: parent.left
                        leftMargin: rootStyle.margin + rootStyle.safeLeftMargin
                        verticalCenter: parent.verticalCenter
                    }
                    text: qsTr("Projection")
                    color: "white"
                    font.pixelSize: rootStyle.fontNormalSize
                }
                Text {
                    anchors {
                        right: parent.right
                        rightMargin: rootStyle.margin
                        verticalCenter: parent.verticalCenter
                    }
                    text: stellarium.projectionName
                    color: "white"
                    font.pixelSize: rootStyle.fontNormalSize
                }
                MouseArea {
                    anchors.fill: parent
                    onClicked: stellarium.cycleProjection(1)
                }
            }

            // Equation of time readout (CORE-043).
            Item {
                width: parent.width
                height: 45*rootStyle.scale

                Text {
                    anchors {
                        left: parent.left
                        leftMargin: rootStyle.margin + rootStyle.safeLeftMargin
                        verticalCenter: parent.verticalCenter
                    }
                    text: qsTr("Equation of time")
                    color: "white"
                    font.pixelSize: rootStyle.fontNormalSize
                }
                StelCheckBox {
                    anchors {
                        right: parent.right
                        rightMargin: rootStyle.margin
                        verticalCenter: parent.verticalCenter
                    }
                    checked: stellarium.equationOfTimeEnabled
                }
                MouseArea {
                    anchors.fill: parent
                    onClicked: stellarium.equationOfTimeEnabled = !stellarium.equationOfTimeEnabled
                }
            }

            // Pointer coordinate readout (CORE-044).
            Item {
                width: parent.width
                height: 45*rootStyle.scale

                Text {
                    anchors {
                        left: parent.left
                        leftMargin: rootStyle.margin + rootStyle.safeLeftMargin
                        verticalCenter: parent.verticalCenter
                    }
                    text: qsTr("Pointer coordinates")
                    color: "white"
                    font.pixelSize: rootStyle.fontNormalSize
                }
                StelCheckBox {
                    anchors {
                        right: parent.right
                        rightMargin: rootStyle.margin
                        verticalCenter: parent.verticalCenter
                    }
                    checked: stellarium.pointerCoordinatesEnabled
                }
                MouseArea {
                    anchors.fill: parent
                    onClicked: stellarium.pointerCoordinatesEnabled = !stellarium.pointerCoordinatesEnabled
                }
            }

            StelListItem {
                checkbox: true
                action: "actionHorizontal_Flip"
                setting: "projection/flip_horz"
                text: qsTr("Flip horizontally")
            }

            StelListItem {
                checkbox: true
                action: "actionVertical_Flip"
                setting: "projection/flip_vert"
                text: qsTr("Flip vertically")
            }

            StelListItem {
                checkbox: true
                action: "actionSwitch_Equatorial_Mount"
                text: qsTr("Equatorial mount")
            }

            StelSectionHeader {
                title: qsTr("Rendering")
            }

            StelSettingSlider {
                label: qsTr("Light pollution")
                value: stellarium.lightPollution
                from: 1
                to: 9
                stepSize: 1
                decimals: 0
                autoUpdateSky: false
                onUserMoved: stellarium.lightPollution = value
            }

            StelSettingSlider {
                label: qsTr("Milky Way brightness")
                value: stellarium.milkyWayBrightness
                from: 0
                to: 10
                stepSize: 1
                decimals: 0
                autoUpdateSky: false
                onUserMoved: stellarium.milkyWayBrightness = value
            }

            StelSettingSlider {
                label: qsTr("Line thickness")
                value: stellarium.linesThickness
                from: 0
                to: 8
                stepSize: 1
                decimals: 0
                autoUpdateSky: false
                onUserMoved: stellarium.linesThickness = value
            }

            Item {
                width: parent.width
                height: rootStyle.margin
            }
        }
    }
}
