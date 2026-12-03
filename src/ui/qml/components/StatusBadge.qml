// Copyright (c) 2026 CrimsonSeraph(ltyy.leoyu@gmail.com)
// SPDX-License-Identifier: GPL-3.0-only

import QtQuick

// 状态徽标：胶囊标签，底色统一 surfaceAlt，文字与描边按 level 取语义色。
Rectangle {
    id: root

    property int level: 0
    readonly property color levelColor: {
        if (root.level === 1) {
            return Theme.success;
        }
        if (root.level === 2) {
            return Theme.warning;
        }
        if (root.level === 3) {
            return Theme.danger;
        }
        return Theme.textSecondary;
    }
    property string text: ""

    border.color: root.level === 0 ? Theme.border : root.levelColor
    border.width: Metrics.borderWidth
    color: Theme.surfaceAlt
    implicitHeight: ComponentStyle.statusBadgeHeight
    implicitWidth: label.implicitWidth + Metrics.spacingMd * 2
    radius: Metrics.radiusSm

    Text {
        id: label

        anchors.centerIn: parent
        color: root.levelColor
        font.pixelSize: Typography.fontBody
        text: root.text
    }
}
