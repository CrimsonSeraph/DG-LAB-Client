// Copyright (c) 2026 CrimsonSeraph(ltyy.leoyu@gmail.com)
// SPDX-License-Identifier: GPL-3.0-only

import QtQuick
import QtQuick.Layouts

Item {
    id: page

    // 下拉模型用 { text } 对象并配 textRole：AppComboBox 的委托只在 textRole 非空时取模型字段
    readonly property var levelModel: [
        {
            text: "DEBUG"
        },
        {
            text: "INFO"
        },
        {
            text: "WARN"
        },
        {
            text: "ERROR"
        }
    ]
    readonly property var levelNames: ["DEBUG", "INFO", "WARN", "ERROR", "NONE"]
    readonly property var rangeModel: [
        {
            text: qsTr("仅该级别")
        },
        {
            text: qsTr("该级别及以上")
        },
        {
            text: qsTr("该级别及以下")
        }
    ]

    objectName: "logPage"

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: Metrics.pageMargin
        spacing: Metrics.cardSpacing

        PageHeader {
            Layout.fillWidth: true
            subtitle: qsTr("运行日志 %1 条 · 界面级别 %2").arg(logBridge.messages.length).arg(page.levelNames[logBridge.levelFilter])
            title: qsTr("日志")
        }
        Rectangle {
            Layout.fillHeight: true
            Layout.fillWidth: true
            Layout.minimumHeight: ComponentStyle.logCardHeight
            border.color: Theme.border
            border.width: Metrics.borderWidth
            color: Theme.surface
            objectName: "logPanel"
            radius: Metrics.cardRadius

            ColumnLayout {
                anchors.fill: parent
                anchors.margins: Metrics.cardPadding
                spacing: ComponentStyle.groupTitleGap

                RowLayout {
                    Layout.fillWidth: true
                    spacing: Metrics.spacingMd

                    Text {
                        color: Theme.textPrimary
                        font.bold: true
                        font.pixelSize: Typography.fontSubtitle
                        text: qsTr("运行日志")
                    }
                    Item {
                        Layout.fillWidth: true
                    }
                    Text {
                        color: Theme.textSecondary
                        font.pixelSize: Typography.fontBody
                        text: qsTr("级别")
                    }
                    AppComboBox {
                        Layout.preferredWidth: ComponentStyle.inputMinWidth
                        currentIndex: logBridge.levelFilter
                        model: page.levelModel
                        objectName: "logLevelCombo"
                        textRole: "text"
                    }
                    AppButton {
                        objectName: "logRefreshButton"
                        text: qsTr("刷新")
                    }
                    AppButton {
                        objectName: "logClearButton"
                        text: qsTr("清空")
                    }
                }
                ListView {
                    id: logList

                    property bool stickToBottom: true

                    Layout.fillHeight: true
                    Layout.fillWidth: true
                    Layout.minimumHeight: ComponentStyle.logListMinHeight
                    clip: true
                    model: logBridge.messages
                    objectName: "logList"
                    spacing: 0

                    delegate: Rectangle {
                        color: Theme.transparentFill
                        height: ComponentStyle.logRowHeight
                        width: logList.width

                        Text {
                            anchors.left: parent.left
                            anchors.verticalCenter: parent.verticalCenter
                            color: modelData.level >= 3 ? Theme.danger : (modelData.level === 2 ? Theme.warning : Theme.textSecondary)
                            elide: Text.ElideRight
                            font.family: Typography.fontMonoFamily
                            font.pixelSize: Typography.fontBody
                            text: modelData.text
                            width: parent.width
                        }
                    }

                    Binding {
                        property: "contentY"
                        restoreMode: Binding.RestoreNone
                        target: logList
                        value: Math.max(0, logList.contentHeight - logList.height)
                        when: logList.stickToBottom
                    }
                }
            }
        }
        Rectangle {
            Layout.fillWidth: true
            border.color: Theme.border
            border.width: Metrics.borderWidth
            color: Theme.surface
            implicitHeight: exportColumn.implicitHeight + Metrics.cardPadding * 2
            objectName: "logExportPanel"
            radius: Metrics.cardRadius

            ColumnLayout {
                id: exportColumn

                anchors.fill: parent
                anchors.margins: Metrics.cardPadding
                spacing: ComponentStyle.groupTitleGap

                RowLayout {
                    Layout.fillWidth: true
                    spacing: Metrics.spacingMd

                    Text {
                        color: Theme.textPrimary
                        font.bold: true
                        font.pixelSize: Typography.fontSubtitle
                        text: qsTr("日志导出")
                    }
                    Item {
                        Layout.fillWidth: true
                    }
                    AppButton {
                        objectName: "logExportButton"
                        text: qsTr("导出日志")
                    }
                }
                RowLayout {
                    Layout.fillWidth: true
                    spacing: Metrics.spacingMd

                    Text {
                        color: Theme.textSecondary
                        font.pixelSize: Typography.fontBody
                        text: qsTr("导出级别")
                    }
                    AppComboBox {
                        Layout.preferredWidth: ComponentStyle.inputMinWidth
                        currentIndex: logBridge.exportLevel
                        model: page.levelModel
                        objectName: "logExportLevelCombo"
                        textRole: "text"
                    }
                    Text {
                        color: Theme.textSecondary
                        font.pixelSize: Typography.fontBody
                        text: qsTr("导出范围")
                    }
                    AppComboBox {
                        Layout.preferredWidth: ComponentStyle.inputMinWidth
                        currentIndex: logBridge.exportRange
                        model: page.rangeModel
                        objectName: "logExportRangeCombo"
                        textRole: "text"
                    }
                    Text {
                        color: Theme.textSecondary
                        font.pixelSize: Typography.fontBody
                        text: qsTr("导出目录")
                    }
                    AppTextField {
                        Layout.fillWidth: true
                        Layout.preferredWidth: 0
                        objectName: "logExportDirField"
                        placeholderText: qsTr("相对程序目录或绝对路径")
                        text: logBridge.exportDirConfig
                    }
                    AppButton {
                        objectName: "logExportDirApplyButton"
                        text: qsTr("应用目录")
                    }
                }
                Text {
                    Layout.fillWidth: true
                    color: Theme.textMuted
                    elide: Text.ElideMiddle
                    font.pixelSize: Typography.fontBody
                    text: qsTr("导出目录：%1 · 相对路径基于程序目录解析").arg(logBridge.exportDir)
                }
            }
        }
    }
}
