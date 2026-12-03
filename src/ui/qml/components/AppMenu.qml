// Copyright (c) 2026 CrimsonSeraph(ltyy.leoyu@gmail.com)
// SPDX-License-Identifier: GPL-3.0-only

import QtQuick
import QtQuick.Controls

// 主题化菜单：底色、描边、圆角与内边距取自 Theme / Metrics；项的文字色、高亮色、按下色与
Menu {
    id: control

    padding: Metrics.spacingXs

    // 逐色组写而不是写 palette.windowText 这种全色组写法：全色组写法会把禁用组一起刷成同一色
    palette.active.windowText: Theme.textPrimary
    palette.disabled.windowText: Theme.textDisabled
    palette.inactive.windowText: Theme.textPrimary
    palette.light: Theme.selectionBg
    palette.mid: Theme.divider
    palette.midlight: Theme.surfacePressed

    background: Rectangle {
        border.color: Theme.border
        border.width: Metrics.borderWidth
        color: Theme.surface
        implicitWidth: Metrics.navWidth
        radius: Metrics.radiusSm
    }
}
