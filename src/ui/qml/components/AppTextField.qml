// Copyright (c) 2026 CrimsonSeraph(ltyy.leoyu@gmail.com)
// SPDX-License-Identifier: GPL-3.0-only

import QtQuick
import QtQuick.Controls

// 主题化单行输入框：文字 / 占位符 / 选区 / 背景全部取自 Theme 令牌。
TextField {
    id: control

    color: !control.enabled ? Theme.textDisabled : (control.readOnly ? Theme.textSecondary : Theme.textPrimary)
    placeholderTextColor: !control.enabled ? Theme.textDisabled : Theme.textMuted
    selectedTextColor: !control.enabled ? Theme.textDisabled : Theme.textPrimary
    selectionColor: Theme.selectionBg

    background: Rectangle {
        border.color: {
            if (!control.enabled) {
                return Theme.borderDisabled;
            }
            return (control.activeFocus || control.visualFocus) ? Theme.focusRing : Theme.border;
        }
        border.width: (control.enabled && (control.activeFocus || control.visualFocus)) ? Metrics.focusRingWidth : Metrics.borderWidth
        color: !control.enabled ? Theme.surfaceDisabled : Theme.surfaceAlt
        implicitHeight: ComponentStyle.inputHeight
        implicitWidth: ComponentStyle.inputMinWidth
        radius: Metrics.radiusSm
    }
}
