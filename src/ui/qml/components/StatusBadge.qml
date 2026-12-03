import QtQuick

// 状态徽标：胶囊标签，底色统一 surfaceAlt，文字与描边按 level 取语义色。
Rectangle {
    id: root

    property string text: ""
    property int level: 0

    readonly property color levelColor: {
        if (root.level === 1) {
            return Theme.success;
        }
        if (root.level === 2) {
            return Theme.warning;
        }
        if (root.level === 3) {
            return Theme.danger;
        }
        return Theme.textSecondary;
    }

    implicitWidth: label.implicitWidth + Metrics.spacingMd * 2
    implicitHeight: ComponentStyle.statusBadgeHeight
    radius: Metrics.radiusSm
    color: Theme.surfaceAlt
    border.width: Metrics.borderWidth
    border.color: root.level === 0 ? Theme.border : root.levelColor

    Text {
        id: label

        anchors.centerIn: parent
        text: root.text
        color: root.levelColor
        font.pixelSize: Typography.fontBody
    }
}
