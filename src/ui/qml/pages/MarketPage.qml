// Copyright (c) 2026 CrimsonSeraph(ltyy.leoyu@gmail.com)
// SPDX-License-Identifier: GPL-3.0-only

import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

// 插件市场：registry 清单驱动的插件安装与更新入口。
Item {
    id: page

    objectName: "marketPage"

    ScrollView {
        id: scrollView

        ScrollBar.vertical.policy: ScrollBar.AsNeeded
        anchors.fill: parent
        clip: true
        contentWidth: availableWidth
        objectName: "marketScrollView"
        padding: Metrics.pageMargin

        ColumnLayout {
            spacing: Metrics.cardSpacing
            width: scrollView.availableWidth

            PageHeader {
                Layout.fillWidth: true
                objectName: "marketHeader"
                subtitle: market.loading ? qsTr("正在获取插件清单…") : qsTr("清单 %1 个插件").arg(market.plugins.length)
                title: qsTr("插件市场")

                AppButton {
                    enabled: !market.loading
                    objectName: "marketRefreshButton"
                    primary: true
                    text: market.loading ? qsTr("刷新中…") : qsTr("刷新清单")
                }
            }
            GlassCard {
                Layout.fillWidth: true
                title: qsTr("插件清单")

                ColumnLayout {
                    spacing: ComponentStyle.groupTitleGap
                    width: parent.width

                    Text {
                        Layout.fillWidth: true
                        color: Theme.textMuted
                        elide: Text.ElideMiddle
                        font.pixelSize: Typography.fontBody
                        objectName: "marketSourceText"
                        text: market.sourceUrl
                    }
                    Text {
                        Layout.fillWidth: true
                        color: Theme.textMuted
                        elide: Text.ElideRight
                        font.pixelSize: Typography.fontBody
                        objectName: "marketUpdatedText"
                        text: market.updatedAt.length > 0 ? qsTr("清单时间 %1").arg(market.updatedAt) : qsTr("尚未获取清单")
                    }
                    Text {
                        Layout.fillWidth: true
                        color: Theme.textSecondary
                        font.pixelSize: Typography.fontBody
                        objectName: "marketLoadingText"
                        text: qsTr("正在获取插件清单…")
                        visible: market.loading
                    }
                    Text {
                        Layout.fillWidth: true
                        color: Theme.danger
                        font.pixelSize: Typography.fontBody
                        objectName: "marketErrorText"
                        text: market.lastError
                        visible: market.lastError.length > 0
                        wrapMode: Text.WordWrap
                    }
                    Text {
                        Layout.fillWidth: true
                        color: Theme.textMuted
                        font.pixelSize: Typography.fontBody
                        objectName: "marketEmptyText"
                        text: qsTr("清单里暂时没有插件，可稍后刷新重试")
                        visible: !market.loading && market.lastError.length === 0 && market.plugins.length === 0
                    }

                    // 与插件中心同一套网格：固定两列、行数不限，卡片各按统一高度顶对齐
                    GridLayout {
                        Layout.fillWidth: true
                        columnSpacing: Metrics.cardSpacing
                        columns: 2
                        objectName: "marketList"
                        rowSpacing: Metrics.cardSpacing

                        Repeater {
                            model: market.plugins

                            delegate: AppCard {
                                // GridLayout 默认把同行单元格拉齐，短卡会被撑出空白
                                Layout.alignment: Qt.AlignTop
                                Layout.fillWidth: true
                                Layout.preferredHeight: ComponentStyle.pluginCardHeight
                                banner: modelData.banner
                                objectName: "marketCard"
                                // 失败原因优先，其次 SDK 不兼容提示，最后是安装状态
                                status: modelData.error.length > 0 ? modelData.error : (modelData.sdkCompatible === false && modelData.sdkWarning.length > 0 ? modelData.sdkWarning : modelData.statusText)
                                subtitle: modelData.description
                                tags: modelData.tags
                                title: modelData.name

                                AppButton {
                                    // 卡片由 Repeater 生成：插件标识写在属性上，由 C++ 侧从 sender 读取
                                    property string pluginId: modelData.id

                                    danger: modelData.status === "update"
                                    enabled: modelData.actionEnabled
                                    objectName: "marketActionButton"
                                    outline: modelData.status === "update"
                                    primary: modelData.status === "install"
                                    text: modelData.actionText
                                }
                                ProgressBar {
                                    id: installProgress

                                    height: Metrics.spacingLg
                                    objectName: "marketProgress"
                                    value: modelData.progress
                                    visible: modelData.status === "installing"
                                    width: Metrics.inputMinWidth

                                    background: Rectangle {
                                        border.color: Theme.border
                                        border.width: Metrics.borderWidth
                                        color: Theme.surfaceAlt
                                        implicitHeight: Metrics.spacingSm
                                        radius: Metrics.radiusXs
                                    }
                                    contentItem: Item {
                                        Rectangle {
                                            color: Theme.accent
                                            height: installProgress.availableHeight
                                            radius: Metrics.radiusXs
                                            width: installProgress.visualPosition * installProgress.availableWidth
                                        }
                                    }
                                }
                            }
                        }
                    }
                }
            }
        }
    }
}
