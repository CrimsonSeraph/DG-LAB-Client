// Copyright (c) 2026 CrimsonSeraph(ltyy.leoyu@gmail.com)
// SPDX-License-Identifier: GPL-3.0-only

pragma ComponentBehavior: Bound

import QtQuick

// 分段控件：等宽分段，选中段为强调色填充 + 深色文字，用于「% / 数值」这类二选一。
// 用法：AppSegment { model: ["%", "数值"]; currentIndex: 0 }

Item {
    id: root

    readonly property int count: root.model ? root.model.length : 0
    property int currentIndex: 0
    property var model: []
    readonly property real segmentInset: Metrics.spacing2xs
    readonly property real segmentWidth: root.count > 0 ? (root.width - root.segmentInset * 2 - Metrics.spacingXs * (root.count - 1)) / root.count : 0

    signal selected(int index)

    implicitHeight: ComponentStyle.inputHeight
    implicitWidth: root.count > 0 ? root.count * 64 : 120
    opacity: root.enabled ? 1.0 : Metrics.disabledOpacity

    Rectangle {
        anchors.fill: parent
        border.color: root.enabled ? Theme.border : Theme.borderDisabled
        border.width: Metrics.borderWidth
        color: Theme.surfaceAlt
        radius: Metrics.radiusSm
    }
    Repeater {
        model: root.count

        delegate: Rectangle {
            id: segment

            readonly property bool current: root.currentIndex === segment.index
            required property int index

            border.color: Theme.accent
            border.width: segment.current ? Metrics.borderWidth : 0
            color: {
                if (!root.enabled) {
                    return Theme.surfaceDisabled;
                }
                if (segment.current) {
                    return area.pressed ? Theme.pressed : (area.containsMouse ? Theme.hover : Theme.accent);
                }
                return (area.pressed || area.containsMouse) ? Theme.surfacePressed : Theme.transparentFill;
            }
            height: Math.max(0, root.height - root.segmentInset * 2)
            radius: Metrics.radiusSm
            width: root.segmentWidth
            x: root.segmentInset + segment.index * (root.segmentWidth + Metrics.spacingXs)
            y: root.segmentInset

            Text {
                anchors.centerIn: parent
                color: {
                    if (!root.enabled) {
                        return Theme.textDisabled;
                    }
                    return segment.current ? Theme.accentText : Theme.textSecondary;
                }
                font.bold: segment.current
                font.pixelSize: Typography.fontBody
                text: root.model[segment.index]
            }
            MouseArea {
                id: area

                anchors.fill: parent
                cursorShape: Qt.PointingHandCursor
                hoverEnabled: true

                onClicked: root.selected(segment.index)
            }
        }
    }
}
