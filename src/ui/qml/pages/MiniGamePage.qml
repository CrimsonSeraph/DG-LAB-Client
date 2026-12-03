// Copyright (c) 2026 CrimsonSeraph(ltyy.leoyu@gmail.com)
// SPDX-License-Identifier: GPL-3.0-only

import QtQuick
import QtQuick.Layouts

// 小游戏页骨架：玩法由后续任务填充。
Item {
    id: page

    objectName: "miniGamePage"

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: Metrics.pageMargin
        spacing: Metrics.cardSpacing

        PageHeader {
            Layout.fillWidth: true
            subtitle: qsTr("娱乐玩法入口，独立于设备控制链路")
            title: qsTr("小游戏")
        }
        Item {
            Layout.fillHeight: true
            Layout.fillWidth: true

            Text {
                anchors.centerIn: parent
                color: Theme.textMuted
                font.pixelSize: Typography.fontSubtitle
                objectName: "miniGamePagePlaceholder"
                text: qsTr("小游戏 · 敬请期待")
            }
        }
    }
}
