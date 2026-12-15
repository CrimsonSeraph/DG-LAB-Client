// Copyright (c) 2026 CrimsonSeraph(ltyy.leoyu@gmail.com)
// SPDX-License-Identifier: GPL-3.0-only

import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

// 设备管理页：蓝牙扫描、已连接链路、默认设备、按设备的通道上下限与通道级回退值。
// 交互约定：本文件不写信号处理器；扫描 / 连接 / 断开 / 下拉 / 上下限 / 回退值全部由 C++（UiConnector）按 objectName 连接。
Item {
    id: page

    // C++ 写入：上下限编辑目标（在线输出设备 + 已记忆设备，离线项名称带「离线」）
    property var limitTargets: []

    // C++ 写入：正在编辑上下限的设备 MAC；该通道是否仍在用通道回退值（回退时标「默认」）
    property string limitsAddress: ""
    property bool limitsFallbackA: true
    property bool limitsFallbackB: true

    // 通道级回退值（app.channels.<通道>）：每设备上下限里没设置的键回退到它，再回退内置默认
    function channelFallback(channel) {
        const source = eventBridge.channels;
        if (source === undefined || source === null || source[channel] === undefined) {
            return null;
        }
        return source[channel];
    }

    // 回退层的通道上限：配置缺失时按内置默认 200 显示
    function channelFallbackLimit(channel) {
        const entry = page.channelFallback(channel);
        return (entry === null || entry.limit === undefined) ? 200 : Number(entry.limit);
    }

    // 回退层的安全上限：配置缺失时按内置默认 150 显示
    function channelFallbackSafety(channel) {
        const entry = page.channelFallback(channel);
        return (entry === null || entry.safety === undefined) ? 150 : Number(entry.safety);
    }

    objectName: "devicePage"

    ScrollView {
        id: scrollView

        ScrollBar.vertical.policy: ScrollBar.AsNeeded
        anchors.fill: parent
        clip: true
        contentWidth: availableWidth
        objectName: "deviceScrollView"
        padding: Metrics.pageMargin

        ColumnLayout {
            spacing: Metrics.cardSpacing
            width: scrollView.availableWidth

            PageHeader {
                Layout.fillWidth: true
                subtitle: ble.scanning ? qsTr("正在扫描附近的设备…") : (ble.connected ? qsTr("默认设备 %1").arg(ble.deviceName) : qsTr("无默认设备"))
                title: qsTr("设备管理")

                AppButton {
                    enabled: !ble.scanning
                    objectName: "deviceScanButton"
                    text: ble.scanning ? qsTr("扫描中…") : qsTr("扫描设备")
                }
            }

            // 扫描：结果按 MAC 一行，行尾按钮按该 MAC 当前是否已连接给「连接」或「断开」
            GlassCard {
                Layout.fillWidth: true
                objectName: "deviceScanCard"
                title: qsTr("扫描")

                ColumnLayout {
                    spacing: ComponentStyle.groupTitleGap
                    width: parent.width

                    Text {
                        Layout.fillWidth: true
                        color: Theme.textMuted
                        elide: Text.ElideRight
                        font.pixelSize: Typography.fontBody
                        objectName: "deviceScanStatusText"
                        text: ble.status.length > 0 ? ble.status : qsTr("点击「扫描设备」开始发现附近的设备")
                    }
                    ListView {
                        id: scanList

                        Layout.fillWidth: true
                        Layout.preferredHeight: Math.min(contentHeight, ComponentStyle.panelBlockMaxHeight)
                        clip: true
                        model: ble.devices
                        objectName: "deviceScanList"
                        spacing: Metrics.spacing2xs
                        visible: ble.devices.length > 0

                        delegate: Rectangle {
                            border.color: Theme.divider
                            border.width: Metrics.borderWidth
                            color: Theme.surface
                            height: scanRow.implicitHeight + Metrics.spacingMd * 2
                            radius: Metrics.radiusSm
                            width: scanList.width

                            RowLayout {
                                id: scanRow

                                anchors.left: parent.left
                                anchors.leftMargin: Metrics.spacingMd
                                anchors.right: parent.right
                                anchors.rightMargin: Metrics.spacingMd
                                anchors.verticalCenter: parent.verticalCenter
                                spacing: Metrics.spacingMd

                                ColumnLayout {
                                    Layout.fillWidth: true
                                    Layout.preferredWidth: 0
                                    spacing: 0

                                    Text {
                                        Layout.fillWidth: true
                                        color: modelData.connectable ? Theme.textPrimary : Theme.textMuted
                                        elide: Text.ElideRight
                                        font.pixelSize: Typography.fontBody
                                        objectName: "deviceScanRowName"
                                        text: modelData.name
                                    }
                                    Text {
                                        Layout.fillWidth: true
                                        color: Theme.textMuted
                                        elide: Text.ElideRight
                                        font.pixelSize: Typography.fontBody
                                        objectName: "deviceScanRowDetail"
                                        text: modelData.address + (modelData.model.length > 0 ? " · " + qsTr("型号 %1").arg(modelData.model) : "") + (modelData.hint.length > 0 ? " · " + modelData.hint : "")
                                    }
                                }
                                StatusBadge {
                                    Layout.alignment: Qt.AlignVCenter
                                    level: modelData.support === 2 ? 1 : (modelData.support === 1 ? 2 : 3)
                                    objectName: "deviceScanRowSupport"
                                    text: modelData.supportText
                                }
                                AppButton {
                                    property string address: modelData.address

                                    Layout.alignment: Qt.AlignVCenter
                                    danger: modelData.connected
                                    enabled: modelData.connected || modelData.connectable
                                    objectName: "deviceScanActionButton"
                                    text: modelData.connected ? qsTr("断开") : qsTr("连接")
                                }
                            }
                        }
                    }
                    Text {
                        Layout.fillWidth: true
                        color: Theme.textMuted
                        elide: Text.ElideRight
                        font.pixelSize: Typography.fontBody
                        objectName: "deviceScanEmpty"
                        text: qsTr("未发现设备：点击「扫描设备」重新扫描")
                        visible: !ble.scanning && ble.devices.length === 0
                    }
                }
            }

            // 已连接设备：数据来自 ble.connectedLinks（MAC / 型号 / 电量 / 连接序号），每行可单独断开
            GlassCard {
                Layout.fillWidth: true
                objectName: "deviceLinksCard"
                title: qsTr("已连接设备")

                ColumnLayout {
                    spacing: ComponentStyle.groupTitleGap
                    width: parent.width

                    Text {
                        Layout.fillWidth: true
                        color: Theme.textSecondary
                        elide: Text.ElideRight
                        font.pixelSize: Typography.fontBody
                        objectName: "deviceLinkCount"
                        text: qsTr("共 %1 条蓝牙链路").arg(ble.connectedLinks.length)
                    }
                    ListView {
                        id: linkList

                        Layout.fillWidth: true
                        Layout.preferredHeight: Math.min(contentHeight, ComponentStyle.panelBlockMaxHeight)
                        clip: true
                        model: ble.connectedLinks
                        objectName: "deviceLinkList"
                        spacing: Metrics.spacing2xs
                        visible: ble.connectedLinks.length > 0

                        delegate: Rectangle {
                            border.color: Theme.divider
                            border.width: Metrics.borderWidth
                            color: Theme.surface
                            height: linkRow.implicitHeight + Metrics.spacingMd * 2
                            radius: Metrics.radiusSm
                            width: linkList.width

                            RowLayout {
                                id: linkRow

                                anchors.left: parent.left
                                anchors.leftMargin: Metrics.spacingMd
                                anchors.right: parent.right
                                anchors.rightMargin: Metrics.spacingMd
                                anchors.verticalCenter: parent.verticalCenter
                                spacing: Metrics.spacingMd

                                ColumnLayout {
                                    Layout.fillWidth: true
                                    Layout.preferredWidth: 0
                                    spacing: 0

                                    Text {
                                        Layout.fillWidth: true
                                        color: Theme.textPrimary
                                        elide: Text.ElideRight
                                        font.pixelSize: Typography.fontBody
                                        objectName: "deviceLinkRowTitle"
                                        text: (modelData.label.length > 0 ? modelData.label : modelData.type) + " · " + modelData.address
                                    }
                                    Text {
                                        Layout.fillWidth: true
                                        color: Theme.textMuted
                                        elide: Text.ElideRight
                                        font.pixelSize: Typography.fontBody
                                        objectName: "deviceLinkRowDetail"
                                        // 输入设备（爪印 / 灵猫）额外显示实例数值模块名，输出链路没有该字段
                                        text: qsTr("型号 %1 · 电量 %2 · 连接序号 %3").arg(modelData.model.length > 0 ? modelData.model : "—").arg(modelData.battery >= 0 ? modelData.battery + "%" : "—").arg(modelData.order) + (modelData.moduleName !== undefined && modelData.moduleName.length > 0 ? qsTr(" · 模块 %1").arg(modelData.moduleName) : "")
                                    }
                                }
                                AppButton {
                                    property string address: modelData.address

                                    Layout.alignment: Qt.AlignVCenter
                                    danger: true
                                    objectName: "deviceLinkDisconnectButton"
                                    text: qsTr("断开")
                                }
                            }
                        }
                    }
                    Text {
                        Layout.fillWidth: true
                        color: Theme.textMuted
                        elide: Text.ElideRight
                        font.pixelSize: Typography.fontBody
                        objectName: "deviceLinkEmpty"
                        text: qsTr("暂无已连接的蓝牙设备")
                        visible: ble.connectedLinks.length === 0
                    }
                }
            }

            // 默认设备：只列在线输出设备，写 app.output.default_device；强度增减下发给默认设备
            GlassCard {
                Layout.fillWidth: true
                objectName: "deviceDefaultCard"
                title: qsTr("默认设备")

                ColumnLayout {
                    spacing: ComponentStyle.groupTitleGap
                    width: parent.width

                    RowLayout {
                        Layout.fillWidth: true
                        spacing: Metrics.spacingMd

                        AppComboBox {
                            Layout.fillWidth: true
                            currentIndex: device.defaultDeviceIndex
                            model: device.outputDevices
                            objectName: "deviceDefaultCombo"
                            textRole: "name"
                            visible: device.outputDevices.length > 0
                        }
                        Text {
                            Layout.fillWidth: true
                            color: Theme.textMuted
                            elide: Text.ElideRight
                            font.pixelSize: Typography.fontBody
                            objectName: "deviceDefaultEmpty"
                            text: qsTr("无在线输出设备")
                            visible: device.outputDevices.length === 0
                        }
                    }
                    Text {
                        Layout.fillWidth: true
                        color: Theme.textMuted
                        elide: Text.ElideRight
                        font.pixelSize: Typography.fontBody
                        objectName: "deviceDefaultRuleText"
                        text: qsTr("评选规则：用户指定优先，否则郊狼 > 负鼠 > 同类型先连接者")
                    }
                    RowLayout {
                        Layout.fillWidth: true
                        spacing: Metrics.spacingMd

                        Text {
                            color: Theme.textSecondary
                            font.pixelSize: Typography.fontBody
                            text: qsTr("强度")
                        }
                        Text {
                            color: Theme.accent
                            font.bold: true
                            font.pixelSize: Typography.fontBody
                            objectName: "deviceDefaultStrengthA"
                            text: "A " + ble.strengthA
                        }
                        AppButton {
                            enabled: ble.connected
                            objectName: "deviceStrengthADecrease"
                            text: "A－"
                        }
                        AppButton {
                            enabled: ble.connected
                            objectName: "deviceStrengthAIncrease"
                            text: "A＋"
                        }
                        Text {
                            color: Theme.accent
                            font.bold: true
                            font.pixelSize: Typography.fontBody
                            objectName: "deviceDefaultStrengthB"
                            text: "B " + ble.strengthB
                        }
                        AppButton {
                            enabled: ble.connected
                            objectName: "deviceStrengthBDecrease"
                            text: "B－"
                        }
                        AppButton {
                            enabled: ble.connected
                            objectName: "deviceStrengthBIncrease"
                            text: "B＋"
                        }
                        Item {
                            Layout.fillWidth: true
                        }
                    }
                    Text {
                        Layout.fillWidth: true
                        color: Theme.textMuted
                        elide: Text.ElideRight
                        font.pixelSize: Typography.fontBody
                        objectName: "deviceDefaultStrengthHint"
                        text: qsTr("强度增减下发给默认设备，未连接设备时点击不产生变化")
                    }
                    Text {
                        Layout.fillWidth: true
                        color: Theme.textMuted
                        elide: Text.ElideRight
                        font.pixelSize: Typography.fontBody
                        objectName: "deviceDefaultStrengthRuleHint"
                        text: qsTr("该强度数值仅当无规则图数据连入通道时生效")
                    }
                }
            }

            // 通道上限与安全上限：先选设备，再分别编辑该设备 A / B 的上限与安全上限
            GlassCard {
                Layout.fillWidth: true
                objectName: "deviceLimitCard"
                title: qsTr("通道上限与安全上限")

                ColumnLayout {
                    spacing: ComponentStyle.groupTitleGap
                    width: parent.width

                    RowLayout {
                        Layout.fillWidth: true
                        spacing: Metrics.spacingMd

                        Text {
                            color: Theme.textSecondary
                            font.pixelSize: Typography.fontBody
                            text: qsTr("设备")
                        }

                        // 目标列表含已记忆设备：设备断开后其上下限仍可查看与编辑（写入不要求在线）
                        AppComboBox {
                            Layout.fillWidth: true
                            model: page.limitTargets
                            objectName: "deviceLimitDeviceCombo"
                            textRole: "name"
                            visible: page.limitTargets.length > 0
                        }
                        Text {
                            Layout.fillWidth: true
                            color: Theme.textMuted
                            elide: Text.ElideRight
                            font.pixelSize: Typography.fontBody
                            objectName: "deviceLimitDeviceEmpty"
                            text: qsTr("无可选设备（无在线输出设备，也没有已记忆的设备）")
                            visible: page.limitTargets.length === 0
                        }
                    }
                    Text {
                        Layout.fillWidth: true
                        color: Theme.textMuted
                        elide: Text.ElideRight
                        font.pixelSize: Typography.fontBody
                        objectName: "deviceLimitAddressText"
                        text: page.limitsAddress.length > 0 ? qsTr("正在编辑 %1 的通道上下限").arg(page.limitsAddress) : qsTr("未选择设备，显示通道回退值")
                    }
                    RowLayout {
                        Layout.fillWidth: true
                        spacing: Metrics.spacingMd

                        Text {
                            color: Theme.textSecondary
                            font.pixelSize: Typography.fontBody
                            text: qsTr("A 通道")
                        }
                        Text {
                            color: Theme.textSecondary
                            font.pixelSize: Typography.fontBody
                            text: qsTr("上限")
                        }
                        AppSpinBox {
                            id: limitASpin

                            editable: true
                            enabled: page.limitsAddress.length > 0
                            from: 0
                            objectName: "deviceLimitA"
                            stepSize: 1
                            to: 200
                        }
                        Text {
                            color: Theme.textSecondary
                            font.pixelSize: Typography.fontBody
                            text: qsTr("安全上限")
                        }
                        AppSpinBox {
                            id: safetyASpin

                            editable: true
                            enabled: page.limitsAddress.length > 0
                            from: 0
                            objectName: "deviceSafetyA"
                            stepSize: 1
                            to: 200
                        }
                        StatusBadge {
                            Layout.alignment: Qt.AlignVCenter
                            level: 0
                            objectName: "deviceLimitFallbackBadgeA"
                            text: qsTr("默认")
                            visible: page.limitsFallbackA
                        }
                        Text {
                            color: Theme.accent
                            elide: Text.ElideRight
                            font.pixelSize: Typography.fontBody
                            objectName: "deviceEffectiveA"
                            text: qsTr("生效 %1").arg(Math.min(limitASpin.value, safetyASpin.value))
                        }
                        Item {
                            Layout.fillWidth: true
                        }
                    }
                    RowLayout {
                        Layout.fillWidth: true
                        spacing: Metrics.spacingMd

                        Text {
                            color: Theme.textSecondary
                            font.pixelSize: Typography.fontBody
                            text: qsTr("B 通道")
                        }
                        Text {
                            color: Theme.textSecondary
                            font.pixelSize: Typography.fontBody
                            text: qsTr("上限")
                        }
                        AppSpinBox {
                            id: limitBSpin

                            editable: true
                            enabled: page.limitsAddress.length > 0
                            from: 0
                            objectName: "deviceLimitB"
                            stepSize: 1
                            to: 200
                        }
                        Text {
                            color: Theme.textSecondary
                            font.pixelSize: Typography.fontBody
                            text: qsTr("安全上限")
                        }
                        AppSpinBox {
                            id: safetyBSpin

                            editable: true
                            enabled: page.limitsAddress.length > 0
                            from: 0
                            objectName: "deviceSafetyB"
                            stepSize: 1
                            to: 200
                        }
                        StatusBadge {
                            Layout.alignment: Qt.AlignVCenter
                            level: 0
                            objectName: "deviceLimitFallbackBadgeB"
                            text: qsTr("默认")
                            visible: page.limitsFallbackB
                        }
                        Text {
                            color: Theme.accent
                            elide: Text.ElideRight
                            font.pixelSize: Typography.fontBody
                            objectName: "deviceEffectiveB"
                            text: qsTr("生效 %1").arg(Math.min(limitBSpin.value, safetyBSpin.value))
                        }
                        Item {
                            Layout.fillWidth: true
                        }
                    }
                    Text {
                        Layout.fillWidth: true
                        color: Theme.textMuted
                        elide: Text.ElideRight
                        font.pixelSize: Typography.fontBody
                        objectName: "deviceLimitHint"
                        text: qsTr("生效值取 min(上限, 安全上限)；未设置过的键沿用 app.channels 通道值与内置默认 200 / 150")
                    }
                }
            }

            // 通道级回退值：每设备上下限里没设置的键回退到这里，再回退内置默认（app.channels.<通道>）
            GlassCard {
                Layout.fillWidth: true
                objectName: "deviceChannelFallbackCard"
                title: qsTr("通道级回退值")

                ColumnLayout {
                    spacing: ComponentStyle.groupTitleGap
                    width: parent.width

                    Text {
                        Layout.fillWidth: true
                        color: Theme.textMuted
                        font.pixelSize: Typography.fontBody
                        objectName: "deviceChannelFallbackHint"
                        text: qsTr("设备未单独设置时使用：上方按设备设置的上下限优先，某台设备缺哪一项就回退到这里的通道值，再回退内置默认 200 / 150；当前生效值仍为 min(上限, 安全上限)。")
                        wrapMode: Text.WordWrap
                    }
                    RowLayout {
                        Layout.fillWidth: true
                        spacing: Metrics.spacingMd

                        Text {
                            color: Theme.textSecondary
                            font.pixelSize: Typography.fontBody
                            text: qsTr("A 通道")
                        }
                        Text {
                            color: Theme.textSecondary
                            font.pixelSize: Typography.fontBody
                            text: qsTr("上限")
                        }
                        AppSpinBox {
                            id: fallbackLimitASpin

                            editable: true
                            from: 0
                            objectName: "deviceChannelLimitA"
                            stepSize: 1
                            to: 200

                            Binding on value {
                                restoreMode: Binding.RestoreNone
                                value: page.channelFallbackLimit("A")
                                when: !fallbackLimitASpin.activeFocus
                            }
                        }
                        Text {
                            color: Theme.textSecondary
                            font.pixelSize: Typography.fontBody
                            text: qsTr("安全上限")
                        }
                        AppSpinBox {
                            id: fallbackSafetyASpin

                            editable: true
                            from: 0
                            objectName: "deviceChannelSafetyA"
                            stepSize: 1
                            to: 200

                            Binding on value {
                                restoreMode: Binding.RestoreNone
                                value: page.channelFallbackSafety("A")
                                when: !fallbackSafetyASpin.activeFocus
                            }
                        }
                        Text {
                            color: Theme.accent
                            elide: Text.ElideRight
                            font.pixelSize: Typography.fontBody
                            objectName: "deviceChannelEffectiveA"
                            text: qsTr("生效 %1").arg(Math.min(fallbackLimitASpin.value, fallbackSafetyASpin.value))
                        }
                        Item {
                            Layout.fillWidth: true
                        }
                    }
                    RowLayout {
                        Layout.fillWidth: true
                        spacing: Metrics.spacingMd

                        Text {
                            color: Theme.textSecondary
                            font.pixelSize: Typography.fontBody
                            text: qsTr("B 通道")
                        }
                        Text {
                            color: Theme.textSecondary
                            font.pixelSize: Typography.fontBody
                            text: qsTr("上限")
                        }
                        AppSpinBox {
                            id: fallbackLimitBSpin

                            editable: true
                            from: 0
                            objectName: "deviceChannelLimitB"
                            stepSize: 1
                            to: 200

                            Binding on value {
                                restoreMode: Binding.RestoreNone
                                value: page.channelFallbackLimit("B")
                                when: !fallbackLimitBSpin.activeFocus
                            }
                        }
                        Text {
                            color: Theme.textSecondary
                            font.pixelSize: Typography.fontBody
                            text: qsTr("安全上限")
                        }
                        AppSpinBox {
                            id: fallbackSafetyBSpin

                            editable: true
                            from: 0
                            objectName: "deviceChannelSafetyB"
                            stepSize: 1
                            to: 200

                            Binding on value {
                                restoreMode: Binding.RestoreNone
                                value: page.channelFallbackSafety("B")
                                when: !fallbackSafetyBSpin.activeFocus
                            }
                        }
                        Text {
                            color: Theme.accent
                            elide: Text.ElideRight
                            font.pixelSize: Typography.fontBody
                            objectName: "deviceChannelEffectiveB"
                            text: qsTr("生效 %1").arg(Math.min(fallbackLimitBSpin.value, fallbackSafetyBSpin.value))
                        }
                        Item {
                            Layout.fillWidth: true
                        }
                    }
                    Text {
                        Layout.fillWidth: true
                        color: Theme.textMuted
                        font.pixelSize: Typography.fontBody
                        objectName: "deviceChannelFallbackWiring"
                        text: qsTr("写入 user.json 的 app.channels.<通道>.{limit, safety}，所有插件共用；事件运行时按它折算强度上限。")
                        wrapMode: Text.WordWrap
                    }
                }
            }
            Item {
                Layout.preferredHeight: Metrics.pageMargin
            }
        }
    }
}
