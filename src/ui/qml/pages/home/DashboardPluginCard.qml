// Copyright (c) 2026 CrimsonSeraph(ltyy.leoyu@gmail.com)
// SPDX-License-Identifier: GPL-3.0-only

import QtQuick
import QtQuick.Layouts

// 已启用插件卡：数量 + 列表（名称 / 加载状态），点击条目直达该插件详情。
// 数据取 moduleBridge.modules 中 kind 为 plugin 且 enabled 的项。
GlassCard {
    id: root

    // 插件中心的页面索引（AppBridge::Page，由页面注入）：插件文件名缺失时退化为只切页
    property int pluginCenterPage: 0
    readonly property var plugins: root.enabledPlugins()

    function enabledPlugins() {
        const source = moduleBridge.modules;
        const list = [];
        for (let i = 0; i < source.length; ++i) {
            if (String(source[i].kind) === "plugin" && source[i].enabled === true) {
                list.push(source[i]);
            }
        }
        return list;
    }

    objectName: "dashboardPluginCard"
    title: qsTr("已启用插件")

    RowLayout {
        spacing: Metrics.spacingMd
        width: parent.width

        Text {
            color: Theme.accent
            font.bold: true
            font.pixelSize: Typography.fontDisplay
            objectName: "dashboardPluginCount"
            text: root.plugins.length
        }
        Text {
            Layout.alignment: Qt.AlignBottom
            Layout.fillWidth: true
            color: Theme.textSecondary
            elide: Text.ElideRight
            font.pixelSize: Typography.fontBody
            text: qsTr("个插件已启用")
        }
    }
    Text {
        color: Theme.textMuted
        font.pixelSize: Typography.fontBody
        text: qsTr("暂无已启用插件，可在插件中心启用")
        visible: root.plugins.length === 0
        width: parent.width
        wrapMode: Text.WordWrap
    }
    Repeater {
        model: root.plugins

        delegate: Rectangle {
            id: pluginRow

            required property var modelData

            color: rowHover.containsMouse ? Theme.surfaceAlt : Theme.transparentFill
            height: pluginLayout.implicitHeight + Metrics.spacingSm * 2
            radius: Metrics.radiusSm
            width: parent.width

            RowLayout {
                id: pluginLayout

                anchors.left: parent.left
                anchors.leftMargin: Metrics.spacingSm
                anchors.right: parent.right
                anchors.rightMargin: Metrics.spacingSm
                anchors.verticalCenter: parent.verticalCenter
                spacing: Metrics.spacingMd

                Text {
                    Layout.fillWidth: true
                    color: Theme.textPrimary
                    elide: Text.ElideRight
                    font.pixelSize: Typography.fontBody
                    text: pluginRow.modelData.name
                }
                Text {
                    color: Theme.textMuted
                    font.pixelSize: Typography.fontBody
                    text: pluginRow.modelData.stateText
                }
            }
            MouseArea {
                id: rowHover

                anchors.fill: parent
                cursorShape: Qt.PointingHandCursor
                hoverEnabled: true

                onClicked: {
                    const fileName = String(pluginRow.modelData.fileName);
                    if (fileName.length > 0) {
                        app.openPluginDetail(fileName);
                    } else if (root.pluginCenterPage > 0) {
                        app.navigate(root.pluginCenterPage);
                    }
                }
            }
        }
    }
}
