// Copyright (c) 2026 CrimsonSeraph(ltyy.leoyu@gmail.com)
// SPDX-License-Identifier: GPL-3.0-only

import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

// 通用确认弹层：标题 + 正文 + 取消/确认，供 C++ 侧 ask_confirm 复用于所有"先确认再执行"的操作。
AppDialog {
    id: dialog

    property bool acceptDanger: false
    property string messageText
    property string titleText

    // 确认弹层只能由按钮、键位或 C++ 关闭：关闭不落在 Popup 自己手里
    closePolicy: Popup.NoAutoClose
    objectName: "confirmDialog"
    preferredWidth: 420
    title: dialog.titleText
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

            // 默认焦点按安全性分配：危险操作落在取消上
            AppButton {
                focus: dialog.visible && dialog.acceptDanger
                objectName: "confirmCancelButton"
                text: qsTr("取消")
            }
            AppButton {
                danger: dialog.acceptDanger
                focus: dialog.visible && !dialog.acceptDanger
                objectName: "confirmAcceptButton"
                primary: !dialog.acceptDanger
                text: qsTr("确认")
            }
        }
    }
}
