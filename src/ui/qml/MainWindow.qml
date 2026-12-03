// Copyright (c) 2026 CrimsonSeraph(ltyy.leoyu@gmail.com)
// SPDX-License-Identifier: GPL-3.0-only

import QtQuick
import QtQuick.Controls
import QtQuick.Dialogs
import QtQuick.Layouts

// 主窗口：左侧导航（图标 + 文字）+ 内容区 + 底部状态栏。
ApplicationWindow {
    id: root

    readonly property int appCount: device.appClientCount

    // 连接状态统一口径：蓝牙已连接链路数（多台累加）+ APP 在线客户端数（来源 device.appClientCount）
    readonly property int bleCount: ble.connectedLinkCount
    readonly property bool compactNav: Responsive.isCompactNav(width)
    readonly property int connectionCount: bleCount + appCount
    readonly property int pageDevice: 7

    // 页面索引与 AppBridge::Page 的枚举值逐项对应，同时决定 pageStack 的条目顺序
    readonly property int pageHome: 0
    readonly property int pageLog: 6
    readonly property int pageMarket: 8
    readonly property int pageMiniGame: 5
    readonly property int pagePluginCenter: 3
    readonly property int pageWave: 4

    color: Theme.windowBg
    height: 800
    minimumHeight: Responsive.minWindowHeight
    minimumWidth: Responsive.minWindowWidth
    objectName: "mainWindow"
    title: app.appName + " [" + app.appVersion + "]"
    visible: true
    width: 1280

    // 处理器例外：主窗口关闭是窗口事件，点 × 只隐藏到托盘，退出只走托盘菜单
    onClosing: close => {
        close.accepted = false;
        tray.handleMainWindowClose();
    }

    // 左侧导航：页头钉顶、面板钉底，导航项夹在两者之间（空间不足时滚动）
    Rectangle {
        id: navigationBar

        anchors.bottom: parent.bottom
        anchors.left: parent.left
        anchors.top: parent.top
        color: Theme.surfaceAlt
        width: root.compactNav ? Metrics.navWidthCompact : Metrics.navWidth

        // 应用名与版本
        RowLayout {
            id: navHeader

            anchors.left: parent.left
            anchors.margins: Metrics.spacingMd
            anchors.right: parent.right
            anchors.top: parent.top
            height: Metrics.navHeaderHeight
            spacing: Metrics.spacingSm

            Image {
                Layout.preferredHeight: 40
                Layout.preferredWidth: 40
                fillMode: Image.PreserveAspectFit
                source: "qrc:/icon/assets/icon/dglab-client-128.png"
                sourceSize.height: 40
                sourceSize.width: 40
            }
            ColumnLayout {
                Layout.fillWidth: true
                Layout.preferredWidth: 0
                spacing: 0

                Text {
                    Layout.fillWidth: true
                    color: Theme.textPrimary
                    elide: Text.ElideRight
                    font.bold: true
                    font.pixelSize: Typography.fontSubtitle
                    text: app.appName
                }
                Text {
                    Layout.fillWidth: true
                    color: Theme.textMuted
                    elide: Text.ElideRight
                    font.pixelSize: Typography.fontBody
                    text: "v" + app.appVersion
                }
            }
        }

        // 导航项：图标暂用几何字符前缀，待图标资源落地后替换为图标列
        Flickable {
            id: navScroll

            anchors.bottom: panelFooter.top
            anchors.left: parent.left
            anchors.margins: Metrics.spacingMd
            anchors.right: parent.right
            anchors.top: navHeader.bottom
            boundsBehavior: Flickable.StopAtBounds
            clip: true
            contentHeight: navColumn.implicitHeight
            contentWidth: width
            interactive: contentHeight > height

            Column {
                id: navColumn

                spacing: Metrics.spacingXs
                width: navScroll.width

                NavButton {
                    id: navHomeButton

                    objectName: "navHomeButton"
                    selected: app.currentPage === root.pageHome
                    text: qsTr("主页")
                    width: parent.width

                    contentItem: NavItemContent {
                        glyph: "f015" // house
                        highlighted: navHomeButton.selected
                        label: navHomeButton.text
                    }
                }
                NavButton {
                    id: navDeviceButton

                    objectName: "navDeviceButton"
                    selected: app.currentPage === root.pageDevice
                    text: qsTr("设备管理")
                    width: parent.width

                    contentItem: NavItemContent {
                        glyph: "f2db" // microchip
                        highlighted: navDeviceButton.selected
                        label: navDeviceButton.text
                    }
                }
                NavButton {
                    id: navPluginCenterButton

                    objectName: "navPluginCenterButton"
                    selected: app.currentPage === root.pagePluginCenter
                    text: qsTr("插件中心")
                    width: parent.width

                    contentItem: NavItemContent {
                        glyph: "f12e" // puzzle-piece
                        highlighted: navPluginCenterButton.selected
                        label: navPluginCenterButton.text
                    }
                }

                // 导航顺序按使用频率排：市场紧跟其来源页（插件中心），枚举值与 pageStack 顺序不动
                NavButton {
                    id: navMarketButton

                    objectName: "navMarketButton"
                    selected: app.currentPage === root.pageMarket
                    text: qsTr("插件市场")
                    width: parent.width

                    contentItem: NavItemContent {
                        glyph: "f54e" // store
                        highlighted: navMarketButton.selected
                        label: navMarketButton.text
                    }
                }
                NavButton {
                    id: navWaveButton

                    objectName: "navWaveButton"
                    selected: app.currentPage === root.pageWave
                    text: qsTr("波形设置")
                    width: parent.width

                    contentItem: NavItemContent {
                        glyph: "f83e" // wave-square
                        highlighted: navWaveButton.selected
                        label: navWaveButton.text
                    }
                }
                NavButton {
                    id: navMiniGameButton

                    objectName: "navMiniGameButton"
                    selected: app.currentPage === root.pageMiniGame
                    text: qsTr("小游戏")
                    width: parent.width

                    contentItem: NavItemContent {
                        glyph: "f11b" // gamepad
                        highlighted: navMiniGameButton.selected
                        label: navMiniGameButton.text
                    }
                }
                NavButton {
                    id: navLogButton

                    objectName: "navLogButton"
                    selected: app.currentPage === root.pageLog
                    text: qsTr("日志")
                    width: parent.width

                    contentItem: NavItemContent {
                        glyph: "f15c" // file-lines
                        highlighted: navLogButton.selected
                        label: navLogButton.text
                    }
                }
            }
        }

        // 左下角常驻面板：设备连接状态 + 设置 / 关于 / 检查更新
        Rectangle {
            id: panelFooter

            anchors.bottom: parent.bottom
            anchors.left: parent.left
            anchors.margins: Metrics.spacingMd
            anchors.right: parent.right
            border.color: Theme.divider
            border.width: Metrics.borderWidth
            color: Theme.surface
            height: implicitHeight
            implicitHeight: footerColumn.implicitHeight + Metrics.spacingLg * 2
            objectName: "panelFooter"
            radius: Metrics.radiusMd

            ColumnLayout {
                id: footerColumn

                anchors.left: parent.left
                anchors.margins: Metrics.spacingLg
                anchors.right: parent.right
                anchors.top: parent.top
                spacing: Metrics.spacingSm

                // 设备连接状态（只读展示）：蓝牙与 APP 两种连接口径并列
                RowLayout {
                    Layout.fillWidth: true
                    objectName: "deviceStatusRow"
                    spacing: Metrics.spacingSm

                    Rectangle {
                        Layout.alignment: Qt.AlignTop
                        color: root.connectionCount > 0 ? Theme.success : Theme.textMuted
                        implicitHeight: Metrics.spacingMd
                        implicitWidth: Metrics.spacingMd
                        objectName: "deviceStatusDot"
                        radius: width / 2
                    }
                    ColumnLayout {
                        Layout.fillWidth: true
                        Layout.preferredWidth: 0
                        spacing: 0

                        Text {
                            Layout.fillWidth: true
                            color: Theme.textPrimary
                            elide: Text.ElideRight
                            font.pixelSize: Typography.fontBody
                            objectName: "deviceStatusName"
                            text: root.connectionCount > 0 ? qsTr("已连接设备 ×%1").arg(root.connectionCount) : qsTr("未连接设备")
                        }
                        Text {
                            Layout.fillWidth: true
                            color: root.bleCount > 0 ? Theme.success : Theme.textMuted
                            elide: Text.ElideRight
                            font.pixelSize: Typography.fontBody
                            objectName: "deviceStatusBle"
                            // 与看板设备卡、状态栏同一句文案：蓝牙链路条数为累加值
                            text: root.bleCount > 0 ? qsTr("蓝牙链路 %1 条").arg(root.bleCount) : qsTr("蓝牙未连接")
                        }
                        Text {
                            Layout.fillWidth: true
                            color: root.appCount > 0 ? Theme.success : Theme.textMuted
                            elide: Text.ElideRight
                            font.pixelSize: Typography.fontBody
                            objectName: "deviceStatusApp"
                            text: root.appCount > 0 ? qsTr("App 已连接 ×%1").arg(root.appCount) : qsTr("App 未连接")
                        }
                        Text {
                            Layout.fillWidth: true
                            color: Theme.textMuted
                            elide: Text.ElideRight
                            font.pixelSize: Typography.fontBody
                            objectName: "deviceStatusDevice"
                            text: ble.deviceName
                            visible: ble.connected && ble.deviceName !== ""
                        }
                    }
                }
                AppButton {
                    Layout.fillWidth: true
                    objectName: "panelSettingsButton"
                    text: qsTr("设置")
                }
                AppButton {
                    Layout.fillWidth: true
                    objectName: "panelAboutButton"
                    text: qsTr("关于")
                }
                AppButton {
                    Layout.fillWidth: true
                    enabled: !updateBridge.checking && !updateBridge.downloading
                    objectName: "panelCheckUpdateButton"
                    text: updateBridge.checking ? qsTr("检查中...") : qsTr("检查更新")
                }
            }
        }
    }

    // 内容区页面栈：条目顺序与 AppBridge::Page 一致，C++ 侧通过 app.currentPage 完成导航
    StackLayout {
        id: pageStack

        anchors.bottom: statusBar.top
        anchors.left: navigationBar.right
        anchors.right: parent.right
        anchors.top: parent.top
        currentIndex: app.currentPage
        objectName: "pageStack"

        HomePage {
            id: homePage

        }
        ConfigPage {
            id: configPage

        }
        AboutPage {
            id: aboutPage

        }
        PluginCenterPage {
            id: pluginCenterPage

        }
        WavePage {
            id: wavePage

        }
        MiniGamePage {
            id: miniGamePage

        }
        LogPage {
            id: logPage

        }
        DevicePage {
            id: devicePage

        }
        MarketPage {
            id: marketPage

        }
    }

    // 一次性反馈浮层：C++ 侧 app.showToast() 驱动，3 秒后自动消失
    Toast {
        id: toast

        bottomInset: Metrics.spacingXl + Metrics.statusBarHeight
    }

    // 波形库与波形编辑器（首页 / 配置页均可打开）
    WaveSelectDialog {
        id: waveSelectDialog

    }
    WaveEditorDialog {
        id: waveEditorDialog

    }

    // 波形导出对话框与名称冲突对话框（波形页「导出」/ 导入遇重名时由 C++ 打开）
    WaveExportDialog {
        id: waveExportDialog

    }
    WaveConflictDialog {
        id: waveConflictDialog

    }

    // 波形标签选择器（波形页「编辑标签」入口打开，C++ 侧按 objectName 驱动）
    WaveTagDialog {
        id: waveTagDialog

    }

    // 系统文件对话框：只负责挑选路径，JSON / .pulse 的读写全部落在 WaveLibrary
    FileDialog {
        defaultSuffix: waveBridge.exportFormatIndex === 1 ? "pulse" : (waveBridge.exportFormatIndex === 2 ? "zip" : "json")
        fileMode: FileDialog.SaveFile
        nameFilters: waveBridge.exportFormatIndex === 1 ? [qsTr("DG-LAB 波形 (*.pulse)")] : (waveBridge.exportFormatIndex === 2 ? [qsTr("波形归档 (*.zip)")] : [qsTr("JSON 波形数组 (*.json)")])
        objectName: "waveExportFileDialog"
        title: qsTr("导出波形")
    }
    FileDialog {
        fileMode: FileDialog.OpenFile
        nameFilters: [qsTr("波形文件 (*.json *.pulse *.zip)"), qsTr("JSON (*.json)"), qsTr(".pulse (*.pulse)"), qsTr("波形归档 (*.zip)")]
        objectName: "waveImportFileDialog"
        title: qsTr("导入波形")
    }

    // 规则可视化编辑器：独立顶层窗口（首页 / 配置页入口打开）
    RuleEditorDialog {
        id: ruleEditorDialog

    }

    // 软件更新对话框（左下角面板「检查更新」打开，C++ 侧按 objectName 驱动）
    UpdateDialog {
        id: updateDialog

    }

    // 网卡 IP 选择对话框（配置页「选择网卡 IP」打开，C++ 侧按 objectName 驱动）
    IpSelectDialog {
        id: ipSelectDialog

    }

    // 版本注意事项对话框（启动后由 NoticeBridge 请求、UiConnector 打开，确认一次即不再提示）
    NoticeDialog {
        id: noticeDialog

    }

    // 通用确认弹层（C++ 侧 UiConnector::ask_confirm 驱动，声明在最后以便盖在更新对话框之上）
    ConfirmDialog {
        id: confirmDialog

    }

    // 迷你窗：跟随主窗口生命周期，显示 / 锁定 / 关闭由 C++（UiConnector）驱动
    MiniWindow {
        id: miniWindow

    }

    // 底部状态栏
    Rectangle {
        id: statusBar

        anchors.bottom: parent.bottom
        anchors.left: navigationBar.right
        anchors.right: parent.right
        border.color: Theme.divider
        border.width: Metrics.borderWidth
        color: Theme.surface
        height: Metrics.statusBarHeight
        objectName: "statusBar"

        Text {
            id: statusLabel

            anchors.left: parent.left
            anchors.leftMargin: Metrics.spacingLg
            anchors.verticalCenter: parent.verticalCenter
            color: Theme.textSecondary
            elide: Text.ElideRight
            font.pixelSize: Typography.fontBody
            objectName: "statusLabel"
            text: (root.connectionCount > 0 ? qsTr("已连接设备 ×%1").arg(root.connectionCount) : qsTr("未连接设备")) + qsTr(" · 蓝牙链路 %1 条 · 通道：%2").arg(root.bleCount).arg(home.channelAState === "idle" && home.channelBState === "idle" ? qsTr("空闲") : qsTr("运行中"))
        }
    }

    // 导航项内容：图标 + 文字。NavButton 默认只渲染文字，这里统一覆盖 contentItem。
    component NavItemContent: RowLayout {
        id: navContent

        property string glyph: ""
        property bool highlighted: false
        property string label: ""

        spacing: Metrics.spacingSm

        AppIcon {
            Layout.alignment: Qt.AlignVCenter
            Layout.leftMargin: Metrics.spacingLg
            color: navContent.highlighted ? Theme.selectionText : Theme.textSecondary
            icon: navContent.glyph
            size: Typography.fontHeading
        }
        Text {
            Layout.alignment: Qt.AlignVCenter
            Layout.fillWidth: true
            color: navContent.highlighted ? Theme.selectionText : Theme.textSecondary
            elide: Text.ElideRight
            font.bold: navContent.highlighted
            font.pixelSize: Typography.fontSubtitle
            text: navContent.label
        }
    }
}
