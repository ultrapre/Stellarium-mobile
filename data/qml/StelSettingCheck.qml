/*
 * Stellarium Mobile
 * Check box row bound to a boolean entry in the Stellarium config.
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

CheckBox {
    id: root

    property string label
    property string setting
    property bool autoUpdateSky: true

    // Emitted after the user changed the value (the config has been written).
    signal userToggled(bool checked)

    text: label
    checked: setting ? stellarium.getboolSetting(setting) : false
    padding: Math.max(6 * rootStyle.scale, rootStyle.margin * 0.75)
    spacing: 0
    indicator: null
    implicitHeight: Math.max(46 * rootStyle.scale, contentRow.implicitHeight + padding * 2)

    contentItem: RowLayout {
        id: contentRow
        spacing: rootStyle.margin

        StelCheckBox {
            checked: root.checked
            width: 26 * rootStyle.scale
            height: 26 * rootStyle.scale
            Layout.alignment: Qt.AlignVCenter
        }

        Text {
            Layout.fillWidth: true
            text: root.label
            color: root.enabled ? "white" : "#888888"
            font.pixelSize: rootStyle.fontNormalSize
            wrapMode: Text.WordWrap
            verticalAlignment: Text.AlignVCenter
        }
    }

    onToggled: {
        if (root.setting)
            stellarium.writeSetting(root.setting, root.checked)
        if (root.autoUpdateSky)
            stellarium.updateSkyView()
        root.userToggled(root.checked)
    }
}
