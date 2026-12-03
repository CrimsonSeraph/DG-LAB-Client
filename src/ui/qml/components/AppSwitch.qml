// Copyright (c) 2026 CrimsonSeraph(ltyy.leoyu@gmail.com)
// SPDX-License-Identifier: GPL-3.0-only

import QtQuick
import QtQuick.Controls

// 开关：关闭态为灰轨，开启态为强调色轨 + 深色滑块，键盘可聚焦切换。
// 用法：AppSwitch { checked: true }

Switch {
    id: control

    readonly property int knobMargin: 3
    readonly property int trackHeight: 22
    readonly property int trackWidth: 40

    implicitHeight: Math.max(ComponentStyle.inputHeight, contentLabel.implicitHeight + control.topPadding + control.bottomPadding)
    opacity: control.enabled ? 1.0 : Metrics.disabledOpacity
    padding: Metrics.spacingXs
    spacing: Metrics.spacingMd

    contentItem: Text {
        id: contentLabel

        color: control.enabled ? Theme.textPrimary : Theme.textDisabled
        elide: Text.ElideRight
        font.pixelSize: Typography.fontBody
        leftPadding: control.indicator && !control.mirrored ? control.indicator.width + control.spacing : 0
        rightPadding: control.indicator && control.mirrored ? control.indicator.width + control.spacing : 0
        text: control.text
        verticalAlignment: Text.AlignVCenter
    }
    indicator: Rectangle {
        id: track

        border.color: {
            if (!control.enabled) {
                return Theme.borderDisabled;
            }
            return control.checked ? Theme.accent : Theme.border;
        }
        border.width: Metrics.borderWidth
        color: {
            if (!control.enabled) {
                return Theme.surfaceDisabled;
            }
            if (control.checked) {
                return (control.hovered || control.down) ? Theme.hover : Theme.accent;
            }
            return (control.hovered || control.down) ? Theme.surfacePressed : Theme.surfaceAlt;
        }
        implicitHeight: control.trackHeight
        implicitWidth: control.trackWidth
        radius: height / 2
        x: control.mirrored ? control.width - width - control.rightPadding : control.leftPadding
        y: control.topPadding + (control.availableHeight - height) / 2

        Rectangle {
            id: knob

            readonly property int knobSize: track.height - control.knobMargin * 2

            color: {
                if (!control.enabled) {
                    return Theme.textDisabled;
                }
                return control.checked ? Theme.accentText : Theme.textMuted;
            }
            height: knobSize
            radius: knobSize / 2
            width: knobSize
            x: control.knobMargin + (track.width - knobSize - control.knobMargin * 2) * control.position
            y: control.knobMargin
        }
        Rectangle {
            anchors.fill: parent
            anchors.margins: -Metrics.focusRingOffset
            border.color: Theme.focusRing
            border.width: Metrics.focusRingWidth
            color: Theme.transparentFill
            radius: parent.radius + Metrics.focusRingOffset
            visible: control.enabled && (control.activeFocus || control.visualFocus)
        }
    }
}
