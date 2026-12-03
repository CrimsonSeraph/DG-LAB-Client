// Copyright (c) 2026 CrimsonSeraph(ltyy.leoyu@gmail.com)
// SPDX-License-Identifier: GPL-3.0-only

import QtQuick
import QtQuick.Layouts

// 近期触发流水卡：最近 8 条（时间 / 通道 / 模块·事件 / 强度增量），无记录时显示空态。
GlassCard {
    id: root

    readonly property var entries: root.recentEntries()
    readonly property int feedLimit: 8

    function entryTitle(item) {
        const module = (item.module === undefined || item.module === null) ? "" : String(item.module);
        const event = (item.event === undefined || item.event === null) ? "" : String(item.event);
        const option = (item.option === undefined || item.option === null) ? "" : String(item.option);
        let title = module + " · " + event;
        if (option.length > 0) {
            title += " · " + option;
        }
        return title;
    }

    // eventBridge.triggers 按时间正序返回，倒序取最近 N 条让最新的排在最上
    function recentEntries() {
        const source = eventBridge.triggers;
        const list = [];
        const start = Math.max(0, source.length - root.feedLimit);
        for (let i = source.length - 1; i >= start; --i) {
            list.push(source[i]);
        }
        return list;
    }

    objectName: "dashboardTriggerCard"
    title: qsTr("近期触发")

    Text {
        color: Theme.textMuted
        font.pixelSize: Typography.fontBody
        objectName: "dashboardTriggerEmpty"
        text: qsTr("暂无触发")
        visible: root.entries.length === 0
        width: parent.width
    }
    Column {
        spacing: Metrics.spacingSm
        width: parent.width

        Repeater {
            model: root.entries

            delegate: RowLayout {
                required property var modelData

                spacing: Metrics.spacingMd
                width: parent.width

                Text {
                    Layout.alignment: Qt.AlignVCenter
                    color: Theme.textMuted
                    font.family: Typography.fontMonoFamily
                    font.pixelSize: Typography.fontBody
                    text: modelData.time
                }
                Text {
                    Layout.alignment: Qt.AlignVCenter
                    color: Theme.textSecondary
                    font.bold: true
                    font.pixelSize: Typography.fontBody
                    text: modelData.channel
                }
                Text {
                    Layout.alignment: Qt.AlignVCenter
                    Layout.fillWidth: true
                    color: Theme.textSecondary
                    elide: Text.ElideRight
                    font.pixelSize: Typography.fontBody
                    text: root.entryTitle(modelData)
                }
                Text {
                    Layout.alignment: Qt.AlignVCenter
                    color: Theme.accent
                    font.bold: true
                    font.pixelSize: Typography.fontBody
                    text: qsTr("Δ %1").arg(modelData.delta)
                }
            }
        }
    }
}
