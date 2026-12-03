// Copyright (c) 2026 CrimsonSeraph(ltyy.leoyu@gmail.com)
// SPDX-License-Identifier: GPL-3.0-only

import QtQuick

// 一次性反馈浮层：右下角胶囊，由 AppBridge::showToast 驱动（3 秒后 text 清空自动隐藏）。
// bottomInset 由宿主给出：默认只留 spacingXl，主窗口再叠加状态栏高度。
Rectangle {
    id: toast

    property int bottomInset: Metrics.spacingXl

    anchors.bottom: parent.bottom
    anchors.bottomMargin: toast.bottomInset
    anchors.right: parent.right
    anchors.rightMargin: Metrics.spacingXl
    border.color: app.toastLevel === 1 ? Theme.success : app.toastLevel === 2 ? Theme.warning : app.toastLevel === 3 ? Theme.danger : Theme.border
    border.width: Metrics.borderWidth
    color: Theme.surface
    height: label.implicitHeight + Metrics.spacingMd * 2
    objectName: "toast"
    radius: Metrics.radiusMd
    visible: app.toastText.length > 0
    width: Math.min(Metrics.toastMaxWidth, Math.max(Metrics.toastMinWidth, label.implicitWidth + Metrics.spacingLg * 2))

    Text {
        id: label

        anchors.left: parent.left
        anchors.leftMargin: Metrics.spacingLg
        anchors.right: parent.right
        anchors.rightMargin: Metrics.spacingLg
        anchors.verticalCenter: parent.verticalCenter
        color: Theme.textPrimary
        elide: Text.ElideRight
        font.pixelSize: Typography.fontBody
        objectName: "toastText"
        text: app.toastText
    }
}
