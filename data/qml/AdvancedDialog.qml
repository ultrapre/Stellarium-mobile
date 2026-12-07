/*
 * Stellarium
 * Copyright (C) 2014 Guillaume Chereau
 *
 * This program is free software; you can redistribute it and/or
 * modify it under the terms of the GNU General Public License
 * as published by the Free Software Foundation; either version 2
 * of the License, or (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program; if not, write to the Free Software
 * Foundation, Inc., 51 Franklin Street, Suite 500, Boston, MA  02110-1335, USA.
 */

import QtQuick 2.2
import Stellarium 1.0

StelDialog {
    id: advanceddiag
    title: qsTr("Advanced")
    width: rootStyle.niceMenuWidth

    Column {
        width: parent.width
        Repeater {
            model: advancedModel
            StelListItem {
                text: qsTr(title)
                withArrow: true
                onClicked: advanceddiag.openPage(page)
            }
        }
    }

    ListModel {
        id: advancedModel
        ListElement {
            title: qsTr("Eyepieces")
            page: "OcularsSettings.qml"
        }
        ListElement {
            title: qsTr("Telrad sight")
            page: "TelradSettings.qml"
        }
        ListElement {
            title: qsTr("Camera / CCD")
            page: "CCDSettings.qml"
        }
        ListElement {
            title: qsTr("Observing list")
            page: "Observation.qml"
        }
        ListElement {
            title: qsTr("AstroCalc")
            page: "AstroCalc.qml"
        }
        ListElement {
            title: qsTr("Almanac")
            page: "Almanac.qml"
        }
        ListElement {
            title: qsTr("Meteor showers")
            page: "MeteorShowers.qml"
        }
        ListElement {
            title: qsTr("Satellite passes")
            page: "SatellitePasses.qml"
        }
        ListElement {
            title: qsTr("Altitude vs time")
            page: "AltVsTime.qml"
        }
        ListElement {
            title: qsTr("Angle measure")
            page: "AngleMeasureSettings.qml"
        }
        ListElement {
            title: qsTr("Comets")
            page: "Comets.qml"
        }
        ListElement {
            title: qsTr("Advanced Setting")
            page: "AdvancedSetting.qml"
        }
    }

}

