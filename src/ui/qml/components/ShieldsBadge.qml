import QtQuick 2.15

Row {
    id: root

    property string label: ""
    // 加载中占位
    property string value: "…"
    property color badgeColor: "#000000"
    property url apiUrl: ""
    property int badgeHeight: 20
    // 是否自动刷新（0 = 不自动刷新）
    property int refreshInterval: 0
    // 是否在 Component.onCompleted 时自己发起请求
    property bool autoFetch: true
    // 必填：如何从响应 JSON 中取出要显示的字符串
    property var valueExtractor: function (data) {
        return String(data);
    }

    height: badgeHeight
    spacing: 0

    // 左侧标签
    Rectangle {
        height: parent.height
        width: labelText.implicitWidth + 10
        color: "#555"
        radius: 3
        Rectangle {
            width: parent.radius
            height: parent.height
            anchors.right: parent.right
            color: parent.color
        }
        Text {
            id: labelText
            anchors.centerIn: parent
            text: root.label
            color: "white"
            font.pixelSize: Math.round(root.badgeHeight * 0.55)
            font.bold: true
        }
    }

    // 右侧数值
    Rectangle {
        height: parent.height
        width: valueText.implicitWidth + 10
        color: root.badgeColor
        radius: 3
        Rectangle {
            width: parent.radius
            height: parent.height
            anchors.left: parent.left
            color: parent.color
        }
        Text {
            id: valueText
            anchors.centerIn: parent
            text: root.value
            color: "white"
            font.pixelSize: Math.round(root.badgeHeight * 0.55)
            font.bold: true
        }
    }

    function fetchValue() {
        if (!root.apiUrl)
            return;
        var xhr = new XMLHttpRequest();
        xhr.onreadystatechange = function () {
            if (xhr.readyState !== XMLHttpRequest.DONE)
                return;
            if (xhr.status !== 200) {
                root.value = "N/A";
                return;
            }
            try {
                var data = JSON.parse(xhr.responseText);
                var v = root.valueExtractor(data);
                root.value = (v === undefined || v === null || v === "") ? "N/A" : String(v);
            } catch (e) {
                root.value = "N/A";
            }
        };
        xhr.open("GET", root.apiUrl);
        xhr.send();
    }

    Component.onCompleted: if (root.autoFetch)
        fetchValue()

    Timer {
        interval: root.refreshInterval
        running: root.autoFetch && root.refreshInterval > 0
        repeat: true
        onTriggered: root.fetchValue()
    }
}
