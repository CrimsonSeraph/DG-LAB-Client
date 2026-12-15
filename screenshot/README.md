# 截图目录 (screenshot)

本目录存放 DG-LAB-Client 当前 QML 界面的文档用截图，全部位于 `pages/`，共 10 张。

> 生成时间：2026/12/16

## 目录结构

```
screenshot/
├── pages/                           # 当前界面截图
│   ├── home_page.png                # 主页（经典主题）
│   ├── home_charcoal_pink_page.png  # 主页（炭黑甜粉主题示例）
│   ├── device_page.png              # 设备管理
│   ├── plugin_center_page.png       # 插件中心
│   ├── plugin_detail_page.png       # 插件详情（触发事件与映射）
│   ├── wave_page.png                # 波形设置
│   ├── log_page.png                 # 日志
│   ├── settings_page.png            # 配置（连接与主题）
│   ├── about_page.png               # 关于
│   └── rule_editor_page.png         # 规则编辑器（独立窗口）
└── README.md                        # 本文件
```

## 页面说明

| 截图 | 页面 | 内容 |
| --- | --- | --- |
| ![home_page](pages/home_page.png) | 主页 | 设备状态与通道开关、已启用插件、近期触发、通道模块与规则、通道波形（经典主题） |
| ![home_charcoal_pink_page](pages/home_charcoal_pink_page.png) | 主页（炭黑甜粉主题） | 同一主页在 `charcoal_pink` 主题下的配色示例 |
| ![device_page](pages/device_page.png) | 设备管理 | 蓝牙扫描与已连接链路、默认设备与强度增减、通道 / 设备上限与安全上限 |
| ![plugin_center_page](pages/plugin_center_page.png) | 插件中心 | 插件卡片（展示名、封面、标签、路径输入框、启停与配置）、已启用栏、统一查询周期 |
| ![plugin_detail_page](pages/plugin_detail_page.png) | 插件详情 | 触发事件页签：事件芯片、输出数据类型（强度 / 百分比 / 波形）、激活窗口与子选项数值折算 |
| ![wave_page](pages/wave_page.png) | 波形设置 | 通道 A / B 波形指派、导入导出、波形标签分类与波形列表 |
| ![log_page](pages/log_page.png) | 日志 | 运行日志级别筛选与日志手动导出（含导出目录设置） |
| ![settings_page](pages/settings_page.png) | 配置 | 中转连接与配对二维码、主题选择 / 自定义主题 |
| ![about_page](pages/about_page.png) | 关于 | 应用名称与版本（版本号来自 `config/main.json`）、项目链接与许可说明 |
| ![rule_editor_page](pages/rule_editor_page.png) | 规则编辑器 | 独立窗口：添加节点、总规则图、通道节点与属性面板 |

## 规格

- 主窗口截图统一为 **1602×1039**：125% DPI 缩放下的 1280×800 窗口（含窗口边框）按整数物理像素截取，未缩放、未裁剪、未后期处理。
- 规则编辑器为独立窗口，按其自身窗口尺寸截取（1377×914）。
- PNG 无损格式，文字清晰；不使用阴影装饰或拼图。
- 截图环境：Windows 11 + Qt 6.12.1 Release 构建，窗口 1280×800（125% 缩放）。
- 拍摄状态：插件路径输入框留空（未保存个人目录）；启用 WarThunder 以展示「运行中」状态（主页与插件中心一致）；未连接蓝牙设备。
- 日志页含本机运行日志目录，设置页含配对二维码：由维护者手动打码后再提交。

## 如何重新生成

1. 以 Release 构建并启动应用（`config/` 等同级目录就位后运行 `DG-LAB-Client.exe`）。
2. 保持窗口尺寸为 1280×800、系统缩放 125%。
3. 清空 `config/plugins/`（或删除已保存的插件路径），确保插件中心的路径输入框显示占位文本；在插件中心启用 WarThunder，使主页与插件中心呈现「已启用 / 运行中」状态。
4. 按左侧导航依次进入主页、设备管理、插件中心、波形设置、日志、设置、关于并截图；插件详情为点 WarThunder 的「配置」进入（显示触发事件映射）；规则编辑器从主页「规则编辑器」打开，点「适配视图」后截取独立窗口。
5. 主题示例：把 `config/user.json` 的 `app.ui.theme` 设为 `charcoal_pink`（或在设置页「选择主题」选「炭黑甜粉」），重启后截取主页，再改回 `classic`。
6. 按上表文件名覆盖 `pages/` 对应文件，并同步更新本文件、主 [README](../README.md) 与 [docs/features.md](../docs/features.md) 的截图章节。
