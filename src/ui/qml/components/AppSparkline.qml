// Copyright (c) 2026 CrimsonSeraph(ltyy.leoyu@gmail.com)
// SPDX-License-Identifier: GPL-3.0-only

pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Shapes

// 强度曲线预览：淡黄描边 + 向底色收拢的渐变填充，含 100/75/50/25 四条相对网格线

Item {
    id: root

    readonly property real axisLabelWidth: 28
    readonly property int count: root.series.length
    readonly property real fillOpacity: 0.28
    property var frames: []
    readonly property var gridLevels: [1.0, 0.75, 0.5, 0.25]
    property real maxValue: 100
    readonly property real plotBottom: root.height - root.plotInset
    readonly property real plotInset: ComponentStyle.waveInset * 2
    readonly property real plotLeft: root.plotInset
    readonly property real plotRight: root.showAxisLabels ? root.width - root.plotInset - root.axisLabelWidth : root.width - root.plotInset
    readonly property real plotTop: root.plotInset
    property var points: []
    readonly property var series: (root.points && root.points.length > 0) ? root.points : (root.frames ? root.frames : [])
    property bool showAxisLabels: false

    function buildFillPath() {
        if (root.count === 0) {
            return "";
        }
        return root.buildStrokePath() + " L " + root.xAt(root.count - 1).toFixed(2) + " " + root.plotBottom.toFixed(2) + " L " + root.xAt(0).toFixed(2) + " " + root.plotBottom.toFixed(2) + " Z";
    }
    function buildStrokePath() {
        if (root.count === 0) {
            return "";
        }
        var path = "M " + root.xAt(0).toFixed(2) + " " + root.yAt(0).toFixed(2);
        for (var i = 1; i < root.count; i++) {
            path += " L " + root.xAt(i).toFixed(2) + " " + root.yAt(i).toFixed(2);
        }
        return path;
    }
    function levelY(level) {
        return root.plotBottom - level * (root.plotBottom - root.plotTop);
    }
    function valueAt(index) {
        var raw = root.maxValue > 0 ? root.series[index] / root.maxValue : 0;
        return Math.max(0.0, Math.min(1.0, raw));
    }
    function xAt(index) {
        var span = root.plotRight - root.plotLeft;
        return root.plotLeft + (root.count > 1 ? index / (root.count - 1) : 0) * span;
    }
    function yAt(index) {
        return root.plotBottom - root.valueAt(index) * (root.plotBottom - root.plotTop);
    }

    clip: true
    implicitHeight: ComponentStyle.wavePreviewHeight
    implicitWidth: ComponentStyle.wavePreviewMinWidth
    opacity: root.enabled ? 1.0 : Metrics.disabledOpacity

    Rectangle {
        anchors.fill: parent
        border.color: (!root.enabled) ? Theme.borderDisabled : (hoverHandler.hovered ? Theme.border : Theme.divider)
        border.width: Metrics.borderWidth
        color: Theme.surfaceAlt
        radius: Metrics.radiusSm
    }
    HoverHandler {
        id: hoverHandler

    }
    Repeater {
        model: root.gridLevels

        delegate: Rectangle {
            required property real modelData

            color: Theme.divider
            height: Metrics.borderWidth
            width: Math.max(0, root.plotRight - root.plotLeft)
            x: root.plotLeft
            y: root.levelY(modelData)
        }
    }
    Shape {
        anchors.fill: parent
        opacity: root.enabled ? root.fillOpacity : 0.0
        visible: root.count > 0

        ShapePath {
            fillColor: Theme.transparentFill
            strokeColor: Theme.transparentFill
            strokeWidth: 0

            fillGradient: LinearGradient {
                x1: 0
                x2: 0
                y1: root.plotTop
                y2: root.plotBottom

                GradientStop {
                    color: Theme.accent
                    position: 0.0
                }
                GradientStop {
                    color: Theme.surfaceAlt
                    position: 1.0
                }
            }

            PathSvg {
                path: root.buildFillPath()
            }
        }
    }
    Shape {
        anchors.fill: parent
        visible: root.enabled && root.count > 0

        ShapePath {
            capStyle: ShapePath.RoundCap
            fillColor: Theme.transparentFill
            joinStyle: ShapePath.RoundJoin
            strokeColor: Theme.accent
            strokeWidth: ComponentStyle.waveStrokeWidth

            PathSvg {
                path: root.buildStrokePath()
            }
        }
    }
    Repeater {
        model: root.gridLevels

        delegate: Text {
            required property real modelData

            color: Theme.textMuted
            font.pixelSize: Typography.fontBody
            text: Math.round(modelData * root.maxValue).toString()
            visible: root.showAxisLabels
            x: root.plotRight + Metrics.spacingXs
            y: root.levelY(modelData) - height / 2
        }
    }
    Text {
        anchors.centerIn: parent
        color: Theme.textMuted
        font.pixelSize: Typography.fontBody
        text: qsTr("无数据")
        visible: root.count === 0
    }
}
