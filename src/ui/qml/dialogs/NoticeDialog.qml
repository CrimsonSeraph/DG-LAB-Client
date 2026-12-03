// Copyright (c) 2026 CrimsonSeraph(ltyy.leoyu@gmail.com)
// SPDX-License-Identifier: GPL-3.0-only

import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

// 版本注意事项对话框：升级后提示一次（例如插件运行期目录变更）。
AppDialog {
    id: dialog

    // 正文区高度上限：窗口高度的 40%，短内容按内容收紧；Overlay 尚未就位时退回令牌值
    readonly property real maxBodyHeight: Overlay.overlay.height > 0 ? Overlay.overlay.height * 0.40 : Metrics.navWidth * 2

    // 只认「我知道了」：点遮罩或 Esc 不会静默关掉，避免用户没看就被当成已读
    closePolicy: Popup.NoAutoClose
    objectName: "noticeDialog"
    // 高度随内容自适应（标题 + 徽标 + 正文 + footer），正文自身另有上限
    preferredHeight: 0
    preferredWidth: Metrics.navWidth * 3 + Metrics.spacing3xl * 2
    title: notice.title !== "" ? notice.title : qsTr("版本注意事项")

    contentItem: ColumnLayout {
        spacing: Metrics.spacingMd

        // 等级徽标：未知名级按 info 处理，只影响展示，不影响是否提示
        StatusBadge {
            Layout.fillWidth: false
            level: notice.level === "error" ? 3 : (notice.level === "warn" ? 2 : 0)
            objectName: "noticeDialogLevelBadge"
            text: notice.level === "error" ? qsTr("错误") : (notice.level === "warn" ? qsTr("注意") : qsTr("提示"))
            visible: notice.level !== ""
        }

        // 正文：容器高度取「文本实际高度」与「上限」的较小值——短内容不留空白
        // 超出上限才滚动；不再用 Layout.fillHeight 撑满对话框
        Rectangle {
            Layout.fillWidth: true
            Layout.preferredHeight: Math.min(bodyText.implicitHeight + Metrics.spacingMd * 2 + Metrics.borderWidth * 2, dialog.maxBodyHeight)
            border.color: Theme.divider
            border.width: Metrics.borderWidth
            color: Theme.surfaceAlt
            radius: Metrics.radiusSm

            Flickable {
                id: bodyView

                anchors.fill: parent
                anchors.margins: Metrics.spacingMd
                boundsBehavior: Flickable.StopAtBounds
                clip: true
                contentHeight: bodyText.implicitHeight
                contentWidth: width

                ScrollBar.vertical: ScrollBar {
                    id: bodyScrollBar

                    objectName: "noticeDialogScrollBar"
                    padding: 0
                    policy: bodyView.contentHeight > bodyView.height + Metrics.borderWidth ? ScrollBar.AsNeeded : ScrollBar.AlwaysOff
                    width: Metrics.spacingSm

                    contentItem: Rectangle {
                        color: bodyScrollBar.pressed ? Theme.accent : Theme.textSecondary
                        implicitHeight: Metrics.spacingXs
                        implicitWidth: Metrics.spacingXs
                        radius: Metrics.radiusXs
                    }
                }

                Text {
                    id: bodyText

                    color: Theme.textSecondary
                    font.pixelSize: Typography.fontBody
                    objectName: "noticeDialogBodyText"
                    text: notice.body_text
                    width: bodyView.width
                    wrapMode: Text.WordWrap
                }
            }
        }
    }

    // 底部只有一个「我知道了」：确认即写入已读，之后同一条不再提示
    footer: Item {
        implicitHeight: footerRow.implicitHeight + Metrics.spacingLg + Metrics.spacingMd

        RowLayout {
            id: footerRow

            anchors.bottomMargin: Metrics.spacingMd
            anchors.fill: parent
            anchors.leftMargin: Metrics.spacingMd
            anchors.rightMargin: Metrics.spacingMd
            anchors.topMargin: Metrics.spacingLg
            spacing: Metrics.spacingMd

            Item {
                Layout.fillWidth: true
            }
            AppButton {
                objectName: "noticeDialogConfirmButton"
                primary: true
                text: qsTr("我知道了")
            }
        }
    }
}
