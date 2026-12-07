/*
 * Stellarium Mobile
 * Deep-sky object display options.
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

StelDialog {
    id: viewdso
    title: qsTr("Deep-sky objects")
    width: rootStyle.niceMenuWidth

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

            StelSectionHeader {
                title: qsTr("Displayed amount")
            }

            StelSettingSlider {
                label: qsTr("Hints amount")
                setting: "astro/nebula_hints_amount"
                from: 0
                to: 10
                stepSize: 0.1
            }

            StelSettingSlider {
                label: qsTr("Labels amount")
                setting: "astro/nebula_labels_amount"
                from: 0
                to: 10
                stepSize: 0.1
            }

            StelSectionHeader {
                title: qsTr("Visibility limits")
            }

            StelSettingCheck {
                id: magLimitCheck
                width: parent.width
                label: qsTr("Magnitude limit")
                setting: "astro/flag_nebula_magnitude_limit"
                autoUpdateSky: false
                onUserToggled: stellarium.setNebulaMagnitudeLimit(checked, magSlider.value)
            }

            StelSettingSlider {
                id: magSlider
                label: qsTr("Faintest magnitude")
                setting: "astro/nebula_magnitude_limit"
                from: 3
                to: 21
                stepSize: 0.1
                autoUpdateSky: false
                enabled: magLimitCheck.checked
                opacity: enabled ? 1 : 0.5
                onUserMoved: stellarium.setNebulaMagnitudeLimit(magLimitCheck.checked, value)
            }

            StelSettingCheck {
                id: sizeLimitCheck
                width: parent.width
                label: qsTr("Angular size limit")
                setting: "astro/flag_size_limits_usage"
            }

            Item {
                id: sizeLimitRow
                width: parent.width
                height: sizeColumn.height
                enabled: sizeLimitCheck.checked
                opacity: enabled ? 1 : 0.5

                // The settings store arc-minutes, the slider uses a log scale
                // so that small objects are still adjustable.
                property bool ready: false
                property real minSize: Math.exp(0.7 * sizeRange.first.value)
                property real maxSize: Math.exp(0.7 * sizeRange.second.value)

                Component.onCompleted: ready = true

                Column {
                    id: sizeColumn
                    width: parent.width
                    spacing: 2 * rootStyle.scale

                    Text {
                        width: parent.width - 2 * rootStyle.margin
                        x: rootStyle.margin
                        color: "#cfd8e3"
                        font.pixelSize: rootStyle.fontNormalSize
                        text: qsTr("Between %1' and %2'").arg(
                                  Math.round(sizeLimitRow.minSize)).arg(
                                  Math.round(sizeLimitRow.maxSize))
                    }

                    RangeSlider {
                        id: sizeRange
                        width: parent.width - 2 * rootStyle.margin
                        x: rootStyle.margin
                        from: 0
                        to: 10
                        live: false
                        first.value: Math.log(stellarium.getDoubleSetting("astro/size_limit_min")) / 0.7
                        second.value: Math.log(stellarium.getDoubleSetting("astro/size_limit_max")) / 0.7

                        first.onValueChanged: {
                            if (!sizeLimitRow.ready || first.value >= second.value)
                                return
                            stellarium.writeDoubleSetting("astro/size_limit_min", Math.exp(0.7 * first.value))
                            stellarium.updateSkyView()
                        }
                        second.onValueChanged: {
                            if (!sizeLimitRow.ready || second.value <= first.value)
                                return
                            stellarium.writeDoubleSetting("astro/size_limit_max", Math.exp(0.7 * second.value))
                            stellarium.updateSkyView()
                        }
                    }
                }
            }

            StelSectionHeader {
                title: qsTr("Catalogs")
            }

            GridLayout {
                width: parent.width
                columns: viewdso.width >= 360 * rootStyle.scale ? 3 : 2
                columnSpacing: 0
                rowSpacing: 0

                Repeater {
                    model: ListModel {
                        ListElement { label: "M"; setting: "dso_catalog_filters/flag_show_m" }
                        ListElement { label: "C"; setting: "dso_catalog_filters/flag_show_c" }
                        ListElement { label: "NGC"; setting: "dso_catalog_filters/flag_show_ngc" }
                        ListElement { label: "IC"; setting: "dso_catalog_filters/flag_show_ic" }
                        ListElement { label: "B"; setting: "dso_catalog_filters/flag_show_b" }
                        ListElement { label: "Sh2"; setting: "dso_catalog_filters/flag_show_sh2" }
                        ListElement { label: "vdB"; setting: "dso_catalog_filters/flag_show_vdb" }
                        ListElement { label: "RCW"; setting: "dso_catalog_filters/flag_show_rcw" }
                        ListElement { label: "LDN"; setting: "dso_catalog_filters/flag_show_ldn" }
                        ListElement { label: "LBN"; setting: "dso_catalog_filters/flag_show_lbn" }
                        ListElement { label: "Cr"; setting: "dso_catalog_filters/flag_show_cr" }
                        ListElement { label: "Mel"; setting: "dso_catalog_filters/flag_show_mel" }
                        ListElement { label: "PGC"; setting: "dso_catalog_filters/flag_show_pgc" }
                        ListElement { label: "UGC"; setting: "dso_catalog_filters/flag_show_ugc" }
                        ListElement { label: "Ced"; setting: "dso_catalog_filters/flag_show_ced" }
                        ListElement { label: "Arp"; setting: "dso_catalog_filters/flag_show_arp" }
                        ListElement { label: "VV"; setting: "dso_catalog_filters/flag_show_vv" }
                        ListElement { label: "PK"; setting: "dso_catalog_filters/flag_show_pk" }
                        ListElement { label: "PN G"; setting: "dso_catalog_filters/flag_show_png" }
                        ListElement { label: "SNR G"; setting: "dso_catalog_filters/flag_show_snrg" }
                        ListElement { label: "ACO"; setting: "dso_catalog_filters/flag_show_aco" }
                        ListElement { label: "HCG"; setting: "dso_catalog_filters/flag_show_hcg" }
                        ListElement { label: "ESO"; setting: "dso_catalog_filters/flag_show_eso" }
                        ListElement { label: "vdBH"; setting: "dso_catalog_filters/flag_show_vdbh" }
                        ListElement { label: "DWB"; setting: "dso_catalog_filters/flag_show_dwb" }
                        ListElement { label: "Tr"; setting: "dso_catalog_filters/flag_show_tr" }
                        ListElement { label: "St"; setting: "dso_catalog_filters/flag_show_st" }
                        ListElement { label: "Ru"; setting: "dso_catalog_filters/flag_show_ru" }
                        ListElement { label: "vdB-Ha"; setting: "dso_catalog_filters/flag_show_vdbha" }
                        ListElement { label: qsTr("Other"); setting: "dso_catalog_filters/flag_show_other" }
                        ListElement { label: qsTr("Observed"); setting: "dso_catalog_filters/flag_show_observed" }
                        ListElement { label: qsTr("Observing"); setting: "dso_catalog_filters/flag_show_observing" }
                    }

                    delegate: StelSettingCheck {
                        Layout.fillWidth: true
                        Layout.minimumWidth: 0
                        label: model.label
                        setting: model.setting
                    }
                }
            }

            StelSectionHeader {
                title: qsTr("Object types")
            }

            StelSettingCheck {
                id: typeFilterCheck
                width: parent.width
                label: qsTr("Use type filter")
                setting: "astro/flag_use_type_filter"
            }

            Column {
                width: parent.width
                enabled: typeFilterCheck.checked
                opacity: enabled ? 1 : 0.5

                Repeater {
                    model: ListModel {
                        ListElement { label: qsTr("Galaxies"); setting: "dso_type_filters/flag_show_galaxies" }
                        ListElement { label: qsTr("Active galaxies"); setting: "dso_type_filters/flag_show_active_galaxies" }
                        ListElement { label: qsTr("Interacting galaxies"); setting: "dso_type_filters/flag_show_interacting_galaxies" }
                        ListElement { label: qsTr("Open clusters"); setting: "dso_type_filters/flag_show_open_clusters" }
                        ListElement { label: qsTr("Globular clusters"); setting: "dso_type_filters/flag_show_globular_clusters" }
                        ListElement { label: qsTr("Bright nebulae"); setting: "dso_type_filters/flag_show_bright_nebulae" }
                        ListElement { label: qsTr("Dark nebulae"); setting: "dso_type_filters/flag_show_dark_nebulae" }
                        ListElement { label: qsTr("Planetary nebulae"); setting: "dso_type_filters/flag_show_planetary_nebulae" }
                        ListElement { label: qsTr("Hydrogen regions"); setting: "dso_type_filters/flag_show_hydrogen_regions" }
                        ListElement { label: qsTr("Supernova remnants"); setting: "dso_type_filters/flag_show_supernova_remnants" }
                        ListElement { label: qsTr("Galaxy clusters"); setting: "dso_type_filters/flag_show_galaxy_clusters" }
                        ListElement { label: qsTr("Other"); setting: "dso_type_filters/flag_show_other" }
                    }

                    delegate: StelSettingCheck {
                        width: parent.width
                        label: model.label
                        setting: model.setting
                    }
                }
            }

            StelSectionHeader {
                title: qsTr("Labels and outlines")
            }

            Column {
                width: parent.width

                Repeater {
                    model: ListModel {
                        ListElement { label: qsTr("Proportional hints"); setting: "astro/flag_nebula_hints_proportional" }
                        ListElement { label: qsTr("Outlines"); setting: "astro/flag_dso_outlines_usage" }
                        ListElement { label: qsTr("Additional names"); setting: "astro/flag_dso_additional_names" }
                        ListElement { label: qsTr("Use designations as labels"); setting: "astro/flag_dso_designation_usage" }
                        ListElement { label: qsTr("Use surface brightness"); setting: "astro/flag_surface_brightness_usage" }
                    }

                    delegate: StelSettingCheck {
                        width: parent.width
                        label: model.label
                        setting: model.setting
                    }
                }
            }

            Item {
                width: parent.width
                height: rootStyle.margin
            }
        }
    }
}
