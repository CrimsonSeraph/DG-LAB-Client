import QtQuick
import QtQuick.Controls

// 主题化单行输入框：文字 / 占位符 / 选区 / 背景全部取自 Theme 令牌。
TextField {
    id: control

    color: !control.enabled ? Theme.textDisabled : (control.readOnly ? Theme.textSecondary : Theme.textPrimary)
    placeholderTextColor: !control.enabled ? Theme.textDisabled : Theme.textMuted
    selectionColor: Theme.selectionBg
    selectedTextColor: !control.enabled ? Theme.textDisabled : Theme.textPrimary

    background: Rectangle {
        implicitWidth: ComponentStyle.inputMinWidth
        implicitHeight: ComponentStyle.inputHeight
        radius: Metrics.radiusSm
        color: !control.enabled ? Theme.surfaceDisabled : Theme.surfaceAlt
        border.width: (control.enabled && (control.activeFocus || control.visualFocus)) ? Metrics.focusRingWidth : Metrics.borderWidth
        border.color: {
            if (!control.enabled) {
                return Theme.borderDisabled;
            }
            return (control.activeFocus || control.visualFocus) ? Theme.focusRing : Theme.border;
        }
    }
}
