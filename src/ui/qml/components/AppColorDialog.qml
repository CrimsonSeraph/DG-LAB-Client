// Copyright (c) 2026 CrimsonSeraph(ltyy.leoyu@gmail.com)
// SPDX-License-Identifier: GPL-3.0-only

import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

// 自绘取色对话框：颜色预览 + HEX 输入 + 色相/饱和度/明度三条滑杆，确定后由 C++ 写回主题。
// 对外只有两个属性：selectedColor（预览与写回用）与 hexError（格式校验提示），都由 C++ 写入。
AppDialog {
    id: root

    // HEX 校验提示：非空即格式非法，界面显示错误行并禁用「确定」
    property string hexError: ""

    // 当前颜色：打开时取传入颜色，之后随滑杆拖动或 HEX 输入实时更新
    property color selectedColor: Theme.accent

    // 宽度沿用基类默认值，高度由内容隐式高度决定
    preferredWidth: Metrics.navWidth * 2 + Metrics.spacing3xl * 2
    title: qsTr("选择颜色")

    ColumnLayout {
        anchors.fill: parent
        spacing: Metrics.spacingMd

        RowLayout {
            Layout.fillWidth: true
            spacing: Metrics.spacingMd

            // 颜色预览块：只绑 selectedColor，不参与交互
            Rectangle {
                Layout.preferredHeight: ComponentStyle.swatchHeight
                Layout.preferredWidth: ComponentStyle.swatchMinWidth
                border.color: Theme.border
                border.width: Metrics.borderWidth
                color: root.selectedColor
                objectName: "colorDialogPreview"
                radius: Metrics.radiusSm
            }

            // HEX 输入：文本由 C++ 直接读写，QML 不绑 text（绑定会被用户输入打断）
            AppTextField {
                Layout.fillWidth: true
                maximumLength: 7
                objectName: "colorDialogHexField"
                placeholderText: qsTr("#RRGGBB")
            }
        }

        // 格式错误行：hexError 为空时不可见，也不占高度
        Text {
            Layout.fillWidth: true
            color: Theme.danger
            font.pixelSize: Typography.fontBody
            objectName: "colorDialogHexError"
            text: root.hexError
            visible: root.hexError.length > 0
            wrapMode: Text.WordWrap
        }

        // 色相：0-359 度，拖动后由 C++ 重算颜色
        RowLayout {
            Layout.fillWidth: true
            spacing: Metrics.spacingMd

            Text {
                Layout.preferredWidth: 48
                color: Theme.textSecondary
                font.pixelSize: Typography.fontBody
                text: qsTr("色相")
            }
            AppSlider {
                Layout.fillWidth: true
                from: 0
                objectName: "colorDialogHueSlider"
                showValue: true
                step: 1
                to: 359
            }
        }

        // 饱和度：0-100（百分比），左侧标签宽度与色相行一致
        RowLayout {
            Layout.fillWidth: true
            spacing: Metrics.spacingMd

            Text {
                Layout.preferredWidth: 48
                color: Theme.textSecondary
                font.pixelSize: Typography.fontBody
                text: qsTr("饱和度")
            }
            AppSlider {
                Layout.fillWidth: true
                from: 0
                objectName: "colorDialogSaturationSlider"
                showValue: true
                step: 1
                to: 100
            }
        }

        // 明度：0-100（百分比），与饱和度同为百分比口径
        RowLayout {
            Layout.fillWidth: true
            spacing: Metrics.spacingMd

            Text {
                Layout.preferredWidth: 48
                color: Theme.textSecondary
                font.pixelSize: Typography.fontBody
                text: qsTr("明度")
            }
            AppSlider {
                Layout.fillWidth: true
                from: 0
                objectName: "colorDialogValueSlider"
                showValue: true
                step: 1
                to: 100
            }
        }

        // 底部动作区：取消只关闭，确定在 HEX 格式非法时置灰
        RowLayout {
            Layout.fillWidth: true
            spacing: Metrics.spacingMd

            Item {
                Layout.fillWidth: true
            }
            AppButton {
                objectName: "colorDialogCancelButton"
                text: qsTr("取消")
            }
            AppButton {
                enabled: root.hexError.length === 0
                objectName: "colorDialogConfirmButton"
                primary: true
                text: qsTr("确定")
            }
        }
    }
}
