// Copyright (c) 2026 CrimsonSeraph(ltyy.leoyu@gmail.com)
// SPDX-License-Identifier: GPL-3.0-only

import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

// 规则图编辑器关闭前的三选确认：保存并关闭 / 放弃改动 / 取消。
AppDialog {
    id: dialog

    /// @brief 哪些图有改动（C++ 侧在打开前写入）
    property string messageText

    // 三选必须由按钮或键位收尾：不让 Popup 自己关掉，避免留下未决的关闭动作
    closePolicy: Popup.NoAutoClose
    objectName: "ruleDiscardDialog"
    preferredWidth: 460
    title: qsTr("保存未保存的改动？")
    visible: false

    contentItem: ColumnLayout {
        spacing: Metrics.spacingLg

        Text {
            Layout.fillWidth: true
            color: Theme.textSecondary
            font.pixelSize: Typography.fontBody
            text: dialog.messageText
            wrapMode: Text.WordWrap
        }
        RowLayout {
            Layout.fillWidth: true
            spacing: Metrics.spacingMd

            Item {
                Layout.fillWidth: true
            }

            // 默认焦点落在「取消」上：三选里唯一不改变磁盘与草稿状态的选项
            AppButton {
                focus: dialog.visible
                objectName: "ruleDiscardCancelButton"
                text: qsTr("取消")
            }
            AppButton {
                danger: true
                objectName: "ruleDiscardDiscardButton"
                outline: true
                text: qsTr("放弃改动")
            }
            AppButton {
                objectName: "ruleDiscardSaveButton"
                primary: true
                text: qsTr("保存并关闭")
            }
        }
    }
}
