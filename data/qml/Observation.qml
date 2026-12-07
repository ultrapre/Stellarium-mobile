/*
 * Stellarium Mobile
 * Observing-list editor and filter.
 *
 * This program is free software; you can redistribute it and/or
 * modify it under the terms of the GNU General Public License
 * as published by the Free Software Foundation; either version 2
 * of the License, or (at your option) any later version.
 */

import QtQuick 2.6
import QtQuick.Dialogs 1.0
import Stellarium 1.0

StelDialog {
    id: page
    title: qsTr("Observing list")
    width: rootStyle.niceMenuWidth

    property var entries: []
    property string listPath: stellarium.getObservingListPath()
    property bool confirmClear: false

    function refresh() {
        listPath = stellarium.getObservingListPath()
        entries = stellarium.getObservingListEntries()
    }

    Component.onCompleted: refresh()

    Timer {
        id: confirmTimer
        interval: 3500
        onTriggered: page.confirmClear = false
    }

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
                topPadding: rootStyle.margin
                color: "#cfd8e3"
                font.pixelSize: rootStyle.fontSmallSize
                wrapMode: Text.WordWrap
                text: qsTr("Select an object in the sky, then add it to the list. Mark entries as observed, tap an entry to go to it, or apply the list as a sky filter.")
            }

            Text {
                width: parent.width - 2 * rootStyle.margin
                x: rootStyle.margin
                color: "white"
                font.pixelSize: rootStyle.fontSmallSize
                wrapMode: Text.WrapAnywhere
                text: qsTr("File: %1").arg(page.listPath)
                opacity: 0.75
            }

            Text {
                width: parent.width - 2 * rootStyle.margin
                x: rootStyle.margin
                color: "#8fc1ff"
                font.pixelSize: rootStyle.fontNormalSize
                font.bold: true
                text: qsTr("Entries: %1").arg(page.entries.length)
            }

            StelButton {
                text: qsTr("Add selected object")
                onClicked: {
                    if (stellarium.addSelectedObjectToObservingList())
                        page.refresh()
                    else
                        rootMessage.show(qsTr("Select an object that is not already in the list"), 3000)
                }
            }

            Rectangle {
                width: parent.width - 2 * rootStyle.margin
                x: rootStyle.margin
                height: Math.max(1, 1 * rootStyle.scale)
                color: "#334a66"
            }

            Column {
                width: parent.width

                Repeater {
                    model: page.entries

                    Item {
                        width: body.width
                        height: 52 * rootStyle.scale

                        Rectangle {
                            anchors.fill: parent
                            color: index % 2 === 0 ? "#071c2e" : "transparent"
                        }

                        Text {
                            id: entryName
                            anchors {
                                left: parent.left
                                leftMargin: rootStyle.margin
                                right: entryButtons.left
                                rightMargin: rootStyle.margin
                                verticalCenter: parent.verticalCenter
                            }
                            text: (modelData.observed ? "✓  " : "") + modelData.text
                            color: modelData.observed ? "#7fe08f" : "white"
                            font.pixelSize: rootStyle.fontNormalSize
                            elide: Text.ElideRight

                            MouseArea {
                                anchors.fill: parent
                                onClicked: {
                                    stellarium.gotoObject(modelData.text)
                                    page.close()
                                }
                            }
                        }

                        Row {
                            id: entryButtons
                            anchors {
                                right: parent.right
                                rightMargin: rootStyle.margin
                                verticalCenter: parent.verticalCenter
                            }
                            spacing: rootStyle.margin

                            Text {
                                height: 44 * rootStyle.scale
                                verticalAlignment: Text.AlignVCenter
                                text: modelData.observed ? qsTr("Unmark") : qsTr("Observed")
                                color: modelData.observed ? "#ffcf7a" : "#9fd0ff"
                                font.pixelSize: rootStyle.fontSmallSize

                                MouseArea {
                                    anchors.fill: parent
                                    onClicked: {
                                        stellarium.toggleObservingEntryObserved(index)
                                        page.refresh()
                                    }
                                }
                            }

                            Text {
                                height: 44 * rootStyle.scale
                                verticalAlignment: Text.AlignVCenter
                                text: qsTr("Remove")
                                color: "#ff9a8a"
                                font.pixelSize: rootStyle.fontSmallSize

                                MouseArea {
                                    anchors.fill: parent
                                    onClicked: {
                                        stellarium.removeObservingListEntry(index)
                                        page.refresh()
                                    }
                                }
                            }
                        }
                    }
                }
            }

            Text {
                width: parent.width - 2 * rootStyle.margin
                x: rootStyle.margin
                visible: page.entries.length === 0
                text: qsTr("The list is empty.")
                color: "#cfd8e3"
                font.pixelSize: rootStyle.fontSmallSize
            }

            Rectangle {
                width: parent.width - 2 * rootStyle.margin
                x: rootStyle.margin
                height: Math.max(1, 1 * rootStyle.scale)
                color: "#334a66"
            }

            StelButton {
                text: qsTr("Apply as sky filter")
                enabled: page.entries.length > 0
                opacity: enabled ? 1 : 0.5
                onClicked: {
                    if (stellarium.applyObservingList())
                        rootMessage.show(qsTr("Observing filter applied"), 3000)
                }
            }

            StelButton {
                text: qsTr("Select list file")
                onClicked: fileDialog.open()
            }

            StelButton {
                text: page.confirmClear ? qsTr("Tap again to clear the list") : qsTr("Clear list")
                enabled: page.entries.length > 0
                opacity: enabled ? 1 : 0.5
                onClicked: {
                    if (!page.confirmClear) {
                        page.confirmClear = true
                        confirmTimer.restart()
                    } else {
                        page.confirmClear = false
                        stellarium.clearObservingList()
                        page.refresh()
                    }
                }
            }

            Item {
                width: parent.width
                height: rootStyle.margin
            }
        }
    }

    FileDialog {
        id: fileDialog
        title: qsTr("Select an observing list")
        folder: "file:///sdcard"
        selectExisting: true
        selectFolder: false
        selectMultiple: false
        nameFilters: [qsTr("Text files (*.txt)")]

        onAccepted: {
            stellarium.writeStringSetting("astro/observingListFile", fileDialog.fileUrl)
            stellarium.applyObservingList()
            page.refresh()
        }
    }
}
