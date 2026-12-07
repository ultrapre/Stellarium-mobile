/*
 * Stellarium Mobile
 * Advanced settings.
 *
 * This program is free software; you can redistribute it and/or
 * modify it under the terms of the GNU General Public License
 * as published by the Free Software Foundation; either version 2
 * of the License, or (at your option) any later version.
 */

import QtQuick 2.2
import Stellarium 1.0

StelDialog {
    id: advancedSettingDiag
    title: qsTr("Advanced settings")
    width: rootStyle.niceMenuWidth

    Flickable {
        id: flick
        width: parent.width
        height: Math.min(columnAdvancedSetting.height, rootStyle.maxMenuHeight)
        clip: true
        contentWidth: width
        contentHeight: columnAdvancedSetting.height
        flickableDirection: Flickable.VerticalFlick

        Column {
            id: columnAdvancedSetting
            width: flick.width
            spacing: rootStyle.margin

            StelSectionHeader {
                title: qsTr("Reset settings")
            }

            Text {
                width: parent.width - 2 * rootStyle.margin
                x: rootStyle.margin
                color: "#cfd8e3"
                font.pixelSize: rootStyle.fontNormalSize
                wrapMode: Text.WordWrap
                text: qsTr("Restore the display, location and sky-culture settings to their default values. This does not delete downloaded data.")
            }

            StelButton {
                text: qsTr("Restore default settings")
                onClicked: stellarium.resetSettings()
            }

            Item {
                width: parent.width
                height: rootStyle.margin
            }
        }
    }
}
