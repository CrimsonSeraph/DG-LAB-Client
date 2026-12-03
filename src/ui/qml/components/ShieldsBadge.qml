// Copyright (c) 2026 CrimsonSeraph(ltyy.leoyu@gmail.com)
// SPDX-License-Identifier: GPL-3.0-only

import QtQuick 2.15

Row {
    id: root

    property url apiUrl: ""
    // 是否在 Component.onCompleted 时自己发起请求
    property bool autoFetch: true
    property color badgeColor: "#000000"
    property int badgeHeight: 20
    property string label: ""
    // 是否自动刷新（0 = 不自动刷新）
    property int refreshInterval: 0
    // 加载中占位
    property string value: "…"
    // 必填：如何从响应 JSON 中取出要显示的字符串
    property var valueExtractor: function (data) {
        return String(data);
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

    height: badgeHeight
    spacing: 0

    Component.onCompleted: if (root.autoFetch)
        fetchValue()

    // 左侧标签
    Rectangle {
        color: "#555"
        height: parent.height
        radius: 3
        width: labelText.implicitWidth + 10

        Rectangle {
            anchors.right: parent.right
            color: parent.color
            height: parent.height
            width: parent.radius
        }
        Text {
            id: labelText

            anchors.centerIn: parent
            color: "white"
            font.bold: true
            font.pixelSize: Math.round(root.badgeHeight * 0.55)
            text: root.label
        }
    }

    // 右侧数值
    Rectangle {
        color: root.badgeColor
        height: parent.height
        radius: 3
        width: valueText.implicitWidth + 10

        Rectangle {
            anchors.left: parent.left
            color: parent.color
            height: parent.height
            width: parent.radius
        }
        Text {
            id: valueText

            anchors.centerIn: parent
            color: "white"
            font.bold: true
            font.pixelSize: Math.round(root.badgeHeight * 0.55)
            text: root.value
        }
    }
    Timer {
        interval: root.refreshInterval
        repeat: true
        running: root.autoFetch && root.refreshInterval > 0

        onTriggered: root.fetchValue()
    }
}
