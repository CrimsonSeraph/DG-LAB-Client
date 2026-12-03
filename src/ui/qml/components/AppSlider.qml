// Copyright (c) 2026 CrimsonSeraph(ltyy.leoyu@gmail.com)
// SPDX-License-Identifier: GPL-3.0-only

import QtQuick
import QtQuick.Controls

// 滑块：细轨道 + 强调色已选段 + 圆形强调色手柄，showValue 打开时右侧显示 valueText。

Item {
    id: root

    property alias from: slider.from
    readonly property int handleSize: ComponentStyle.checkIndicatorSize
    readonly property bool hovered: slider.hovered
    readonly property bool pressed: slider.pressed
    property bool showValue: false
    property real step: 1
    property alias to: slider.to
    readonly property int trackThickness: 4
    property alias value: slider.value
    readonly property int valueLabelWidth: 40
    property string valueText: Math.round(slider.value).toString()

    signal moved

    implicitHeight: ComponentStyle.swatchHeight
    implicitWidth: 220
    opacity: root.enabled ? 1.0 : Metrics.disabledOpacity

    Slider {
        id: slider

        anchors.left: parent.left
        anchors.right: root.showValue ? valueLabel.left : parent.right
        anchors.rightMargin: root.showValue ? Metrics.spacingMd : 0
        anchors.verticalCenter: parent.verticalCenter
        from: 0
        height: root.height
        opacity: root.enabled ? 1.0 : Metrics.disabledOpacity
        stepSize: root.step > 0 ? root.step : 0
        to: 100

        background: Rectangle {
            border.color: slider.enabled ? Theme.border : Theme.borderDisabled
            border.width: Metrics.borderWidth
            color: {
                if (!slider.enabled) {
                    return Theme.surfaceDisabled;
                }
                return (slider.hovered || slider.pressed) ? Theme.surfacePressed : Theme.surfaceAlt;
            }
            height: root.trackThickness
            radius: height / 2
            width: slider.availableWidth
            x: slider.leftPadding
            y: slider.topPadding + (slider.availableHeight - height) / 2

            Rectangle {
                color: {
                    if (!slider.enabled) {
                        return Theme.textDisabled;
                    }
                    return slider.pressed ? Theme.pressed : Theme.accent;
                }
                height: parent.height
                radius: parent.radius
                width: slider.visualPosition * parent.width
            }
        }
        handle: Rectangle {
            color: {
                if (!slider.enabled) {
                    return Theme.surfaceDisabled;
                }
                if (slider.pressed) {
                    return Theme.pressed;
                }
                return slider.hovered ? Theme.hover : Theme.accent;
            }
            height: root.handleSize
            radius: height / 2
            width: root.handleSize
            x: slider.leftPadding + slider.visualPosition * (slider.availableWidth - width)
            y: slider.topPadding + (slider.availableHeight - height) / 2
        }

        onMoved: root.moved()
    }
    Text {
        id: valueLabel

        anchors.right: parent.right
        anchors.verticalCenter: parent.verticalCenter
        color: root.enabled ? Theme.textSecondary : Theme.textDisabled
        elide: Text.ElideRight
        font.pixelSize: Typography.fontBody
        horizontalAlignment: Text.AlignRight
        text: root.valueText
        verticalAlignment: Text.AlignVCenter
        visible: root.showValue
        width: root.showValue ? root.valueLabelWidth : 0
    }
}
