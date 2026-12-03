// Copyright (c) 2026 CrimsonSeraph(ltyy.leoyu@gmail.com)
// SPDX-License-Identifier: GPL-3.0-only

pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls

// 主题化下拉框：内容区 / 指示器 / 弹层 / 委托全部取自 Theme 令牌。
ComboBox {
    id: control

    opacity: control.enabled ? 1.0 : Metrics.disabledOpacity

    background: Rectangle {
        border.color: {
            if (!control.enabled) {
                return Theme.borderDisabled;
            }
            return (control.activeFocus || control.visualFocus) ? Theme.focusRing : Theme.border;
        }
        border.width: (control.enabled && (control.activeFocus || control.visualFocus)) ? Metrics.focusRingWidth : Metrics.borderWidth
        color: {
            if (!control.enabled) {
                return Theme.surfaceDisabled;
            }
            return control.hovered ? Theme.surface : Theme.surfaceAlt;
        }
        implicitHeight: ComponentStyle.inputHeight
        implicitWidth: ComponentStyle.inputMinWidth
        radius: Metrics.radiusSm
    }
    contentItem: Text {
        color: control.enabled ? Theme.textPrimary : Theme.textDisabled
        elide: Text.ElideRight
        font: control.font
        leftPadding: ComponentStyle.inputPadding
        rightPadding: control.indicator ? control.indicator.width + control.spacing : 0
        text: control.displayText
        verticalAlignment: Text.AlignVCenter
    }
    delegate: ItemDelegate {
        id: optionDelegate

        required property int index

        highlighted: control.highlightedIndex === index
        hoverEnabled: control.hoverEnabled
        // 委托文案统一走 ComboBox.textAt：textRole 为空时取列表项本身，非空时取该字段
        text: control.textAt(index)
        width: ListView.view.width

        background: Rectangle {
            color: (optionDelegate.highlighted || optionDelegate.hovered) ? Theme.selectionBg : Theme.surface
        }
        contentItem: Text {
            color: control.enabled ? Theme.textPrimary : Theme.textDisabled
            elide: Text.ElideRight
            font: optionDelegate.font
            leftPadding: ComponentStyle.inputPadding
            rightPadding: ComponentStyle.inputPadding
            text: control.textAt(index)
            verticalAlignment: Text.AlignVCenter
        }
    }
    indicator: Text {
        color: control.enabled ? Theme.textSecondary : Theme.textDisabled
        font.pixelSize: Typography.fontBody
        text: "▾"
        x: control.mirrored ? control.padding : control.width - width - control.padding
        y: control.topPadding + (control.availableHeight - height) / 2
    }
    popup: Popup {
        implicitHeight: contentItem.implicitHeight + topPadding + bottomPadding
        padding: Metrics.borderWidth
        width: control.width
        y: control.height

        background: Rectangle {
            border.color: Theme.border
            border.width: Metrics.borderWidth
            color: Theme.surface
            radius: Metrics.radiusSm
        }
        contentItem: ListView {
            clip: true
            currentIndex: control.highlightedIndex
            highlightMoveDuration: 0
            implicitHeight: contentHeight
            model: control.delegateModel
        }
    }
}
