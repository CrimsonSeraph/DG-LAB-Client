// Copyright (c) 2026 CrimsonSeraph(ltyy.leoyu@gmail.com)
// SPDX-License-Identifier: GPL-3.0-only

import QtQuick
import QtQuick.Controls

// 通用按钮：primary = 强调色，danger = 危险色，默认 = 表面色。
// outline = 描边态：底色透明、只留语义色描边与文字，用于「运行中」这类需要危险色
Button {
    id: control

    property bool danger: false
    property bool outline: false
    property bool primary: false

    implicitHeight: Metrics.buttonHeight
    leftPadding: Metrics.spacingLg
    opacity: control.enabled ? 1.0 : Metrics.disabledOpacity
    rightPadding: Metrics.spacingLg

    background: Rectangle {
        border.color: {
            if (!control.enabled) {
                return Theme.borderDisabled;
            }
            if (control.outline) {
                return control.danger ? Theme.danger : Theme.border;
            }
            return (control.primary || control.danger) ? Theme.transparentFill : Theme.border;
        }
        border.width: (control.outline && control.down) ? Metrics.focusRingWidth : Metrics.borderWidth
        color: {
            if (!control.enabled) {
                return Theme.surfaceDisabled;
            }
            if (control.outline) {
                // 悬停/按下都停在 surfaceAlt：surfacePressed 会把语义色文字压到 4.5:1 以下
                return (control.hovered || control.down) ? Theme.surfaceAlt : Theme.transparentFill;
            }
            if (control.danger) {
                return control.down ? Theme.dangerPressed : (control.hovered ? Theme.dangerHover : Theme.danger);
            }
            if (control.primary) {
                return control.down ? Theme.pressed : (control.hovered ? Theme.hover : Theme.accent);
            }
            return control.down ? Theme.surfacePressed : (control.hovered ? Theme.surfaceAlt : Theme.surface);
        }
        radius: Metrics.radiusSm

        // 焦点环：键盘/程序聚焦时向外扩一圈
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
    contentItem: Text {
        color: {
            if (!control.enabled) {
                return Theme.textDisabled;
            }
            if (control.outline) {
                // 描边态文字落在 surface / surfaceAlt 上：danger 用 dangerOnAlt
                return control.danger ? Theme.dangerOnAlt : (control.primary ? Theme.accent : Theme.textPrimary);
            }
            if (control.danger) {
                return Theme.dangerText;
            }
            if (control.primary) {
                return Theme.accentText;
            }
            return Theme.textPrimary;
        }
        elide: Text.ElideRight
        font.pixelSize: Typography.fontBody
        horizontalAlignment: Text.AlignHCenter
        text: control.text
        verticalAlignment: Text.AlignVCenter
    }
}
