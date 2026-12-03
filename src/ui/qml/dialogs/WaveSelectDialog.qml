// Copyright (c) 2026 CrimsonSeraph(ltyy.leoyu@gmail.com)
// SPDX-License-Identifier: GPL-3.0-only

import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

// 选择波形对话框：列出波形库，点击行即指派到目标通道；也可创建新波形或删除。
AppDialog {
    id: dialog

    objectName: "waveSelectDialog"
    preferredHeight: ComponentStyle.dialogWaveSelectHeight
    // 令牌值是理想尺寸，由 AppDialog 钳制到视口内，避免最小窗口下对话框被裁掉底部按钮
    preferredWidth: ComponentStyle.dialogWaveSelectWidth
    title: qsTr("选择波形")

    // 底部按钮区：左次要（关闭）、右主操作（创建波形）
    footer: Item {
        // 上边距 = spacingLg（与内容区留白），左右与下边距 = spacingMd（与内容区内缩对齐）
        implicitHeight: waveSelectFooter.implicitHeight + Metrics.spacingLg + Metrics.spacingMd

        RowLayout {
            id: waveSelectFooter

            anchors.bottomMargin: Metrics.spacingMd
            anchors.fill: parent
            anchors.leftMargin: Metrics.spacingMd
            anchors.rightMargin: Metrics.spacingMd
            anchors.topMargin: Metrics.spacingLg
            spacing: Metrics.spacingMd

            AppButton {
                objectName: "waveSelectCloseButton"
                text: qsTr("关闭")
            }
            Item {
                Layout.fillWidth: true
            }
            AppButton {
                objectName: "waveSelectCreateButton"
                primary: true
                text: qsTr("创建波形")
            }
        }
    }

    ColumnLayout {
        anchors.fill: parent
        spacing: Metrics.spacingMd

        Text {
            color: Theme.textSecondary
            font.pixelSize: Typography.fontBody
            text: qsTr("目标通道：%1").arg(waveBridge.targetChannel)
        }
        ListView {
            id: waveList

            Layout.fillHeight: true
            Layout.fillWidth: true
            clip: true
            model: waveBridge.waves
            objectName: "waveLibraryList"
            spacing: Metrics.spacingXs

            delegate: Rectangle {
                border.color: Theme.divider
                border.width: Metrics.borderWidth
                color: Theme.surfaceAlt
                height: 52
                radius: Metrics.radiusSm
                width: waveList.width

                RowLayout {
                    anchors.fill: parent
                    anchors.margins: Metrics.spacingMd
                    spacing: Metrics.spacingMd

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
                        text: qsTr("%1 帧 · %2ms").arg(modelData.frameCount).arg(modelData.durationMs)
                    }

                    // 已指派到通道的行就地标出，省得用户回首页确认
                    StatusBadge {
                        level: 0
                        objectName: "waveCurrentABadge"
                        text: qsTr("当前 A")
                        visible: waveBridge.currentA === modelData.name
                    }
                    StatusBadge {
                        level: 0
                        objectName: "waveCurrentBBadge"
                        text: qsTr("当前 B")
                        visible: waveBridge.currentB === modelData.name
                    }
                    AppButton {
                        property string waveName: modelData.name

                        danger: true
                        objectName: "waveDeleteClick"
                        text: qsTr("删除")
                    }
                }
                MouseArea {
                    property string waveName: modelData.name

                    anchors.fill: parent
                    objectName: "waveSelectClick"
                    // 让行热区位于删除按钮下层
                    z: -1
                }
            }

            // 空态：库为空时给出下一步指引
            Text {
                anchors.centerIn: parent
                color: Theme.textMuted
                font.pixelSize: Typography.fontBody
                horizontalAlignment: Text.AlignHCenter
                objectName: "waveLibraryEmptyText"
                text: qsTr("波形库为空，点击下方「创建波形」新建一个")
                visible: waveBridge.waves.length === 0
                width: parent.width - Metrics.spacingXl * 2
                wrapMode: Text.WordWrap
            }
        }
    }
}
