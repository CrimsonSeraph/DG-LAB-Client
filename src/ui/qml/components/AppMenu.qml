import QtQuick
import QtQuick.Controls

// 主题化菜单：底色、描边、圆角与内边距取自 Theme / Metrics；项的文字色、高亮色、按下色与
Menu {
    id: control

    padding: Metrics.spacingXs

    // 逐色组写而不是写 palette.windowText 这种全色组写法：全色组写法会把禁用组一起刷成同一色
    palette.active.windowText: Theme.textPrimary
    palette.inactive.windowText: Theme.textPrimary
    palette.disabled.windowText: Theme.textDisabled
    palette.light: Theme.selectionBg
    palette.midlight: Theme.surfacePressed
    palette.mid: Theme.divider

    background: Rectangle {
        implicitWidth: Metrics.navWidth
        radius: Metrics.radiusSm
        color: Theme.surface
        border.width: Metrics.borderWidth
        border.color: Theme.border
    }
}
