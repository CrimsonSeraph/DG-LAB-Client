// Copyright (c) 2026 CrimsonSeraph(ltyy.leoyu@gmail.com)
// SPDX-License-Identifier: GPL-3.0-only

import QtQuick
import QtQuick.Layouts

// 通道卡：已挂载模块与直连规则（只读绑定），入口仍在页头的模块管理与规则编辑器。
GlassCard {
    id: root

    property string channel: "A"
    property var modules: []
    property var rules: []

    Accessible.name: root.title

    // 无障碍：整卡作为 Pane 暴露（UIA 与辅助技术能读到卡片范围与标题）
    Accessible.role: Accessible.Pane
    objectName: "dashboardChannel" + root.channel + "Card"
    title: qsTr("通道 %1 · 模块与规则").arg(root.channel)

    // 分组之间用 groupSpacing 分隔，组内保持「小标题 + 留白」，不画内层描边
    Column {
        id: groups

        spacing: ComponentStyle.groupSpacing
        width: parent.width

        Column {
            id: moduleGroup

            spacing: ComponentStyle.groupTitleGap
            width: groups.width

            Text {
                color: Theme.textSecondary
                font.bold: true
                font.pixelSize: Typography.fontBody
                text: qsTr("已挂载模块")
            }
            Text {
                color: Theme.textMuted
                font.pixelSize: Typography.fontBody
                text: qsTr("未挂载模块")
                visible: root.modules.length === 0
                width: moduleGroup.width
            }

            // 条目再多区块高度也有界：限高 + 裁剪 + 滚动，卡片不会被列表撑出可视区
            Flickable {
                id: moduleFlick

                boundsBehavior: Flickable.StopAtBounds
                clip: true
                contentHeight: moduleList.implicitHeight
                contentWidth: width
                height: Math.min(moduleList.implicitHeight, ComponentStyle.panelBlockMaxHeight)
                width: moduleGroup.width

                Column {
                    id: moduleList

                    spacing: Metrics.spacingSm
                    width: moduleFlick.width

                    Repeater {
                        model: root.modules

                        delegate: RowLayout {
                            required property var modelData

                            spacing: Metrics.spacingSm
                            width: moduleList.width

                            Text {
                                Layout.fillWidth: true
                                color: Theme.textSecondary
                                elide: Text.ElideRight
                                font.pixelSize: Typography.fontBody
                                text: modelData.name
                            }
                            Text {
                                color: Theme.textMuted
                                font.pixelSize: Typography.fontBody
                                text: qsTr("%1ms").arg(modelData.periodMs)
                            }
                        }
                    }
                }
            }
        }
        Column {
            id: ruleGroup

            spacing: ComponentStyle.groupTitleGap
            width: groups.width

            Text {
                color: Theme.textSecondary
                font.bold: true
                font.pixelSize: Typography.fontBody
                text: qsTr("规则")
            }
            Text {
                color: Theme.textMuted
                font.pixelSize: Typography.fontBody
                text: qsTr("无直连规则")
                visible: root.rules.length === 0
                width: ruleGroup.width
            }
            Flickable {
                id: ruleFlick

                boundsBehavior: Flickable.StopAtBounds
                clip: true
                contentHeight: ruleList.implicitHeight
                contentWidth: width
                height: Math.min(ruleList.implicitHeight, ComponentStyle.panelBlockMaxHeight)
                width: ruleGroup.width

                Column {
                    id: ruleList

                    spacing: Metrics.spacingSm
                    width: ruleFlick.width

                    Repeater {
                        model: root.rules

                        delegate: RowLayout {
                            required property var modelData

                            spacing: Metrics.spacingSm
                            width: ruleList.width

                            Text {
                                Layout.fillWidth: true
                                color: Theme.textSecondary
                                elide: Text.ElideRight
                                font.pixelSize: Typography.fontBody
                                text: modelData.name
                            }
                            Text {
                                color: Theme.accent
                                font.bold: true
                                font.pixelSize: Typography.fontBody
                                text: modelData.value === undefined || modelData.value === null ? "--" : modelData.value
                            }
                        }
                    }
                }
            }
        }
    }
    Text {
        color: Theme.textMuted
        font.pixelSize: Typography.fontBody
        objectName: "dashboardChannel" + root.channel + "Hint"
        text: qsTr("强度调节与波形选择将在迷你窗与波形设置页提供")
        width: parent.width
        wrapMode: Text.WordWrap
    }
}
