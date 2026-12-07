/*
 * Stellarium Mobile
 * "View" settings menu.
 *
 * This program is free software; you can redistribute it and/or
 * modify it under the terms of the GNU General Public License
 * as published by the Free Software Foundation; either version 2
 * of the License, or (at your option) any later version.
 */

import QtQuick 2.2
import Stellarium 1.0

StelDialog {
    id: viewdiag
    title: qsTr("View")
    width: rootStyle.niceMenuWidth

    Column {
        width: parent.width

        StelListItem {
            text: qsTr("View Sky")
            withArrow: true
            onClicked: viewdiag.openPage("ViewSky.qml")
        }

        StelListItem {
            text: qsTr("View DSO")
            withArrow: true
            onClicked: viewdiag.openPage("ViewDSO.qml")
        }
    }
}
