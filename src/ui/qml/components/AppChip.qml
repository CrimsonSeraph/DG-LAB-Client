// Copyright (c) 2026 CrimsonSeraph(ltyy.leoyu@gmail.com)
// SPDX-License-Identifier: GPL-3.0-only

import QtQuick

// 可选中小药丸：用于事件 / 礼物类型选择，checked 态为强调色填充 + 深色文字。

Rectangle {
    id: root

    property bool checked: false
    property string text: ""

    signal clicked

    border.color: {
        if (!root.enabled) {
            return Theme.borderDisabled;
        }
        return root.checked ? Theme.accent : Theme.border;
    }
    border.width: Metrics.borderWidth
    color: {
        if (!root.enabled) {
            return Theme.surfaceDisabled;
        }
        if (root.checked) {
            return area.pressed ? Theme.pressed : (area.containsMouse ? Theme.hover : Theme.accent);
        }
        return (area.pressed || area.containsMouse) ? Theme.surfacePressed : Theme.surface;
    }
    implicitHeight: ComponentStyle.statusBadgeHeight
    implicitWidth: label.implicitWidth + Metrics.spacingMd * 2
    opacity: root.enabled ? 1.0 : Metrics.disabledOpacity
    radius: height / 2

    Text {
        id: label

        anchors.centerIn: parent
        color: {
            if (!root.enabled) {
                return Theme.textDisabled;
            }
            return root.checked ? Theme.accentText : Theme.textSecondary;
        }
        font.pixelSize: Typography.fontBody
        text: root.text
    }
    MouseArea {
        id: area

        anchors.fill: parent
        cursorShape: Qt.PointingHandCursor
        hoverEnabled: true

        onClicked: root.clicked()
    }
}
