// Copyright (c) 2026 CrimsonSeraph(ltyy.leoyu@gmail.com)
// SPDX-License-Identifier: GPL-3.0-only

import QtQuick
import QtQuick.Layouts

// 设备状态卡：连接状态 + 中转地址 + A/B 通道强度与上限（只读）+ 通道启停。
GlassCard {
    id: root

    readonly property int appCount: device.appClientCount

    // 连接状态统一口径：蓝牙已连接链路数（多台累加）+ APP 在线客户端数（来源 device.appClientCount）
    readonly property int bleCount: ble.connectedLinkCount
    readonly property int connectionCount: bleCount + appCount

    objectName: "dashboardDeviceCard"
    title: qsTr("设备状态")

    RowLayout {
        spacing: Metrics.spacingMd
        width: parent.width

        Rectangle {
            Layout.alignment: Qt.AlignTop
            color: root.connectionCount > 0 ? Theme.success : Theme.textMuted
            implicitHeight: Metrics.spacingMd
            implicitWidth: Metrics.spacingMd
            objectName: "dashboardDeviceDot"
            radius: width / 2
        }
        ColumnLayout {
            Layout.fillWidth: true
            Layout.preferredWidth: 0
            spacing: Metrics.spacing2xs

            Text {
                Layout.fillWidth: true
                color: Theme.textPrimary
                elide: Text.ElideRight
                font.bold: true
                font.pixelSize: Typography.fontSubtitle
                objectName: "dashboardDeviceName"
                text: root.connectionCount > 0 ? qsTr("已连接设备 ×%1").arg(root.connectionCount) : qsTr("未连接设备")
            }
            Text {
                Layout.fillWidth: true
                color: root.bleCount > 0 ? Theme.success : Theme.textMuted
                elide: Text.ElideRight
                font.pixelSize: Typography.fontBody
                objectName: "dashboardDeviceState"
                // 与状态栏、左下角面板同一句文案：蓝牙链路条数为累加值，多台在线时逐台计入
                text: root.bleCount > 0 ? qsTr("蓝牙链路 %1 条").arg(root.bleCount) : qsTr("蓝牙未连接")
            }
            Text {
                Layout.fillWidth: true
                color: root.appCount > 0 ? Theme.success : Theme.textMuted
                elide: Text.ElideRight
                font.pixelSize: Typography.fontBody
                objectName: "dashboardDeviceAppState"
                text: root.appCount > 0 ? qsTr("App 已连接 ×%1").arg(root.appCount) : qsTr("App 未连接")
            }
            Text {
                Layout.fillWidth: true
                color: Theme.textMuted
                elide: Text.ElideRight
                font.pixelSize: Typography.fontBody
                objectName: "dashboardDeviceBleName"
                text: ble.deviceName
                visible: ble.connected && ble.deviceName !== ""
            }
        }
        StatusBadge {
            Layout.alignment: Qt.AlignVCenter
            level: device.outputReady ? 1 : 2
            objectName: "dashboardOutputBadge"
            text: device.outputReady ? qsTr("输出可用") : qsTr("无可用输出")
        }
    }

    // 默认设备：只列在线输出设备（郊狼 / 负鼠等有输出能力的型号）
    RowLayout {
        spacing: Metrics.spacingMd
        width: parent.width

        Text {
            color: Theme.textSecondary
            font.pixelSize: Typography.fontBody
            text: qsTr("默认设备")
        }
        AppComboBox {
            Layout.fillWidth: true
            Layout.preferredWidth: 0
            currentIndex: home.defaultDeviceIndex
            model: home.outputDevices
            objectName: "homeDefaultDeviceCombo"
            textRole: "name"
            visible: home.outputDevices.length > 0
        }
        Text {
            color: Theme.textMuted
            font.pixelSize: Typography.fontBody
            objectName: "homeDefaultDeviceEmpty"
            text: qsTr("无在线输出设备")
            visible: home.outputDevices.length === 0
        }
    }
    Text {
        color: Theme.textMuted
        elide: Text.ElideRight
        font.pixelSize: Typography.fontBody
        objectName: "dashboardRelayState"
        text: qsTr("中转 %1 · %2:%3").arg(device.connected ? qsTr("已连接") : qsTr("未启动")).arg(device.ip).arg(device.port)
        width: parent.width
    }
    DashboardChannelRow {
        channel: "A"
        limit: home.limitA
        running: home.runningA
        state: home.channelAState
        strength: home.strengthA
    }
    DashboardChannelRow {
        channel: "B"
        limit: home.limitB
        running: home.runningB
        state: home.channelBState
        strength: home.strengthB
    }
}
