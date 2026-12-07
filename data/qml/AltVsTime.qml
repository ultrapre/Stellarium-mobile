/*
 * Stellarium Mobile
 * Altitude versus time chart for the selected object, drawn with a QML Canvas.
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
    title: qsTr("Altitude vs time")
    width: rootStyle.niceMenuWidth

    property var curve: []
    property string objectName: ""
    property int chartHeight: 230

    function refresh() {
        objectName = stellarium.selectedObjectName
        if (!objectName) {
            curve = []
        } else {
            curve = stellarium.getAltitudeCurve(24, 96)
        }
        chart.requestPaint()
    }

    function maximumAltitude() {
        var best = -90
        for (var i = 0; i < curve.length; ++i) {
            if (curve[i].altitude > best)
                best = curve[i].altitude
        }
        return best
    }

    Component.onCompleted: refresh()

    Connections {
        target: stellarium
        onSelectedObjectChanged: page.refresh()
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

            Text {
                x: rootStyle.margin + rootStyle.safeLeftMargin
                width: parent.width - 2 * rootStyle.margin - rootStyle.safeLeftMargin
                visible: page.curve.length === 0
                text: qsTr("Select an object in the sky to plot its altitude for the next 24 hours.")
                color: "#cfd8e3"
                font.pixelSize: rootStyle.fontNormalSize
                wrapMode: Text.WordWrap
            }

            Canvas {
                id: chart
                x: rootStyle.margin + rootStyle.safeLeftMargin
                width: parent.width - 2 * rootStyle.margin - rootStyle.safeLeftMargin
                height: page.chartHeight * rootStyle.scale
                visible: page.curve.length > 0
                onWidthChanged: requestPaint()
                onHeightChanged: requestPaint()

                MouseArea {
                    anchors.fill: parent
                    onClicked: page.refresh()
                }

                onPaint: {
                    var ctx = getContext("2d")
                    ctx.clearRect(0, 0, width, height)
                    if (page.curve.length < 2)
                        return

                    var scale = rootStyle.scale
                    var padLeft = 38 * scale
                    var padRight = 8 * scale
                    var padTop = 10 * scale
                    var padBottom = 22 * scale
                    var w = width - padLeft - padRight
                    var h = height - padTop - padBottom
                    var minAlt = -30
                    var maxAlt = 90

                    function xFor(t) { return padLeft + w * (t / 24.0) }
                    function yFor(a) { return padTop + h * (maxAlt - a) / (maxAlt - minAlt) }

                    ctx.fillStyle = "#061a2b"
                    ctx.fillRect(padLeft, padTop, w, h)

                    // Shade the part of the curve that happens during the night.
                    ctx.fillStyle = "rgba(0, 0, 0, 0.30)"
                    for (var n = 0; n < page.curve.length - 1; ++n) {
                        if (page.curve[n].sunAltitude < -6) {
                            var left = xFor(page.curve[n].hours)
                            var right = xFor(page.curve[n + 1].hours)
                            ctx.fillRect(left, padTop, right - left + 0.6, h)
                        }
                    }

                    // Horizontal altitude grid.
                    ctx.strokeStyle = "#173a56"
                    ctx.lineWidth = 1
                    var altitudes = [0, 30, 60, 90]
                    for (var a = 0; a < altitudes.length; ++a) {
                        var y = yFor(altitudes[a])
                        ctx.beginPath()
                        ctx.moveTo(padLeft, y)
                        ctx.lineTo(padLeft + w, y)
                        ctx.stroke()
                    }

                    // Vertical time grid.
                    var times = [0, 6, 12, 18, 24]
                    for (var t = 0; t < times.length; ++t) {
                        var x = xFor(times[t])
                        ctx.beginPath()
                        ctx.moveTo(x, padTop)
                        ctx.lineTo(x, padTop + h)
                        ctx.stroke()
                    }

                    // Horizon.
                    ctx.strokeStyle = "#4a6f8f"
                    ctx.lineWidth = 1.5 * scale
                    ctx.beginPath()
                    ctx.moveTo(padLeft, yFor(0))
                    ctx.lineTo(padLeft + w, yFor(0))
                    ctx.stroke()

                    // Altitude curve.
                    ctx.strokeStyle = "#8fc1ff"
                    ctx.lineWidth = 2 * scale
                    ctx.beginPath()
                    for (var i = 0; i < page.curve.length; ++i) {
                        var px = xFor(page.curve[i].hours)
                        var py = yFor(page.curve[i].altitude)
                        if (i === 0)
                            ctx.moveTo(px, py)
                        else
                            ctx.lineTo(px, py)
                    }
                    ctx.stroke()

                    // Labels.
                    ctx.fillStyle = "#9fb6cc"
                    ctx.font = Math.round(11 * scale) + "px sans-serif"
                    ctx.textAlign = "right"
                    ctx.fillText("0°", padLeft - 4 * scale, yFor(0) + 4 * scale)
                    ctx.fillText("30°", padLeft - 4 * scale, yFor(30) + 4 * scale)
                    ctx.fillText("60°", padLeft - 4 * scale, yFor(60) + 4 * scale)
                    ctx.fillText("90°", padLeft - 4 * scale, yFor(90) + 4 * scale)

                    ctx.textAlign = "center"
                    for (var l = 0; l < times.length; ++l)
                        ctx.fillText(times[l] + "h", xFor(times[l]), height - 6 * scale)
                }
            }

            Text {
                x: rootStyle.margin + rootStyle.safeLeftMargin
                width: parent.width - 2 * rootStyle.margin - rootStyle.safeLeftMargin
                visible: page.curve.length > 0
                text: qsTr("%1 · now %2° · maximum %3° in the next 24 hours")
                      .arg(page.objectName)
                      .arg(page.curve.length > 0 ? page.curve[0].altitude.toFixed(1) : "—")
                      .arg(page.maximumAltitude().toFixed(1))
                color: "#d7e6f5"
                font.pixelSize: rootStyle.fontSmallSize
                wrapMode: Text.WordWrap
            }

            Text {
                x: rootStyle.margin + rootStyle.safeLeftMargin
                width: parent.width - 2 * rootStyle.margin - rootStyle.safeLeftMargin
                visible: page.curve.length > 0
                text: qsTr("Shaded areas are astronomical night (Sun below -6°). Tap the chart to refresh.")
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
