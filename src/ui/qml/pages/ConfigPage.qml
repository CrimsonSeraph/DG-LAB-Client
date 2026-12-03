// Copyright (c) 2026 CrimsonSeraph(ltyy.leoyu@gmail.com)
// SPDX-License-Identifier: GPL-3.0-only

import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

// 配置页：连接（中转表单 + 扫码配对）与主题，以及规则编辑器入口
// 卡片语言与首页一致：层级只在卡片这一层，卡片内分组一律「小标题 + 留白」
Item {
    id: page

    objectName: "configPage"

    ScrollView {
        id: scrollView

        ScrollBar.vertical.policy: ScrollBar.AsNeeded
        anchors.fill: parent
        clip: true
        contentWidth: availableWidth
        objectName: "configScrollView"
        padding: Metrics.pageMargin

        ColumnLayout {
            spacing: Metrics.cardSpacing
            width: scrollView.availableWidth

            PageHeader {
                Layout.fillWidth: true
                subtitle: device.pairingStage === 2 ? qsTr("已配对") : (device.pairingStage === 1 ? qsTr("等待 APP 扫码配对") : qsTr("未启动"))
                title: qsTr("配置")

                AppButton {
                    objectName: "configRuleEditorButton"
                    text: qsTr("规则编辑器")
                }
            }

            // 连接：上排左列中转表单、右列扫码配对（右列固定宽度，不再独占整卡）
            GlassCard {
                id: connectCard

                Layout.fillWidth: true
                objectName: "configConnectionCard"
                title: qsTr("连接")

                ColumnLayout {
                    spacing: ComponentStyle.groupSpacing
                    width: parent.width

                    RowLayout {
                        Layout.fillWidth: true
                        spacing: ComponentStyle.groupSpacing

                        // 左列：地址 / 端口 / 连接 / 状态行 / 错误行
                        ColumnLayout {
                            // 顶对齐：右列二维码较高时表单仍从列首开始，不被行高居中
                            Layout.alignment: Qt.AlignTop
                            Layout.fillWidth: true
                            Layout.preferredWidth: 0
                            objectName: "configConnectionFormColumn"
                            spacing: ComponentStyle.groupTitleGap

                            Text {
                                color: Theme.textSecondary
                                font.bold: true
                                font.pixelSize: Typography.fontBody
                                text: qsTr("中转连接")
                            }
                            RowLayout {
                                Layout.fillWidth: true
                                spacing: Metrics.spacingMd

                                Text {
                                    color: Theme.textSecondary
                                    font.pixelSize: Typography.fontBody
                                    text: qsTr("地址")
                                }
                                AppTextField {
                                    id: ipField

                                    Layout.preferredWidth: ComponentStyle.configIpFieldWidth
                                    objectName: "configIpField"
                                    text: device.ip
                                }
                                Text {
                                    color: Theme.textSecondary
                                    font.pixelSize: Typography.fontBody
                                    text: qsTr("端口")
                                }
                                AppTextField {
                                    id: portField

                                    Layout.preferredWidth: ComponentStyle.configPortFieldWidth
                                    objectName: "configPortField"
                                    text: device.port

                                    validator: IntValidator {
                                        bottom: 1
                                        top: 65535
                                    }
                                }
                                AppButton {
                                    enabled: !device.connecting
                                    objectName: "configConnectButton"
                                    primary: !device.connected
                                    text: device.connected ? qsTr("断开") : qsTr("连接")
                                }
                                Item {
                                    Layout.fillWidth: true
                                }
                            }

                            // 网卡 IP 选择：按黑/白名单过滤后手动指定中转地址
                            RowLayout {
                                Layout.fillWidth: true
                                spacing: Metrics.spacingMd

                                AppButton {
                                    objectName: "configSelectIpButton"
                                    text: qsTr("选择网卡 IP")
                                }
                                Text {
                                    Layout.fillWidth: true
                                    color: Theme.textMuted
                                    elide: Text.ElideRight
                                    font.pixelSize: Typography.fontBody
                                    text: qsTr("自动选择会跳过 VPN 与虚拟网卡")
                                }
                            }

                            // 状态行：按配对阶段显示
                            Text {
                                Layout.fillWidth: true
                                color: device.pairingStage === 2 ? Theme.success : (device.pairingStage === 1 ? Theme.warning : Theme.textMuted)
                                elide: Text.ElideRight
                                font.pixelSize: Typography.fontBody
                                text: device.pairingStage === 2 ? qsTr("已配对") : (device.pairingStage === 1 ? qsTr("等待 APP 扫码配对") : qsTr("未启动"))
                            }

                            // 错误行：有错误时单独占一行，不与状态行混排
                            Text {
                                Layout.fillWidth: true
                                color: Theme.danger
                                elide: Text.ElideRight
                                font.pixelSize: Typography.fontBody
                                text: device.lastError
                                visible: device.lastError.length > 0
                            }
                        }

                        // 右列：扫码配对（宽度令牌固定，列内二维码按边长令牌）
                        ColumnLayout {
                            Layout.fillWidth: false
                            Layout.preferredWidth: ComponentStyle.configQrColumnWidth
                            objectName: "configQrColumn"
                            spacing: ComponentStyle.groupTitleGap

                            Text {
                                color: Theme.textSecondary
                                font.bold: true
                                font.pixelSize: Typography.fontBody
                                text: qsTr("扫码配对")
                            }
                            Image {
                                Layout.preferredHeight: ComponentStyle.configQrSize
                                Layout.preferredWidth: ComponentStyle.configQrSize
                                fillMode: Image.PreserveAspectFit
                                objectName: "configQrImage"
                                source: device.qrImageUrl
                                sourceSize.height: ComponentStyle.configQrSize
                                sourceSize.width: ComponentStyle.configQrSize
                                visible: device.connected
                            }
                            Text {
                                Layout.fillWidth: true
                                color: Theme.textMuted
                                font.pixelSize: Typography.fontBody
                                text: qsTr("连接后显示配对二维码")
                                visible: !device.connected
                                wrapMode: Text.WordWrap
                            }
                            Text {
                                Layout.fillWidth: true
                                color: Theme.textMuted
                                elide: Text.ElideMiddle
                                font.pixelSize: Typography.fontBody
                                objectName: "configPairingUrlText"
                                text: device.pairingUrlText
                                visible: device.connected
                            }
                            Text {
                                Layout.fillWidth: true
                                color: (device.v3Paired || device.v4Attached) ? Theme.accent : Theme.textMuted
                                font.pixelSize: Typography.fontBody
                                text: device.v3Paired ? qsTr("APP 已配对") : (device.v4Attached ? qsTr("V4 已接入，等待设备上报") : qsTr("等待 APP 扫码配对"))
                                visible: device.connected
                                wrapMode: Text.WordWrap
                            }
                        }
                    }
                }
            }

            // 主题
            GlassCard {
                Layout.fillWidth: true
                title: qsTr("主题")

                RowLayout {
                    spacing: Metrics.spacingLg
                    width: parent.width

                    Text {
                        color: Theme.textPrimary
                        font.bold: true
                        font.pixelSize: Typography.fontSubtitle
                        text: Theme.displayName
                    }

                    // 主色：色块（描边取文字令牌，对卡片底色恒 ≥4.5:1，任意填充色都能看出边界）+ 标签
                    Rectangle {
                        Layout.preferredHeight: ComponentStyle.swatchHeight
                        Layout.preferredWidth: ComponentStyle.swatchMinWidth
                        border.color: Theme.textMuted
                        border.width: Metrics.borderWidth
                        color: Theme.primary
                        radius: Metrics.radiusSm

                        MouseArea {
                            anchors.fill: parent
                            hoverEnabled: true
                        }
                    }
                    Column {
                        spacing: Metrics.spacing2xs

                        Text {
                            color: Theme.textSecondary
                            font.pixelSize: Typography.fontBody
                            text: qsTr("主色")
                        }
                        Text {
                            color: Theme.textMuted
                            font.pixelSize: Typography.fontBody
                            text: Theme.primary
                        }
                    }
                    Rectangle {
                        Layout.preferredHeight: ComponentStyle.swatchHeight
                        Layout.preferredWidth: ComponentStyle.swatchMinWidth
                        border.color: Theme.textMuted
                        border.width: Metrics.borderWidth
                        color: Theme.secondary
                        radius: Metrics.radiusSm

                        MouseArea {
                            anchors.fill: parent
                            hoverEnabled: true
                        }
                    }
                    Column {
                        spacing: Metrics.spacing2xs

                        Text {
                            color: Theme.textSecondary
                            font.pixelSize: Typography.fontBody
                            text: qsTr("副色")
                        }
                        Text {
                            color: Theme.textMuted
                            font.pixelSize: Typography.fontBody
                            text: Theme.secondary
                        }
                    }
                    Item {
                        Layout.fillWidth: true
                    }
                    AppButton {
                        objectName: "configThemeSelectButton"
                        text: qsTr("选择主题")
                    }
                    AppButton {
                        objectName: "configThemeCustomButton"
                        primary: Theme.custom
                        text: qsTr("自定义主题")
                    }
                }
            }
            Item {
                Layout.preferredHeight: Metrics.pageMargin
            }
        }
    }

    // 预设主题对话框
    AppDialog {
        id: themePresetDialog

        objectName: "themePresetDialog"
        preferredHeight: 460
        // 理想尺寸，由 AppDialog 钳制到视口内，避免最小窗口下对话框被裁切
        preferredWidth: 560
        title: qsTr("选择主题")

        ListView {
            id: presetList

            anchors.fill: parent
            clip: true
            model: Theme.presets
            objectName: "themePresetList"
            spacing: Metrics.spacingXs

            delegate: Item {
                height: 54
                width: presetList.width

                Rectangle {
                    anchors.fill: parent
                    anchors.margins: Metrics.spacing2xs
                    border.color: Theme.border
                    border.width: Metrics.borderWidth
                    color: Theme.surfaceAlt
                    radius: Metrics.radiusSm

                    RowLayout {
                        anchors.fill: parent
                        anchors.margins: Metrics.spacingMd
                        spacing: Metrics.spacingMd

                        Rectangle {
                            Layout.preferredHeight: 20
                            Layout.preferredWidth: 40
                            border.color: Theme.divider
                            border.width: Metrics.borderWidth
                            color: modelData.primary
                            radius: Metrics.radiusXs
                        }
                        Rectangle {
                            Layout.preferredHeight: 20
                            Layout.preferredWidth: 40
                            border.color: Theme.divider
                            border.width: Metrics.borderWidth
                            color: modelData.secondary
                            radius: Metrics.radiusXs
                        }
                        Text {
                            Layout.fillWidth: true
                            color: Theme.textPrimary
                            elide: Text.ElideRight
                            font.pixelSize: Typography.fontBody
                            text: modelData.name
                        }
                        Text {
                            color: Theme.textMuted
                            font.pixelSize: Typography.fontBody
                            text: modelData.mode
                        }
                    }
                }

                // C++ 侧扫描该热区并按 mode 应用主题（QML 不写 onClicked）
                MouseArea {
                    property string mode: modelData.mode

                    anchors.fill: parent
                    objectName: "themePresetClick"
                }
            }
        }
    }

    // 自定义主题对话框
    AppDialog {
        id: customThemeDialog

        property color customPrimary: Theme.primary
        property color customSecondary: Theme.secondary

        objectName: "customThemeDialog"
        preferredHeight: 260
        // 理想尺寸，由 AppDialog 钳制到视口内，避免最小窗口下对话框被裁切
        preferredWidth: 420
        title: qsTr("自定义主题")

        ColumnLayout {
            anchors.fill: parent
            spacing: Metrics.spacingLg

            RowLayout {
                Layout.fillWidth: true
                spacing: Metrics.spacingMd

                Text {
                    Layout.preferredWidth: 48
                    color: Theme.textSecondary
                    font.pixelSize: Typography.fontBody
                    text: qsTr("主色")
                }
                Rectangle {
                    Layout.preferredHeight: ComponentStyle.swatchHeight
                    Layout.preferredWidth: ComponentStyle.swatchMinWidth
                    border.color: Theme.border
                    border.width: Metrics.borderWidth
                    color: customThemeDialog.customPrimary
                    radius: Metrics.radiusSm
                }
                Text {
                    Layout.fillWidth: true
                    color: Theme.textMuted
                    font.pixelSize: Typography.fontBody
                    text: customThemeDialog.customPrimary
                }
                AppButton {
                    objectName: "customThemePrimaryButton"
                    text: qsTr("选色")
                }
            }
            RowLayout {
                Layout.fillWidth: true
                spacing: Metrics.spacingMd

                Text {
                    Layout.preferredWidth: 48
                    color: Theme.textSecondary
                    font.pixelSize: Typography.fontBody
                    text: qsTr("副色")
                }
                Rectangle {
                    Layout.preferredHeight: ComponentStyle.swatchHeight
                    Layout.preferredWidth: ComponentStyle.swatchMinWidth
                    border.color: Theme.border
                    border.width: Metrics.borderWidth
                    color: customThemeDialog.customSecondary
                    radius: Metrics.radiusSm
                }
                Text {
                    Layout.fillWidth: true
                    color: Theme.textMuted
                    font.pixelSize: Typography.fontBody
                    text: customThemeDialog.customSecondary
                }
                AppButton {
                    objectName: "customThemeSecondaryButton"
                    text: qsTr("选色")
                }
            }
            Item {
                Layout.fillHeight: true
            }
            AppButton {
                Layout.fillWidth: true
                objectName: "customThemeSaveButton"
                primary: true
                text: qsTr("保存并应用")
            }
        }
    }

    // 主/副色取色：自绘对话框继承 AppDialog，颜色与令牌随主题变化；颜色换算在 UiConnector
    AppColorDialog {
        id: primaryColorDialog

        objectName: "primaryColorDialog"
        title: qsTr("选择主色")
    }
    AppColorDialog {
        id: secondaryColorDialog

        objectName: "secondaryColorDialog"
        title: qsTr("选择副色")
    }
}
