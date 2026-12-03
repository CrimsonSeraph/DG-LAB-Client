// Copyright (c) 2026 CrimsonSeraph(ltyy.leoyu@gmail.com)
// SPDX-License-Identifier: GPL-3.0-only

import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

// 导出波形对话框：先选格式（JSON / .pulse / zip）与范围（当前波形 / 全部波形）
// 确认后由 C++ 打开系统保存对话框；不可导出的组合就地给出原因并禁用确认按钮。
AppDialog {
    id: dialog

    objectName: "waveExportDialog"
    preferredWidth: ComponentStyle.dialogWaveSelectWidth
    title: qsTr("导出波形")

    footer: Item {
        implicitHeight: waveExportFooter.implicitHeight + Metrics.spacingLg + Metrics.spacingMd

        RowLayout {
            id: waveExportFooter

            anchors.bottomMargin: Metrics.spacingMd
            anchors.fill: parent
            anchors.leftMargin: Metrics.spacingMd
            anchors.rightMargin: Metrics.spacingMd
            anchors.topMargin: Metrics.spacingLg
            spacing: Metrics.spacingMd

            AppButton {
                objectName: "waveExportCancelButton"
                text: qsTr("取消")
            }
            Item {
                Layout.fillWidth: true
            }
            AppButton {
                enabled: waveBridge.exportAllowed
                objectName: "waveExportConfirmButton"
                primary: true
                text: qsTr("导出")
            }
        }
    }

    ColumnLayout {
        anchors.fill: parent
        spacing: Metrics.spacingMd

        Text {
            Layout.fillWidth: true
            color: Theme.textSecondary
            font.pixelSize: Typography.fontBody
            text: qsTr("格式")
        }
        AppSegment {
            Layout.fillWidth: true
            currentIndex: waveBridge.exportFormatIndex
            model: [qsTr("JSON"), qsTr(".pulse"), qsTr("zip")]
            objectName: "waveExportFormatSegment"
        }
        Text {
            Layout.fillWidth: true
            color: Theme.textSecondary
            font.pixelSize: Typography.fontBody
            text: qsTr("范围")
        }
        AppSegment {
            Layout.fillWidth: true
            currentIndex: waveBridge.exportScopeIndex
            model: [qsTr("当前波形"), qsTr("全部波形")]
            objectName: "waveExportScopeSegment"
        }
        Text {
            Layout.fillWidth: true
            color: waveBridge.exportAllowed ? Theme.textMuted : Theme.warning
            font.pixelSize: Typography.fontBody
            objectName: "waveExportHintText"
            text: waveBridge.exportHint
            wrapMode: Text.WordWrap
        }
    }
}
