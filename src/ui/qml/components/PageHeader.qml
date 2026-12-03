// Copyright (c) 2026 CrimsonSeraph(ltyy.leoyu@gmail.com)
// SPDX-License-Identifier: GPL-3.0-only

import QtQuick
import QtQuick.Layouts

// 页面标题行：页面名（fontTitle 加粗）+ 一行副标题（承载该页关键状态）+ 右侧操作区。
Item {
    id: header

    default property alias actions: actionRow.data
    property string subtitle: ""
    property string title: ""

    implicitHeight: row.implicitHeight
    implicitWidth: row.implicitWidth
    objectName: "pageHeader"

    RowLayout {
        id: row

        anchors.left: parent.left
        anchors.right: parent.right
        spacing: Metrics.spacingMd

        ColumnLayout {
            Layout.fillWidth: true
            // 文字列的隐含宽度不参与分配：窗口收窄时由副标题 elide 吸收，操作区不被挤出
            Layout.preferredWidth: 0
            spacing: Metrics.pageSubtitleGap

            Text {
                Layout.fillWidth: true
                color: Theme.textPrimary
                elide: Text.ElideRight
                font.bold: true
                font.pixelSize: Typography.fontTitle
                objectName: "pageHeaderTitle"
                text: header.title
            }
            Text {
                Layout.fillWidth: true
                color: Theme.textSecondary
                elide: Text.ElideRight
                font.pixelSize: Typography.fontBody
                objectName: "pageHeaderSubtitle"
                text: header.subtitle
            }
        }
        RowLayout {
            id: actionRow

            spacing: Metrics.spacingSm
        }
    }
}
