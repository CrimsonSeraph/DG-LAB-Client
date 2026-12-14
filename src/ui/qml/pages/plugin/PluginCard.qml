// Copyright (c) 2026 CrimsonSeraph(ltyy.leoyu@gmail.com)
// SPDX-License-Identifier: GPL-3.0-only

import QtQuick
import QtQuick.Layouts

// 插件卡：AppCard 本体 + 状态行（状态文本 + 启停 / 规则 / 配置）。
Item {
    id: root

    // 头图源交给 C++ 判定：绝对 http(s) URL 直接用，纯文件名走 modulebanner 提供器
    readonly property string bannerSource: {
        if (root.item === null || root.item.banner === undefined || root.item.fileName === undefined) {
            return "";
        }
        return moduleBridge.bannerSource(String(root.item.fileName), String(root.item.banner));
    }
    readonly property int cardGap: Metrics.spacingSm
    readonly property string cardSubtitle: {
        if (root.item === null) {
            return "";
        }
        if (root.item.description !== undefined && String(root.item.description).length > 0) {
            return String(root.item.description);
        }
        return root.item.author === undefined ? "" : String(root.item.author);
    }
    readonly property var cardTags: (root.item !== null && root.item.tags !== undefined) ? root.item.tags : []
    readonly property string cardTitle: root.item === null ? "" : String(root.item.name)
    readonly property bool disabledState: root.item !== null && root.item.state === "disabled"
    readonly property bool enabledState: root.item !== null && root.item.enabled === true
    readonly property bool failedState: root.item !== null && !root.disabledState && (root.item.state === "failed" || (root.item.error !== undefined && root.item.error !== ""))
    readonly property bool hasPathButton: root.pathRequirements.length > 1
    readonly property bool hasPathField: root.pathRequirements.length === 1
    // C++ 侧按插件标识写回：该插件已有 config/rules/plugin_<标识>.json 时按钮显示「编辑规则」
    property bool hasRuleGraph: false
    property var item: null
    // 侧车 requires.paths：单路径直接内嵌输入框，多路径走编辑对话框
    readonly property var pathRequirements: {
        const _modules = moduleBridge.modules;
        if (root.item === null || root.item.fileName === undefined) {
            return [];
        }
        return moduleBridge.pluginPathRequirements(String(root.item.fileName));
    }
    property bool selected: false
    readonly property color stateColor: (root.failedState || root.disabledState) ? Theme.danger : (root.enabledState ? Theme.success : Theme.textMuted)
    readonly property string stateText: root.disabledState ? (root.item.error !== undefined && root.item.error !== "" ? String(root.item.error) : qsTr("已禁用")) : (root.failedState ? qsTr("加载失败") : (root.enabledState ? qsTr("运行中") : qsTr("未启用")))

    signal openDetail
    signal toggleEnabled

    Accessible.name: root.cardTitle

    // 无障碍：整卡作为 Pane 暴露（辅助技术与 UIA 能读到卡片范围与标题），内部按钮仍各自独立可读
    Accessible.role: Accessible.Pane
    // 统一高度令牌：插件中心网格里所有卡片同高，有无头图
    implicitHeight: ComponentStyle.pluginCardHeight + (root.hasPathField || root.hasPathButton ? pathRow.height + root.cardGap : 0)
    implicitWidth: Metrics.navWidth + Metrics.spacing3xl * 2

    Item {
        id: cardShell

        anchors.bottom: pathRow.top
        anchors.bottomMargin: root.cardGap
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.top: parent.top

        AppCard {
            id: cardBody

            anchors.fill: parent
            banner: root.bannerSource
            subtitle: root.cardSubtitle
            tags: root.cardTags
            title: root.cardTitle
        }
        Rectangle {
            anchors.fill: parent
            anchors.margins: -Metrics.borderWidth
            border.color: Theme.accent
            border.width: Metrics.focusRingWidth
            color: Theme.transparentFill
            radius: Metrics.cardRadius + Metrics.borderWidth
            visible: root.selected
        }
        MouseArea {
            anchors.fill: parent
            cursorShape: Qt.PointingHandCursor

            onClicked: root.openDetail()
        }
    }
    Item {
        id: pathRow

        anchors.bottom: statusRow.top
        anchors.bottomMargin: visible ? root.cardGap : 0
        anchors.left: parent.left
        anchors.right: parent.right
        height: visible ? Math.max(pathField.implicitHeight, pathEditButton.implicitHeight) : 0
        visible: root.hasPathField || root.hasPathButton

        PluginPathField {
            id: pathField

            anchors.left: parent.left
            anchors.right: parent.right
            fileName: root.item === null ? "" : String(root.item.fileName)
            label: root.pathRequirements.length > 0 ? String(root.pathRequirements[0].label) : ""
            pathId: root.pathRequirements.length > 0 ? String(root.pathRequirements[0].id) : ""
            value: root.pathRequirements.length > 0 ? String(root.pathRequirements[0].value) : ""
            visible: root.hasPathField
        }
        AppButton {
            id: pathEditButton

            anchors.right: parent.right
            objectName: "pluginPathsEditButton"
            text: qsTr("编辑插件所需文件路径")
            visible: root.hasPathButton

            onClicked: pathsDialog.open()
        }
    }
    Item {
        id: statusRow

        anchors.bottom: parent.bottom
        anchors.left: parent.left
        anchors.right: parent.right
        height: actions.implicitHeight
        implicitHeight: actions.implicitHeight

        Text {
            anchors.left: parent.left
            anchors.right: actions.left
            anchors.rightMargin: Metrics.spacingMd
            anchors.verticalCenter: parent.verticalCenter
            color: root.stateColor
            elide: Text.ElideRight
            font.pixelSize: Typography.fontBody
            text: root.stateText
        }
        Row {
            id: actions

            anchors.right: parent.right
            anchors.verticalCenter: parent.verticalCenter
            spacing: Metrics.spacingMd

            AppButton {
                text: root.enabledState ? qsTr("停用") : qsTr("启用")

                onClicked: root.toggleEnabled()
            }

            // 规则入口：只有已启用插件显示；没有规则文件时是「创建规则」，已有则「编辑规则」
            AppButton {
                id: ruleEntryButton

                // 下面两个属性由 C++ 侧点击时读取（sender 的属性），用于定位插件图并写日志
                property string pluginModule: root.item === null || root.item.moduleName === undefined ? "" : String(root.item.moduleName)
                property bool ruleGraphExists: root.hasRuleGraph

                objectName: "pluginRuleEntryButton"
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
                primary: true
                text: qsTr("配置")

                onClicked: root.openDetail()
            }
        }
    }
    PluginPathsDialog {
        id: pathsDialog

        fileName: root.item === null ? "" : String(root.item.fileName)
        requirements: root.pathRequirements
    }
}
