// Copyright (c) 2026 CrimsonSeraph(ltyy.leoyu@gmail.com)
// SPDX-License-Identifier: GPL-3.0-only

import QtQuick
import QtQuick.Layouts

// 通道状态行：通道名 + 状态徽标 + 强度/上限（只读）+ 启停按钮。
// 强度只读展示，增减与波形选择已不在主页。
RowLayout {
    id: root

    property string channel: "A"
    property int limit: 200
    property bool running: false
    // 通道输出状态（home.channelAState / channelBState）
    property string state: "idle"
    readonly property int statusLevel: root.state === "running" ? 1 : (root.state === "runningNoOutput" ? 3 : 0)
    readonly property string statusText: root.state === "running" ? qsTr("运行中") : (root.state === "runningNoOutput" ? qsTr("无输出") : qsTr("未运行"))
    property int strength: 0

    spacing: Metrics.spacingMd
    width: parent ? parent.width : implicitWidth

    Text {
        Layout.alignment: Qt.AlignVCenter
        color: Theme.textPrimary
        font.bold: true
        font.pixelSize: Typography.fontSubtitle
        objectName: "dashboardChannel" + root.channel + "Name"
        text: qsTr("通道 %1").arg(root.channel)
    }
    StatusBadge {
        Layout.alignment: Qt.AlignVCenter
        level: root.statusLevel
        objectName: "dashboardChannel" + root.channel + "Badge"
        text: root.statusText
    }
    Text {
        Layout.alignment: Qt.AlignVCenter
        Layout.fillWidth: true
        color: Theme.textSecondary
        elide: Text.ElideRight
        font.pixelSize: Typography.fontBody
        horizontalAlignment: Text.AlignRight
        text: qsTr("强度 %1 / 上限 %2").arg(root.strength).arg(root.limit)
    }
    AppButton {
        danger: root.running
        objectName: "channel" + root.channel + "StartButton"
        outline: root.running
        // 运行态用危险色描边而不是实心填充：卡头右侧的状态徽标才是视觉重心
        primary: !root.running
        text: root.running ? qsTr("关闭通道") : qsTr("启动通道")
    }
}
