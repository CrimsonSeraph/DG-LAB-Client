// Copyright (c) 2026 CrimsonSeraph(ltyy.leoyu@gmail.com)
// SPDX-License-Identifier: GPL-3.0-only

import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

// 插件详情：返回入口 + 头图区 + 两个页签（触发事件 / 数值）。
// 通道上限与安全上限属于通道级回退值，入口在设备管理页，本页不再暴露。
Item {
    id: root

    property int activeTab: 0
    // 头图遮罩不透明度：压暗图片左侧，保证叠在上面的文字可读
    readonly property real bannerScrimOpacity: 0.9
    // 头图源与插件卡同一口径：绝对 http(s) URL 直接用，纯文件名走 modulebanner 提供器
    readonly property string bannerSource: {
        if (root.item === null || root.item.banner === undefined || root.item.fileName === undefined) {
            return "";
        }
        return moduleBridge.bannerSource(String(root.item.fileName), String(root.item.banner));
    }
    readonly property bool disabledState: root.item !== null && root.item.state === "disabled"
    readonly property bool enabledState: root.item !== null && root.item.enabled === true
    property var eventsItem: null
    // 与插件卡同一份数据（pluginCenterPage.ruleGraphPlugins）派生：该插件已有规则图文件时为真
    property bool hasRuleGraph: false
    property var item: null
    readonly property string moduleName: (root.item !== null && root.item.moduleName !== undefined) ? String(root.item.moduleName) : ""
    // 侧车 requires.paths：单路径直接内嵌输入框，多路径走编辑对话框
    readonly property var pathRequirements: {
        const _modules = moduleBridge.modules;
        if (root.item === null || root.item.fileName === undefined) {
            return [];
        }
        return moduleBridge.pluginPathRequirements(String(root.item.fileName));
    }
    // 选中插件已注册的数值项，由 C++ 侧 selectModule 后的刷新驱动
    readonly property var valueList: moduleBridge.selectedValues

    signal back

    // 数值查询周期文本，未注册周期时显示为空
    function periodText(entry) {
        if (entry === null || entry.periodText === undefined || entry.periodText === null) {
            return "";
        }
        return String(entry.periodText);
    }

    // 数值上下限：未配置的一端显示破折号，不按 0 处理
    function rangeText(entry) {
        if (entry === null) {
            return qsTr("范围未知");
        }
        const hasMin = entry.min !== undefined && entry.min !== null;
        const hasMax = entry.max !== undefined && entry.max !== null;
        if (!hasMin && !hasMax) {
            return qsTr("范围未知");
        }
        return (hasMin ? String(entry.min) : "—") + " ~ " + (hasMax ? String(entry.max) : "—");
    }

    // 数值当前值：尚未上报时给占位符，不用 0 冒充
    function valueText(entry) {
        if (entry === null || entry.value === undefined || entry.value === null) {
            return qsTr("暂无");
        }
        return String(entry.value);
    }

    objectName: "pluginDetail"

    ColumnLayout {
        anchors.fill: parent
        spacing: Metrics.cardSpacing

        RowLayout {
            Layout.fillWidth: true
            spacing: Metrics.spacingMd

            AppButton {
                text: qsTr("← 返回")

                onClicked: root.back()
            }
            Item {
                Layout.fillWidth: true
            }
        }

        // 头图区：头图铺满并按需裁切，无图或加载失败时保持 surfaceAlt 铺底
        Rectangle {
            Layout.fillWidth: true
            border.color: Theme.border
            border.width: Metrics.borderWidth
            clip: true
            color: Theme.surfaceAlt
            implicitHeight: headerColumn.implicitHeight + Metrics.spacing3xl * 2
            radius: Metrics.cardRadius

            // 头图：加载完成前与失败时都不显示，避免出现破图
            Image {
                id: headerBanner

                anchors.fill: parent
                asynchronous: true
                cache: true
                fillMode: Image.PreserveAspectCrop
                source: root.bannerSource
                visible: root.bannerSource.length > 0 && status === Image.Ready
            }

            // 头图上的水平渐变遮罩：保证左侧标题与副标题在任意图片上仍可读
            Rectangle {
                anchors.fill: parent
                opacity: root.bannerScrimOpacity
                visible: headerBanner.visible

                gradient: Gradient {
                    orientation: Gradient.Horizontal

                    GradientStop {
                        color: Theme.windowBg
                        position: 0.0
                    }
                    GradientStop {
                        color: Theme.windowBg
                        position: 0.6
                    }
                    GradientStop {
                        color: Theme.transparentFill
                        position: 1.0
                    }
                }
            }
            ColumnLayout {
                id: headerColumn

                anchors.left: parent.left
                anchors.leftMargin: Metrics.spacing2xl
                anchors.right: headerActions.left
                anchors.rightMargin: Metrics.spacing2xl
                anchors.verticalCenter: parent.verticalCenter
                spacing: Metrics.spacingMd

                Text {
                    Layout.fillWidth: true
                    color: Theme.textPrimary
                    elide: Text.ElideRight
                    font.bold: true
                    font.pixelSize: Typography.fontDisplay
                    text: root.item === null ? "" : String(root.item.name)
                }
                RowLayout {
                    Layout.fillWidth: true
                    spacing: Metrics.spacingSm

                    Rectangle {
                        color: root.enabledState ? Theme.success : Theme.textMuted
                        height: Metrics.spacingSm
                        radius: width / 2
                        width: Metrics.spacingSm
                    }
                    Text {
                        color: root.enabledState ? Theme.success : (root.disabledState ? Theme.danger : Theme.textMuted)
                        font.pixelSize: Typography.fontBody
                        text: root.enabledState ? qsTr("运行中") : (root.disabledState ? qsTr("已禁用") : qsTr("未启用"))
                    }
                    Text {
                        color: Theme.textMuted
                        elide: Text.ElideRight
                        font.pixelSize: Typography.fontBody
                        text: visible ? qsTr("v%1").arg(String(root.item.version)) : ""
                        visible: root.item !== null && root.item.version !== undefined && String(root.item.version).length > 0
                    }
                }
                Text {
                    Layout.fillWidth: true
                    color: Theme.textSecondary
                    font.pixelSize: Typography.fontBody
                    text: (root.item === null || root.item.description === undefined) ? "" : String(root.item.description)
                    visible: text.length > 0
                    wrapMode: Text.WordWrap
                }
            }
            RowLayout {
                id: headerActions

                anchors.right: parent.right
                anchors.rightMargin: Metrics.spacing2xl
                anchors.verticalCenter: parent.verticalCenter
                spacing: Metrics.spacingMd

                // 规则入口：口径与插件卡一致
                AppButton {
                    id: ruleEntryButton

                    // 下面两个属性由 C++ 侧点击时读取（sender 的属性），用于定位插件图并写日志
                    property string pluginModule: root.moduleName
                    property bool ruleGraphExists: root.hasRuleGraph

                    objectName: "pluginDetailRuleEntryButton"
                    text: root.hasRuleGraph ? qsTr("编辑规则") : qsTr("创建规则")
                    visible: root.enabledState

                    // 图标 + 文案：创建用加号（f067），编辑用钢笔（f304），颜色只取令牌
                    contentItem: RowLayout {
                        spacing: Metrics.spacingXs

                        AppIcon {
                            color: Theme.textPrimary
                            icon: ruleEntryButton.ruleGraphExists ? "f304" : "f067"
                            size: Typography.fontBody
                        }
                        Text {
                            color: Theme.textPrimary
                            elide: Text.ElideRight
                            font.pixelSize: Typography.fontBody
                            text: ruleEntryButton.text
                            verticalAlignment: Text.AlignVCenter
                        }
                    }
                }
                AppButton {
                    danger: root.enabledState
                    text: root.enabledState ? qsTr("停用插件") : qsTr("启用插件")

                    onClicked: moduleBridge.togglePlugin(String(root.item.fileName))
                }
            }
        }
        Text {
            Layout.fillWidth: true
            color: Theme.danger
            font.pixelSize: Typography.fontBody
            text: root.item !== null && root.item.error !== undefined ? String(root.item.error) : ""
            visible: text.length > 0
            wrapMode: Text.WordWrap
        }
        // 插件所需外部程序路径：单路径直接内嵌，多路径走编辑对话框
        RowLayout {
            Layout.fillWidth: true
            spacing: Metrics.spacingMd
            visible: root.pathRequirements.length > 0

            PluginPathField {
                Layout.fillWidth: true
                fileName: root.item === null ? "" : String(root.item.fileName)
                label: root.pathRequirements.length > 0 ? String(root.pathRequirements[0].label) : ""
                pathId: root.pathRequirements.length > 0 ? String(root.pathRequirements[0].id) : ""
                value: root.pathRequirements.length > 0 ? String(root.pathRequirements[0].value) : ""
                visible: root.pathRequirements.length === 1
            }
            AppButton {
                Layout.leftMargin: root.pathRequirements.length === 1 ? 0 : 0
                objectName: "pluginDetailPathsEditButton"
                text: qsTr("编辑插件所需文件路径")
                visible: root.pathRequirements.length > 1

                onClicked: detailPathsDialog.open()
            }
        }
        AppTabs {
            Layout.fillWidth: true
            currentIndex: root.activeTab
            model: [qsTr("触发事件"), qsTr("数值")]

            onTabClicked: function (index) {
                root.activeTab = index;
            }
        }
        EventMappingPanel {
            Layout.fillHeight: true
            Layout.fillWidth: true
            item: root.eventsItem
            visible: root.activeTab === 0
        }

        // 数值页签：列出选中插件已注册的数值项与当前值，空态给明确文案
        Flickable {
            Layout.fillHeight: true
            Layout.fillWidth: true
            boundsBehavior: Flickable.StopAtBounds
            clip: true
            contentHeight: valueColumn.implicitHeight
            contentWidth: width
            objectName: "pluginValuesPanel"
            visible: root.activeTab === 1

            // 竖向滚动条：长数值列表（12 项）在可视区外仍有可滚动提示，句柄常驻可见
            ScrollBar.vertical: ScrollBar {
                id: valuesScrollBar

                objectName: "pluginValuesScrollBar"
                padding: 0
                policy: ScrollBar.AsNeeded
                width: Metrics.spacingSm

                contentItem: Rectangle {
                    color: valuesScrollBar.pressed ? Theme.accent : Theme.textSecondary
                    implicitHeight: Metrics.spacingXs
                    implicitWidth: Metrics.spacingXs
                    radius: Metrics.radiusXs
                }
            }

            Column {
                id: valueColumn

                spacing: Metrics.spacingSm
                width: parent.width

                Text {
                    color: Theme.textSecondary
                    elide: Text.ElideRight
                    font.pixelSize: Typography.fontBody
                    text: qsTr("%1 · 已注册 %2 个数值").arg(moduleBridge.selectedDisplayName).arg(root.valueList.length)
                    visible: root.valueList.length > 0
                    width: valueColumn.width
                }
                Repeater {
                    model: root.valueList

                    delegate: Rectangle {
                        required property var modelData

                        border.color: Theme.divider
                        border.width: Metrics.borderWidth
                        color: Theme.surfaceAlt
                        implicitHeight: valueRow.implicitHeight + Metrics.spacingMd * 2
                        radius: Metrics.radiusSm
                        width: valueColumn.width

                        RowLayout {
                            id: valueRow

                            anchors.left: parent.left
                            anchors.margins: Metrics.spacingMd
                            anchors.right: parent.right
                            anchors.verticalCenter: parent.verticalCenter
                            spacing: Metrics.spacingMd

                            ColumnLayout {
                                Layout.fillWidth: true
                                Layout.preferredWidth: 0
                                spacing: Metrics.spacingXs

                                Text {
                                    Layout.fillWidth: true
                                    color: Theme.textPrimary
                                    elide: Text.ElideRight
                                    font.pixelSize: Typography.fontBody
                                    text: String(modelData.name)
                                }
                                Text {
                                    Layout.fillWidth: true
                                    color: Theme.textMuted
                                    elide: Text.ElideRight
                                    font.pixelSize: Typography.fontBody
                                    text: String(modelData.id)
                                }
                            }
                            Text {
                                color: Theme.accent
                                font.bold: true
                                font.pixelSize: Typography.fontSubtitle
                                text: root.valueText(modelData)
                            }
                            Text {
                                color: Theme.textMuted
                                font.pixelSize: Typography.fontBody
                                text: root.rangeText(modelData)
                            }
                            Text {
                                Layout.preferredWidth: Metrics.navWidth
                                color: Theme.textSecondary
                                font.pixelSize: Typography.fontBody
                                horizontalAlignment: Text.AlignRight
                                text: root.periodText(modelData)
                            }
                        }
                    }
                }
                Rectangle {
                    border.color: Theme.divider
                    border.width: Metrics.borderWidth
                    color: Theme.surfaceAlt
                    implicitHeight: valueEmptyColumn.implicitHeight + Metrics.cardPadding * 2
                    objectName: "pluginValuesEmpty"
                    radius: Metrics.radiusSm
                    visible: root.valueList.length === 0
                    width: valueColumn.width

                    ColumnLayout {
                        id: valueEmptyColumn

                        anchors.left: parent.left
                        anchors.margins: Metrics.cardPadding
                        anchors.right: parent.right
                        anchors.verticalCenter: parent.verticalCenter
                        spacing: Metrics.spacingSm

                        Text {
                            Layout.fillWidth: true
                            color: Theme.textSecondary
                            font.pixelSize: Typography.fontSubtitle
                            horizontalAlignment: Text.AlignHCenter
                            text: qsTr("该插件尚未注册数值")
                        }
                        Text {
                            Layout.fillWidth: true
                            color: Theme.textMuted
                            font.pixelSize: Typography.fontBody
                            horizontalAlignment: Text.AlignHCenter
                            text: qsTr("启用插件并由数据源上报后，这里会逐项列出数值名称、当前值与查询周期。")
                            wrapMode: Text.WordWrap
                        }
                    }
                }
            }
        }
    }
    PluginPathsDialog {
        id: detailPathsDialog

        fileName: root.item === null ? "" : String(root.item.fileName)
        requirements: root.pathRequirements
    }
}
