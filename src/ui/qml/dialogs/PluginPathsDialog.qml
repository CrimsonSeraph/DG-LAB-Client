// Copyright (c) 2026 CrimsonSeraph(ltyy.leoyu@gmail.com)
// SPDX-License-Identifier: GPL-3.0-only

import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

// 多路径插件编辑：每个所需程序一行 PluginPathField
AppDialog {
    id: dialog

    property string fileName: ""
    property var requirements: []

    closePolicy: Popup.NoAutoClose
    objectName: "pluginPathsDialog"
    title: qsTr("编辑插件所需文件路径")

    contentItem: ColumnLayout {
        spacing: Metrics.spacingMd

        Repeater {
            model: dialog.requirements

            delegate: PluginPathField {
                Layout.fillWidth: true
                fileName: dialog.fileName
                label: modelData.label === undefined ? "" : String(modelData.label)
                pathId: String(modelData.id)
                value: modelData.value === undefined ? "" : String(modelData.value)
            }
        }
        RowLayout {
            Layout.fillWidth: true
            spacing: Metrics.spacingMd

            Item {
                Layout.fillWidth: true
            }
            AppButton {
                objectName: "pluginPathsCloseButton"
                text: qsTr("关闭")

                onClicked: dialog.close()
            }
        }
    }
}
