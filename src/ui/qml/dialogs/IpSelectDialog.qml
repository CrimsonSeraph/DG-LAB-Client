// Copyright (c) 2026 CrimsonSeraph(ltyy.leoyu@gmail.com)
// SPDX-License-Identifier: GPL-3.0-only

import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

// 选择网卡 IP 对话框：左右两列维护黑/白名单，下方列出过滤后的候选地址，点行即选中。
AppDialog {
    id: dialog

    // 待写入地址字段的候选（C++ 侧在点击行时写入，确定后才落到地址与二维码）
    property string pendingIp: ""

    objectName: "ipSelectDialog"
    preferredHeight: ComponentStyle.dialogWaveEditorHeight
    // 宽度取「列表对话框 + 侧栏」两枚令牌之和，容纳左右两列；高度沿用编辑器对话框令牌
    preferredWidth: ComponentStyle.dialogWaveSelectWidth + ComponentStyle.dialogSidePanelWidth
    title: qsTr("选择网卡 IP")

    // 底部按钮区：恢复自动选择在左，确定 / 取消在右
    footer: Item {
        implicitHeight: ipSelectFooter.implicitHeight + Metrics.spacingLg + Metrics.spacingMd

        RowLayout {
            id: ipSelectFooter

            anchors.fill: parent
            anchors.leftMargin: Metrics.spacingMd
            anchors.rightMargin: Metrics.spacingMd
            anchors.topMargin: Metrics.spacingLg
            spacing: Metrics.spacingMd

            AppButton {
                objectName: "ipSelectAutoButton"
                text: qsTr("恢复自动选择")
            }
            Item {
                Layout.fillWidth: true
            }
            AppButton {
                enabled: dialog.pendingIp.length > 0
                objectName: "ipSelectConfirmButton"
                primary: true
                text: qsTr("确定")
            }
            AppButton {
                objectName: "ipSelectCancelButton"
                text: qsTr("取消")
            }
        }
    }

    ColumnLayout {
        anchors.fill: parent
        spacing: Metrics.spacingMd

        RowLayout {
            Layout.fillWidth: true
            spacing: Metrics.spacingLg

            // 左列：黑名单（网卡名或描述包含即忽略）
            ColumnLayout {
                Layout.alignment: Qt.AlignTop
                Layout.fillWidth: true
                spacing: Metrics.spacingXs

                Text {
                    color: Theme.textSecondary
                    font.pixelSize: Typography.fontBody
                    text: qsTr("黑名单关键词（网卡名或描述包含则忽略）")
                }
                ListView {
                    Layout.fillWidth: true
                    Layout.preferredHeight: ComponentStyle.inputHeight * 3
                    clip: true
                    model: device.ipSelector.blacklist
                    objectName: "ipBlacklistList"
                    spacing: Metrics.spacing2xs

                    delegate: Rectangle {
                        border.color: Theme.divider
                        border.width: Metrics.borderWidth
                        color: Theme.surfaceAlt
                        height: ComponentStyle.dialogListRowHeight
                        radius: Metrics.radiusSm
                        width: ListView.view.width

                        Text {
                            anchors.left: parent.left
                            anchors.leftMargin: Metrics.spacingMd
                            anchors.right: blackRemoveButton.left
                            anchors.rightMargin: Metrics.spacingSm
                            anchors.verticalCenter: parent.verticalCenter
                            color: Theme.textPrimary
                            elide: Text.ElideRight
                            font.pixelSize: Typography.fontBody
                            text: modelData
                        }
                        AppButton {
                            id: blackRemoveButton

                            property string keyword: modelData

                            anchors.right: parent.right
                            anchors.rightMargin: Metrics.spacingXs
                            anchors.verticalCenter: parent.verticalCenter
                            danger: true
                            height: ComponentStyle.dialogListRowHeight - Metrics.spacingXs
                            objectName: "ipBlacklistRemoveClick"
                            outline: true
                            text: qsTr("删除")
                        }
                    }

                    Text {
                        anchors.centerIn: parent
                        color: Theme.textMuted
                        font.pixelSize: Typography.fontBody
                        objectName: "ipBlacklistEmpty"
                        text: qsTr("黑名单为空，所有网卡都会进入候选")
                        visible: device.ipSelector.blacklist.length === 0
                    }
                }
                RowLayout {
                    Layout.fillWidth: true
                    spacing: Metrics.spacingXs

                    AppTextField {
                        Layout.fillWidth: true
                        objectName: "ipBlacklistField"
                        placeholderText: qsTr("输入关键词")
                    }
                    AppButton {
                        objectName: "ipBlacklistAddButton"
                        text: qsTr("添加")
                    }
                }
            }

            // 右列：白名单（匹配即优先选择）
            ColumnLayout {
                Layout.alignment: Qt.AlignTop
                Layout.fillWidth: true
                spacing: Metrics.spacingXs

                Text {
                    color: Theme.textSecondary
                    font.pixelSize: Typography.fontBody
                    text: qsTr("白名单关键词（匹配则优先选择）")
                }
                ListView {
                    Layout.fillWidth: true
                    Layout.preferredHeight: ComponentStyle.inputHeight * 3
                    clip: true
                    model: device.ipSelector.whitelist
                    objectName: "ipWhitelistList"
                    spacing: Metrics.spacing2xs

                    delegate: Rectangle {
                        border.color: Theme.divider
                        border.width: Metrics.borderWidth
                        color: Theme.surfaceAlt
                        height: ComponentStyle.dialogListRowHeight
                        radius: Metrics.radiusSm
                        width: ListView.view.width

                        Text {
                            anchors.left: parent.left
                            anchors.leftMargin: Metrics.spacingMd
                            anchors.right: whiteRemoveButton.left
                            anchors.rightMargin: Metrics.spacingSm
                            anchors.verticalCenter: parent.verticalCenter
                            color: Theme.textPrimary
                            elide: Text.ElideRight
                            font.pixelSize: Typography.fontBody
                            text: modelData
                        }
                        AppButton {
                            id: whiteRemoveButton

                            property string keyword: modelData

                            anchors.right: parent.right
                            anchors.rightMargin: Metrics.spacingXs
                            anchors.verticalCenter: parent.verticalCenter
                            danger: true
                            height: ComponentStyle.dialogListRowHeight - Metrics.spacingXs
                            objectName: "ipWhitelistRemoveClick"
                            outline: true
                            text: qsTr("删除")
                        }
                    }

                    Text {
                        anchors.centerIn: parent
                        color: Theme.textMuted
                        font.pixelSize: Typography.fontBody
                        objectName: "ipWhitelistEmpty"
                        text: qsTr("白名单为空，按枚举顺序取第一个候选")
                        visible: device.ipSelector.whitelist.length === 0
                    }
                }
                RowLayout {
                    Layout.fillWidth: true
                    spacing: Metrics.spacingXs

                    AppTextField {
                        Layout.fillWidth: true
                        objectName: "ipWhitelistField"
                        placeholderText: qsTr("输入关键词")
                    }
                    AppButton {
                        objectName: "ipWhitelistAddButton"
                        text: qsTr("添加")
                    }
                }
            }
        }
        RowLayout {
            Layout.fillWidth: true
            spacing: Metrics.spacingMd

            Text {
                color: Theme.textSecondary
                font.pixelSize: Typography.fontBody
                objectName: "ipSelectActiveText"
                text: qsTr("当前使用：%1").arg(device.ipSelector.activeIp)
            }
            Item {
                Layout.fillWidth: true
            }
            Text {
                color: Theme.textMuted
                font.pixelSize: Typography.fontBody
                text: qsTr("点击某行选中，确定后写入地址")
            }
        }

        // 候选地址：网卡名 / 描述 / 地址，选中行描边转 accent 并带「已选中」徽标
        ListView {
            Layout.fillHeight: true
            Layout.fillWidth: true
            clip: true
            model: device.ipSelector.candidates
            objectName: "ipCandidateList"
            spacing: Metrics.spacingXs

            delegate: Rectangle {
                border.color: dialog.pendingIp === modelData.address ? Theme.accent : Theme.divider
                border.width: Metrics.borderWidth
                color: dialog.pendingIp === modelData.address ? Theme.surfaceAlt : Theme.surface
                height: ComponentStyle.dialogListRowHeight + Metrics.spacingSm
                radius: Metrics.radiusSm
                width: ListView.view.width

                RowLayout {
                    anchors.fill: parent
                    anchors.margins: Metrics.spacingMd
                    spacing: Metrics.spacingMd

                    Text {
                        color: Theme.textPrimary
                        elide: Text.ElideRight
                        font.bold: true
                        font.pixelSize: Typography.fontBody
                        text: modelData.name
                    }
                    Text {
                        Layout.fillWidth: true
                        color: Theme.textMuted
                        elide: Text.ElideRight
                        font.pixelSize: Typography.fontBody
                        text: modelData.description
                    }
                    StatusBadge {
                        level: 1
                        objectName: "ipCandidateSelectedBadge"
                        text: qsTr("已选中")
                        visible: dialog.pendingIp === modelData.address
                    }
                    Text {
                        color: Theme.accent
                        font.bold: true
                        font.pixelSize: Typography.fontBody
                        text: modelData.address
                    }
                }
                MouseArea {
                    property string address: modelData.address

                    anchors.fill: parent
                    cursorShape: Qt.PointingHandCursor
                    hoverEnabled: true
                    objectName: "ipCandidateClick"
                }
            }

            Text {
                anchors.centerIn: parent
                color: Theme.textMuted
                font.pixelSize: Typography.fontBody
                objectName: "ipCandidateEmpty"
                text: qsTr("没有可用网卡，请检查名单或在地址栏手动填写")
                visible: device.ipSelector.candidates.length === 0
            }
        }
    }
}
