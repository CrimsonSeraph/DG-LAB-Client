// Copyright (c) 2026 CrimsonSeraph(ltyy.leoyu@gmail.com)
// SPDX-License-Identifier: GPL-3.0-only

import QtQuick
import QtQuick.Controls

// 主题化 SpinBox：内容区 / 上下指示器 / 背景全部取自 Theme 令牌。
SpinBox {
    id: control

    // 通道卡等场景用「键入 + 外侧 ± 按钮」，不需要内置上下箭头
    property bool showIndicator: true

    background: Rectangle {
        border.color: {
            if (!control.enabled) {
                return Theme.borderDisabled;
            }
            return (control.activeFocus || control.visualFocus) ? Theme.focusRing : Theme.border;
        }
        border.width: (control.enabled && (control.activeFocus || control.visualFocus)) ? Metrics.focusRingWidth : Metrics.borderWidth
        color: control.enabled ? Theme.surfaceAlt : Theme.surfaceDisabled
        implicitHeight: ComponentStyle.inputHeight
        implicitWidth: ComponentStyle.inputMinWidth
        radius: Metrics.radiusSm
    }
    contentItem: TextInput {
        clip: width < implicitWidth
        color: control.enabled ? Theme.textPrimary : Theme.textDisabled
        font: control.font
        horizontalAlignment: Qt.AlignHCenter
        inputMethodHints: control.inputMethodHints
        padding: ComponentStyle.spinContentPadding
        readOnly: !control.editable
        selectedTextColor: control.enabled ? Theme.textPrimary : Theme.textDisabled
        selectionColor: Theme.selectionBg
        text: control.displayText
        validator: control.validator
        verticalAlignment: Qt.AlignVCenter
        z: 2
    }
    down.indicator: Rectangle {
        border.color: control.enabled ? Theme.border : Theme.borderDisabled
        border.width: Metrics.borderWidth
        color: !control.enabled ? Theme.surfaceDisabled : (control.down.pressed ? Theme.pressed : Theme.surface)
        height: control.height
        implicitHeight: control.showIndicator ? ComponentStyle.spinIndicatorWidth : 0
        implicitWidth: control.showIndicator ? ComponentStyle.spinIndicatorWidth : 0
        radius: Metrics.radiusSm
        visible: control.showIndicator
        x: control.mirrored ? parent.width - width : 0

        Text {
            anchors.centerIn: parent
            color: control.enabled ? Theme.textPrimary : Theme.textDisabled
            font.pixelSize: Typography.fontBody
            text: "−"
        }
    }
    up.indicator: Rectangle {
        border.color: control.enabled ? Theme.border : Theme.borderDisabled
        border.width: Metrics.borderWidth
        color: !control.enabled ? Theme.surfaceDisabled : (control.up.pressed ? Theme.pressed : Theme.surface)
        height: control.height
        implicitHeight: control.showIndicator ? ComponentStyle.spinIndicatorWidth : 0
        implicitWidth: control.showIndicator ? ComponentStyle.spinIndicatorWidth : 0
        radius: Metrics.radiusSm
        visible: control.showIndicator
        x: control.mirrored ? 0 : control.width - width

        Text {
            anchors.centerIn: parent
            color: control.enabled ? Theme.textPrimary : Theme.textDisabled
            font.pixelSize: Typography.fontBody
            text: "+"
        }
    }
}
