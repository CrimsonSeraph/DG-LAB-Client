// Copyright (c) 2026 CrimsonSeraph(ltyy.leoyu@gmail.com)
// SPDX-License-Identifier: GPL-3.0-only

import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

// 迷你窗：无边框置顶小窗，可拖四边 / 四角调整大小（最小到最大尺寸有限制，锁定后不可拖动与缩放）。
// 内容自下而上依次为标题条、A/B 强度块、透明度、近期触发与 A/B 波形。
// 标题条拖动与边框缩放是登记在案的指针手势例外；波形相位由 C++ 的 100 ms 计时器推进，QML 不开计时器。
Window {
    id: root

    readonly property int maximumWindowHeight: 960
    readonly property int maximumWindowWidth: 640
    readonly property int minimumWindowHeight: 320

    // 尺寸上下限（逻辑像素，与 UiConnector.cpp 的常量一致）
    readonly property int minimumWindowWidth: 260

    // eventBridge.triggers 按时间正序返回，倒序取最近 N 条让最新的排在最上（同首页触发流水卡）
    readonly property var triggerEntries: root.recentTriggers()
    readonly property int triggerLimit: 5
    readonly property int triggerRowHeight: Typography.fontBody + Metrics.spacingXs

    // 取最近 N 条触发记录，最新的在前
    function recentTriggers() {
        const source = eventBridge.triggers;
        const list = [];
        const start = Math.max(0, source.length - root.triggerLimit);
        for (let i = source.length - 1; i >= start; --i) {
            list.push(source[i]);
        }
        return list;
    }

    // 拼触发条目标题：模块 · 事件（· 子选项）
    function triggerTitle(item) {
        const module = (item.module === undefined || item.module === null) ? "" : String(item.module);
        const event = (item.event === undefined || item.event === null) ? "" : String(item.event);
        const option = (item.option === undefined || item.option === null) ? "" : String(item.option);
        let title = module + " · " + event;
        if (option.length > 0) {
            title += " · " + option;
        }
        return title;
    }

    // 通道波形显示量程（未启用 100，启用为通道上限）
    function waveMax(channel) {
        return (channel === "B") ? home.waveDisplayMaxB : home.waveDisplayMaxA;
    }

    // 通道当前绑定的波形名，未绑定返回空串
    function waveName(channel) {
        const name = (channel === "B") ? waveBridge.currentB : waveBridge.currentA;
        return (name === undefined || name === null) ? "" : String(name);
    }

    // 通道波形显示序列（C++ 每 100 ms 推进理论相位）
    function waveSeries(channel) {
        return (channel === "B") ? home.waveDisplayB : home.waveDisplayA;
    }

    // 圆角外的区域透出桌面：窗口本身不着色
    color: "transparent"
    // Tool 去掉任务栏与 Alt-Tab 条目；无边框 + 置顶
    flags: Qt.Tool | Qt.FramelessWindowHint | Qt.WindowStaysOnTopHint
    // 初始尺寸（有存档时由 UiConnector::setup_mini_window 恢复），可拖边框在上下限内调整
    height: 600
    maximumHeight: root.maximumWindowHeight
    maximumWidth: root.maximumWindowWidth
    minimumHeight: root.minimumWindowHeight
    minimumWidth: root.minimumWindowWidth
    objectName: "miniWindow"
    // 透明度只由 home 驱动，滑杆写入 home 后经绑定生效
    opacity: home.miniWindowOpacity
    title: qsTr("迷你窗")
    visible: false
    width: 340

    Rectangle {
        id: frame

        anchors.fill: parent
        border.color: Theme.border
        border.width: Metrics.borderWidth
        color: Theme.surface
        objectName: "miniWindowFrame"
        radius: Metrics.radiusMd

        ColumnLayout {
            id: contentBody

            anchors.fill: parent
            anchors.margins: Metrics.spacingLg
            spacing: Metrics.spacingMd

            // 标题条：标题 + 锁定 + 关闭；空白处为拖动热区
            Item {
                id: titleBar

                Layout.fillWidth: true
                Layout.preferredHeight: Metrics.buttonHeight
                objectName: "miniWindowTitleBar"

                // 指针手势例外：无边框窗口的拖动只能由指针按下与移动驱动
                MouseArea {
                    id: dragArea

                    // 按下时的指针屏幕坐标与窗口坐标。位移按屏幕坐标算
                    property point pressCursor: Qt.point(0, 0)
                    property point pressWindow: Qt.point(0, 0)

                    anchors.fill: parent
                    enabled: !home.miniWindowLocked

                    onPositionChanged: mouse => {
                        if (!mouse.pressed) {
                            return;
                        }
                        // 指针屏幕坐标 = 窗口坐标加窗口内相对坐标，该值与窗口是否已经移动无关
                        const scene = dragArea.mapToItem(null, mouse.x, mouse.y);
                        root.x = dragArea.pressWindow.x + (root.x + scene.x) - dragArea.pressCursor.x;
                        root.y = dragArea.pressWindow.y + (root.y + scene.y) - dragArea.pressCursor.y;
                    }
                    onPressed: mouse => {
                        if (mouse.button !== Qt.LeftButton) {
                            return;
                        }
                        // 优先交给系统窗口管理器拖动
                        root.startSystemMove();
                        const scene = dragArea.mapToItem(null, mouse.x, mouse.y);
                        dragArea.pressCursor = Qt.point(root.x + scene.x, root.y + scene.y);
                        dragArea.pressWindow = Qt.point(root.x, root.y);
                    }
                }
                RowLayout {
                    anchors.fill: parent
                    spacing: Metrics.spacingSm

                    Text {
                        color: home.miniWindowLocked ? Theme.textMuted : Theme.textPrimary
                        font.bold: true
                        font.pixelSize: Typography.fontSubtitle
                        objectName: "miniWindowTitleText"
                        text: qsTr("迷你窗")
                    }
                    Item {
                        Layout.fillWidth: true
                    }
                    AppButton {
                        Layout.preferredWidth: Metrics.spacing3xl * 2
                        objectName: "miniWindowLockButton"
                        text: home.miniWindowLocked ? qsTr("解锁") : qsTr("锁定")
                    }
                    AppButton {
                        objectName: "miniWindowCloseButton"
                        text: "×"
                    }
                }
            }
            ChannelStrengthBlock {
                Layout.fillWidth: true
                channel: "A"
                limit: home.limitA
                running: home.runningA
                strength: home.strengthA
            }
            ChannelStrengthBlock {
                Layout.fillWidth: true
                channel: "B"
                limit: home.limitB
                running: home.runningB
                strength: home.strengthB
            }

            // 透明度：拖动中即时生效，写盘由 C++ 的 400 ms 合并计时器统一处理
            RowLayout {
                Layout.fillWidth: true
                spacing: Metrics.spacingSm

                Text {
                    color: Theme.textSecondary
                    font.pixelSize: Typography.fontBody
                    text: qsTr("透明度")
                }
                AppSlider {
                    Layout.fillWidth: true
                    from: 0.3
                    objectName: "miniWindowOpacitySlider"
                    showValue: true
                    step: 0.05
                    to: 1.0
                    value: home.miniWindowOpacity
                    valueText: Math.round(home.miniWindowOpacity * 100) + "%"
                }
            }

            // 近 N 条触发流水：列表限高可滚，条目高度之和超过上限时在列表内部滚动
            ColumnLayout {
                Layout.fillWidth: true
                spacing: Metrics.spacingXs

                Text {
                    color: Theme.textSecondary
                    font.pixelSize: Typography.fontBody
                    text: qsTr("近期触发")
                }
                Text {
                    Layout.fillWidth: true
                    color: Theme.textMuted
                    font.pixelSize: Typography.fontBody
                    objectName: "miniWindowTriggerEmpty"
                    text: qsTr("暂无触发")
                    visible: root.triggerEntries.length === 0
                }
                ListView {
                    id: triggerList

                    Layout.fillWidth: true
                    Layout.preferredHeight: Math.min(triggerList.contentHeight, root.triggerLimit * root.triggerRowHeight)
                    clip: true
                    model: root.triggerEntries
                    objectName: "miniWindowTriggerList"
                    spacing: Metrics.spacingXs
                    visible: root.triggerEntries.length > 0

                    delegate: RowLayout {
                        required property var modelData

                        spacing: Metrics.spacingSm
                        width: triggerList.width

                        Text {
                            color: Theme.textMuted
                            font.family: Typography.fontMonoFamily
                            font.pixelSize: Typography.fontBody
                            text: modelData.time
                        }
                        Text {
                            color: Theme.textSecondary
                            font.bold: true
                            font.pixelSize: Typography.fontBody
                            text: modelData.channel
                        }
                        Text {
                            Layout.fillWidth: true
                            color: Theme.textSecondary
                            elide: Text.ElideRight
                            font.pixelSize: Typography.fontBody
                            text: root.triggerTitle(modelData)
                        }
                        Text {
                            color: Theme.accent
                            font.bold: true
                            font.pixelSize: Typography.fontBody
                            text: qsTr("Δ %1").arg(modelData.delta)
                        }
                    }
                }
            }

            // A/B 滚动波形：曲线取 waveBridge.amplitudeA/B（每帧强度字节均值 0~100）的滚动窗口
            RowLayout {
                Layout.fillWidth: true
                spacing: Metrics.spacingMd

                Repeater {
                    model: ["A", "B"]

                    delegate: ColumnLayout {
                        id: waveColumn

                        readonly property bool bound: root.waveName(waveColumn.modelData).length > 0
                        required property string modelData

                        Layout.fillWidth: true
                        Layout.preferredWidth: 0
                        spacing: Metrics.spacingXs

                        RowLayout {
                            Layout.fillWidth: true
                            spacing: Metrics.spacingXs

                            Text {
                                color: Theme.textSecondary
                                font.bold: true
                                font.pixelSize: Typography.fontBody
                                text: qsTr("通道 %1").arg(waveColumn.modelData)
                            }
                            Text {
                                Layout.fillWidth: true
                                color: Theme.textMuted
                                elide: Text.ElideRight
                                font.pixelSize: Typography.fontBody
                                horizontalAlignment: Text.AlignRight
                                objectName: "miniWindowWaveName" + waveColumn.modelData
                                text: root.waveName(waveColumn.modelData)
                                visible: waveColumn.bound
                            }
                        }
                        Item {
                            Layout.fillWidth: true
                            Layout.preferredHeight: ComponentStyle.wavePreviewHeight
                            Layout.preferredWidth: 0

                            AppSparkline {
                                anchors.fill: parent
                                maxValue: root.waveMax(waveColumn.modelData)
                                objectName: "miniWindowWaveSparkline" + waveColumn.modelData
                                points: root.waveSeries(waveColumn.modelData)
                                visible: waveColumn.bound
                            }
                            Text {
                                anchors.centerIn: parent
                                color: Theme.textMuted
                                font.pixelSize: Typography.fontBody
                                objectName: "miniWindowWaveEmpty" + waveColumn.modelData
                                text: qsTr("未绑定波形")
                                visible: !waveColumn.bound
                            }
                        }
                    }
                }
            }
            Item {
                Layout.fillHeight: true
            }
        }
    }
    ResizeHandle {
        anchors.bottom: parent.bottom
        anchors.left: parent.left
        anchors.top: parent.top
        cursorShape: Qt.SizeHorCursor
        edges: Qt.LeftEdge
        width: 6
    }
    ResizeHandle {
        anchors.bottom: parent.bottom
        anchors.right: parent.right
        anchors.top: parent.top
        cursorShape: Qt.SizeHorCursor
        edges: Qt.RightEdge
        width: 6
    }
    ResizeHandle {
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.top: parent.top
        cursorShape: Qt.SizeVerCursor
        edges: Qt.TopEdge
        height: 6
    }
    ResizeHandle {
        anchors.bottom: parent.bottom
        anchors.left: parent.left
        anchors.right: parent.right
        cursorShape: Qt.SizeVerCursor
        edges: Qt.BottomEdge
        height: 6
    }
    ResizeHandle {
        anchors.left: parent.left
        anchors.top: parent.top
        cursorShape: Qt.SizeFDiagCursor
        edges: Qt.TopEdge | Qt.LeftEdge
        height: 12
        width: 12
    }
    ResizeHandle {
        anchors.right: parent.right
        anchors.top: parent.top
        cursorShape: Qt.SizeBDiagCursor
        edges: Qt.TopEdge | Qt.RightEdge
        height: 12
        width: 12
    }
    ResizeHandle {
        anchors.bottom: parent.bottom
        anchors.left: parent.left
        cursorShape: Qt.SizeBDiagCursor
        edges: Qt.BottomEdge | Qt.LeftEdge
        height: 12
        width: 12
    }
    ResizeHandle {
        anchors.bottom: parent.bottom
        anchors.right: parent.right
        cursorShape: Qt.SizeFDiagCursor
        edges: Qt.BottomEdge | Qt.RightEdge
        height: 12
        width: 12
    }

    // 单通道强度块：大数字 + 上限 + 占比 + 运行状态 + 通道启停
    component ChannelStrengthBlock: ColumnLayout {
        id: block

        required property string channel
        required property int limit
        readonly property int percent: block.limit > 0 ? Math.min(100, Math.round(block.strength * 100 / block.limit)) : 0
        required property bool running
        required property int strength

        spacing: Metrics.spacingXs

        RowLayout {
            Layout.fillWidth: true
            spacing: Metrics.spacingSm

            StatusBadge {
                objectName: "miniWindowChannel" + block.channel + "Name"
                text: qsTr("通道 ") + block.channel
            }
            Text {
                color: block.running ? Theme.success : Theme.textMuted
                font.pixelSize: Typography.fontBody
                objectName: "miniWindowChannel" + block.channel + "State"
                text: block.running ? qsTr("运行中") : qsTr("未运行")
            }
            Item {
                Layout.fillWidth: true
            }
        }
        RowLayout {
            Layout.fillWidth: true
            spacing: Metrics.spacingSm

            Text {
                color: Theme.textPrimary
                font.bold: true
                font.pixelSize: Typography.fontDisplay
                objectName: "miniWindowChannel" + block.channel + "Value"
                text: block.strength
            }
            Text {
                color: Theme.textMuted
                font.pixelSize: Typography.fontSubtitle
                objectName: "miniWindowChannel" + block.channel + "Limit"
                text: "/ " + block.limit
            }
            Item {
                Layout.fillWidth: true
            }
            Text {
                color: Theme.accent
                font.pixelSize: Typography.fontTitle
                objectName: "miniWindowChannel" + block.channel + "Percent"
                text: block.limit > 0 ? block.percent + "%" : "--"
            }
        }

        // 通道启停（强度由外部数据驱动，不提供手工增减）
        RowLayout {
            Layout.fillWidth: true
            spacing: Metrics.spacingSm

            Item {
                Layout.fillWidth: true
            }
            AppButton {
                danger: block.running
                objectName: "miniWindowChannel" + block.channel + "ToggleButton"
                outline: true
                text: block.running ? qsTr("关闭通道") : qsTr("启动通道")
            }
        }
    }

    // 边框缩放热区：无边框窗口只能显式调 startSystemResize；锁定后禁用
    component ResizeHandle: MouseArea {
        id: handle

        property int edges: 0

        enabled: !home.miniWindowLocked
        hoverEnabled: true
        z: 1

        onPressed: mouse => {
            if (mouse.button === Qt.LeftButton) {
                root.startSystemResize(handle.edges);
            }
        }
    }
}
