// Copyright (c) 2026 CrimsonSeraph(ltyy.leoyu@gmail.com)
// SPDX-License-Identifier: GPL-3.0-only

import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

// 软件更新对话框：当前版本、完整更新说明、下载进度与更新动作。
// 关闭只隐藏窗口，下载状态保存在 UpdateBridge，重新打开后接着显示进度。
AppDialog {
    id: dialog

    objectName: "updateDialog"
    preferredHeight: Metrics.navWidth * 4 + Metrics.spacing3xl * 2
    // 尺寸由令牌推导，由 AppDialog 钳制到视口内：说明再长也只滚动，不撑高对话框
    preferredWidth: Metrics.navWidth * 3 + Metrics.spacing3xl * 2
    title: qsTr("软件更新")

    contentItem: ColumnLayout {
        spacing: Metrics.spacingMd

        // 版本行：当前版本吃满左侧，有更新时右侧补新版本徽标
        RowLayout {
            Layout.fillWidth: true
            spacing: Metrics.spacingMd

            Text {
                Layout.fillWidth: true
                color: Theme.textPrimary
                elide: Text.ElideRight
                font.pixelSize: Typography.fontBody
                objectName: "updateDialogVersionText"
                text: qsTr("当前版本 v%1").arg(app.appVersion)
            }
            StatusBadge {
                level: 1
                objectName: "updateDialogUpdateBadge"
                text: qsTr("新版本 v%1").arg(updateBridge.remote_version)
                visible: updateBridge.hasUpdate
            }
        }

        // 更新说明：全文放进可滚动容器，不设最大行数也不 elide
        Rectangle {
            Layout.fillHeight: true
            Layout.fillWidth: true
            border.color: Theme.divider
            border.width: Metrics.borderWidth
            color: Theme.surfaceAlt
            radius: Metrics.radiusSm

            Flickable {
                id: notesView

                anchors.fill: parent
                anchors.margins: Metrics.spacingMd
                boundsBehavior: Flickable.StopAtBounds
                clip: true
                contentHeight: notesColumn.implicitHeight
                contentWidth: width

                // 竖向滚动条：说明过长时可滚动提示，句柄取 Theme 令牌、尺寸取 Metrics
                ScrollBar.vertical: ScrollBar {
                    id: notesScrollBar

                    objectName: "updateDialogNotesScrollBar"
                    padding: 0
                    policy: ScrollBar.AsNeeded
                    width: Metrics.spacingSm

                    contentItem: Rectangle {
                        color: notesScrollBar.pressed ? Theme.accent : Theme.textSecondary
                        implicitHeight: Metrics.spacingXs
                        implicitWidth: Metrics.spacingXs
                        radius: Metrics.radiusXs
                    }
                }

                Column {
                    id: notesColumn

                    spacing: Metrics.spacingXs
                    width: notesView.width

                    Text {
                        color: Theme.textSecondary
                        font.pixelSize: Typography.fontBody
                        objectName: "updateDialogReleaseNotes"
                        text: updateBridge.release_notes
                        textFormat: TextEdit.MarkdownText
                        visible: updateBridge.release_notes !== ""
                        width: parent.width
                        wrapMode: Text.WordWrap
                    }
                    Text {
                        color: Theme.textMuted
                        font.pixelSize: Typography.fontBody
                        objectName: "updateDialogReleaseNotesEmpty"
                        text: qsTr("暂无更新说明")
                        visible: updateBridge.release_notes === ""
                        width: parent.width
                        wrapMode: Text.WordWrap
                    }
                }
            }
        }

        // 错误行：只在有错误时占位，避免空行吃掉内容区高度
        Text {
            Layout.fillWidth: true
            color: Theme.danger
            font.pixelSize: Typography.fontBody
            objectName: "updateDialogErrorText"
            text: updateBridge.error_message
            visible: updateBridge.error_message !== ""
            wrapMode: Text.WordWrap
        }

        // 下载进度：进度值来自 UpdateBridge，关闭对话框不中断下载
        ProgressBar {
            id: downloadProgress

            Layout.fillWidth: true
            implicitHeight: Metrics.spacingSm
            objectName: "updateDialogProgress"
            value: updateBridge.progress / 100.0
            visible: updateBridge.downloading

            background: Rectangle {
                color: Theme.surfaceAlt
                radius: Metrics.radiusSm
            }
            contentItem: Item {
                Rectangle {
                    color: Theme.primary
                    height: parent.height
                    radius: Metrics.radiusSm
                    width: downloadProgress.visualPosition * parent.width
                }
            }
        }
    }

    // 底部按钮区：上行检查更新与更新说明链接，下行更新动作与关闭
    footer: Item {
        implicitHeight: footerColumn.implicitHeight + Metrics.spacingLg + Metrics.spacingMd

        ColumnLayout {
            id: footerColumn

            anchors.bottomMargin: Metrics.spacingMd
            anchors.fill: parent
            anchors.leftMargin: Metrics.spacingMd
            anchors.rightMargin: Metrics.spacingMd
            anchors.topMargin: Metrics.spacingLg
            spacing: Metrics.spacingMd

            RowLayout {
                Layout.fillWidth: true
                spacing: Metrics.spacingMd

                AppButton {
                    enabled: !updateBridge.checking && !updateBridge.downloading
                    objectName: "updateDialogCheckButton"
                    text: updateBridge.checking ? qsTr("检查中…") : qsTr("检查更新")
                }
                Item {
                    Layout.fillWidth: true
                }
                AppButton {
                    objectName: "updateDialogReleaseUrlButton"
                    text: qsTr("查看完整更新说明")
                    visible: updateBridge.release_url !== ""
                }
            }
            RowLayout {
                Layout.fillWidth: true
                spacing: Metrics.spacingMd

                Item {
                    Layout.fillWidth: true
                }
                AppButton {
                    enabled: !updateBridge.downloading
                    objectName: "updateDialogDownloadButton"
                    primary: true
                    text: updateBridge.downloading ? qsTr("下载中…") : qsTr("下载更新")
                    visible: updateBridge.hasUpdate && !updateBridge.ready_to_install
                }
                AppButton {
                    danger: true
                    objectName: "updateDialogApplyButton"
                    outline: true
                    text: qsTr("重启并安装")
                    visible: updateBridge.ready_to_install
                }
                AppButton {
                    objectName: "updateDialogCloseButton"
                    text: qsTr("关闭")
                }
            }
        }
    }
}
