// Copyright (c) 2026 CrimsonSeraph(ltyy.leoyu@gmail.com)
// SPDX-License-Identifier: GPL-3.0-only

import QtQuick
import QtQuick.Controls

// 左侧导航按钮。
Button {
    id: control

    property bool selected: false

    implicitHeight: Metrics.navButtonHeight
    implicitWidth: parent ? parent.width : Metrics.navWidth
    opacity: control.enabled ? 1.0 : Metrics.disabledOpacity

    background: Rectangle {
        border.color: control.enabled ? Theme.transparentFill : Theme.borderDisabled
        border.width: Metrics.borderWidth
        color: {
            if (!control.enabled) {
                return Theme.surfaceDisabled;
            }
            if (control.selected) {
                return Theme.selectionBg;
            }
            if (control.down) {
                return Theme.surfacePressed;
            }
            return control.hovered ? Theme.surfaceAlt : Theme.transparentFill;
        }
        radius: Metrics.radiusMd

        // 焦点环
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
        color: !control.enabled ? Theme.textDisabled : (control.selected ? Theme.selectionText : Theme.textSecondary)
        elide: Text.ElideRight
        font.bold: control.selected
        font.pixelSize: Typography.fontSubtitle
        leftPadding: Metrics.spacingLg
        text: control.text
        verticalAlignment: Text.AlignVCenter
    }
}
