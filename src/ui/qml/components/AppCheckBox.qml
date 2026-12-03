// Copyright (c) 2026 CrimsonSeraph(ltyy.leoyu@gmail.com)
// SPDX-License-Identifier: GPL-3.0-only

import QtQuick
import QtQuick.Controls

// 主题化勾选框：指示器与文本颜色取自 Theme 令牌，选中态使用强调色。
CheckBox {
    id: control

    padding: Metrics.spacingXs
    spacing: Metrics.spacingSm

    contentItem: Text {
        color: control.enabled ? Theme.textPrimary : Theme.textDisabled
        elide: Text.ElideRight
        font: control.font
        leftPadding: control.indicator && !control.mirrored ? control.indicator.width + control.spacing : 0
        rightPadding: control.indicator && control.mirrored ? control.indicator.width + control.spacing : 0
        text: control.text
        verticalAlignment: Text.AlignVCenter
    }
    indicator: Rectangle {
        border.color: {
            if (!control.enabled) {
                return Theme.borderDisabled;
            }
            return (control.checked || control.visualFocus) ? Theme.accent : Theme.border;
        }
        border.width: Metrics.borderWidth
        color: {
            if (!control.enabled) {
                return Theme.surfaceDisabled;
            }
            return control.checked ? Theme.accent : (control.down ? Theme.pressed : Theme.surfaceAlt);
        }
        implicitHeight: ComponentStyle.checkIndicatorSize
        implicitWidth: ComponentStyle.checkIndicatorSize
        radius: Metrics.radiusXs
        x: control.mirrored ? control.width - width - control.rightPadding : control.leftPadding
        y: control.topPadding + (control.availableHeight - height) / 2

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
        Text {
            anchors.centerIn: parent
            color: control.enabled ? Theme.accentText : Theme.textDisabled
            font.pixelSize: Typography.fontBody
            text: control.checkState === Qt.PartiallyChecked ? "−" : "✓"
            visible: control.checkState !== Qt.Unchecked
        }
    }
}
