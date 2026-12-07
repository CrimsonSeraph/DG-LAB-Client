// Copyright (c) 2026 CrimsonSeraph(ltyy.leoyu@gmail.com)
// SPDX-License-Identifier: GPL-3.0-only

import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

// 波形设置页：目标通道、A/B 波形预览、波形库入口、按分类展开的标签与可折叠的波形列表。
// 内容随窗口高度滚动（外层 ScrollView 撑满窗口），页内分组只用「小标题 + 留白」。
Item {
    id: page

    // 内置分类固定连在最前：拖动调序的目标下标不越过这一段
    readonly property int builtinCategoryCount: {
        const categories = waveBridge.tagCategories;
        let count = 0;
        for (let i = 0; i < categories.length; ++i) {
            if (!categories[i].builtin) {
                break;
            }
            ++count;
        }
        return count;
    }
    property var categoryDrag: ({
            active: false,
            name: "",
            fromIndex: -1,
            targetIndex: -1,
            restore: []
        })

    // 展开集合与拖动 / 改名状态都是纯视图状态：只在本文件里维护
    property var expandedCategories: []
    property var expandedWaves: []
    property string renamingCategory: ""

    // 目标通道当前是否绑定了波形：清除入口按它表达可用性
    readonly property bool targetWaveBound: {
        const current = waveBridge.targetChannel === "A" ? waveBridge.currentA : waveBridge.currentB;
        return current.length > 0;
    }

    // 拖动开始：被拖动的分类先收起，收起态行高一致才好把位移换算成目标下标
    function beginCategoryDrag(name, index) {
        page.categoryDrag = {
            active: true,
            name: name,
            fromIndex: index,
            targetIndex: index,
            restore: page.expandedCategories.indexOf(name) >= 0 ? [name] : []
        };
        page.setCategoryExpanded(name, false);
    }

    // 改名提交：与现有分类重名由桥接拒绝并经 operationFailed 提示，原名保持不变
    function commitCategoryRename(name, value) {
        if (page.renamingCategory !== name) {
            return;
        }
        page.renamingCategory = "";
        const trimmed = value.trim();
        if (trimmed.length === 0 || trimmed === name) {
            return;
        }
        waveBridge.renameTagCategory(name, trimmed);
    }

    // 拖动结束：先恢复让位分类原本的展开态，再提交调序（被拖动的分类保持收起）
    function endCategoryDrag() {
        const drag = page.categoryDrag;
        if (!drag.active) {
            return;
        }
        page.categoryDrag = {
            active: false,
            name: "",
            fromIndex: -1,
            targetIndex: -1,
            restore: []
        };
        for (let i = 0; i < drag.restore.length; ++i) {
            if (drag.restore[i] !== drag.name) {
                page.setCategoryExpanded(drag.restore[i], true);
            }
        }
        if (drag.targetIndex === drag.fromIndex || drag.targetIndex < page.builtinCategoryCount) {
            return;
        }
        // 调序会让分类模型整表重建并销毁当前委托：提交放到本次手势回调之后
        Qt.callLater(function () {
            waveBridge.moveTagCategory(drag.name, drag.targetIndex);
        });
    }

    // 改写分类展开集合（false 用于拖动期间强制收起）
    function setCategoryExpanded(name, expanded) {
        const next = page.expandedCategories.slice();
        const at = next.indexOf(name);
        if (expanded && at < 0) {
            next.push(name);
        } else if (!expanded && at >= 0) {
            next.splice(at, 1);
        } else {
            return;
        }
        page.expandedCategories = next;
    }

    // 双击标题开始就地改名：内置分类（含「用户自定义」）名称固定，不进入改名状态
    function startCategoryRename(name) {
        const categories = waveBridge.tagCategories;
        for (let i = 0; i < categories.length; ++i) {
            if (categories[i].name !== name) {
                continue;
            }
            if (!categories[i].builtin) {
                page.renamingCategory = name;
            }
            return;
        }
    }

    // 波形的强度序列：每帧 4 个 25ms 子单元，strength 取 0~100
    function strengthSeries(name) {
        const points = waveBridge.wavePoints(name);
        const series = [];
        for (let i = 0; i < points.length; ++i) {
            series.push(points[i].strength);
        }
        return series;
    }

    // 点击某一行的标题：C++ 按 objectName 找到点击项后调本函数翻转集合中的一项
    function toggleExpanded(propertyName, name) {
        const fromWaves = propertyName === "expandedWaves";
        const next = (fromWaves ? page.expandedWaves : page.expandedCategories).slice();
        const at = next.indexOf(name);
        if (at >= 0) {
            next.splice(at, 1);
        } else {
            next.push(name);
        }
        if (fromWaves) {
            page.expandedWaves = next;
        } else {
            page.expandedCategories = next;
        }
    }

    // 拖动中：按位移更新目标下标，途经的让位分类一并收起并记下原本展开的
    function updateCategoryDrag(deltaY) {
        const drag = page.categoryDrag;
        if (!drag.active) {
            return;
        }
        const categories = waveBridge.tagCategories;
        const step = ComponentStyle.waveTagHeaderHeight + Metrics.spacingXs;
        const moved = Math.round(deltaY / step);
        let target = drag.fromIndex + moved;
        target = Math.max(page.builtinCategoryCount, Math.min(categories.length - 1, target));
        if (target === drag.targetIndex) {
            return;
        }
        const restore = drag.restore.slice();
        const first = Math.min(drag.fromIndex, target);
        const last = Math.max(drag.fromIndex, target);
        for (let i = first; i <= last; ++i) {
            const name = categories[i].name;
            if (name === drag.name || restore.indexOf(name) >= 0) {
                continue;
            }
            if (page.expandedCategories.indexOf(name) >= 0) {
                restore.push(name);
            }
            page.setCategoryExpanded(name, false);
        }
        page.categoryDrag = {
            active: true,
            name: drag.name,
            fromIndex: drag.fromIndex,
            targetIndex: target,
            restore: restore
        };
    }

    objectName: "wavePage"

    ScrollView {
        id: scrollView

        ScrollBar.vertical.policy: ScrollBar.AsNeeded
        anchors.fill: parent
        clip: true
        contentWidth: availableWidth
        objectName: "waveScrollView"
        padding: Metrics.pageMargin

        ColumnLayout {
            spacing: Metrics.cardSpacing
            width: scrollView.availableWidth

            PageHeader {
                Layout.fillWidth: true
                subtitle: qsTr("波形库管理与 A/B 通道波形指派 · 当前目标通道 %1").arg(waveBridge.targetChannel)
                title: qsTr("波形设置")
            }
            GlassCard {
                Layout.fillWidth: true
                objectName: "waveChannelCard"
                title: qsTr("通道波形")

                Column {
                    spacing: ComponentStyle.groupSpacing
                    width: parent.width

                    RowLayout {
                        spacing: Metrics.spacingMd
                        width: parent.width

                        Text {
                            color: Theme.textSecondary
                            font.pixelSize: Typography.fontBody
                            text: qsTr("目标通道")
                        }

                        // 选中态沿用 primary 语义：当前编辑目标通道整块强调，另一个保持默认表面色
                        AppButton {
                            Layout.maximumWidth: Layout.preferredWidth
                            Layout.minimumWidth: Layout.preferredWidth
                            Layout.preferredWidth: Metrics.buttonHeight * 2
                            objectName: "waveChannelAButton"
                            primary: waveBridge.targetChannel === "A"
                            text: "A"
                        }
                        AppButton {
                            Layout.maximumWidth: Layout.preferredWidth
                            Layout.minimumWidth: Layout.preferredWidth
                            Layout.preferredWidth: Metrics.buttonHeight * 2
                            objectName: "waveChannelBButton"
                            primary: waveBridge.targetChannel === "B"
                            text: "B"
                        }
                        Item {
                            Layout.fillWidth: true
                        }
                        Text {
                            color: Theme.textMuted
                            elide: Text.ElideRight
                            font.pixelSize: Typography.fontBody
                            text: qsTr("当前：A = %1 ｜ B = %2").arg(waveBridge.currentA.length > 0 ? waveBridge.currentA : qsTr("未选择")).arg(waveBridge.currentB.length > 0 ? waveBridge.currentB : qsTr("未选择"))
                        }
                    }

                    // A 与 B 平级：两列权重相同（preferredWidth 0 + fillWidth）
                    // 文本宽度与预览框隐含宽度都不参与列宽分配，只由布局权重等分。
                    RowLayout {
                        spacing: Metrics.spacingLg
                        width: parent.width

                        ColumnLayout {
                            Layout.fillWidth: true
                            Layout.preferredWidth: 0
                            spacing: Metrics.spacingXs

                            Text {
                                Layout.fillWidth: true
                                color: Theme.textSecondary
                                elide: Text.ElideRight
                                font.pixelSize: Typography.fontBody
                                text: qsTr("通道 A")
                            }
                            WavePreview {
                                Layout.fillWidth: true
                                Layout.preferredHeight: ComponentStyle.wavePreviewHeight
                                Layout.preferredWidth: 0
                                points: waveBridge.pointsA
                            }
                        }
                        ColumnLayout {
                            Layout.fillWidth: true
                            Layout.preferredWidth: 0
                            spacing: Metrics.spacingXs

                            Text {
                                Layout.fillWidth: true
                                color: Theme.textSecondary
                                elide: Text.ElideRight
                                font.pixelSize: Typography.fontBody
                                text: qsTr("通道 B")
                            }
                            WavePreview {
                                Layout.fillWidth: true
                                Layout.preferredHeight: ComponentStyle.wavePreviewHeight
                                Layout.preferredWidth: 0
                                points: waveBridge.pointsB
                            }
                        }
                    }

                    // 卡片底部行：导入 / 导出在左，选择 / 清除 / 创建波形在右
                    RowLayout {
                        spacing: Metrics.spacingMd
                        width: parent.width

                        AppButton {
                            objectName: "waveImportButton"
                            text: qsTr("导入")
                        }
                        AppButton {
                            objectName: "waveExportButton"
                            text: qsTr("导出")
                        }
                        Item {
                            Layout.fillWidth: true
                        }
                        AppButton {
                            objectName: "waveSelectButton"
                            text: qsTr("选择波形")
                        }
                        AppButton {
                            enabled: page.targetWaveBound
                            objectName: "waveClearButton"
                            text: qsTr("清除波形")
                        }
                        AppButton {
                            objectName: "waveCreateButton"
                            text: qsTr("创建波形")
                        }
                    }
                }
            }

            // 波形标签：分类展开栏（顺序即 waveBridge.tagCategories 的顺序）+ 可折叠的波形列表
            GlassCard {
                Layout.fillWidth: true
                objectName: "waveTagCard"
                title: qsTr("波形标签")

                Column {
                    spacing: ComponentStyle.groupSpacing
                    width: parent.width

                    // 标题行：标签分类 + 筛选控制（清除筛选 / 任一 / 全部）+ 新建分类
                    RowLayout {
                        spacing: Metrics.spacingMd
                        width: parent.width

                        Text {
                            color: Theme.textSecondary
                            font.pixelSize: Typography.fontBody
                            text: qsTr("标签分类")
                        }
                        Item {
                            Layout.fillWidth: true
                        }
                        AppButton {
                            objectName: "waveTagFilterClearButton"
                            text: qsTr("清除筛选")
                            visible: waveBridge.filterTags.length > 0
                        }
                        AppButton {
                            objectName: "waveTagFilterModeOrButton"
                            primary: waveBridge.filterMode !== "and"
                            text: qsTr("任一")
                        }
                        AppButton {
                            objectName: "waveTagFilterModeAndButton"
                            primary: waveBridge.filterMode === "and"
                            text: qsTr("全部")
                        }
                        AppTextField {
                            Layout.preferredWidth: ComponentStyle.inputMinWidth * 2
                            objectName: "waveTagNewCategoryField"
                            placeholderText: qsTr("新建分类名")
                        }
                        AppButton {
                            objectName: "waveTagNewCategoryButton"
                            primary: true
                            text: qsTr("新建分类")
                        }
                    }

                    // 分类展开栏：默认全部收起，点标题行展开该分类的标签
                    Column {
                        id: waveTagCategoryList

                        objectName: "waveTagCategoryList"
                        spacing: Metrics.spacingXs
                        width: parent.width

                        Repeater {
                            model: waveBridge.tagCategories

                            delegate: Column {
                                id: categoryBlock

                                readonly property bool categoryBuiltin: modelData.builtin
                                readonly property bool categoryExpanded: page.expandedCategories.indexOf(categoryName) >= 0
                                readonly property int categoryIndex: index
                                readonly property string categoryName: modelData.name
                                readonly property bool categoryRenaming: page.renamingCategory === categoryName

                                spacing: 0
                                width: waveTagCategoryList.width

                                // 标题行：内置分类只显示名称；自建分类可双击改名，右侧手柄按住上下拖动调序
                                Rectangle {
                                    id: categoryHeader

                                    border.color: Theme.divider
                                    border.width: Metrics.borderWidth
                                    color: Theme.surfaceAlt
                                    height: ComponentStyle.waveTagHeaderHeight
                                    radius: Metrics.radiusSm
                                    width: parent.width
                                    z: reorderDrag.active ? 1 : 0

                                    transform: Translate {
                                        y: reorderDrag.active ? reorderDrag.activeTranslation.y : 0
                                    }

                                    // 整行热区：点击展开 / 收起由 C++ 连接，双击自建分类就地改名
                                    MouseArea {
                                        property string categoryName: categoryBlock.categoryName

                                        anchors.fill: parent
                                        enabled: !categoryBlock.categoryRenaming
                                        objectName: "waveTagCategoryHeader"

                                        onDoubleClicked: page.startCategoryRename(categoryName)
                                    }
                                    RowLayout {
                                        anchors.fill: parent
                                        anchors.leftMargin: Metrics.spacingMd
                                        anchors.rightMargin: Metrics.spacingXs
                                        spacing: Metrics.spacingSm

                                        AppIcon {
                                            color: Theme.textMuted
                                            icon: categoryBlock.categoryExpanded ? "f078" : "f054"
                                            size: Typography.fontBody
                                        }
                                        Text {
                                            Layout.fillWidth: true
                                            color: Theme.textPrimary
                                            elide: Text.ElideRight
                                            font.pixelSize: Typography.fontBody
                                            text: categoryBlock.categoryName
                                            visible: !categoryBlock.categoryRenaming
                                        }
                                        AppTextField {
                                            Layout.fillWidth: true
                                            focus: categoryBlock.categoryRenaming
                                            objectName: "waveTagCategoryRenameField"
                                            text: categoryBlock.categoryName
                                            visible: categoryBlock.categoryRenaming

                                            onEditingFinished: page.commitCategoryRename(categoryBlock.categoryName, text)
                                        }

                                        // 调序手柄：三条横线，按住上下拖动，内置分类不提供
                                        AppIcon {
                                            Layout.preferredHeight: ComponentStyle.waveTagHeaderHeight
                                            Layout.preferredWidth: ComponentStyle.waveTagHandleWidth
                                            color: Theme.textMuted
                                            icon: "f0c9"
                                            objectName: "waveTagCategoryHandle"
                                            size: Typography.fontBody
                                            visible: !categoryBlock.categoryBuiltin

                                            HoverHandler {
                                                cursorShape: Qt.SizeVerCursor
                                            }
                                            DragHandler {
                                                id: reorderDrag

                                                target: null
                                                xAxis.enabled: false
                                                yAxis.enabled: true

                                                onActiveChanged: {
                                                    if (active) {
                                                        page.beginCategoryDrag(categoryBlock.categoryName, categoryBlock.categoryIndex);
                                                    } else {
                                                        page.endCategoryDrag();
                                                    }
                                                }
                                                onActiveTranslationChanged: page.updateCategoryDrag(activeTranslation.y)
                                            }
                                        }
                                    }
                                }

                                // 展开内容：该分类的标签列表 + 新建标签 / 删除分类入口
                                Column {
                                    spacing: Metrics.spacingXs
                                    topPadding: Metrics.spacingXs
                                    visible: categoryBlock.categoryExpanded
                                    width: parent.width

                                    Repeater {
                                        model: modelData.tags

                                        delegate: Rectangle {
                                            // 是否已被选入筛选条件
                                            readonly property bool tagSelected: waveBridge.filterTags.indexOf(modelData.name) >= 0

                                            border.color: tagSelected ? Theme.textSecondary : Theme.divider
                                            border.width: Metrics.borderWidth
                                            color: Theme.surface
                                            height: Metrics.buttonHeight + Metrics.spacingMd
                                            radius: Metrics.radiusSm
                                            width: categoryBlock.width

                                            // 整行点击切换该标签的筛选选中态
                                            MouseArea {
                                                property string tagName: modelData.name

                                                anchors.fill: parent
                                                objectName: "waveTagFilterTag"
                                            }
                                            RowLayout {
                                                anchors.fill: parent
                                                anchors.leftMargin: Metrics.spacingMd
                                                anchors.margins: Metrics.spacingXs
                                                spacing: Metrics.spacingMd

                                                Text {
                                                    Layout.fillWidth: true
                                                    color: Theme.textPrimary
                                                    elide: Text.ElideRight
                                                    font.pixelSize: Typography.fontBody
                                                    text: modelData.name
                                                }
                                                AppIcon {
                                                    color: tagSelected ? Theme.textPrimary : Theme.textMuted
                                                    icon: "f00c"
                                                    size: Typography.fontBody
                                                    visible: tagSelected
                                                }
                                                AppIcon {
                                                    color: tagSelected ? Theme.textPrimary : Theme.textMuted
                                                    icon: "f023"
                                                    size: Typography.fontBody
                                                    visible: modelData.builtin
                                                }
                                                Text {
                                                    color: Theme.textMuted
                                                    font.pixelSize: Typography.fontBody
                                                    text: qsTr("%1 个波形在用").arg(modelData.usage)
                                                    visible: modelData.usage > 0
                                                }

                                                // 内置标签不提供删除入口
                                                AppButton {
                                                    property string tagName: modelData.name

                                                    danger: true
                                                    objectName: "waveTagCategoryTagDelete"
                                                    outline: true
                                                    text: qsTr("删除")
                                                    visible: !modelData.builtin
                                                }
                                            }
                                        }
                                    }
                                    Text {
                                        color: Theme.textMuted
                                        font.pixelSize: Typography.fontBody
                                        text: qsTr("该分类还没有标签")
                                        visible: modelData.tags.length === 0
                                        width: parent.width
                                    }
                                    RowLayout {
                                        spacing: Metrics.spacingMd
                                        width: parent.width

                                        AppTextField {
                                            id: categoryNewTagField

                                            Layout.fillWidth: true
                                            objectName: "waveTagCategoryNewField"
                                            placeholderText: qsTr("在该分类下新建标签")
                                        }

                                        // 新标签名经属性绑定交给 C++，委托里的重复控件不为每个实例写处理器
                                        AppButton {
                                            property string categoryName: categoryBlock.categoryName
                                            property string tagName: categoryNewTagField.text

                                            objectName: "waveTagCategoryCreateClick"
                                            text: qsTr("新建标签")
                                        }

                                        // 删除自建分类：二次确认由 C++ 走既有的 confirmDialog
                                        AppButton {
                                            property string categoryName: categoryBlock.categoryName

                                            danger: true
                                            objectName: "waveTagCategoryRemoveClick"
                                            outline: true
                                            text: qsTr("删除分类")
                                            visible: !categoryBlock.categoryBuiltin
                                        }
                                    }
                                }
                            }
                        }
                    }

                    // 波形列表：model 与选择波形对话框一致，跟随筛选条件实时更新
                    Text {
                        color: Theme.textSecondary
                        font.pixelSize: Typography.fontBody
                        text: qsTr("波形列表 · 点击行展开静态波形图")
                    }
                    Column {
                        id: waveTagWaveList

                        objectName: "waveTagWaveList"
                        spacing: Metrics.spacingXs
                        width: parent.width

                        Repeater {
                            model: waveBridge.filteredWaves

                            delegate: Rectangle {
                                border.color: Theme.divider
                                border.width: Metrics.borderWidth
                                color: Theme.surfaceAlt
                                height: waveEntry.implicitHeight + Metrics.spacingMd * 2
                                radius: Metrics.radiusSm
                                width: waveTagWaveList.width

                                // 标题行热区：只覆盖标题行，行内按钮与标签条在它上层，各自接收事件
                                MouseArea {
                                    property string waveName: modelData.name

                                    anchors.left: parent.left
                                    anchors.right: parent.right
                                    anchors.top: parent.top
                                    height: waveEntryRow.height + Metrics.spacingMd
                                    objectName: "waveTagWaveHeader"
                                }

                                // 内容贴顶排列：展开静态波形图时标题行位置不动，整行高度随内容撑开
                                Column {
                                    id: waveEntry

                                    anchors.left: parent.left
                                    anchors.margins: Metrics.spacingMd
                                    anchors.right: parent.right
                                    anchors.top: parent.top
                                    spacing: Metrics.spacingXs

                                    // 名称与标签同一行：名称占满剩余宽度并省略号截断
                                    RowLayout {
                                        id: waveEntryRow

                                        spacing: Metrics.spacingMd
                                        width: parent.width

                                        Text {
                                            Layout.fillWidth: true
                                            Layout.minimumWidth: 0
                                            color: Theme.textPrimary
                                            elide: Text.ElideRight
                                            font.pixelSize: Typography.fontBody
                                            text: modelData.name
                                        }
                                        AppTagStrip {
                                            Layout.alignment: Qt.AlignVCenter
                                            Layout.maximumWidth: Math.round(waveEntryRow.width * 0.4)
                                            tags: modelData.tags
                                        }
                                        Text {
                                            color: Theme.textMuted
                                            font.pixelSize: Typography.fontBody
                                            text: modelData.official ? qsTr("内置只读") : qsTr("%1 帧 · %2ms").arg(modelData.frameCount).arg(modelData.durationMs)
                                        }

                                        // 标签可编辑的对象含官方波形：官方条目的帧与名称只读，标签是用户侧叠加数据
                                        AppButton {
                                            property string waveName: modelData.name

                                            objectName: "waveTagEditClick"
                                            text: qsTr("编辑标签")
                                        }
                                    }

                                    // 展开内容：该波形的静态波形图（strength 序列，取值 0~100）
                                    AppSparkline {
                                        height: ComponentStyle.waveTagWaveChartHeight
                                        maxValue: 100
                                        objectName: "waveTagWavePreview"
                                        // wavePoints 是 Q_INVOKABLE：收起态不必逐行解析帧，展开时才取序列
                                        points: visible ? page.strengthSeries(modelData.name) : []
                                        visible: page.expandedWaves.indexOf(modelData.name) >= 0
                                        width: parent.width
                                    }
                                }
                            }
                        }
                    }
                    // 筛选后空态：无匹配波形时给出提示，避免列表区看上去是空白
                    Text {
                        color: Theme.textMuted
                        font.pixelSize: Typography.fontBody
                        text: waveBridge.filterTags.length > 0 ? qsTr("没有符合筛选条件的波形") : qsTr("波形库为空")
                        visible: waveBridge.filteredWaves.length === 0
                        width: parent.width
                    }
                }
            }
            Item {
                Layout.preferredHeight: Metrics.pageMargin
            }
        }
    }
}
