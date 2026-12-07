/*
 * Stellarium
 * Copyright (C) 2013 Fabien Chereau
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

StelDialog {
    id: storeDialog
    title: qsTr("商店")
    width: rootStyle.niceMenuWidth
    withMargins: true

    Flickable {
        id: flick
        width: parent.width
        height: Math.min(column.height, rootStyle.maxMenuHeight)
        clip: true
        contentWidth: width
        contentHeight: column.height
        flickableDirection: Flickable.VerticalFlick

        Column {
            id: column
            width: flick.width
            spacing: rootStyle.margin

            Rectangle {
                id: card
                width: parent.width
                height: cardColumn.height + 2 * rootStyle.margin
                radius: 8 * rootStyle.scale
                color: "#1b2635"
                border.color: "#334a66"
                border.width: Math.max(1, 1 * rootStyle.scale)

                Column {
                    id: cardColumn
                    width: card.width - 2 * rootStyle.margin
                    x: rootStyle.margin
                    y: rootStyle.margin
                    spacing: rootStyle.margin

                    Image {
                        source: "images/stores.png"
                        width: parent.width
                        fillMode: Image.PreserveAspectFit
                        smooth: true
                        asynchronous: true
                    }

                    Text {
                        width: parent.width
                        horizontalAlignment: Text.AlignHCenter
                        color: "white"
                        font.pixelSize: rootStyle.fontNormalSize
                        wrapMode: Text.Wrap
                        text: qsTr("天文器材与观测指导")
                    }

                    Rectangle {
                        width: parent.width
                        height: 46 * rootStyle.scale
                        radius: 6 * rootStyle.scale
                        color: storeMouse.pressed ? "#2c4a70" : "#24405f"
                        border.color: "#3f6fa3"

                        Text {
                            anchors.centerIn: parent
                            width: parent.width - 2 * rootStyle.margin
                            horizontalAlignment: Text.AlignHCenter
                            elide: Text.ElideRight
                            color: "white"
                            font.pixelSize: rootStyle.fontNormalSize
                            text: "★ 从厂家代理购买天文器材 ★"
                        }

                        MouseArea {
                            id: storeMouse
                            anchors.fill: parent
                            onClicked: Qt.openUrlExternally("https://shop.m.taobao.com/shop/shop_index.htm?shop_id=342660783")
                        }
                    }

                    Rectangle {
                        width: parent.width
                        height: 46 * rootStyle.scale
                        radius: 6 * rootStyle.scale
                        color: guideMouse.pressed ? "#2c4a70" : "#24405f"
                        border.color: "#3f6fa3"

                        Text {
                            anchors.centerIn: parent
                            width: parent.width - 2 * rootStyle.margin
                            horizontalAlignment: Text.AlignHCenter
                            elide: Text.ElideRight
                            color: "white"
                            font.pixelSize: rootStyle.fontNormalSize
                            text: qsTr("获取天文观测指导")
                        }

                        MouseArea {
                            id: guideMouse
                            anchors.fill: parent
                            onClicked: Qt.openUrlExternally("https://www.zhihu.com/people/yu-yuan-87-3")
                        }
                    }
                }
            }

            Text {
                width: parent.width
                horizontalAlignment: Text.AlignHCenter
                color: "#cfd8e3"
                font.pixelSize: rootStyle.fontSmallSize
                wrapMode: Text.Wrap
                text: qsTr("点击按钮将在浏览器中打开链接")
                opacity: 0.7
            }

            Item {
                width: parent.width
                height: rootStyle.margin
            }
        }
    }
}
