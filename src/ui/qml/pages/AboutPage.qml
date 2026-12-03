// Copyright (c) 2026 CrimsonSeraph(ltyy.leoyu@gmail.com)
// SPDX-License-Identifier: GPL-3.0-only

import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import Dglab

// 关于页：README 风格的软件介绍 + 许可证与依赖。
Item {
    id: page

    // 三个 shields 徽标共用的主色：这是远程资源 URL 的 color 参数
    readonly property string badgeColor: "#ff4d8d"
    readonly property int badgeHeight: ComponentStyle.statusBadgeHeight

    // README 头部度量：图标边长与徽标高都从令牌派生，不写裸尺寸
    readonly property int iconSize: Metrics.spacing3xl * 3

    // 正文的 Markdown 源：一个元素是一段，段间空行成段。列表没有逐条拆行
    readonly property var introBlocks: [qsTr("## 这是什么"), qsTr("DG-LAB-Client 是一个跑在电脑上的 DG-LAB 控制端。设备连到电脑之后，强度、波形与自动化规则都在这一个窗口里管理，不必在手机和电脑之间来回切换。"), qsTr("## 怎么连上设备"), qsTr("最省事的做法是用手机 App 扫一下屏幕上的二维码：中转服务由应用自己带起来，电脑上不需要再装别的运行环境。也可以用蓝牙直接把郊狼 V3 连上；负鼠、爪印与灵猫的驱动还在验证，扫描列表会在每台设备后面写明支持程度，连不上的会给出原因。"), qsTr("## 用它做什么"), qsTr("两个通道分别调整强度与波形，强度受上限约束。波形库里有内置波形，也可以自己编辑一段发过去。"), qsTr("不想每次手动调的话，可以把条件写成规则，让输出跟着情势走；插件上报的事件也能映射成强度、百分比或一段波形。插件负责从游戏、传感器、无线按钮这类来源读数据，在插件中心启停与配置，插件市场里按需安装或更新。"), qsTr("迷你窗置顶显示两路强度与滚动波形，调参时不用切回主窗口；关掉主窗口会收进托盘继续运行。"), qsTr("## 外观"), qsTr("内置多套预设主题，也可以自定义主色与副色，整个界面一起更换。")]

    objectName: "aboutPage"

    ScrollView {
        id: scrollView

        ScrollBar.vertical.policy: ScrollBar.AsNeeded
        anchors.fill: parent
        clip: true
        contentWidth: availableWidth
        objectName: "aboutScrollView"
        padding: Metrics.pageMargin

        ColumnLayout {
            spacing: Metrics.cardSpacing
            width: scrollView.availableWidth

            PageHeader {
                Layout.fillWidth: true
                subtitle: "v" + app.appVersion
                title: qsTr("关于")
            }
            GlassCard {
                Layout.fillWidth: true
                title: qsTr("软件信息")

                // 头部与项目 README 同构：图标 → 标题 → 三个徽标 → 一句副标题，整块居中
                Column {
                    objectName: "aboutBrandBlock"
                    spacing: Metrics.spacingMd
                    width: parent.width

                    // 随包分发的本地图标（QRC），离线也有图
                    Image {
                        fillMode: Image.PreserveAspectFit
                        objectName: "aboutAppIcon"
                        smooth: true
                        source: "qrc:/icon/assets/icon/dglab-client-128.png"
                        sourceSize.height: page.iconSize
                        sourceSize.width: page.iconSize
                        x: (parent.width - width) / 2
                    }
                    Text {
                        color: Theme.textPrimary
                        elide: Text.ElideRight
                        font.bold: true
                        font.pixelSize: Typography.fontTitle
                        horizontalAlignment: Text.AlignHCenter
                        objectName: "aboutAppTitle"
                        text: app.appName
                        width: parent.width
                    }

                    // 三个 shields 徽标
                    Row {
                        id: aboutBadgeRow

                        // 一次请求，同时填充 license 和 stars
                        function fetchRepoInfo() {
                            var xhr = new XMLHttpRequest();
                            xhr.onreadystatechange = function () {
                                if (xhr.readyState !== XMLHttpRequest.DONE)
                                    return;

                                if (xhr.status !== 200) {
                                    licenseBadge.value = "N/A";
                                    starsBadge.value = "N/A";
                                    return;
                                }
                                try {
                                    var data = JSON.parse(xhr.responseText);
                                    licenseBadge.value = (data.license && data.license.spdx_id) || "N/A";
                                    starsBadge.value = (data.stargazers_count !== undefined) ? String(data.stargazers_count) : "N/A";
                                } catch (e) {
                                    licenseBadge.value = "N/A";
                                    starsBadge.value = "N/A";
                                }
                            };
                            xhr.open("GET", "https://api.github.com/repos/CrimsonSeraph/DG-LAB-Client");
                            xhr.setRequestHeader("Accept", "application/vnd.github+json");
                            xhr.send();
                        }

                        objectName: "aboutBadgeRow"
                        spacing: Metrics.spacingSm
                        x: (parent.width - width) / 2

                        Component.onCompleted: fetchRepoInfo()

                        // version：独立请求 raw JSON，raw.githubusercontent.com 不占 GitHub API 配额
                        ShieldsBadge {
                            id: versionBadge

                            apiUrl: "https://raw.githubusercontent.com/CrimsonSeraph/DG-LAB-Client/main/config/main.json"
                            badgeColor: page.badgeColor
                            badgeHeight: page.badgeHeight
                            label: "version"
                            objectName: "aboutVersionBadge"
                            valueExtractor: function (data) {
                                return data.app && data.app.version;
                            }
                        }

                        // license：不自取，等 Row 统一赋值
                        ShieldsBadge {
                            id: licenseBadge

                            autoFetch: false
                            badgeColor: page.badgeColor
                            badgeHeight: page.badgeHeight
                            label: "license"
                            objectName: "aboutLicenseBadge"
                            value: "…"
                        }

                        // stars：同上
                        ShieldsBadge {
                            id: starsBadge

                            autoFetch: false
                            badgeColor: page.badgeColor
                            badgeHeight: page.badgeHeight
                            label: "stars"
                            objectName: "aboutStarsBadge"
                            value: "…"
                        }
                    }
                    Text {
                        color: Theme.textSecondary
                        font.pixelSize: Typography.fontBody
                        horizontalAlignment: Text.AlignHCenter
                        objectName: "aboutSubtitleText"
                        text: qsTr("一个基于 Qt/QML 的 DG-LAB 桌面客户端 · 自建中转 · 郊狼 V3 蓝牙直连")
                        width: parent.width
                        wrapMode: Text.WordWrap
                    }
                }

                // 正文：Markdown 渲染，标题 / 段落 / 强调都按 Markdown 语法解析
                Text {
                    color: Theme.textSecondary
                    font.pixelSize: Typography.fontBody
                    linkColor: Theme.accent
                    objectName: "aboutIntroText"
                    text: page.introBlocks.join("\n\n")
                    textFormat: Text.MarkdownText
                    width: parent.width
                    wrapMode: Text.WordWrap
                }
            }
            GlassCard {
                Layout.fillWidth: true
                title: qsTr("许可证与依赖")

                Text {
                    color: Theme.textSecondary
                    font.pixelSize: Typography.fontBody
                    objectName: "aboutLicenseText"
                    text: qsTr("本软件以 GPL-3.0-only 许可证发布：可以自由使用、修改和分发，修改后的版本需以同一许可证开源。")
                    width: parent.width
                    wrapMode: Text.WordWrap
                }
                Text {
                    color: Theme.textSecondary
                    font.pixelSize: Typography.fontBody
                    objectName: "aboutDependenciesText"
                    text: qsTr("用到的第三方组件主要是 Qt 6（界面、网络、蓝牙与并发），各自遵循原有许可证。")
                    width: parent.width
                    wrapMode: Text.WordWrap
                }
                Text {
                    color: Theme.textSecondary
                    font.pixelSize: Typography.fontBody
                    objectName: "aboutRepositoryText"
                    text: qsTr("项目地址：github.com/CrimsonSeraph/DG-LAB-Client")
                    width: parent.width
                    wrapMode: Text.WordWrap
                }
            }
            Item {
                Layout.fillHeight: true
            }
        }
    }
}
