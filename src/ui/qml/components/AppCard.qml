pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Effects

// 卡片容器：深色表面 + 细描边；头图解码完成时图片铺满卡片、标题叠在图片底部
// 布局只取「是否声明了头图」（hasBanner），与头图是否解码完成无关：加载完成的那一刻

Rectangle {
    id: root

    property string title: ""
    property string subtitle: ""
    property url banner: ""
    property var tags: []
    property string status: ""

    default property alias actions: actionsRow.data

    // 布局开关：只看是否声明了头图（声明后坏图也走头图布局，加载完成时布局不会跳）
    readonly property bool hasBanner: root.banner.toString().length > 0
    // 只负责头图自身的呈现：解码完成后才上圆角裁切图层，遮罩也只在这时出现。
    readonly property bool bannerReady: root.hasBanner && bannerImage.status === Image.Ready
    readonly property real scrimOpacity: 0.9

    implicitWidth: 240
    implicitHeight: content.implicitHeight + Metrics.cardPadding * 2
    radius: Metrics.cardRadius
    color: Theme.surface
    border.width: Metrics.borderWidth
    border.color: {
        if (!root.enabled) {
            return Theme.borderDisabled;
        }
        return hoverHandler.hovered ? Theme.accent : Theme.border;
    }
    clip: true
    opacity: root.enabled ? 1.0 : Metrics.disabledOpacity

    HoverHandler {
        id: hoverHandler
    }

    // 头图常态即按卡片圆角裁切：MultiEffect 用一张同尺寸同圆角的实心矩形做遮罩
    // 四角在无焦点时也是圆的，与聚焦态焦点环的轮廓一致
    Image {
        id: bannerImage

        anchors.fill: parent
        visible: root.hasBanner
        source: root.hasBanner ? root.banner : ""
        fillMode: Image.PreserveAspectCrop
        asynchronous: true
        cache: true
        layer.enabled: root.bannerReady
        layer.effect: MultiEffect {
            maskEnabled: true
            maskSource: bannerMask
        }
    }

    // 遮罩源：只取 alpha 形状（圆角矩形），本身不参与显示
    Rectangle {
        id: bannerMask

        anchors.fill: parent
        radius: root.radius
        color: Theme.surface
        visible: false
        layer.enabled: true
    }

    Rectangle {
        anchors.fill: parent
        visible: root.bannerReady
        opacity: root.scrimOpacity
        gradient: Gradient {
            GradientStop {
                position: 0.0
                color: Theme.transparentFill
            }
            GradientStop {
                position: 0.55
                color: Theme.transparentFill
            }
            GradientStop {
                position: 1.0
                color: Theme.windowBg
            }
        }
    }

    Item {
        id: content

        anchors.left: parent.left
        anchors.right: parent.right
        anchors.top: parent.top
        anchors.bottom: parent.bottom
        anchors.margins: Metrics.cardPadding

        Item {
            id: innerContainer

            width: parent.width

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
            // 有头图：铺满可用高度，底部块压在卡片下沿
            // 两种模式的取值都不超过父项高度，内容不可能越过卡片边界。
            height: root.hasBanner ? parent.height : Math.min(implicitHeight, parent.height)

            anchors.verticalCenter: root.hasBanner ? undefined : parent.verticalCenter
            anchors.top: root.hasBanner ? parent.top : undefined

            // 顶部：标题（固定位置）
            Text {
                id: titleText
                anchors.top: parent.top
                anchors.left: parent.left
                anchors.right: parent.right
                visible: root.title.length > 0
                text: root.title
                color: Theme.textPrimary
                font.pixelSize: Typography.fontSubtitle
                font.bold: true
                horizontalAlignment: root.hasBanner ? Text.AlignLeft : Text.AlignHCenter
                elide: Text.ElideRight
            }

            // 底部：标签、状态、操作（固定贴底）
            Column {
                id: bottomContainer
                anchors.bottom: parent.bottom
                anchors.left: parent.left
                anchors.right: parent.right
                spacing: Metrics.spacingMd

                Flow {
                    width: parent.width
                    visible: root.tags && root.tags.length > 0
                    spacing: Metrics.spacingXs

                    Repeater {
                        model: root.tags

                        delegate: Rectangle {
                            id: tag

                            required property int index
                            required property var modelData

                            implicitWidth: tagLabel.implicitWidth + Metrics.spacingMd * 2
                            implicitHeight: ComponentStyle.statusBadgeHeight
                            radius: height / 2
                            color: Theme.surfaceAlt
                            border.width: Metrics.borderWidth
                            border.color: Theme.border

                            Text {
                                id: tagLabel

                                anchors.centerIn: parent
                                text: tag.modelData
                                color: Theme.textSecondary
                                font.pixelSize: Typography.fontBody
                            }
                        }
                    }
                }

                Item {
                    width: parent.width
                    height: statusText.implicitHeight
                    visible: root.status.length > 0

                    Rectangle {
                        id: statusDot

                        width: 6
                        height: 6
                        radius: width / 2
                        anchors.left: parent.left
                        anchors.verticalCenter: parent.verticalCenter
                        color: Theme.accent
                    }

                    Text {
                        id: statusText

                        anchors.left: statusDot.right
                        anchors.leftMargin: Metrics.spacingSm
                        anchors.right: parent.right
                        anchors.verticalCenter: parent.verticalCenter
                        text: root.status
                        color: Theme.textSecondary
                        font.pixelSize: Typography.fontBody
                        elide: Text.ElideRight
                    }
                }

                Row {
                    id: actionsRow

                    width: parent.width
                    spacing: Metrics.spacingMd
                }
            }

            // 中间：描述（自适应填充，支持多行截断）
            Text {
                id: subtitleText
                anchors.top: titleText.visible ? titleText.bottom : parent.top
                anchors.bottom: bottomContainer.visible ? bottomContainer.top : parent.bottom
                anchors.left: parent.left
                anchors.right: parent.right

                anchors.topMargin: root.title.length > 0 ? Metrics.spacingMd : 0
                anchors.bottomMargin: bottomContainer.visible ? Metrics.spacingMd : 0

                visible: root.subtitle.length > 0
                text: root.subtitle
                color: Theme.textSecondary
                font.pixelSize: Typography.fontBody
                horizontalAlignment: root.hasBanner ? Text.AlignLeft : Text.AlignHCenter

                wrapMode: Text.WordWrap
                maximumLineCount: 3    // 最多显示 3 行
                elide: Text.ElideRight // 达到最大行数时，末尾显示 ...
                clip: true             // 裁剪掉超出范围的文本
            }
        }
    }
}
