// Copyright (c) 2026 CrimsonSeraph(ltyy.leoyu@gmail.com)
// SPDX-License-Identifier: GPL-3.0-only

pragma ComponentBehavior: Bound

import QtQuick

// 药丸式页签：选中项为强调色填充 + 深色文字，未选中为透明 + 次要文字。
// 用法：AppTabs { model: ["波形", "规则"]; currentIndex: 0 }

Item {
    id: root

    readonly property int count: root.model ? root.model.length : 0
    property int currentIndex: 0
    property var model: []

    signal tabClicked(int index)

    implicitHeight: row.implicitHeight
    implicitWidth: row.implicitWidth
    opacity: root.enabled ? 1.0 : Metrics.disabledOpacity

    Row {
        id: row

        spacing: Metrics.spacingXs

        Repeater {
            model: root.model

            delegate: Rectangle {
                id: pill

                readonly property bool current: root.currentIndex === pill.index
                required property int index
                required property var modelData

                border.color: {
                    if (!root.enabled) {
                        return Theme.borderDisabled;
                    }
                    if (pill.current) {
                        return Theme.accent;
                    }
                    return area.containsMouse ? Theme.border : Theme.divider;
                }
                border.width: Metrics.borderWidth
                color: {
                    if (!root.enabled) {
                        return Theme.surfaceDisabled;
                    }
                    if (pill.current) {
                        return area.pressed ? Theme.pressed : (area.containsMouse ? Theme.hover : Theme.accent);
                    }
                    return (area.pressed || area.containsMouse) ? Theme.surfacePressed : Theme.transparentFill;
                }
                implicitHeight: ComponentStyle.inputHeight
                implicitWidth: pillLabel.implicitWidth + Metrics.spacingLg * 2
                radius: height / 2

                Text {
                    id: pillLabel

                    anchors.centerIn: parent
                    color: {
                        if (!root.enabled) {
                            return Theme.textDisabled;
                        }
                        return pill.current ? Theme.accentText : Theme.textSecondary;
                    }
                    font.bold: pill.current
                    font.pixelSize: Typography.fontBody
                    text: pill.modelData
                }
                MouseArea {
                    id: area

                    anchors.fill: parent
                    cursorShape: Qt.PointingHandCursor
                    hoverEnabled: true

                    onClicked: root.tabClicked(pill.index)
                }
            }
        }
    }
}
