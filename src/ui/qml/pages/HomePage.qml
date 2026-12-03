// Copyright (c) 2026 CrimsonSeraph(ltyy.leoyu@gmail.com)
// SPDX-License-Identifier: GPL-3.0-only

import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

// 主页看板：设备状态、通道与波形逐行配对，已启用插件与近期触发在同行右侧滚动。
// 窄窗口整体退化为单列，单列时等高约束自然失效（行内只有一个孩子）。
Item {
    id: page

    // 页面索引与 AppBridge::Page 一致（与 MainWindow 的页面常量同源）
    readonly property int pagePluginCenter: 4

    // 内容区宽度 = 窗口宽度 - 导航栏宽度，导航栏按窄态取值即可反推窗口临界宽度
    readonly property bool singleColumn: page.width < Responsive.compactNavWidth - Metrics.navWidthCompact

    objectName: "homePage"

    ScrollView {
        id: pageScroll

        ScrollBar.vertical.policy: ScrollBar.AsNeeded
        anchors.fill: parent
        clip: true
        contentWidth: availableWidth
        objectName: "homeScrollView"
        padding: Metrics.pageMargin

        ColumnLayout {
            spacing: Metrics.cardSpacing
            width: pageScroll.availableWidth

            PageHeader {
                Layout.fillWidth: true
                subtitle: (device.outputReady ? qsTr("输出可用") : qsTr("输出不可用")) + " · " + (ble.connected ? qsTr("蓝牙已连接") : qsTr("蓝牙未连接")) + " · " + (home.channelAState === "idle" && home.channelBState === "idle" ? qsTr("通道空闲") : qsTr("通道运行中"))
                title: qsTr("主页")

                // 操作区从左到右：迷你窗入口（打开无边框置顶小窗）、规则编辑器
                AppButton {
                    objectName: "homeMiniWindowEntryButton"
                    text: qsTr("迷你窗")
                }
                AppButton {
                    objectName: "homeRuleEditorButton"
                    text: qsTr("规则编辑器")
                }
            }

            // 看板栅格：两列时按「设备 | 插件+触发」「通道 A | A 波形」「通道 B | B 波形」逐行排列
            // 不会出现「左边卡高、右边卡矮一截」；单列时行内只有一个孩子，格高即它的期望高度
            GridLayout {
                Layout.fillWidth: true
                columnSpacing: Metrics.cardSpacing
                columns: page.singleColumn ? 1 : 2
                objectName: "homeDashboardGrid"
                rowSpacing: Metrics.cardSpacing

                // 第一行左：设备状态卡
                DashboardDeviceCard {
                    Accessible.name: qsTr("设备状态")
                    // 无障碍：卡容器本身没有 a11y 角色，在实例上补 Pane 与标题（UIA / 读屏可读到整卡范围）
                    Accessible.role: Accessible.Pane
                    Layout.fillHeight: true
                    Layout.fillWidth: true
                    Layout.preferredWidth: 0
                }

                // 第一行右：已启用插件 + 近期触发纵向排列，高度跟随同行的设备状态卡
                Flickable {
                    id: rightStack

                    Accessible.name: qsTr("已启用插件与近期触发")
                    // 无障碍：整块右列作为 Pane 暴露（UIA / 读屏能读到这块区域与标题）
                    Accessible.role: Accessible.Pane
                    Layout.fillHeight: !page.singleColumn
                    Layout.fillWidth: true
                    // 两列时不给期望高度，行高完全由设备状态卡决定；单列时没有同行伙伴，按内容自然高度
                    Layout.preferredHeight: page.singleColumn ? rightStackContent.implicitHeight : 0
                    Layout.preferredWidth: 0
                    boundsBehavior: Flickable.StopAtBounds
                    clip: true
                    // 内容不足一屏时按可视高度铺满（卡片内部的空白由下方 fillHeight 分配到近期触发卡）
                    contentHeight: Math.max(rightStackContent.implicitHeight, rightStack.height)
                    contentWidth: width
                    objectName: "homeDashboardRightStack"

                    ScrollBar.vertical: ScrollBar {
                        id: rightStackBar

                        padding: 0

                        // 只在内容确实高出可视区时出现：单列时高度按内容给足，不该留下一条空滚动条
                        policy: rightStack.contentHeight > rightStack.height ? ScrollBar.AsNeeded : ScrollBar.AlwaysOff
                        width: Metrics.spacingSm

                        contentItem: Rectangle {
                            color: rightStackBar.pressed ? Theme.accent : Theme.textSecondary
                            implicitHeight: Metrics.spacingXs
                            implicitWidth: Metrics.spacingXs
                            radius: Metrics.radiusXs
                        }
                    }

                    ColumnLayout {
                        id: rightStackContent

                        // 与 contentHeight 同一口径：内容短于可视区时撑到可视高度
                        height: Math.max(implicitHeight, rightStack.height)
                        spacing: Metrics.cardSpacing
                        width: rightStack.width

                        DashboardPluginCard {
                            Layout.fillWidth: true
                            pluginCenterPage: page.pagePluginCenter
                        }
                        DashboardTriggerFeed {
                            Layout.fillHeight: true
                            Layout.fillWidth: true
                        }
                    }
                }

                // 第二行：通道 A 卡与其波形卡同行，两张卡都拉满格高（较高的一张决定行高）
                DashboardChannelCard {
                    Layout.fillHeight: true
                    Layout.fillWidth: true
                    Layout.preferredWidth: 0
                    channel: "A"
                    modules: home.modulesA
                    rules: home.rulesA
                }
                DashboardWaveCard {
                    Layout.fillHeight: true
                    Layout.fillWidth: true
                    Layout.preferredWidth: 0
                    channel: "A"
                }

                // 第三行：通道 B 卡与其波形卡同行，同上
                DashboardChannelCard {
                    Layout.fillHeight: true
                    Layout.fillWidth: true
                    Layout.preferredWidth: 0
                    channel: "B"
                    modules: home.modulesB
                    rules: home.rulesB
                }
                DashboardWaveCard {
                    Layout.fillHeight: true
                    Layout.fillWidth: true
                    Layout.preferredWidth: 0
                    channel: "B"
                }
            }
        }
    }
}
