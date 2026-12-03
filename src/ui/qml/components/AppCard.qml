// Copyright (c) 2026 CrimsonSeraph(ltyy.leoyu@gmail.com)
// SPDX-License-Identifier: GPL-3.0-only

pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Effects

// 卡片容器：深色表面 + 细描边；头图解码完成时图片铺满卡片、标题叠在图片底部
// 布局只取「是否声明了头图」（hasBanner），与头图是否解码完成无关：加载完成的那一刻

Rectangle {
    id: root

    default property alias actions: actionsRow.data
    property url banner: ""
    // 只负责头图自身的呈现：解码完成后才上圆角裁切图层，遮罩也只在这时出现。
    readonly property bool bannerReady: root.hasBanner && bannerImage.status === Image.Ready

    // 布局开关：只看是否声明了头图（声明后坏图也走头图布局，加载完成时布局不会跳）
    readonly property bool hasBanner: root.banner.toString().length > 0
    readonly property real scrimOpacity: 0.9
    property string status: ""
    property string subtitle: ""
    property var tags: []
    property string title: ""

    border.color: {
        if (!root.enabled) {
            return Theme.borderDisabled;
        }
        return hoverHandler.hovered ? Theme.accent : Theme.border;
    }
    border.width: Metrics.borderWidth
    clip: true
    color: Theme.surface
    implicitHeight: content.implicitHeight + Metrics.cardPadding * 2
    implicitWidth: 240
    opacity: root.enabled ? 1.0 : Metrics.disabledOpacity
    radius: Metrics.cardRadius

    HoverHandler {
        id: hoverHandler

    }

    // 头图常态即按卡片圆角裁切：MultiEffect 用一张同尺寸同圆角的实心矩形做遮罩
    // 四角在无焦点时也是圆的，与聚焦态焦点环的轮廓一致
    Image {
        id: bannerImage

        anchors.fill: parent
        asynchronous: true
        cache: true
        fillMode: Image.PreserveAspectCrop
        layer.enabled: root.bannerReady
        source: root.hasBanner ? root.banner : ""
        visible: root.hasBanner

        layer.effect: MultiEffect {
            maskEnabled: true
            maskSource: bannerMask
        }
    }

    // 遮罩源：只取 alpha 形状（圆角矩形），本身不参与显示
    Rectangle {
        id: bannerMask

        anchors.fill: parent
        color: Theme.surface
        layer.enabled: true
        radius: root.radius
        visible: false
    }
    Rectangle {
        anchors.fill: parent
        opacity: root.scrimOpacity
        visible: root.bannerReady

        gradient: Gradient {
            GradientStop {
                color: Theme.transparentFill
                position: 0.0
            }
            GradientStop {
                color: Theme.transparentFill
                position: 0.55
            }
            GradientStop {
                color: Theme.windowBg
                position: 1.0
            }
        }
    }
    Item {
        id: content

        anchors.bottom: parent.bottom
        anchors.left: parent.left
        anchors.margins: Metrics.cardPadding
        anchors.right: parent.right
        anchors.top: parent.top

        Item {
            id: innerContainer

            anchors.top: root.hasBanner ? parent.top : undefined
            anchors.verticalCenter: root.hasBanner ? undefined : parent.verticalCenter
            // 有头图：铺满可用高度，底部块压在卡片下沿
            // 两种模式的取值都不超过父项高度，内容不可能越过卡片边界。
            height: root.hasBanner ? parent.height : Math.min(implicitHeight, parent.height)

            // 自然高度 = 标题 + 描述 + 底部标签 / 状态 / 操作块。间距与下面 subtitleText 的
            // anchors 外边距同源：只有相邻块存在时才留一个 Metrics.spacingMd。
            implicitHeight: {
                let natural = bottomContainer.implicitHeight;
                if (titleText.visible) {
                    natural += titleText.implicitHeight + Metrics.spacingMd;
                }
                if (subtitleText.visible) {
                    natural += subtitleText.implicitHeight;
                    if (bottomContainer.implicitHeight > 0) {
                        natural += Metrics.spacingMd;
                    }
                }
                return natural;
            }
            width: parent.width

            // 顶部：标题（固定位置）
            Text {
                id: titleText

                anchors.left: parent.left
                anchors.right: parent.right
                anchors.top: parent.top
                color: Theme.textPrimary
                elide: Text.ElideRight
                font.bold: true
                font.pixelSize: Typography.fontSubtitle
                horizontalAlignment: root.hasBanner ? Text.AlignLeft : Text.AlignHCenter
                text: root.title
                visible: root.title.length > 0
            }

            // 底部：标签、状态、操作（固定贴底）
            Column {
                id: bottomContainer

                anchors.bottom: parent.bottom
                anchors.left: parent.left
                anchors.right: parent.right
                spacing: Metrics.spacingMd

                Flow {
                    spacing: Metrics.spacingXs
                    visible: root.tags && root.tags.length > 0
                    width: parent.width

                    Repeater {
                        model: root.tags

                        delegate: Rectangle {
                            id: tag

                            required property int index
                            required property var modelData

                            border.color: Theme.border
                            border.width: Metrics.borderWidth
                            color: Theme.surfaceAlt
                            implicitHeight: ComponentStyle.statusBadgeHeight
                            implicitWidth: tagLabel.implicitWidth + Metrics.spacingMd * 2
                            radius: height / 2

                            Text {
                                id: tagLabel

                                anchors.centerIn: parent
                                color: Theme.textSecondary
                                font.pixelSize: Typography.fontBody
                                text: tag.modelData
                            }
                        }
                    }
                }
                Item {
                    height: statusText.implicitHeight
                    visible: root.status.length > 0
                    width: parent.width

                    Rectangle {
                        id: statusDot

                        anchors.left: parent.left
                        anchors.verticalCenter: parent.verticalCenter
                        color: Theme.accent
                        height: 6
                        radius: width / 2
                        width: 6
                    }
                    Text {
                        id: statusText

                        anchors.left: statusDot.right
                        anchors.leftMargin: Metrics.spacingSm
                        anchors.right: parent.right
                        anchors.verticalCenter: parent.verticalCenter
                        color: Theme.textSecondary
                        elide: Text.ElideRight
                        font.pixelSize: Typography.fontBody
                        text: root.status
                    }
                }
                Row {
                    id: actionsRow

                    spacing: Metrics.spacingMd
                    width: parent.width
                }
            }

            // 中间：描述（自适应填充，支持多行截断）
            Text {
                id: subtitleText

                anchors.bottom: bottomContainer.visible ? bottomContainer.top : parent.bottom
                anchors.bottomMargin: bottomContainer.visible ? Metrics.spacingMd : 0
                anchors.left: parent.left
                anchors.right: parent.right
                anchors.top: titleText.visible ? titleText.bottom : parent.top
                anchors.topMargin: root.title.length > 0 ? Metrics.spacingMd : 0
                clip: true             // 裁剪掉超出范围的文本
                color: Theme.textSecondary
                elide: Text.ElideRight // 达到最大行数时，末尾显示 ...
                font.pixelSize: Typography.fontBody
                horizontalAlignment: root.hasBanner ? Text.AlignLeft : Text.AlignHCenter
                maximumLineCount: 3    // 最多显示 3 行
                text: root.subtitle
                visible: root.subtitle.length > 0
                wrapMode: Text.WordWrap
            }
        }
    }
}
