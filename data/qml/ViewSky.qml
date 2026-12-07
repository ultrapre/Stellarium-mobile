import QtQuick 2.0

import QtQuick 2.2
import QtQuick.Controls 2.5
import QtQuick.Layouts 1.12
import QtQuick.Controls.Styles 1.4
import Stellarium 1.0
import QtQuick.Dialogs 1.0


StelDialog {
    id: viewsky
    title: qsTr("Sky View")
    width: rootStyle.niceMenuWidth

    // XXX: I guess we could move the flickable + column into a custom item.
    Flickable {
        width: parent.width
        height: Math.min(columnSky.height, rootStyle.maxMenuHeight)
        clip: true
        contentWidth: parent.width
        contentHeight: columnSky.height
        flickableDirection: Flickable.VerticalFlick


        Column {
            id: columnSky
            width: parent.width
            height: childrenRect.height

        StelListItem {
            checkbox: true
            action: "actionShow_Planets_Hints"
            setting: "astro/flag_planets_hints"
            text: qsTr("Show planet markers")
        }

        StelListItem {
            checkbox: true
            action: "actionShow_Ecliptic_Line"
            setting: "viewing/flag_ecliptic_line"
            text: qsTr("Show ecliptic line")
        }

        StelListItem {
            checkbox: true
            action: "actionShow_Meridian_Line"
            setting: "viewing/flag_meridian_line"
            text: qsTr("Show meridian line")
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
            text: qsTr("Light pollution")
            rightText: stellarium.lightPollution
            withArrow: true
            onClicked: {
                var picker = viewsky.openPage("ValuePicker.qml")
                picker.title = qsTr("Light pollution")
                picker.min = 1
                picker.max = 9
                picker.value = stellarium.lightPollution
                function onValueChanged() {
                    stellarium.lightPollution = picker.value
                }
                picker.valueChanged.connect(onValueChanged)
            }
        }

        StelListItem {
            text: qsTr("Milky Way brightness")
            rightText: stellarium.milkyWayBrightness
            withArrow: true
            onClicked: {
                var picker = viewsky.openPage("ValuePicker.qml")
                picker.title = qsTr("Milky Way brightness")
                picker.min = 0
                picker.max = 10
                picker.value = stellarium.milkyWayBrightness
                function onValueChanged() {
                    stellarium.milkyWayBrightness = picker.value
                }
                picker.valueChanged.connect(onValueChanged)
            }
        }

        StelListItem {
            text: qsTr("Thickness of lines")
            rightText: stellarium.linesThickness
            withArrow: true
            onClicked: {
                var picker = viewsky.openPage("ValuePicker.qml")
                picker.title = qsTr("Thickness of lines")
                picker.min = 0
                picker.max = 8
                picker.value = stellarium.linesThickness
                function onValueChanged() {
                    stellarium.linesThickness = picker.value
                }
                picker.valueChanged.connect(onValueChanged)
            }
        }

        StelListItem {
            checkbox: true
            action: "actionShow_Telrads"
            setting: "astro/flag_telrads"
            text: qsTr("Show telrads")
        }

        StelListItem {
            checkbox: true
            action: "actionShow_Toast_Survey"
            setting: "astro/flag_toast_survey"
            text: qsTr("Show toast survey")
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
        }        StelListItem {
            checkbox: true
            action: "actionHorizontal_Flip"
            setting: "projection/flip_horz"
            text: qsTr("Horizontal Flip")
        }

        StelListItem {
            checkbox: true
            action: "actionVertical_Flip"
            setting: "projection/flip_vert"
            text: qsTr("Vertical Flip")
        }

        StelListItem {
            checkbox: true
            action: "actionSwitch_Equatorial_Mount"
            //setting: "projection/flip_vert"
            text: qsTr("Equatorial Mount")
        }


        }
    }
}
