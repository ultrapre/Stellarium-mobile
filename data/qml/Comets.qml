/*
 * Stellarium Mobile
 * Online comet element update.
 *
 * This program is free software; you can redistribute it and/or
 * modify it under the terms of the GNU General Public License
 * as published by the Free Software Foundation; either version 2
 * of the License, or (at your option) any later version.
 */

import QtQuick 2.6
import Stellarium 1.0

StelDialog {
    id: cometsplugin
    title: qsTr("Comet data")
    width: rootStyle.niceMenuWidth

    Flickable {
        id: flick
        width: parent.width
        height: Math.min(columnComets.height, rootStyle.maxMenuHeight)
        clip: true
        contentWidth: width
        contentHeight: columnComets.height
        flickableDirection: Flickable.VerticalFlick

        Column {
            id: columnComets
            width: flick.width
            spacing: rootStyle.margin

            Text {
                width: parent.width - 2 * rootStyle.margin
                x: rootStyle.margin
                topPadding: rootStyle.margin
                color: "#cfd8e3"
                font.pixelSize: rootStyle.fontNormalSize
                wrapMode: Text.WordWrap
                text: qsTr("Download the latest comet orbital elements. An internet connection is required. Your other custom solar-system objects are kept.")
            }

            StelButton {
                text: qsTr("Automatic update")
                action: "action_updatecomets1"
                onTriggered: cometMessage.show(qsTr("Updating comets, please wait..."))
            }

            StelButton {
                text: qsTr("Minor Planet Center only")
                action: "action_updatecomets2"
                onTriggered: cometMessage.show(qsTr("Updating comets, please wait..."))
            }

            Text {
                width: parent.width - 2 * rootStyle.margin - rootStyle.safeLeftMargin
                x: rootStyle.margin + rootStyle.safeLeftMargin
                color: "#7f93a8"
                font.pixelSize: rootStyle.fontSmallSize
                wrapMode: Text.WordWrap
                text: qsTr("Automatic update starts with a bundled MPC snapshot, then falls back to the Minor Planet Center, COBS and vanBuitenen.")
            }

            Item {
                width: parent.width
                height: rootStyle.margin
            }
        }
    }

    StelMessage {
        id: cometMessage
        duration: 3000
    }
}
