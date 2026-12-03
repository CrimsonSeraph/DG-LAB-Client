// Copyright (c) 2026 CrimsonSeraph(ltyy.leoyu@gmail.com)
// SPDX-License-Identifier: GPL-3.0-only

import QtQuick
import QtQuick.Controls

// 带状态徽标的按钮：徽标圆点按 statusLevel 取语义色，clicked 直接透传。
// 用法：AppStatusButton { text: "运行中"; statusLevel: 1 }

Button {
    id: control

    readonly property int badgeSize: 6
    readonly property color statusColor: {
        if (control.statusLevel === 1) {
            return Theme.success;
        }
        if (control.statusLevel === 2) {
            return Theme.warning;
        }
        if (control.statusLevel === 3) {
            return Theme.danger;
        }
        return Theme.textMuted;
    }
    property int statusLevel: 0

    implicitHeight: Metrics.buttonHeight
    leftPadding: Metrics.spacingLg
    opacity: control.enabled ? 1.0 : Metrics.disabledOpacity
    rightPadding: Metrics.spacingLg

    background: Rectangle {
        border.color: {
            if (!control.enabled) {
                return Theme.borderDisabled;
            }
            return (control.hovered || control.activeFocus || control.visualFocus) ? Theme.accent : Theme.border;
        }
        border.width: Metrics.borderWidth
        color: {
            if (!control.enabled) {
                return Theme.surfaceDisabled;
            }
            return control.down ? Theme.surfacePressed : (control.hovered ? Theme.surfaceAlt : Theme.surface);
        }
        radius: Metrics.radiusSm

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
    contentItem: Item {
        id: contentRoot

        readonly property real groupWidth: control.badgeSize + Metrics.spacingSm + contentLabel.implicitWidth

        Rectangle {
            id: badgeDot

            anchors.verticalCenter: parent.verticalCenter
            color: control.enabled ? control.statusColor : Theme.textDisabled
            height: control.badgeSize
            radius: width / 2
            width: control.badgeSize
            x: Math.max(0, (contentRoot.width - contentRoot.groupWidth) / 2)
        }
        Text {
            id: contentLabel

            anchors.verticalCenter: parent.verticalCenter
            color: control.enabled ? Theme.textPrimary : Theme.textDisabled
            elide: Text.ElideRight
            font.pixelSize: Typography.fontBody
            text: control.text
            verticalAlignment: Text.AlignVCenter
            width: Math.max(0, contentRoot.width - x)
            x: badgeDot.x + badgeDot.width + Metrics.spacingSm
        }
    }
}
