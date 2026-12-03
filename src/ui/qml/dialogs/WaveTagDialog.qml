// Copyright (c) 2026 CrimsonSeraph(ltyy.leoyu@gmail.com)
// SPDX-License-Identifier: GPL-3.0-only

import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

// 波形标签选择器：按分类分组勾选 / 取消当前波形的标签，新建标签（自动入库）
// 分类标题只读（改名与调序在波形设置页的标签分类里做）
AppDialog {
    id: dialog

    objectName: "waveTagDialog"
    preferredHeight: ComponentStyle.dialogWaveSelectHeight
    // 令牌值是理想尺寸，由 AppDialog 钳制到视口内，避免最小窗口下对话框被裁掉底部按钮
    preferredWidth: ComponentStyle.dialogWaveSelectWidth
    title: qsTr("编辑标签 · %1").arg(waveBridge.tagTargetName)

    footer: Item {
        implicitHeight: tagFooter.implicitHeight + Metrics.spacingLg + Metrics.spacingMd

        RowLayout {
            id: tagFooter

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
                objectName: "waveTagDialogCloseButton"
                primary: true
                text: qsTr("完成")
            }
        }
    }

    ColumnLayout {
        anchors.fill: parent
        spacing: Metrics.spacingMd

        Text {
            Layout.fillWidth: true
            color: Theme.textSecondary
            font.pixelSize: Typography.fontBody
            text: qsTr("勾选即写入该波形；取消勾选只从波形上移除，不删除标签库里的标签。")
            wrapMode: Text.WordWrap
        }

        // 标签按分类分组：顺序即展示顺序，每组标题只有分类名
        Flickable {
            id: tagCategoryView

            Layout.fillHeight: true
            Layout.fillWidth: true
            boundsBehavior: Flickable.StopAtBounds
            clip: true
            contentHeight: tagCategoryColumn.implicitHeight
            contentWidth: width

            ScrollBar.vertical: ScrollBar {
                padding: 0
                policy: ScrollBar.AsNeeded
                width: Metrics.spacingSm
            }

            Column {
                id: tagCategoryColumn

                objectName: "waveTagDialogList"
                spacing: Metrics.spacingLg
                width: tagCategoryView.width

                Repeater {
                    model: waveBridge.tagCategories

                    delegate: Column {
                        id: tagCategoryBlock

                        spacing: Metrics.spacingXs
                        width: tagCategoryColumn.width

                        RowLayout {
                            spacing: Metrics.spacingSm
                            width: parent.width

                            Text {
                                Layout.fillWidth: true
                                color: Theme.textSecondary
                                elide: Text.ElideRight
                                font.pixelSize: Typography.fontBody
                                text: modelData.name
                            }
                            Text {
                                color: Theme.textMuted
                                font.pixelSize: Typography.fontBody
                                text: qsTr("暂无标签")
                                visible: modelData.tags.length === 0
                            }
                        }
                        Repeater {
                            model: modelData.tags

                            delegate: Rectangle {
                                border.color: modelData.checked ? Theme.accent : Theme.divider
                                border.width: Metrics.borderWidth
                                color: Theme.surfaceAlt
                                height: Metrics.buttonHeight + Metrics.spacingMd
                                radius: Metrics.radiusSm
                                width: tagCategoryBlock.width

                                RowLayout {
                                    anchors.fill: parent
                                    anchors.leftMargin: Metrics.spacingMd
                                    anchors.margins: Metrics.spacingXs
                                    spacing: Metrics.spacingMd

                                    // 勾选指示：纯展示，点选由 C++ 按 objectName 连接
                                    Rectangle {
                                        border.color: modelData.checked ? Theme.accent : Theme.border
                                        border.width: Metrics.borderWidth
                                        color: modelData.checked ? Theme.accent : Theme.surface
                                        implicitHeight: ComponentStyle.checkIndicatorSize
                                        implicitWidth: ComponentStyle.checkIndicatorSize
                                        radius: Metrics.radiusXs

                                        Text {
                                            anchors.centerIn: parent
                                            color: Theme.accentText
                                            font.pixelSize: Typography.fontBody
                                            text: "✓"
                                            visible: modelData.checked
                                        }
                                    }

                                    // 内置标签：锁标识 + 不可删除
                                    AppIcon {
                                        color: Theme.textMuted
                                        icon: "f023"
                                        size: Typography.fontBody
                                        visible: modelData.builtin
                                    }
                                    Text {
                                        Layout.fillWidth: true
                                        color: Theme.textPrimary
                                        elide: Text.ElideRight
                                        font.pixelSize: Typography.fontBody
                                        text: modelData.name
                                    }
                                    Text {
                                        color: Theme.textMuted
                                        font.pixelSize: Typography.fontBody
                                        text: qsTr("%1 个波形在用").arg(modelData.usage)
                                        visible: modelData.usage > 0
                                    }

                                    // 内置表挂在官方波形上的标签：锁定，热区不可点
                                    StatusBadge {
                                        level: 2
                                        text: qsTr("锁定")
                                        visible: modelData.locked
                                    }
                                    StatusBadge {
                                        level: 0
                                        text: qsTr("内置")
                                        visible: modelData.builtin
                                    }
                                    AppButton {
                                        property string tagName: modelData.name

                                        danger: true
                                        objectName: "waveTagDeleteClick"
                                        outline: true
                                        text: qsTr("删除")
                                        visible: !modelData.builtin
                                    }
                                }
                                MouseArea {
                                    property string tagName: modelData.name

                                    anchors.fill: parent
                                    enabled: !modelData.locked
                                    objectName: "waveTagToggleClick"
                                    // 让行热区位于删除按钮下层；锁定的标签不接收点选
                                    z: -1
                                }
                            }
                        }
                    }
                }
            }
        }

        // 新建：入库并勾选到当前波形
        RowLayout {
            Layout.fillWidth: true
            spacing: Metrics.spacingMd

            AppTextField {
                Layout.fillWidth: true
                objectName: "waveTagDialogNewField"
                placeholderText: qsTr("新建标签名（最多 %1 个字符）").arg(waveBridge.tagMaxLength)
            }
            AppButton {
                objectName: "waveTagDialogCreateButton"
                primary: true
                text: qsTr("新建并勾选")
            }
        }
    }
}
