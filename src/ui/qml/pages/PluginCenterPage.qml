// Copyright (c) 2026 CrimsonSeraph(ltyy.leoyu@gmail.com)
// SPDX-License-Identifier: GPL-3.0-only

pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Layouts

// 插件中心：两列卡片网格 + 右侧已启用栏，点卡片或「配置」进入同页详情。
// 详情定位统一走 app.openPluginDetail()（带插件键），页面自身不改选中项。
Item {
    id: page

    property int categoryIndex: 0

    // 分类判定：游戏 = 标签含「游戏」或「HTTP」；外设 = 标签含「WebSocket」「桥接」「串口」「HID」「外设」
    readonly property var categoryOptions: [qsTr("全部"), qsTr("游戏"), qsTr("外设")]
    property bool detailVisible: false
    // C++ 写入：已有 config/rules/plugin_<插件标识>.json 的插件标识（moduleName）列表
    property var ruleGraphPlugins: []
    property string searchText: ""
    readonly property var selectedEvents: page.selectedPlugin === null ? null : page.eventsFor(String(page.selectedPlugin.moduleName))
    property string selectedFile: ""
    readonly property var selectedPlugin: page.findPlugin(page.selectedFile)
    readonly property int sidebarWidth: Metrics.navWidth + Metrics.spacing3xl * 2
    property int viewMode: 0

    function enabledPlugins() {
        const all = page.pluginList();
        const list = [];
        for (let i = 0; i < all.length; ++i) {
            if (all[i].enabled === true) {
                list.push(all[i]);
            }
        }
        return list;
    }
    function eventsFor(moduleName) {
        const source = eventBridge.events;
        for (let i = 0; i < source.length; ++i) {
            if (String(source[i].module) === String(moduleName)) {
                return source[i];
            }
        }
        return null;
    }
    function findPlugin(fileName) {
        const all = page.pluginList();
        for (let i = 0; i < all.length; ++i) {
            if (String(all[i].fileName) === String(fileName)) {
                return all[i];
            }
        }
        return null;
    }

    // 该插件是否已有规则图文件（plugin_<插件标识>.json）
    function hasRuleGraph(moduleName) {
        if (moduleName === undefined || moduleName === null) {
            return false;
        }
        return page.ruleGraphPlugins.indexOf(String(moduleName)) >= 0;
    }
    function matchCategory(item) {
        if (page.categoryIndex === 0) {
            return true;
        }
        const keywords = page.categoryIndex === 1 ? ["游戏", "http"] : ["websocket", "桥接", "串口", "hid", "外设"];
        const tags = page.tagList(item);
        for (let t = 0; t < tags.length; ++t) {
            const value = String(tags[t]).toLowerCase();
            for (let k = 0; k < keywords.length; ++k) {
                if (value.indexOf(keywords[k]) >= 0) {
                    return true;
                }
            }
        }
        return false;
    }
    function matchSearch(item) {
        const needle = page.searchText.toLowerCase();
        if (needle.length === 0) {
            return true;
        }
        const fields = [item.name, item.author, item.moduleName];
        const tags = page.tagList(item);
        for (let t = 0; t < tags.length; ++t) {
            fields.push(tags[t]);
        }
        for (let f = 0; f < fields.length; ++f) {
            const value = (fields[f] === undefined || fields[f] === null) ? "" : String(fields[f]);
            if (value.toLowerCase().indexOf(needle) >= 0) {
                return true;
            }
        }
        return false;
    }
    function openDetail(fileName) {
        page.selectedFile = fileName;
        page.detailVisible = true;
    }
    function pluginList() {
        const source = moduleBridge.modules;
        const list = [];
        for (let i = 0; i < source.length; ++i) {
            if (String(source[i].kind) === "plugin") {
                list.push(source[i]);
            }
        }
        return list;
    }
    function tagList(item) {
        return (item.tags === undefined || item.tags === null) ? [] : item.tags;
    }
    function visiblePlugins() {
        const all = page.pluginList();
        const list = [];
        for (let i = 0; i < all.length; ++i) {
            if (page.matchSearch(all[i]) && page.matchCategory(all[i])) {
                list.push(all[i]);
            }
        }
        return list;
    }

    objectName: "pluginCenterPage"

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: Metrics.pageMargin
        spacing: Metrics.cardSpacing

        PageHeader {
            Layout.fillWidth: true
            subtitle: page.detailVisible ? qsTr("插件详情与事件映射") : qsTr("%1 个插件 · %2 个已启用").arg(page.pluginList().length).arg(page.enabledPlugins().length)
            title: qsTr("插件中心")
        }

        // 查询周期：原模块页的统一周期控件，objectName 不变，UiConnector 的既有连接继续生效
        Rectangle {
            Layout.fillWidth: true
            border.color: Theme.border
            border.width: Metrics.borderWidth
            color: Theme.surface
            implicitHeight: periodRow.implicitHeight + Metrics.cardPadding * 2
            radius: Metrics.cardRadius

            RowLayout {
                id: periodRow

                anchors.left: parent.left
                anchors.margins: Metrics.cardPadding
                anchors.right: parent.right
                anchors.verticalCenter: parent.verticalCenter
                spacing: Metrics.spacingMd

                Text {
                    color: Theme.textSecondary
                    font.pixelSize: Typography.fontBody
                    text: qsTr("统一查询周期")
                }
                AppComboBox {
                    id: periodCombo

                    Layout.preferredWidth: 160
                    model: moduleBridge.periodOptions
                    objectName: "modulePeriodCombo"
                    textRole: "text"

                    // 回显实际周期：全部数值一致时选中该周期，不一致时无选中项
                    Binding on currentIndex {
                        restoreMode: Binding.RestoreNone
                        value: moduleBridge.uniformPeriodIndex
                    }
                }
                Text {
                    color: Theme.textMuted
                    font.pixelSize: Typography.fontBody
                    objectName: "modulePeriodMismatchHint"
                    text: qsTr("各数值周期不一致")
                    visible: moduleBridge.uniformPeriodIndex < 0
                }
                AppButton {
                    objectName: "modulePeriodApplyButton"
                    text: qsTr("应用到全部数值")
                }
                Item {
                    Layout.fillWidth: true
                }
                Text {
                    color: Theme.textMuted
                    font.pixelSize: Typography.fontBody
                    text: qsTr("当前基准周期 %1ms").arg(moduleBridge.basePeriodMs)
                }
            }
        }
        RowLayout {
            Layout.fillHeight: true
            Layout.fillWidth: true
            spacing: Metrics.cardSpacing

            // 网格视图
            ColumnLayout {
                Layout.fillHeight: true
                Layout.fillWidth: true
                spacing: Metrics.cardSpacing
                visible: !page.detailVisible

                RowLayout {
                    Layout.fillWidth: true
                    spacing: Metrics.spacingMd

                    AppTextField {
                        Layout.fillWidth: true
                        placeholderText: qsTr("搜索插件名 / 作者 / 标签")

                        onTextChanged: page.searchText = text
                    }
                    AppComboBox {
                        Layout.preferredWidth: Metrics.navWidth
                        currentIndex: page.categoryIndex
                        model: page.categoryOptions

                        onActivated: function (index) {
                            page.categoryIndex = index;
                        }
                    }
                    AppSegment {
                        currentIndex: page.viewMode
                        model: [qsTr("网格"), qsTr("列表")]

                        onSelected: function (index) {
                            page.viewMode = index;
                        }
                    }
                }
                Flickable {
                    Layout.fillHeight: true
                    Layout.fillWidth: true
                    boundsBehavior: Flickable.StopAtBounds
                    clip: true
                    contentHeight: cardGrid.implicitHeight
                    contentWidth: width
                    visible: page.visiblePlugins().length > 0

                    GridLayout {
                        id: cardGrid

                        columnSpacing: Metrics.cardSpacing
                        columns: page.viewMode === 0 ? 2 : 1
                        objectName: "pluginCardGrid"
                        rowSpacing: Metrics.cardSpacing
                        width: parent.width

                        Repeater {
                            model: page.visiblePlugins()

                            delegate: PluginCard {
                                required property var modelData

                                Layout.alignment: Qt.AlignTop

                                // 按自身内容高度顶对齐：GridLayout 默认把同行单元格拉齐，短卡会被撑出大片空白
                                Layout.fillWidth: true
                                Layout.preferredHeight: implicitHeight
                                hasRuleGraph: page.hasRuleGraph(modelData.moduleName)
                                item: modelData
                                selected: String(page.selectedFile) === String(modelData.fileName)

                                onOpenDetail: page.openDetail(modelData.fileName)
                                onToggleEnabled: moduleBridge.togglePlugin(String(modelData.fileName))
                            }
                        }
                    }
                }
                Text {
                    Layout.fillHeight: true
                    Layout.fillWidth: true
                    color: Theme.textMuted
                    font.pixelSize: Typography.fontSubtitle
                    horizontalAlignment: Text.AlignHCenter
                    text: qsTr("没有匹配的插件")
                    verticalAlignment: Text.AlignVCenter
                    visible: page.visiblePlugins().length === 0
                }
            }

            // 详情视图
            PluginDetail {
                Layout.fillHeight: true
                Layout.fillWidth: true
                eventsItem: page.selectedEvents
                // 与网格卡片同一份数据：详情页的规则按钮据此在「创建规则 / 编辑规则」之间切换
                hasRuleGraph: page.selectedPlugin !== null && page.hasRuleGraph(page.selectedPlugin.moduleName)
                item: page.selectedPlugin
                visible: page.detailVisible && page.selectedPlugin !== null

                onBack: page.detailVisible = false
            }

            // 已启用栏
            Rectangle {
                Layout.fillHeight: true
                Layout.preferredWidth: page.sidebarWidth
                border.color: Theme.border
                border.width: Metrics.borderWidth
                color: Theme.surface
                radius: Metrics.cardRadius
                visible: !page.detailVisible

                ColumnLayout {
                    anchors.fill: parent
                    anchors.margins: Metrics.cardPadding
                    spacing: Metrics.spacingMd

                    RowLayout {
                        Layout.fillWidth: true
                        spacing: Metrics.spacingSm

                        Text {
                            Layout.fillWidth: true
                            color: Theme.textPrimary
                            font.bold: true
                            font.pixelSize: Typography.fontSubtitle
                            text: qsTr("已启用")
                        }
                        Text {
                            color: Theme.textMuted
                            font.pixelSize: Typography.fontBody
                            text: page.enabledPlugins().length.toString()
                        }
                    }
                    Text {
                        Layout.fillWidth: true
                        color: Theme.textMuted
                        font.pixelSize: Typography.fontBody
                        text: qsTr("可同时运行多个插件。各通道取最高强度，不叠加。")
                        wrapMode: Text.WordWrap
                    }
                    Flickable {
                        Layout.fillHeight: true
                        Layout.fillWidth: true
                        boundsBehavior: Flickable.StopAtBounds
                        clip: true
                        contentHeight: enabledColumn.implicitHeight
                        contentWidth: width

                        Column {
                            id: enabledColumn

                            spacing: Metrics.spacingSm
                            width: parent.width

                            Repeater {
                                model: page.enabledPlugins()

                                delegate: Rectangle {
                                    required property var modelData

                                    border.color: Theme.border
                                    border.width: Metrics.borderWidth
                                    color: Theme.surfaceAlt
                                    implicitHeight: entryColumn.implicitHeight + Metrics.spacingMd * 2
                                    radius: Metrics.radiusSm
                                    width: enabledColumn.width

                                    ColumnLayout {
                                        id: entryColumn

                                        anchors.left: parent.left
                                        anchors.margins: Metrics.spacingMd
                                        anchors.right: parent.right
                                        anchors.top: parent.top
                                        spacing: Metrics.spacingXs

                                        RowLayout {
                                            Layout.fillWidth: true
                                            spacing: Metrics.spacingSm

                                            Text {
                                                Layout.fillWidth: true
                                                color: Theme.textPrimary
                                                elide: Text.ElideRight
                                                font.pixelSize: Typography.fontBody
                                                text: String(modelData.name)
                                            }
                                            Text {
                                                color: Theme.success
                                                font.pixelSize: Typography.fontBody
                                                text: qsTr("运行中")
                                            }
                                        }
                                        RowLayout {
                                            Layout.fillWidth: true
                                            spacing: Metrics.spacingSm

                                            Text {
                                                id: configLink

                                                color: Theme.accent
                                                font.pixelSize: Typography.fontBody
                                                text: qsTr("配置 →")

                                                MouseArea {
                                                    anchors.fill: parent
                                                    cursorShape: Qt.PointingHandCursor

                                                    onClicked: app.openPluginDetail(String(modelData.fileName))
                                                }
                                            }
                                            Item {
                                                Layout.fillWidth: true
                                            }
                                            AppButton {
                                                text: qsTr("停用")

                                                onClicked: moduleBridge.togglePlugin(String(modelData.fileName))
                                            }
                                        }
                                    }
                                }
                            }
                        }
                    }
                    AppButton {
                        Layout.fillWidth: true
                        text: qsTr("查看运行状态 →")

                        onClicked: app.navigate(0)
                    }
                }
            }
        }
    }
}
