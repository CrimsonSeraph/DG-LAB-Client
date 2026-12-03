// Copyright (c) 2026 CrimsonSeraph(ltyy.leoyu@gmail.com)
// SPDX-License-Identifier: GPL-3.0-only

import QtQuick
import QtQuick.Layouts

// 玻璃拟态卡片容器：统一背景 / 圆角 / 描边 / 内边距，内容通过默认属性注入。
// 常态视觉固定；仅在禁用（enabled=false）或获得焦点时改变描边与透明度。
Rectangle {
    id: root

    default property alias contentData: body.data
    property string title: ""
    property bool titleVisible: root.title.length > 0

    border.color: {
        if (!root.enabled) {
            return Theme.borderDisabled;
        }
        return root.activeFocus ? Theme.focusRing : Theme.border;
    }
    border.width: (root.enabled && root.activeFocus) ? Metrics.focusRingWidth : Metrics.borderWidth
    color: Theme.surface
    implicitHeight: layout.implicitHeight + Metrics.cardPadding * 2
    implicitWidth: layout.implicitWidth + Metrics.cardPadding * 2
    opacity: root.enabled ? 1.0 : Metrics.disabledOpacity
    radius: Metrics.cardRadius

    Column {
        id: layout

        anchors.left: parent.left
        anchors.margins: Metrics.cardPadding
        anchors.right: parent.right
        anchors.top: parent.top
        spacing: Metrics.spacingMd

        Text {
            color: Theme.textPrimary
            elide: Text.ElideRight
            font.bold: true
            font.pixelSize: Typography.fontSubtitle
            text: root.title
            visible: root.titleVisible
            width: parent.width
        }
        Column {
            id: body

            spacing: Metrics.spacingMd
            width: parent.width
        }
    }
}
