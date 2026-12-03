// Copyright (c) 2026 CrimsonSeraph(ltyy.leoyu@gmail.com)
// SPDX-License-Identifier: GPL-3.0-only

import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

// 创建/编辑波形对话框：左侧段落编辑，右侧实时预览、原始 V3 帧与发送/保存。
AppDialog {
    id: dialog

    // 草稿可能有未保存改动：关闭只走「关闭」按钮（由 C++ 判断后弹确认），不用 Esc/点外自动关
    closePolicy: Popup.NoAutoClose
    objectName: "waveEditorDialog"
    preferredHeight: ComponentStyle.dialogWaveEditorHeight
    // 令牌值是理想尺寸，由 AppDialog 钳制到视口内，避免最小窗口下对话框被裁掉底部按钮
    preferredWidth: ComponentStyle.dialogWaveEditorWidth
    // 标题按草稿是否已对应库中波形区分：新建 →「新建波形」，载入/已保存 →「波形编辑 · 名称」。
    // 判定只用既有 API（draftName 与 waves 列表）；WaveBridge 未暴露「是否编辑中」标志
    title: {
        var list = waveBridge.waves;
        for (var i = 0; i < list.length; i++) {
            if (list[i].name === waveBridge.draftName) {
                return qsTr("波形编辑 · %1").arg(waveBridge.draftName);
            }
        }
        return qsTr("新建波形");
    }

    // 底部按钮区：左次要（关闭）、右主操作（保存到波形库）
    footer: Item {
        // 上边距 = spacingLg（与内容区留白），左右与下边距 = spacingMd（与内容区内缩对齐）
        implicitHeight: waveFooter.implicitHeight + Metrics.spacingLg + Metrics.spacingMd

        RowLayout {
            id: waveFooter

            anchors.bottomMargin: Metrics.spacingMd
            anchors.fill: parent
            anchors.leftMargin: Metrics.spacingMd
            anchors.rightMargin: Metrics.spacingMd
            anchors.topMargin: Metrics.spacingLg
            spacing: Metrics.spacingMd

            AppButton {
                objectName: "waveEditorCloseButton"
                text: qsTr("关闭")
            }
            Item {
                Layout.fillWidth: true
            }
            AppButton {
                objectName: "waveSendAButton"
                text: qsTr("发送到 A")
            }
            AppButton {
                objectName: "waveSendBButton"
                text: qsTr("发送到 B")
            }
            AppButton {
                objectName: "waveSaveButton"
                primary: true
                text: qsTr("保存到波形库")
            }
        }
    }

    RowLayout {
        anchors.fill: parent
        spacing: Metrics.spacingLg

        // 左：段落
        ColumnLayout {
            Layout.fillHeight: true
            Layout.preferredWidth: 350
            spacing: Metrics.spacingMd

            Text {
                color: Theme.textSecondary
                font.pixelSize: Typography.fontBody
                text: qsTr("波形名称")
            }
            AppTextField {
                id: nameField

                Layout.fillWidth: true
                objectName: "waveNameField"
                text: waveBridge.draftName
            }
            Text {
                color: Theme.textSecondary
                font.pixelSize: Typography.fontBody
                text: qsTr("段落（点击选中后编辑参数）")
            }
            ListView {
                id: sectionList

                Layout.fillWidth: true
                Layout.preferredHeight: 160
                clip: true
                model: waveBridge.draftSections
                objectName: "waveSectionList"
                spacing: Metrics.spacing2xs

                delegate: Rectangle {
                    border.color: modelData.selected ? Theme.accent : Theme.divider
                    border.width: Metrics.borderWidth
                    color: modelData.selected ? Theme.selectionBg : Theme.surfaceAlt
                    height: ComponentStyle.dialogListRowHeight
                    radius: Metrics.radiusXs
                    width: sectionList.width

                    Text {
                        anchors.left: parent.left
                        anchors.leftMargin: Metrics.spacingMd
                        anchors.verticalCenter: parent.verticalCenter
                        color: Theme.textSecondary
                        font.pixelSize: Typography.fontBody
                        text: "#" + (modelData.index + 1) + "  " + modelData.summary
                    }
                    MouseArea {
                        property int sectionIndex: modelData.index

                        anchors.fill: parent
                        objectName: "waveSectionClick"
                    }
                }
            }
            RowLayout {
                Layout.fillWidth: true
                spacing: Metrics.spacingMd

                AppButton {
                    objectName: "waveAddSectionButton"
                    text: qsTr("添加段落")
                }
                AppButton {
                    objectName: "waveRemoveSectionButton"
                    text: qsTr("删除段落")
                }
                Item {
                    Layout.fillWidth: true
                }
            }
            GridLayout {
                columnSpacing: Metrics.spacingMd
                columns: 2
                rowSpacing: Metrics.spacingSm

                Text {
                    color: Theme.textSecondary
                    font.pixelSize: Typography.fontBody
                    text: qsTr("时长 (ms)")
                }
                AppSpinBox {
                    id: durationSpin

                    Layout.fillWidth: true
                    editable: true
                    from: 100
                    objectName: "waveSectionDurationSpin"
                    stepSize: 100
                    to: 60000

                    Binding {
                        property: "value"
                        target: durationSpin
                        value: waveBridge.sectionDuration
                    }
                }
                Text {
                    color: Theme.textSecondary
                    font.pixelSize: Typography.fontBody
                    text: qsTr("起始频率 (Hz)")
                }
                AppSpinBox {
                    id: freqStartSpin

                    Layout.fillWidth: true
                    editable: true
                    from: 10
                    objectName: "waveSectionFreqStartSpin"
                    to: 240

                    Binding {
                        property: "value"
                        target: freqStartSpin
                        value: waveBridge.sectionFreqStart
                    }
                }
                Text {
                    color: Theme.textSecondary
                    font.pixelSize: Typography.fontBody
                    text: qsTr("结束频率 (Hz)")
                }
                AppSpinBox {
                    id: freqEndSpin

                    Layout.fillWidth: true
                    editable: true
                    from: 10
                    objectName: "waveSectionFreqEndSpin"
                    to: 240

                    Binding {
                        property: "value"
                        target: freqEndSpin
                        value: waveBridge.sectionFreqEnd
                    }
                }
                Text {
                    color: Theme.textSecondary
                    font.pixelSize: Typography.fontBody
                    text: qsTr("起始强度")
                }
                AppSpinBox {
                    id: strengthStartSpin

                    Layout.fillWidth: true
                    editable: true
                    from: 0
                    objectName: "waveSectionStrengthStartSpin"
                    to: 100

                    Binding {
                        property: "value"
                        target: strengthStartSpin
                        value: waveBridge.sectionStrengthStart
                    }
                }
                Text {
                    color: Theme.textSecondary
                    font.pixelSize: Typography.fontBody
                    text: qsTr("结束强度")
                }
                AppSpinBox {
                    id: strengthEndSpin

                    Layout.fillWidth: true
                    editable: true
                    from: 0
                    objectName: "waveSectionStrengthEndSpin"
                    to: 100

                    Binding {
                        property: "value"
                        target: strengthEndSpin
                        value: waveBridge.sectionStrengthEnd
                    }
                }
            }
            AppButton {
                Layout.fillWidth: true
                objectName: "waveApplySectionButton"
                text: qsTr("应用段落参数")
            }

            // 状态行：失败原因优先（红字），否则提示草稿是否已保存
            Text {
                Layout.fillWidth: true
                color: waveBridge.lastError.length > 0 ? Theme.danger : Theme.textMuted
                font.pixelSize: Typography.fontBody
                objectName: "waveEditorStatusLine"
                text: {
                    if (waveBridge.lastError.length > 0) {
                        return waveBridge.lastError;
                    }
                    return waveBridge.draftDirty ? qsTr("草稿未保存") : qsTr("已保存");
                }
                wrapMode: Text.WordWrap
            }
            Item {
                Layout.fillHeight: true
            }
        }

        // 右：预览与帧
        ColumnLayout {
            Layout.fillHeight: true
            Layout.fillWidth: true
            spacing: Metrics.spacingMd

            WavePreview {
                Layout.fillWidth: true
                Layout.preferredHeight: 160
                points: waveBridge.draftPoints
            }
            Text {
                color: Theme.textMuted
                font.pixelSize: Typography.fontBody
                text: qsTr("%1 帧 · %2ms（每帧 100ms）").arg(waveBridge.draftFrameCount).arg(waveBridge.draftDurationMs)
            }
            Text {
                color: Theme.textSecondary
                font.pixelSize: Typography.fontBody
                text: qsTr("原始 V3 帧（每行一个 8 字节 HEX，可粘贴后应用）")
            }
            ScrollView {
                Layout.fillHeight: true
                Layout.fillWidth: true
                clip: true

                AppTextArea {
                    id: rawArea

                    font.family: Typography.fontMonoFamily
                    font.pixelSize: Typography.fontBody
                    objectName: "waveRawFramesArea"
                    text: waveBridge.draftFramesText
                    wrapMode: TextArea.NoWrap

                    Binding {
                        property: "text"
                        target: rawArea
                        value: waveBridge.draftFramesText
                    }
                }
            }
            RowLayout {
                Layout.fillWidth: true
                spacing: Metrics.spacingMd

                AppButton {
                    objectName: "waveApplyRawButton"
                    text: qsTr("应用原始帧")
                }
                Item {
                    Layout.fillWidth: true
                }
            }
        }
    }
}
