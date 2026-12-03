// Copyright (c) 2026 CrimsonSeraph(ltyy.leoyu@gmail.com)
// SPDX-License-Identifier: GPL-3.0-only

import QtQuick

// 表单行：标签在上、控件在下，间距走 Metrics，hint 为控件下方的补充说明。

Column {
    id: root

    default property alias contentData: controlColumn.data
    property string hint: ""
    property string label: ""

    opacity: root.enabled ? 1.0 : Metrics.disabledOpacity
    spacing: Metrics.spacingXs

    HoverHandler {
        id: hoverHandler

    }
    Text {
        id: labelText

        color: (root.enabled && hoverHandler.hovered) ? Theme.textPrimary : Theme.textSecondary
        elide: Text.ElideRight
        font.pixelSize: Typography.fontBody
        text: root.label
        visible: root.label.length > 0
    }
    Column {
        id: controlColumn

        spacing: Metrics.spacingXs
        width: root.width
    }
    Text {
        id: hintText

        color: Theme.textMuted
        elide: Text.ElideRight
        font.pixelSize: Typography.fontBody
        text: root.hint
        visible: root.hint.length > 0
    }
}
