import QtQuick
import QtQuick.Controls

// 左侧导航按钮。
Button {
    id: control

    property bool selected: false

    implicitHeight: Metrics.navButtonHeight
    implicitWidth: parent ? parent.width : Metrics.navWidth
    opacity: control.enabled ? 1.0 : Metrics.disabledOpacity

    background: Rectangle {
        radius: Metrics.radiusMd
        color: {
            if (!control.enabled) {
                return Theme.surfaceDisabled;
            }
            if (control.selected) {
                return Theme.selectionBg;
            }
            if (control.down) {
                return Theme.surfacePressed;
            }
            return control.hovered ? Theme.surfaceAlt : Theme.transparentFill;
        }
        border.width: Metrics.borderWidth
        border.color: control.enabled ? Theme.transparentFill : Theme.borderDisabled

        // 焦点环
        Rectangle {
            anchors.fill: parent
            anchors.margins: -Metrics.focusRingOffset
            radius: parent.radius + Metrics.focusRingOffset
            color: Theme.transparentFill
            border.width: Metrics.focusRingWidth
            border.color: Theme.focusRing
            visible: control.enabled && (control.activeFocus || control.visualFocus)
        }
    }

    contentItem: Text {
        leftPadding: Metrics.spacingLg
        text: control.text
        color: !control.enabled ? Theme.textDisabled : (control.selected ? Theme.selectionText : Theme.textSecondary)
        font.pixelSize: Typography.fontSubtitle
        font.bold: control.selected
        verticalAlignment: Text.AlignVCenter
        elide: Text.ElideRight
    }
}
