// Copyright (c) 2026 CrimsonSeraph(ltyy.leoyu@gmail.com)
// SPDX-License-Identifier: GPL-3.0-only

import QtQuick
import QtQuick.Layouts

// 单通道波形卡：当前绑定波形的强度曲线 + 强度/上限，正在下发时显示帧序号。
// 曲线取 home.waveDisplayA/B：通道未启用为整条静态预览，启用后为按理论相位滚动的实时窗口
GlassCard {
    id: root

    readonly property var amplitudes: (root.channel === "B") ? home.waveDisplayB : home.waveDisplayA
    readonly property bool bound: root.waveName.length > 0

    // 卡片渲染的通道（"A" / "B"）：取数与 objectName 都按它派生
    property string channel: "A"
    readonly property int frame: (root.channel === "B") ? home.waveFrameB : home.waveFrameA
    readonly property int frames: (root.channel === "B") ? home.waveFramesB : home.waveFramesA
    readonly property int limit: (root.channel === "B") ? home.limitB : home.limitA
    readonly property bool sending: (root.channel === "B") ? home.waveSendingB : home.waveSendingA
    readonly property int strength: (root.channel === "B") ? home.strengthB : home.strengthA
    readonly property int waveMax: (root.channel === "B") ? home.waveDisplayMaxB : home.waveDisplayMaxA
    readonly property string waveName: {
        const name = (root.channel === "B") ? waveBridge.currentB : waveBridge.currentA;
        return (name === undefined || name === null) ? "" : String(name);
    }

    Accessible.name: root.title

    // 无障碍：整卡作为 Pane 暴露（UIA 与辅助技术能读到卡片范围与标题）
    Accessible.role: Accessible.Pane
    objectName: "dashboardWaveCard" + root.channel
    title: qsTr("通道 %1 波形").arg(root.channel)

    Text {
        color: Theme.textMuted
        elide: Text.ElideRight
        font.pixelSize: Typography.fontBody
        objectName: "dashboardWaveName" + root.channel
        text: root.waveName
        visible: root.bound
        width: parent.width
    }
    Item {
        height: ComponentStyle.wavePreviewHeight
        width: parent.width

        AppSparkline {
            anchors.fill: parent
            maxValue: root.waveMax
            objectName: "dashboardWaveSparkline" + root.channel
            points: root.amplitudes
            showAxisLabels: true
            visible: root.bound
        }
        Text {
            anchors.centerIn: parent
            color: Theme.textMuted
            font.pixelSize: Typography.fontBody
            objectName: "dashboardWaveEmpty" + root.channel
            text: qsTr("未绑定波形")
            visible: !root.bound
        }
    }
    Text {
        color: Theme.success
        elide: Text.ElideRight
        font.pixelSize: Typography.fontBody
        objectName: "dashboardWaveSending" + root.channel
        text: qsTr("正在下发 · 第 %1/%2 帧").arg(root.frame).arg(root.frames)
        visible: root.sending
        width: parent.width
    }
    Text {
        color: Theme.textSecondary
        elide: Text.ElideRight
        font.pixelSize: Typography.fontBody
        objectName: "dashboardWaveStrength" + root.channel
        text: qsTr("强度 %1 / 上限 %2").arg(root.strength).arg(root.limit)
        width: parent.width
    }
    Text {
        color: Theme.textMuted
        font.pixelSize: Typography.fontBody
        objectName: "dashboardWaveHint"
        text: qsTr("通道启用时按理论播放相位滚动，右端为当前播放位置；未启用时为静态预览")
        width: parent.width
        wrapMode: Text.WordWrap
    }
}
