/*
 * Stellarium Mobile
 * Upcoming satellite passes for one group of the satellite catalog.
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
    title: qsTr("Satellite passes")
    width: rootStyle.niceMenuWidth

    property var groups: []
    property int groupIndex: 0
    property int hourIndex: 1
    property int altitudeIndex: 1
    property int filterIndex: 0
    property var passes: []

    property var hourTable: [6, 12, 24, 48]
    property var altitudeTable: [5, 10, 20, 30]
    property var filterTable: [false, true]

    function refresh() {
        if (groups.length === 0 || groupIndex < 0) {
            passes = []
            return
        }
        var list = stellarium.getSatellitePasses(groups[groupIndex],
                                                 hourTable[hourIndex],
                                                 altitudeTable[altitudeIndex],
                                                 100)
        if (filterTable[filterIndex])
            passes = list.filter(function(entry) { return entry.visible === true })
        else
            passes = list
    }

    function startText(hours) {
        if (hours <= 0.02)
            return qsTr("now")
        if (hours < 1)
            return qsTr("in %1 min").arg(Math.round(hours * 60))
        return qsTr("in %1 h").arg(hours.toFixed(1))
    }

    function visibilityText(entry) {
        if (entry.visibility === 2) {
            if (entry.magnitude !== undefined && entry.magnitude > -90)
                return qsTr("Visible · mag %1").arg(entry.magnitude.toFixed(1))
            return qsTr("Visible")
        }
        if (entry.visibility === 3)
            return qsTr("In Earth's shadow")
        if (entry.visibility === 1)
            return qsTr("Sunlit, but the sky is too bright")
        return qsTr("Below the horizon")
    }

    Component.onCompleted: {
        groups = stellarium.getSatelliteGroups()
        if (groups.length > 0)
            refresh()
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
            spacing: rootStyle.margin

            Item {
                width: parent.width
                height: rootStyle.margin
            }

            StelIndexSelector {
                label: qsTr("Catalog group")
                valueText: page.groups.length > 0 ? page.groups[page.groupIndex] : qsTr("No satellites")
                onStep: {
                    if (page.groups.length === 0)
                        return
                    page.groupIndex = (page.groupIndex + delta + page.groups.length) % page.groups.length
                    page.refresh()
                }
            }

            StelIndexSelector {
                label: qsTr("Sky window")
                valueText: qsTr("Next %1 hours").arg(page.hourTable[page.hourIndex])
                onStep: {
                    page.hourIndex = (page.hourIndex + delta + page.hourTable.length) % page.hourTable.length
                    page.refresh()
                }
            }

            StelIndexSelector {
                label: qsTr("Minimum altitude")
                valueText: qsTr("%1° above the horizon").arg(page.altitudeTable[page.altitudeIndex])
                onStep: {
                    page.altitudeIndex = (page.altitudeIndex + delta + page.altitudeTable.length) % page.altitudeTable.length
                    page.refresh()
                }
            }

            StelIndexSelector {
                label: qsTr("Visibility")
                valueText: page.filterTable[page.filterIndex] ? qsTr("Visible only") : qsTr("All passes")
                onStep: {
                    page.filterIndex = (page.filterIndex + delta + page.filterTable.length) % page.filterTable.length
                    page.refresh()
                }
            }

            StelSectionHeader {
                title: qsTr("Upcoming passes")
            }

            Text {
                x: rootStyle.margin + rootStyle.safeLeftMargin
                width: parent.width - 2 * rootStyle.margin - rootStyle.safeLeftMargin
                visible: page.passes.length === 0
                text: page.filterTable[page.filterIndex]
                      ? qsTr("No visible passes in this window. Choose \"All passes\" to include eclipsed or daylight passes.")
                      : qsTr("No passes found. Try a wider time window or a lower minimum altitude.")
                color: "#cfd8e3"
                font.pixelSize: rootStyle.fontSmallSize
                wrapMode: Text.WordWrap
            }

            Repeater {
                model: page.passes

                Item {
                    width: flick.width
                    height: passColumn.height + 2 * rootStyle.margin

                    Rectangle {
                        anchors.fill: parent
                        color: "#0b2c44"
                        opacity: passMouse.pressed ? 0.9 : 0.0
                    }

                    Column {
                        id: passColumn
                        x: rootStyle.margin + rootStyle.safeLeftMargin
                        y: rootStyle.margin
                        width: parent.width - 2 * rootStyle.margin - rootStyle.safeLeftMargin
                        spacing: rootStyle.margin * 0.25

                        Text {
                            width: parent.width
                            text: modelData.name
                            color: "#ffffff"
                            font.pixelSize: rootStyle.fontNormalSize
                            font.bold: true
                            elide: Text.ElideRight
                        }

                        Text {
                            width: parent.width
                            text: qsTr("Rise %1 · max %2° at %3 · set %4")
                                  .arg(modelData.riseTime)
                                  .arg(modelData.maxAlt.toFixed(0))
                                  .arg(modelData.maxTime)
                                  .arg(modelData.setTime)
                            color: "#d7e6f5"
                            font.pixelSize: rootStyle.fontSmallSize
                            elide: Text.ElideRight
                        }

                        Text {
                            width: parent.width
                            text: qsTr("%1 · %2 min above %3°")
                                  .arg(page.startText(modelData.startInHours))
                                  .arg(modelData.durationMin.toFixed(0))
                                  .arg(page.altitudeTable[page.altitudeIndex])
                            color: "#8fc1ff"
                            font.pixelSize: rootStyle.fontSmallSize
                            elide: Text.ElideRight
                        }

                        Text {
                            width: parent.width
                            text: page.visibilityText(modelData)
                            color: modelData.visible ? "#7fe08a" : "#c9a06a"
                            font.pixelSize: rootStyle.fontSmallSize
                            elide: Text.ElideRight
                        }
                    }

                    Rectangle {
                        anchors.bottom: parent.bottom
                        width: parent.width
                        height: Math.max(1, 1 * rootStyle.scale)
                        color: "#1d4b6e"
                    }

                    MouseArea {
                        id: passMouse
                        anchors.fill: parent
                        onClicked: {
                            var target = modelData.name
                            page.close()
                            stellarium.gotoObject(target)
                        }
                    }
                }
            }

            Text {
                width: parent.width - 2 * rootStyle.margin - rootStyle.safeLeftMargin
                x: rootStyle.margin + rootStyle.safeLeftMargin
                text: qsTr("Passes above the horizon. Earth's shadow and the observer's daylight are taken into account; magnitudes are approximate.")
                color: "#7f93a8"
                font.pixelSize: rootStyle.fontSmallSize
                wrapMode: Text.WordWrap
            }

            Item {
                width: parent.width
                height: rootStyle.margin
            }
        }
    }
}
