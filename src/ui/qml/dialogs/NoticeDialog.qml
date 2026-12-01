import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

// 版本注意事项对话框：升级后提示一次（例如插件运行期目录变更）。
// 交互约定：QML 不写信号处理器，按钮点击由 UiConnector 按 objectName 连接；
// 内容由 NoticeBridge 提供，「我知道了」会把它写进 user.json 的 app.notice_acknowledged。
AppDialog {
    id: dialog

    objectName: "noticeDialog"
    title: notice.title !== "" ? notice.title : qsTr("版本注意事项")
    preferredWidth: Metrics.navWidth * 3 + Metrics.spacing3xl * 2
    // 高度随内容自适应（标题 + 徽标 + 正文 + footer），正文自身另有上限；
    // preferredHeight 保持 0，AppDialog 才会退回按 implicitHeight 计算
    preferredHeight: 0
    // 只认「我知道了」：点遮罩或 Esc 不会静默关掉，避免用户没看就被当成已读
    closePolicy: Popup.NoAutoClose

    // 正文区高度上限：窗口高度的 40%，短内容按内容收紧；Overlay 尚未就位时退回令牌值
    readonly property real maxBodyHeight: Overlay.overlay.height > 0
        ? Overlay.overlay.height * 0.40
        : Metrics.navWidth * 2

    contentItem: ColumnLayout {
        spacing: Metrics.spacingMd

        // 等级徽标：未知名级按 info 处理，只影响展示，不影响是否提示
        StatusBadge {
            objectName: "noticeDialogLevelBadge"
            Layout.fillWidth: false
            visible: notice.level !== ""
            text: notice.level === "error"
                ? qsTr("错误")
                : (notice.level === "warn" ? qsTr("注意") : qsTr("提示"))
            level: notice.level === "error" ? 3 : (notice.level === "warn" ? 2 : 0)
        }

        // 正文：容器高度取「文本实际高度」与「上限」的较小值——短内容不留空白，
        // 超出上限才滚动；不再用 Layout.fillHeight 撑满对话框
        Rectangle {
            Layout.fillWidth: true
            Layout.preferredHeight: Math.min(
                bodyText.implicitHeight + Metrics.spacingMd * 2 + Metrics.borderWidth * 2,
                dialog.maxBodyHeight)
            radius: Metrics.radiusSm
            color: Theme.surfaceAlt
            border.width: Metrics.borderWidth
            border.color: Theme.divider

            Flickable {
                id: bodyView

                anchors.fill: parent
                anchors.margins: Metrics.spacingMd
                contentWidth: width
                contentHeight: bodyText.implicitHeight
                clip: true
                boundsBehavior: Flickable.StopAtBounds

                ScrollBar.vertical: ScrollBar {
                    id: bodyScrollBar

                    objectName: "noticeDialogScrollBar"
                    // 只有确实溢出时才出现：否则整条（含轨道）不参与渲染，不留空白
                    policy: bodyView.contentHeight > bodyView.height + Metrics.borderWidth
                        ? ScrollBar.AsNeeded
                        : ScrollBar.AlwaysOff
                    width: Metrics.spacingSm
                    padding: 0

                    contentItem: Rectangle {
                        implicitWidth: Metrics.spacingXs
                        implicitHeight: Metrics.spacingXs
                        radius: Metrics.radiusXs
                        color: bodyScrollBar.pressed ? Theme.accent : Theme.textSecondary
                    }
                }

                Text {
                    id: bodyText

                    objectName: "noticeDialogBodyText"
                    width: bodyView.width
                    text: notice.body_text
                    color: Theme.textSecondary
                    font.pixelSize: Typography.fontBody
                    wrapMode: Text.WordWrap
                }
            }
        }
    }

    // 底部只有一个「我知道了」：确认即写入已读，之后同一条不再提示
    footer: Item {
        implicitHeight: footerRow.implicitHeight + Metrics.spacingLg + Metrics.spacingMd

        RowLayout {
            id: footerRow

            anchors.fill: parent
            anchors.topMargin: Metrics.spacingLg
            anchors.leftMargin: Metrics.spacingMd
            anchors.rightMargin: Metrics.spacingMd
            anchors.bottomMargin: Metrics.spacingMd
            spacing: Metrics.spacingMd

            Item {
                Layout.fillWidth: true
            }

            AppButton {
                objectName: "noticeDialogConfirmButton"
                text: qsTr("我知道了")
                primary: true
            }
        }
    }
}
