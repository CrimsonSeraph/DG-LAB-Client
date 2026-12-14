// Copyright (c) 2026 CrimsonSeraph(ltyy.leoyu@gmail.com)
// SPDX-License-Identifier: GPL-3.0-only

import QtQuick
import QtQuick.Controls
import QtQuick.Dialogs
import QtQuick.Layouts

// 插件所需程序路径输入框：占位文本显示当前路径或提示语，「选择…」菜单选目录或程序
RowLayout {
    id: field

    property string fileName: ""
    property string inputText: ""
    property string label: ""
    property string pathId: ""
    property string value: ""

    signal picked(string path)

    // 校验并保存：目录内自动查找所需程序，文件校验是否为所需程序
    function submit(candidate) {
        if (candidate === undefined || candidate === null || String(candidate).length === 0) {
            return;
        }
        const result = moduleBridge.validatePluginPath(field.fileName, field.pathId, String(candidate));
        if (result.ok) {
            field.inputText = "";
            moduleBridge.setPluginPath(field.fileName, field.pathId, result.path);
            field.picked(result.path);
        } else {
            app.showToast(result.message, 2);
        }
    }

    spacing: Metrics.spacingSm

    Text {
        color: Theme.textPrimary
        font.pixelSize: Typography.fontBody
        text: field.label
        visible: field.label.length > 0
    }
    AppTextField {
        id: input

        Layout.fillWidth: true
        objectName: "pluginPathField"
        placeholderText: field.value.length > 0 ? field.value : qsTr("请输入插件所需程序路径")
        text: field.inputText

        onAccepted: field.submit(input.text)
        onTextEdited: field.inputText = text
    }
    AppButton {
        objectName: "pluginPathChooseButton"
        text: qsTr("选择…")

        onClicked: chooseMenu.open()
    }
    AppMenu {
        id: chooseMenu

        objectName: "pluginPathChooseMenu"

        MenuItem {
            text: qsTr("选择目录")

            onTriggered: folderDialog.open()
        }
        MenuItem {
            text: qsTr("选择程序")

            onTriggered: fileDialog.open()
        }
    }
    FileDialog {
        id: fileDialog

        fileMode: FileDialog.OpenFile
        objectName: "pluginPathFileDialog"
        title: qsTr("选择程序")

        onAccepted: field.submit(moduleBridge.localFilePath(selectedFile))
    }
    FolderDialog {
        id: folderDialog

        objectName: "pluginPathFolderDialog"
        title: qsTr("选择目录")

        onAccepted: field.submit(moduleBridge.localFilePath(selectedFolder))
    }
}
