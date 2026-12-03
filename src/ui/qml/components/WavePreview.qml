// Copyright (c) 2026 CrimsonSeraph(ltyy.leoyu@gmail.com)
// SPDX-License-Identifier: GPL-3.0-only

import QtQuick
import QtQuick.Shapes

// 波形预览：强度曲线（主色）与频率曲线（副色）。
// 常态视觉固定；仅在禁用（enabled=false）或获得焦点时改变外框描边与透明度。
Item {
    id: root

    property var points: []
    property bool showFrequency: true

    /// @brief 生成曲线路径；freq 为 true 时生成频率曲线（0~240 归一化）
    function buildPath(freq) {
        var result = [];
        var pts = root.points;
        if (!pts || pts.length === 0) {
            return result;
        }
        var w = root.width - 2 * ComponentStyle.waveInset;
        var h = root.height - 2 * ComponentStyle.waveInset;
        if (w <= 0 || h <= 0) {
            return result;
        }
        var count = pts.length;
        for (var i = 0; i < count; i++) {
            var x = count > 1 ? (i / (count - 1)) * w : 0;
            var raw = freq ? pts[i].freq / 240.0 : pts[i].strength / 100.0;
            var value = Math.max(0.0, Math.min(1.0, raw));
            result.push(Qt.point(x, h - value * h));
        }
        return result;
    }

    clip: true
    implicitHeight: ComponentStyle.wavePreviewHeight
    implicitWidth: ComponentStyle.wavePreviewMinWidth
    opacity: root.enabled ? 1.0 : Metrics.disabledOpacity

    Rectangle {
        anchors.fill: parent
        border.color: {
            if (!root.enabled) {
                return Theme.borderDisabled;
            }
            return root.activeFocus ? Theme.focusRing : Theme.divider;
        }
        border.width: (root.enabled && root.activeFocus) ? Metrics.focusRingWidth : Metrics.borderWidth
        color: Theme.surface
        radius: Metrics.radiusSm
    }
    Shape {
        anchors.fill: parent
        anchors.margins: ComponentStyle.waveInset

        ShapePath {
            capStyle: ShapePath.RoundCap
            fillColor: Theme.transparentFill
            joinStyle: ShapePath.RoundJoin
            strokeColor: Theme.accent
            strokeWidth: ComponentStyle.waveStrokeWidth

            PathPolyline {
                path: root.buildPath(false)
            }
        }
    }
    Shape {
        anchors.fill: parent
        anchors.margins: ComponentStyle.waveInset
        visible: root.showFrequency && root.points.length > 0

        ShapePath {
            fillColor: Theme.transparentFill
            strokeColor: Theme.secondary
            strokeWidth: ComponentStyle.waveFrequencyStrokeWidth

            PathPolyline {
                path: root.buildPath(true)
            }
        }
    }
    Text {
        anchors.centerIn: parent
        color: Theme.textMuted
        font.pixelSize: Typography.fontBody
        text: qsTr("无波形")
        visible: root.points.length === 0
    }
}
