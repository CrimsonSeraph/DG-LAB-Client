// Copyright (c) 2026 CrimsonSeraph(ltyy.leoyu@gmail.com)
// SPDX-License-Identifier: GPL-3.0-only

import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

// 波形名称冲突对话框：与波形库重名的导入条目按「覆盖 / 重命名 / 跳过」统一处理。
AppDialog {
    id: dialog

    closePolicy: Popup.NoAutoClose
    objectName: "waveConflictDialog"
    preferredWidth: ComponentStyle.dialogWaveSelectWidth
    title: qsTr("波形名称冲突")

    footer: Item {
        implicitHeight: waveConflictFooter.implicitHeight + Metrics.spacingLg + Metrics.spacingMd

        RowLayout {
            id: waveConflictFooter

            anchors.bottomMargin: Metrics.spacingMd
            anchors.fill: parent
            anchors.leftMargin: Metrics.spacingMd
            anchors.rightMargin: Metrics.spacingMd
            anchors.topMargin: Metrics.spacingLg
            spacing: Metrics.spacingMd

            AppButton {
                objectName: "waveConflictSkipButton"
                text: qsTr("跳过")
            }
            Item {
                Layout.fillWidth: true
            }
            AppButton {
                danger: true
                objectName: "waveConflictOverwriteButton"
                outline: true
                text: qsTr("覆盖")
            }
            AppButton {
                objectName: "waveConflictRenameButton"
                primary: true
                text: qsTr("重命名")
            }
        }
    }

    ColumnLayout {
        anchors.fill: parent
        spacing: Metrics.spacingMd

        Text {
            Layout.fillWidth: true
            color: Theme.textPrimary
            font.pixelSize: Typography.fontBody
            objectName: "waveConflictSummaryText"
            text: qsTr("波形库中已存在以下名称：%1").arg(waveBridge.conflictNamesText)
            wrapMode: Text.WordWrap
        }
        Text {
            Layout.fillWidth: true
            color: Theme.textSecondary
            font.pixelSize: Typography.fontBody
            text: qsTr("重命名使用的新名称")
        }
        AppTextField {
            Layout.fillWidth: true
            enabled: waveBridge.conflictCount === 1
            objectName: "waveConflictRenameField"
            placeholderText: qsTr("新名称")
        }
        Text {
            Layout.fillWidth: true
            color: Theme.textMuted
            font.pixelSize: Typography.fontBody
            objectName: "waveConflictHintText"
            text: waveBridge.conflictCount === 1 ? qsTr("「覆盖」替换库中同名用户波形（内置官方波形不可覆盖）；「重命名」按上方名称写入；「跳过」不导入该条。") : qsTr("共 %1 条重名，本次选择对整批生效：「重命名」按「名称 (2)」序号依次生成。").arg(waveBridge.conflictCount)
            wrapMode: Text.WordWrap
        }
    }
}
