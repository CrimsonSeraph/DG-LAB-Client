// Copyright (c) 2026 CrimsonSeraph(ltyy.leoyu@gmail.com)
// SPDX-License-Identifier: GPL-3.0-only

import QtQuick
import QtQuick.Controls

// 主题化多行输入框：供规则编辑器表达式等场景使用，令牌与 AppTextField 保持一致。
// 状态：enabled / readOnly / activeFocus / visualFocus 各有独立视觉，只读不等于禁用。
TextArea {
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
        implicitHeight: ComponentStyle.inputMinWidth
        implicitWidth: ComponentStyle.inputMinWidth
        radius: Metrics.radiusSm
    }
}
