# ui（QML 界面层）

## 职责

提供全部界面（QML）与静态资源；交互由 C++ 按 `objectName` 连接，QML 不写信号处理器。

不负责 `rule/` 业务规则、`module/` 数值与插件、`DeviceController` 通信、`core/` 配置解析。

## 依赖

| 依赖 | 说明 |
| --- | --- |
| `Qt6::Quick` / `Qt6::Qml` | QML 运行时 |
| `Qt6::QuickControls2` | 控件（应用统一样式设为 `Basic`，外观完全由样式令牌控制） |
| `Qt6::QuickDialogs2` | `FileDialog` 文件选择（`import QtQuick.Dialogs`），已在 `DGLAB_QT_MODULES`；取色改用 `AppColorDialog` |
| `Qt6::Widgets` | `QSystemTrayIcon` / `QMenu`：系统托盘图标与三项菜单（`TrayController`） |
| `AppConfig` / `DebugLog` | 核心基础设施 |
| `ModuleManager` / `RuleManager` | 数据与规则来源 |
| `DeviceController` / `DglabRelayServer` / `IOutputDevice` / `CoyoteBleController` / `CoyoteBleDevice` / `BleDeviceManager` / `OpossumBleController` / `PawPrintsBleController` / `DeviceValueBridge` | V3/V4 中转 + 蓝牙直连（郊狼 V3、负鼠 V1、爪印 V1.1）；`DeviceController` 只接 `IOutputDevice`（`attach_output()`/`detach_output()`）；默认设备取 `include/ble/BleDeviceManager.h` 的 `pick_default_device()`；爪印经 `DeviceValueBridge` 写 `paw` |

## 目录结构

```text
src/ui/
├── README.md
├── qml/
│   ├── MainWindow.qml          # 左侧导航 + 内容区页栈 + 左下常驻面板 + 状态栏
│   ├── MiniWindow.qml         # 迷你窗
│   ├── dialogs/
│   │   ├── RuleEditorDialog.qml # 规则可视化编辑器
│   │   ├── RuleDiscardDialog.qml # 规则图未保存改动的三选确认
│   │   ├── UpdateDialog.qml     # 软件更新：版本 / 完整更新说明 / 进度 / 更新动作
│   │   ├── IpSelectDialog.qml   # 网卡 IP 选择：黑/白名单维护 + 过滤后的候选地址
│   │   ├── WaveSelectDialog.qml
│   │   ├── WaveEditorDialog.qml
│   │   ├── WaveExportDialog.qml   # 波形导出：格式（JSON / .pulse）与范围（当前波形 / 全部波形）
│   │   ├── WaveConflictDialog.qml # 导入名称冲突：覆盖 / 重命名 / 跳过，整批生效
│   │   └── WaveTagDialog.qml      # 波形标签选择器：按分类分组勾选 / 新建 / 删除自定义标签
│   ├── pages/
│   │   ├── HomePage.qml        # 主页看板：设备 / 通道 / 插件 / 触发流水
│   │   ├── home/              # 看板卡片：设备状态、通道行与通道卡、已启用插件、触发流水
│   │   ├── PluginCenterPage.qml # 插件中心：搜索 / 分类 / 网格与列表、已启用栏、同页插件详情
│   │   ├── MarketPage.qml      # 插件市场：清单与安装 / 更新三态
│   │   ├── WavePage.qml        # 波形设置：通道、预览、波形库与标签栏
│   │   ├── MiniGamePage.qml    # 小游戏
│   │   ├── LogPage.qml         # 日志：列表、级别过滤与手动导出选项
│   │   ├── DevicePage.qml      # 设备管理：扫描、链路、通道上下限
│   │   ├── ConfigPage.qml      # 设置：连接（中转表单 + 扫码配对）与主题
│   │   ├── plugin/            # 插件中心：插件卡、插件详情、事件映射面板
│   │   └── AboutPage.qml       # 关于：README 风格头部（图标 + 标题 + 徽标）+ Markdown 正文与许可证
│   ├── components/
│   │   ├── GlassCard.qml       # 卡片容器
│   │   ├── AppButton.qml       # 通用按钮（primary / danger / outline）
│   │   ├── NavButton.qml       # 左侧导航按钮
│   │   ├── AppSpinBox.qml      # 主题化 SpinBox
│   │   ├── AppTextField.qml    # 主题化单行输入框
│   │   ├── AppTextArea.qml     # 主题化多行输入框
│   │   ├── AppComboBox.qml     # 主题化下拉框
│   │   ├── AppCheckBox.qml     # 主题化勾选框
│   │   ├── AppSwitch.qml       # 主题化开关
│   │   ├── AppSlider.qml       # 连续值滑杆
│   │   ├── AppTabs.qml         # 标签页切换条
│   │   ├── AppChip.qml         # 可选中标签片
│   │   ├── AppCard.qml         # 横幅 / 标签 / 状态卡片
│   │   ├── AppTagStrip.qml     # 可横向滚动的标签条（与波形名同行，滚轮 / 拖动查看）
│   │   ├── TagStripMath.js     # 标签条滚动的纯计算（夹取两端 / 滚轮步进 / 拖动换算）
│   │   ├── AppField.qml        # 表单行（标签 + 提示 + 内容槽）
│   │   ├── AppSparkline.qml    # 迷你曲线
│   │   ├── AppStatusButton.qml # 带状态点的按钮
│   │   ├── AppSegment.qml      # 分段选择器
│   │   ├── AppDialog.qml       # 对话框基类（主题化底色 / 遮罩 / 标题行 / 视口内尺寸钳制）
│   │   ├── AppColorDialog.qml  # 自绘取色对话框（颜色预览 + HEX 输入 + 色相/饱和度/明度滑杆）
│   │   ├── AppMenu.qml         # 主题化菜单（底色 / 描边 / 圆角 / 内边距 + 项配色经 palette 下传）
│   │   ├── ConfirmDialog.qml   # 通用确认弹层（ask_confirm 复用）
│   │   ├── PageHeader.qml      # 页面标题行（标题 + 副标题 + 右侧操作区）
│   │   ├── StatusBadge.qml     # 状态徽标（info / success / warning / danger）
│   │   ├── Toast.qml           # 右下角一次性反馈浮层
│   │   └── WavePreview.qml     # 波形预览（强度曲线 + 频率曲线）
│   └── style/                  # [QML 单例] 设计令牌（页面只引用，不写字面量）
│       ├── Metrics.qml         # 间距 / 圆角 / 描边 / 通用尺寸
│       ├── Typography.qml      # 字号
│       ├── Responsive.qml      # 断点与派生判断
│       └── ComponentStyle.qml  # 组件专属度量（通道卡片 / 波形预览 / 节点编辑器 / 色块）
└── （C++ 桥接见 include/ui、src/ui）
```

> 颜色令牌由 C++ 的 `ThemeManager` 注册为 QML 单例 `Theme`（`qmlRegisterSingletonInstance`），暴露 `primary`/`secondary`/`surface`/`textPrimary`/`accent` 等语义色。

## C++ 桥接对象

| 上下文属性 | 类型 | 职责 |
| --- | --- | --- |
| `app` | `AppBridge` | 名称/版本、当前页面 `currentPage`、Toast（`toastText`/`toastLevel`/`showToast()`） |
| `device` | `DeviceController` | 状态与地址/端口、`pairingUrl`/`pairingUrlText`/`qrImageUrl`；下发回执按链路二选一（蓝牙只认 B1）；事件经 `set_event_output()` 合并（取大、钳制）与 `apply_event_wave()`；`device.ipSelector` 是地址解析唯一来源；`app.output.<A \| B>.target`；`outputDevices`/`defaultDevice`/`defaultDeviceIndex`/`setDefaultDeviceByIndex()`；限值 `limits_for(mac, channel)` |
| `home` | `HomeBridge` | 强度、上限（默认设备 `min(limit, safety)`）；`waveSending{A,B}`/`waveFrame{A,B}`/`waveFrames{A,B}` 随 `waveStateChanged` 广播 |
| `moduleBridge` | `ModuleBridge` | 模块卡片、统一查询周期（`periodOptions`/`basePeriodMs`/`uniformPeriodIndex`，`applyAllPeriod`）、选中模块数值 |
| `market` | `MarketBridge` | 清单源 `sourceUrl`（读 `app.market.registry_url`）、`loading`/`lastError`/`updatedAt`、`plugins`（`status`/`actionText`/`progress`/`error`）；`refresh()` 与 `install(id)` 经 `ModuleManager::download_plugin()` |
| `waveBridge` | `WaveBridge` | 波形库（`source`/`official`/`sendable`、`frameCountV2`/`frameCountV3`）、A/B 当前波形与草稿；`protocol` 读写 `app.wave.protocol`（缺帧 `lastError` 拒发，`draftSendable` 判可否发）；标签 `tagCategories`（`createTag*`/`renameTagCategory`/`moveTagCategory`/`removeTagCategory`），`config/waves/tags.json` v2，官方标签见 `src/wave/TagCatalog.cpp`，用户追加 `official_wave_tags`（[docs/reference.md](../../docs/reference.md#波形数据)） |
| `ble` | `CoyoteBleController` | 扫描/连接入口（郊狼 V3 与负鼠 V1 共用列表）；`connected`/`deviceName`/`battery`/`strengthA`/`strengthB`/`status`/`deviceAddress`/`deviceModel` 为默认设备快照，`connectedLinks` 列全部已连接；型号按 MAC 与 `47L1xxxx` 前缀（`kModelTable`），扫描行带 `address`/`model`/`type`/`connected` 与 `support`/`supportText`；非 `47L1` 拒绝，`connectDevice()` 同拒；实例由 `BleDeviceManager` 按 MAC 建 |
| `logBridge` | `LogBridge` | 日志列表与级别过滤、手动导出（`setExportLevel`/`setExportRange`/`setExportDir` 写 `user.json` 的 `app.log.manual.*`）、自动日志启动 |
| `ruleGraph` | `RuleGraphBridge` | 规则图节点/连线、模块数值面板、节点编辑与保存写回 |
| `Theme` | `ThemeManager`（QML 单例） | 主题令牌，`presets`/`applyPreset`/`applyCustom`；见 [docs/theme.md](../../docs/theme.md) |
| `updateBridge` | `UpdateBridge` | 手动与启动后 60 秒静默检查（`app.update.manifest_url`，一天记 `app.update.last_check`，仅新版本发 Toast）、下载、重启安装（`confirmDialog` 确认） |
| `tray` | `TrayController` | 托盘图标与三项菜单（显示主窗口 / 显示迷你窗 / 退出）、双击恢复主窗口、主窗口关闭的落点 |

图像提供器（由 `main.cpp` 注册到 `QQmlApplicationEngine`）：

| 协议 | 提供器 | 说明 |
| --- | --- | --- |
| `image://dglabqr/<rev>` | `QrImageProvider` | 配对二维码，`DeviceController` 持有；官方终端协议（官网下载地址 + `DGLAB-SOCKET` + `ws://<ip>:<V3 端口>/<终端 ID>`），`qrcodegen` 提升版本 |
| `image://modulebanner/<插件文件名>/<头图文件名>` | `ModuleBannerImageProvider` | 侧车头图，根 `ModuleManager::get_plugin_dir()`；id 只接受「插件文件名 + 纯文件名」（拒 `..`、盘符、分隔符）；绝对 URL 的 `banner` 由 `ModuleBridge::bannerSource()` 返回 |

## objectName 契约表

> 历史 `navConfigButton`/`navModuleButton`/`navAboutButton` 已随导航重排移除；下表以代码中的 `objectName` 为准。

导航与左下角面板：

左侧导航按固定顺序排列「主页 / 设备管理 / 插件中心 / 插件市场 / 波形设置 / 小游戏 / 日志」，与 `AppBridge::Page` 枚举、`pageStack` 索引无关；跳转按 `objectName` 查 `nav_bindings()`（`UiConnector`），QML 不写 `onClicked`；面板连接数为 `ble.connectedLinkCount` + `device.appClientCount`。

| objectName | 行为 |
| --- | --- |
| `navHomeButton` | 主页（`AppBridge::HomePage`） |
| `navDeviceButton` | 设备管理（`DevicePage`，`f2db`，导航第 2 项）：`AppBridge::Page::DevicePage = 7`，`pageStack` 追加 `DevicePage`，`ModulePage = 2` 占位槽未改 |
| `navPluginCenterButton` | 插件中心（`PluginCenterPage`） |
| `navWaveButton` | 波形设置（`WavePage`） |
| `navMiniGameButton` | 小游戏（`MiniGamePage`） |
| `navLogButton` | 日志（`LogPage`） |
| `navMarketButton` | 插件市场（`MarketPage`，`f54e`，导航第 4 项，紧跟 `navPluginCenterButton`）：`AppBridge::Page::MarketPage = 8` 与 `pageStack` 末条为既有枚举，只移动 `Column` 位置，`app.navigate()` 实参不变 |
| `panelSettingsButton` / `panelAboutButton` | 左下角面板「设置」→ `ConfigPage`、「关于」→ `AboutPage` |
| `panelCheckUpdateButton` | 「检查更新」→ `UiConnector::on_panel_check_update_clicked()`：先开 `updateDialog` 再调 `UpdateBridge::on_check_update_clicked()`；`checking`/`downloading` 置灰 |
| `mainWindow` / `pageStack` / `statusBar` / `panelFooter` | 窗口根项、内容区页栈、底部状态栏、左下常驻面板容器 |
| `retiredModulePageSlot` | `pageStack` 中模块页的空占位（保持索引与 `AppBridge::Page` 枚举对应），无交互 |
| `deviceStatusRow` / `deviceStatusDot` | 面板连接状态行与状态点（`connectionCount > 0` 时取 `success`） |
| `deviceStatusName` | 连接总数：`已连接设备 ×N`，N = `ble.connectedLinkCount` + App 在线客户端数（无连接时「未连接设备」） |
| `deviceStatusBle` / `deviceStatusApp` | 蓝牙 0/1（`蓝牙已连接`/`蓝牙未连接`）与 App 在线数（`App 已连接 ×N`/`App 未连接`） |
| `deviceStatusDevice` | 蓝牙设备名：`ble.connected` 且 `ble.deviceName` 非空时可见 |
| `homeRuleEditorButton` / `configRuleEditorButton` | 打开规则编辑器 |

`app.openPluginDetail(pluginKey)` 是带标识导航的唯一入口：`AppBridge` 先切插件中心再发 `pluginDetailRequested(pluginKey)`，`UiConnector::on_plugin_detail_requested()` 解析后写 `pluginCenterPage` 的 `selectedFile` 与 `detailVisible`；缺失时只停列表并弹 `warning` Toast（`未找到插件 …，已打开插件中心`）；`navigate` 不扩展（保持 `navigate(int page)` 纯切页）。

主页看板（`pages/HomePage.qml` 与 `pages/home/`）：

主页看板：设备状态卡与「插件 + 触发」同行，A/B 卡各配波形卡；强度在迷你窗、波形在波形设置页。

`homePage`/`homeScrollView`/`homeDashboardGrid` 为根项、滚动视图与两列栅格（`columns` 随 `page.singleColumn` 在 2/1 间切换）；`homeDashboardRightStack` 为「插件 + 触发」容器（`Flickable`，`contentHeight` 取 `ColumnLayout` 的 `max(隐式高度, 可视高度)`）；`homeDashboardLeftColumn`/`homeDashboardRightColumn` 已移除。

看板逐行等高靠 `Layout.fillHeight`：`GridLayout` 行高取两孩子较大期望高度，都设 `Layout.fillHeight: true`；右列 `ColumnLayout` 的 `fillHeight` 余量由「近期触发」吸收；单列时不等高。

| objectName | 行为 |
| --- | --- |
| `dashboardDeviceCard` / `dashboardDeviceName` | 设备状态卡与连接总数（`已连接设备 ×N` / `未连接设备`）：只读 |
| `dashboardDeviceDot` / `dashboardDeviceState` / `dashboardDeviceAppState` | 状态点、蓝牙状态行（`蓝牙链路 N 条` / `蓝牙未连接`，N 取 `ble.connectedLinkCount`）、App 行（`App 已连接 ×N` / `App 未连接`）：只读 |
| `dashboardDeviceBleName` / `dashboardOutputBadge` / `dashboardRelayState` | 蓝牙名、输出可用徽标（`device.outputReady`）、中转摘要（`中转 已连接 · ip:port`）：只读 |
| `homeDefaultDeviceCombo` / `homeDefaultDeviceEmpty` | `AppComboBox`（`model: home.outputDevices`、`textRole: "name"`、`currentIndex: home.defaultDeviceIndex`），只列在线输出设备，切换经 `UiConnector::on_home_default_device_activated(int)` → `HomeBridge::setDefaultDeviceIndex()` → `DeviceController::setDefaultDeviceByIndex()` 落 `app.output.default_device` |
| `dashboardChannel{A,B}Card` | 通道卡根节点（`GlassCard`）：只读展示该通道已挂载模块与直连规则；带 `Accessible.role: Pane` |
| `dashboardChannel{A,B}Hint` | 通道卡脚注「强度调节与波形选择将在迷你窗与波形设置页提供」：只读 |
| `dashboardChannel{A,B}Name` / `dashboardChannel{A,B}Badge` | 通道状态行（`pages/home/DashboardChannelRow.qml`）的通道名与徽标（未运行 / 运行中 / 无输出） |
| `channel{A,B}StartButton` | 切换通道启用（同步规则引擎通道变量）；在设备状态卡通道行，沿用旧 `objectName`，运行态 `danger` + `outline` |
| `dashboardPluginCard` / `dashboardPluginCount` | 已启用插件卡与计数（`moduleBridge.modules` 中 `kind` 为 plugin 且已启用）；热区经 `app.openPluginDetail(fileName)` 直达详情，缺失退化为 `app.navigate(pluginCenterPage)` |
| `dashboardTriggerCard` / `dashboardTriggerEmpty` | 近期触发流水卡（最近 8 条）与无记录时的空态文案：只读 |
| `dashboardWaveCardA` / `dashboardWaveCardB` | 单通道波形卡（`pages/home/DashboardWaveCard.qml`，按 `channel` 渲染，`objectName` 由 `"dashboardWaveCard" + channel` 派生）；旧名 `dashboardWaveCard` 已移除，`UiConnector` 未引用；带 `Accessible.role: Pane` |
| `dashboardWaveName{A,B}` | 该通道当前波形名（`waveBridge.currentA/currentB`）：未绑定波形时隐藏 |
| `dashboardWaveSparkline{A,B}` | 强度曲线：取 `home.waveDisplay{A,B}`，量程 `home.waveDisplayMax{A,B}`。通道未启用为整条静态波形预览（原始均值 0~100）；启用后为按理论播放相位滚动的 32 帧窗口（右端即当前帧；帧值 = 均值 × 当前强度 / 100；强度 0 为横线） |
| `dashboardWaveStrength{A,B}` | 该通道「强度 / 上限」数字行（`home.strength{A,B}` / `home.limit{A,B}`）：只读 |
| `dashboardWaveSending{A,B}` | 指示行「正在下发 · 第 n/N 帧」（`home.waveSending{A,B}`/`home.waveFrame{A,B}`/`home.waveFrames{A,B}`）：下发时可见 |
| `dashboardWaveEmpty{A,B}` / `dashboardWaveHint` | 空态文案与卡底说明「静态预览 · 强度与下发帧实时刷新，滚动播放在迷你窗」：只读 |
| `homeMiniWindowEntryButton` | 首页页头「迷你窗」入口 → `UiConnector::on_home_mini_window_clicked()`：显示迷你窗并置于前台 |

迷你窗（`MiniWindow.qml`：`Qt.Tool` + 无边框 + 置顶，不进任务栏；声明在 `MainWindow.qml` 内跟随应用生命周期）：

| objectName | 行为 |
| --- | --- |
| `miniWindow` | 根项（`Window`）：从 `app.ui.mini_window.{x,y}` 恢复位置并夹回屏幕，宽取档位、高按 `implicitHeight` 封顶；变化后 400 ms 合并写回 `app.ui.mini_window.*`（`opacity` 缺省 1.0、`size` 缺省 `medium`） |
| `miniWindowFrame` / `miniWindowTitleBar` / `miniWindowTitleText` | 圆角底板（`Theme.surface` + `Theme.border`）、标题条与文字；锁定态转 `Theme.textMuted` |
| `miniWindowLockButton` | 锁定 / 解锁（`UiConnector::on_mini_window_lock_clicked()` → `HomeBridge::toggleMiniWindowLock()`，写 `app.ui.mini_window.locked`），锁定后拖动失效 |
| `miniWindowCloseButton` | 关闭（×）只隐藏窗口并写回位置，不退出进程 |
| `miniWindowChannel{A,B}Name` / `miniWindowChannel{A,B}State` | 通道徽标与运行状态（`home.running{A,B}` → 运行中 / 未运行）：只读 |
| `miniWindowChannel{A,B}Value` / `miniWindowChannel{A,B}Limit` / `miniWindowChannel{A,B}Percent` | 强度数字、上限（`home.strength{A,B}`/`home.limit{A,B}`）与占比（上限 0 时 `--`） |
| `miniWindowStrength{A,B}Decrease` / `miniWindowStrength{A,B}Increase` | 强度增减：复用 `UiConnector::on_ble_strength_clicked()`（按 `StrengthA`/`StrengthB` 与 `Increase`/`Decrease` 判通道方向），同配置页 `bleStrength{A,B}{Increase,Decrease}` → `CoyoteBleController::setStrength()` |
| `miniWindowChannel{A,B}ToggleButton` | 通道启停：复用 `UiConnector::on_channel_toggle_clicked()`，`channel_of()` 大小写不敏感（`miniWindowChannelAToggleButton` 解析为 A），`channel{A,B}StartButton` 行为不变；关闭运行中通道先经 `confirmDialog`，运行态 `danger` + `outline` |
| `miniWindowOpacitySlider` | 透明度（0.3~1.0，步进 0.05）：拖动经 `UiConnector::on_mini_window_opacity_moved()` 写 `home.miniWindowOpacity`（`Window.opacity` 绑该属性），400 ms 计时器落盘 `app.ui.mini_window.opacity` |
| `miniWindowSizeSmallButton` / `miniWindowSizeMediumButton` / `miniWindowSizeLargeButton` | 大小三档（宽 280 / 340 / 420）：`on_mini_window_size_clicked()` 按 `...SmallButton` 后缀写 `home.miniWindowSize`（`small`/`medium`/`large`）与 `app.ui.mini_window.size`，当前档取 `primary` |
| `miniWindowTriggerList` / `miniWindowTriggerEmpty` | 近 5 条触发：`eventBridge.triggers` 倒序（时间 / 通道 / 模块·事件·子选项 / Δ）；无记录显示「暂无触发」，超出内部滚动 |
| `miniWindowWaveName{A,B}` / `miniWindowWaveSparkline{A,B}` / `miniWindowWaveEmpty{A,B}` | 通道波形：曲线取 `home.waveDisplay{A,B}`（与主页同一数据源），量程 `home.waveDisplayMax{A,B}`，名称取 `waveBridge.current{A,B}`；未绑定波形时隐藏 |

迷你窗交互全部按 objectName 由 C++ 连接，`MiniWindow.qml` 不新增信号处理器（仍标题条拖动 2 处例外）；波形相位不用 QML 计时器：`HomeBridge` 的 100 ms 计时器推进理论播放相位并广播 `waveDisplayChanged`。

主窗口关闭语义：`main.cpp` 设 `setQuitOnLastWindowClosed(false)`，`onClosing` 只调 `tray.handleMainWindowClose()`——托盘可用则隐藏到托盘，否则退出；退出只走托盘菜单。

配置页：

| objectName | 行为 |
| --- | --- |
| `configScrollView` | 配置页滚动容器 |
| `configConnectionCard` | 连接卡根节点（`GlassCard`），左列表单 + 右列二维码 |
| `configConnectionFormColumn` / `configQrColumn` | 连接卡左列表单列 / 右列二维码列（右列固定宽度） |
| `configIpField` / `configPortField` | 连接地址与端口（连接时读取并持久化） |
| `configSelectIpButton` | 打开 `ipSelectDialog`（`UiConnector::on_config_select_ip_clicked()`）：刷新候选并把当前地址填进 `pendingIp`；确定后写回 `configIpField` 并走 `setEndpoint()` |
| `configConnectButton` | 连接 / 断开 |
| `configQrImage` | 连接成功后展示二维码（载荷为 `device.pairingUrl`） |
| `configPairingUrlText` | 短地址文本（`device.pairingUrlText`，仅连接后可见）：只展示去掉官方前缀的 `ws://<ip>:<端口>/<终端 ID>` |
| `configThemeSelectButton` | 打开预设主题对话框 |
| `configThemeCustomButton` | 打开自定义主题对话框 |
| `themePresetList` / `themePresetClick` | 预设主题列表与行热区（`mode` 属性） |
| `customThemePrimaryButton` / `customThemeSecondaryButton` | 打开主/副色取色对话框 |
| `customThemeSaveButton` | 保存并应用自定义主题 |
| `themePresetDialog` / `customThemeDialog` | 预设主题与自定义主题对话框（后者的主/副色与应用按钮即上两行的 `customTheme*` 控件） |
| `primaryColorDialog` / `secondaryColorDialog` | 主/副色取色对话框（`components/AppColorDialog.qml`，继承 `AppDialog`），由 `customThemePrimaryButton` / `customThemeSecondaryButton` 打开；颜色换算在 `UiConnector`，确定后经 `on_primary_color_accepted` / `on_secondary_color_accepted` 写回主题 |
| `colorDialogPreview` / `colorDialogHexField` / `colorDialogHexError` | 预览块、HEX 输入框与错误行；HEX 接受 `#RRGGBB` / `#RGB`（可省 `#`），非法时显示错误行并禁用「确定」，`UiConnector` 从各自对话框查找 |
| `colorDialogHueSlider` / `colorDialogSaturationSlider` / `colorDialogValueSlider` | 色相（0-359）/ 饱和度（0-100%）/ 明度（0-100%）滑杆，`moved()` 由 C++ 连接后按 HSV 重算颜色与 HEX |
| `colorDialogConfirmButton` / `colorDialogCancelButton` | 确定（`Dialog::accept()`，由 accepted 槽写回主题）与取消（只关闭） |

设备管理页（`pages/DevicePage.qml`，导航第 6 项，`AppBridge::Page::DevicePage = 7`）：五张卡——扫描结果、已连接链路、默认设备、通道上限与安全上限、通道级回退值。

| objectName | 行为 |
| --- | --- |
| `devicePage` | 页面根项：承载四个 C++ 写入的编辑态属性 `limitsAddress`（正在编辑的 MAC）/ `limitsFallbackA` / `limitsFallbackB`（两键未落盘时标「默认」）/ `limitTargets`（下拉模型） |
| `deviceScrollView` | 页面滚动容器 |
| `deviceScanButton` | 扫描（`UiConnector::on_ble_scan_clicked()` → `CoyoteBleController::startScan()`）；扫描中置灰，文案「扫描中…」 |
| `deviceScanCard` / `deviceLinksCard` / `deviceDefaultCard` / `deviceLimitCard` / `deviceChannelFallbackCard` | 五张卡的根节点（`GlassCard`）：只承载排版，无交互 |
| `deviceScanStatusText` | 扫描状态行（绑 `ble.status`），无状态时给「点击「扫描设备」开始发现附近的设备」 |
| `deviceScanList` | 扫描结果列表（`model: ble.devices`）：行固定细边框与圆角，无悬停态，动作集中在行尾按钮 |
| `deviceScanRowName` / `deviceScanRowDetail` | 行内两行文本：蓝牙名（暂不支持的型号取 `Theme.textMuted`）与「MAC · 型号 · 原因」 |
| `deviceScanRowSupport` | 支持状态徽标（`StatusBadge`）：`modelData.support` 2 已支持 / 1 实验性 / 0 暂不支持，文案取 `modelData.supportText`，原因取 `modelData.hint` |
| `deviceScanActionButton` | 行尾「连接」/「断开」（`AppButton`，`address` 属性）：`watch_items` 连到 `on_device_scan_action_clicked()`，按 `CoyoteBleController::has_link(address)` 决定连接或断开；已连接行取 `danger`，不支持的行 `enabled: modelData.connectable` |
| `deviceScanEmpty` | 未扫描到设备时的空态文案 |
| `deviceLinkCount` / `deviceLinkList` | 已连接链路条数与列表（`model: ble.connectedLinks`：输出链路在前，爪印 / 灵猫追加在后），条数同源 `ble.connectedLinkCount` |
| `deviceLinkRowTitle` / `deviceLinkRowDetail` | 行内「型号名 · MAC」与「型号 · 电量 · 序号」（未上报显示 —）；输入设备行带「模块 paw_<后四位>」（`modelData.moduleName` 有值时） |
| `deviceLinkDisconnectButton` | 行尾「断开」（`address` 属性，`danger`）：`watch_items` → `on_device_link_disconnect_clicked()` → `disconnectDeviceByAddress(address)`，只断该 MAC |
| `deviceLinkEmpty` | 无已连接链路时的空态文案 |
| `deviceDefaultCombo` / `deviceDefaultEmpty` | 默认设备下拉（`model: device.outputDevices`、`textRole: "name"`、`currentIndex: device.defaultDeviceIndex`）：只列在线输出设备，切换经 `on_device_default_activated(int)` → `DeviceController::setDefaultDeviceByIndex()` 写 `app.output.default_device` |
| `deviceDefaultRuleText` | 评选规则旁注「用户指定优先，否则郊狼 > 负鼠 > 同类型先连接者」：只读 |
| `deviceDefaultStrength{A,B}` / `deviceStrength{A,B}{Increase,Decrease}` | 默认设备的 A/B 强度与增减：复用 `UiConnector::on_ble_strength_clicked()`（按 `StrengthA`/`StrengthB` 与 `Increase`/`Decrease` 判通道方向） |
| `deviceDefaultStrengthHint` | 强度增减的作用范围说明：只读 |
| `deviceLimitDeviceCombo` / `deviceLimitDeviceEmpty` | 编辑目标下拉（`model: page.limitTargets`，由 `UiConnector::refresh_device_limits_fields()` 写入）：在线 + 已记忆设备（`app.devices` 的非输入 MAC，带「离线」）；`activated` 写 `limits_device_`；`deviceDefaultCombo` 只列在线 |
| `deviceLimitAddressText` | 编辑目标行：有设备时「正在编辑 <MAC> 的通道上下限」，否则「未选择设备，显示通道回退值」 |
| `deviceLimitA` / `deviceSafetyA` / `deviceLimitB` / `deviceSafetyB` | 四台 `AppSpinBox`（0~200，步进 1）：`valueModified()` 按 objectName（`Limit`/`Safety` + `A`/`B`）走 `DeviceController::setDeviceLimit()` 只写被编辑键；无选中设备置灰；程序回填走 `value` 不发 `valueModified` |
| `deviceLimitFallbackBadge{A,B}` | 「默认」徽标（`StatusBadge` level 0）：该通道两个键都未落盘时可见 |
| `deviceEffective{A,B}` | 生效值行「生效 N」：纯绑定 `Math.min(上限, 安全上限)` |
| `deviceLimitHint` | 回退链说明「生效值取 min(上限, 安全上限)；未设置的键沿用 app.channels 通道值与内置默认 200 / 150」 |
| `deviceChannelFallbackHint` | 回退层说明行「设备未单独设置时使用：按设备设置的上下限优先……再回退内置默认 200 / 150」 |
| `deviceChannelLimit{A,B}` / `deviceChannelSafety{A,B}` | 四台 `AppSpinBox`（0~200，步进 1），编辑通道回退值 `app.channels.<A\|B>.{limit, safety}`；回显走 `Binding on value` 绑 `eventBridge.channels`，`valueModified()` 按 objectName（`Limit`/`Safety` + `A`/`B`）调 `UiConnector::on_device_channel_fallback_modified()` |
| `deviceChannelEffective{A,B}` | 回退层的生效值行「生效 N」：纯绑定 `Math.min(上限, 安全上限)` |
| `deviceChannelFallbackWiring` | 写入位置说明行（`user.json` 的 `app.channels.<通道>.{limit, safety}`，所有插件共用）：只读 |

C++ 侧配套：`DeviceController::limitsFor(mac, channel)` 读 limit / safety / effective 与 `device_limit` / `device_safety`；`setDeviceLimit(mac, channel, kind, value)` 写 `app.devices.<MAC>.{limit,safety}_{a,b}` 并 `refresh_limits()`；`CoyoteBleController::has_link(address)` 与 `disconnectDeviceByAddress(address)` 按 MAC 断开；`UiConnector::refresh_device_limits_fields()` 回填输入；回退值走 `UiConnector::on_device_channel_fallback_modified()` → `context_object("eventBridge")` → `EventBridge::setChannelConfig(channel, limit, safety)`，`EventBridge::dataChanged` 刷新 `Binding on value`（一键由 `read_channel_config(channel)` 带出）。

蓝牙型号三态与提示文案（由 `CoyoteBleController::identify()` 的 `kModelTable`、该 MAC 记忆的型号与 `on_device_discovered()` 决定，QML 只显示；现由 `deviceScanRowSupport` / `deviceScanRowDetail` 呈现）：

| 型号 | 徽标 | 行内 hint | 可点选 |
| --- | --- | --- | --- |
| `47L121` 郊狼 V3 | 已支持 | 空 | 是 |
| `47L127` 负鼠 V1 | 实验性 | `型号 47L127，实验性驱动已实现，未经实机验证` | 是 |
| `47L120` 爪印 V1.1 | 实验性 | `型号 47L120，实验性驱动已实现，未经实机验证` | 是（首次连接弹「此设备连接为实验性，功能未经完整验证」） |
| `47L120100` 爪印 V1.0 | 暂不支持 | `需先升级固件（V1.0 不可连接，请在 DG-LAB 3.0 APP 更新配件固件）` | 否 |
| `47L124` 灵猫 V1 | 实验性 | `实验性驱动已实现，未经实机验证` | 是（首次连接弹「此设备连接为实验性，功能未经完整验证」） |
| 其它 `47L1` 前缀（未登记型号） | 暂不支持 | `未登记的 DG-LAB 型号` | 否 |
| 非 `47L1` 前缀（手机、耳机、手环等） | 暂不支持 | `非 DG-LAB 设备` | 否 |
| 任一 MAC 记忆命中型号表 | 按记忆型号 | 按记忆型号 | 按记忆型号 |

爪印/灵猫不进 `ble.connected`（输出链路与默认设备评选），计入 `ble.connectedLinkCount`；`51` 未确认时「爪印未确认 50 指令」「灵猫未确认 50 指令」各弹一次 danger Toast；实例按 MAC 建 `paw_<后四位>` / `civet_<后四位>`。

插件市场（`pages/MarketPage.qml`，导航第 4 项，`AppBridge::Page::MarketPage = 8`）：清单驱动，卡片与插件中心同一套两列网格；条目来自 `registry.json`（`schemaVersion` 1），三态按本地版本比对（`install` / `update` / `installed`），安装中 `installing` 且 `progress` 前进。

| objectName | 行为 |
| --- | --- |
| `marketPage` | 页面根项，不承载交互 |
| `marketScrollView` | 页面滚动容器 |
| `marketHeader` | 页头（`PageHeader`）：标题「插件市场」+ 副标题（`market.loading` 时「正在获取插件清单…」，否则「清单 N 个插件」）；右侧只有刷新按钮 |
| `marketRefreshButton` | 刷新 → `UiConnector::on_market_refresh_clicked()` → `MarketBridge::refresh()`；`loading` 期间置灰，文案「刷新中…」 |
| `marketSourceText` | 清单源地址（`market.sourceUrl`，只读，过长时中间省略） |
| `marketUpdatedText` | 清单时间行（`market.updatedAt`，从未获取过时为「尚未获取清单」） |
| `marketLoadingText` / `marketEmptyText` / `marketErrorText` | 拉取中 / 空清单 / 最近一次失败原因（`market.lastError`，危险色）：三者互斥，只读 |
| `marketList` | 卡片网格（`GridLayout`，`columns: 2`、`columnSpacing` / `rowSpacing` 取 `Metrics.cardSpacing`，`Repeater`，模型 `market.plugins`）：与 `pluginCardGrid` 同一套度量（`Layout.fillWidth`、`Layout.alignment: Qt.AlignTop`），窄窗口仍两列；`UiConnector::watch_items()` 扫卡上按钮 |
| `marketCard` | 单项卡片（`AppCard`，高度 `ComponentStyle.pluginCardHeight`）：头图 `modelData.banner`、标签 `modelData.tags`、状态行优先 `modelData.error` 否则 `modelData.statusText`；头图由 `MarketBridge` 按 `ModuleBridge::bannerSource()` 同口径判 scheme |
| `marketActionButton` | 操作按钮（`AppButton`，带 `pluginId`）：文案 `modelData.actionText`，`enabled` 取 `modelData.actionEnabled`；点击由 `watch_items` 连到 `UiConnector::on_market_action_clicked()` → `MarketBridge::install(id)` |
| `marketProgress` | 下载进度条（`ProgressBar`，值取 `modelData.progress`，`status === "installing"` 时可见），底色 / 填充取 `Theme.surfaceAlt` / `Theme.accent` |

C++ 侧配套：`ModuleManager::download_plugin(url, sha256)` 只收 http(s) 与 64 位小写 SHA256，进度与结果经 `plugin_install_progress(target, received, total)`（`target` 解压前为空串）与 `plugin_install_finished(target, ok, error)` 上报；产物先解压到 `<插件目录>/.staging/<顶层目录>`，校验后替换 `<插件目录>/<顶层目录>`（旧版进 `.backup`，失败回滚），再 `ModuleManager::scan_plugins()` 重扫（`.staging` 不参与扫描）。

波形设置页（`pages/WavePage.qml`）：外层 `ScrollView` 撑满窗口，页面只在高度不足时滚动；波形内容全部来自配置页迁移，行为不变。

| objectName | 行为 |
| --- | --- |
| `waveScrollView` | 波形设置页滚动容器 |
| `waveChannelCard` | 通道波形卡根节点（`GlassCard`）：目标通道、A/B 预览与波形库入口 |
| `waveChannelAButton` / `waveChannelBButton` | 选择波形目标通道（对应 `waveBridge.targetChannel`） |
| `waveSelectButton` / `waveCreateButton` | 打开波形库 / 直接新建波形（打开 `waveEditorDialog`） |
| `waveClearButton` | 「清除波形」→ `UiConnector::on_wave_clear_clicked()` → `WaveBridge::clearWave(targetChannel)`：只解除当前目标通道的指派，不删库条目；未绑定时 `enabled: false`；清除后 `WaveLibrary::current_changed` 经 `WaveBridge::dataChanged` 刷新 `currentA` / `currentB` 与 `WavePreview` |
| `waveImportButton` | 导入 → `on_wave_import_clicked()`：打开 `waveImportFileDialog`（`.json` / `.pulse` / `.zip` 按扩展名判格式，zip 内逐个 `.pulse` 复用冲突三选） |
| `waveExportButton` | 导出波形 → `on_wave_export_clicked()`：打开 `waveExportDialog` 先选格式与范围 |
| `waveTagCard` | 标签卡根节点（`GlassCard`）：分类展开栏（按 `waveBridge.tagCategories`，顺序即展示顺序）与波形列表 |
| `waveTagFilterClearButton` | 清空筛选标签按键 |
| `waveTagFilterModeOrButton` / `waveTagFilterModeAndButton` | 筛选模式选择按键 |
| `waveTagFilterTag` | 用于整行点击，切换该标签的筛选选中态 |
| `waveTagCategoryList` | 分类展开栏容器（`Repeater` 按 `waveBridge.tagCategories` 生成）：每类一行标题，默认收起；`watch_items` 扫标题与分类内按钮；内置七类固定在最前 |
| `waveTagCategoryHeader` | 标题行热区（`MouseArea`，`categoryName` 属性）：点击由 `watch_items` 连到 `on_wave_tag_category_header_clicked()`，调 `toggleExpanded()` 翻转 `expandedCategories`；双击自建分类就地改名（见「信号处理器例外」） |
| `waveTagCategoryRenameField` | 自建分类就地改名输入框：双击后出现取焦，结束调 `WaveBridge::renameTagCategory()`；重名由桥接拒绝并经 `operationFailed` 提示 |
| `waveTagCategoryHandle` | 自建分类调序手柄（`f0c9` + `DragHandler`，内置分类不提供）：拖动时收起让位分类，松手按目标下标调 `WaveBridge::moveTagCategory(name, targetIndex)` |
| `waveTagCategoryNewField` / `waveTagCategoryCreateClick` | 分类内新建标签输入框与按钮：`categoryName` / `tagName` 由委托属性带过来 → `on_wave_tag_category_create_clicked()` → `createTagInCategory(category, tag)`；成功后分类表整表重建 |
| `waveTagCategoryTagDelete` | 分类内标签删除入口（`tagName` 属性，内置标签 `visible: false`）→ `on_wave_tag_delete_clicked()`：仍有用先经 `confirmDialog` 确认，确认后连带移除 |
| `waveTagCategoryRemoveClick` | 「删除分类」（`categoryName` 属性，内置分类不显示）→ `on_wave_tag_category_remove_clicked()`：先经 `confirmDialog` 确认再调 `removeTagCategory()` |
| `waveTagNewCategoryField` / `waveTagNewCategoryButton` | 新建分类输入框与按钮（`connect_clicked`）→ `on_wave_tag_new_category_clicked()` → `WaveBridge::createTagCategory(name)`：空名忽略，重名与超长由桥接拒绝并经 `operationFailed` 提示 |
| `waveTagWaveList` | 波形列表容器（`Repeater` 按 `waveBridge.waves` 生成）：条目默认折叠，标签与名称同行（`components/AppTagStrip.qml`，名称 `Layout.fillWidth` 截断）；无标签时标签条 `visible: false`；删除在标签选择器里做 |
| `waveTagWaveHeader` | 标题行热区（`MouseArea`，`waveName` 属性）：只覆盖标题行 → `on_wave_tag_wave_header_clicked()` 翻转 `expandedWaves` |
| `waveTagWavePreview` | 展开后的静态图（`AppSparkline`，高取 `ComponentStyle.waveTagWaveChartHeight`）：点取 `waveBridge.wavePoints(波形名)` 的 `strength`（每帧 4 个 25ms 子单元，0~100，`maxValue: 100`） |
| `waveTagEditClick` | 「编辑标签」（`AppButton`，`waveName` 属性）→ `on_wave_tag_edit_clicked()`：写 `WaveBridge::beginTagEdit` 并打开 `waveTagDialog`；官方波形只读帧与名称 |

日志页（`pages/LogPage.qml`）：`ColumnLayout` 撑满窗口，列表吃满剩余高度并自行滚动；手动导出设置写入 `user.json` 的 `app.log.manual.*`，导出时按该设置过滤。

| objectName | 行为 |
| --- | --- |
| `logPanel` | 日志面板容器（最小高度取 `ComponentStyle.logCardHeight` 令牌） |
| `logList` | 日志列表；`movementEnded` 时按 `atYEnd` 维护 QML 侧 `stickToBottom`（贴底跟随 / 上滚回看） |
| `logLevelCombo` | 界面日志级别过滤（`logBridge.levelFilter` → `app.log.ui_log_level`） |
| `logExportButton` / `logClearButton` | 导出日志（成功弹 Toast 带完整路径）、清空列表 |
| `logExportLevelCombo` | 手动导出级别（`logBridge.exportLevel` → `app.log.manual.export_level`，DEBUG / INFO / WARN / ERROR） |
| `logExportRangeCombo` | 导出范围三态：0 仅该级别（`only_level=true`）、1 及以上（`only_level=false, level_above=true`）、2 及以下（`only_level=false, level_above=false`） |
| `logExportDirField` / `logExportDirApplyButton` | 导出目录（`logBridge.exportDirConfig` 存 `app.log.manual.export_dir` 原文，可相对程序目录）；「应用目录」创建目录并写入，失败弹 Toast |

页面骨架与反馈：

| objectName | 行为 |
| --- | --- |
| `pageHeader` / `pageHeaderTitle` / `pageHeaderSubtitle` | `components/PageHeader.qml`：页面名 + 副标题 + 右侧操作区（默认属性槽），四个页面各有同名实例 |
| `toast` / `toastText` | `components/Toast.qml`：右下角一次性反馈浮层，`app.showToast(text, level)` 驱动，3 秒消失；描边按 `toastLevel` 取 `success` / `warning` / `danger` / `border` |
| `statusLabel` | 底部状态栏常驻摘要（中转 / 蓝牙 / 通道），**不**承载一次性消息 |
| `homePage` / `pluginCenterPage` / `wavePage` / `miniGamePage` / `logPage` / `configPage` / `aboutPage` | 各页面根项标记，不承载交互 |
| `miniGamePagePlaceholder` | 小游戏骨架页的占位文案（该页尚未实现）：只读 |

插件中心（`pages/PluginCenterPage.qml`）：

| objectName | 行为 |
| --- | --- |
| `modulePeriodCombo` | 统一周期下拉（`periodOptions`，毫秒数值）；`currentIndex` 绑 `moduleBridge.uniformPeriodIndex`（全一致时为该下标，不一致 -1，未注册按 `basePeriodMs`）；`activated` 与「应用」同槽 |
| `modulePeriodMismatchHint` | 「各数值周期不一致」提示，仅 `uniformPeriodIndex < 0` 时可见：只读 |
| `modulePeriodApplyButton` | 把所选周期应用到全部数值 |
| `pluginCardGrid` | 插件卡片网格（`GridLayout`，`columns` 随视图在 2 / 1 间切换）：`UiConnector::watch_items()` 扫每卡规则入口；卡高统一 `ComponentStyle.pluginCardHeight`（无图时 `AppCard` 内容居中）；带 `Accessible.role: Pane` |
| `pluginRuleEntryButton` | 卡片上的规则入口（`AppButton`，`visible: item.enabled`）：无 `config/rules/plugin_<插件标识>.json` 时「创建规则」+`f067`，有则「编辑规则」+`f304`；点击由 `watch_items` 连到 `UiConnector::on_plugin_rule_entry_clicked()`，按 `pluginModule` / `ruleGraphExists` 调 `loadPluginGraph()` 再开 `ruleEditorDialog` |
| `pluginDetailRuleEntryButton` | 详情页头部入口（停用 / 启用左侧，同一槽 `UiConnector::on_plugin_rule_entry_clicked()`，`connect_clicked` 直连）：未启用不显示，无 `config/rules/plugin_<插件标识>.json` 为「创建规则」+`f067`，有则「编辑规则」+`f304`；状态经 `PluginDetail.hasRuleGraph` 取自 `pluginCenterPage.ruleGraphPlugins` |

规则入口两种文案由 `pluginCenterPage.ruleGraphPlugins` 驱动，刷新三处：`attach()` 后、`ModuleBridge::dataChanged`、`RuleGraphBridge::pluginGraphsChanged`；每次同时重扫 `pluginCardGrid`（`connected_items_` 去重）。

已启用栏「配置 →」同样调 `app.openPluginDetail(fileName)`，走与看板相同的解析与降级路径；网格卡片热区仍走页面内 `openDetail()`（已在本页）。

插件详情（`pages/plugin/PluginDetail.qml`）：头图 + 两页签（切换沿用 `onTabClicked`）；头图由 `moduleBridge.bannerSource(item.fileName, item.banner)` 给出，纯文件名拼 `image://modulebanner/<插件文件名>/<banner>`（含 `/`、`\` 或 `:` 按无图处理），绝对 URL 交给 `Image`，失败保持 `Theme.surfaceAlt`；`pluginDetailRuleEntryButton` 按 `config/rules/plugin_<插件标识>.json` 切换文案；「数值」绑 `moduleBridge.selectedValues`，`item` 变化时 `UiConnector::on_plugin_detail_item_changed()` 调 `ModuleBridge::selectModule()`；上下限在设备管理页 `app.channels.<A\|B>`。

| objectName | 行为 |
| --- | --- |
| `pluginDetail` | 详情根项；`item` 变化即同步模块标识到 `ModuleBridge::selectModule()`，其余属性只读 |
| `pluginValuesPanel` | 「数值」页签的滚动容器，`activeTab === 1` 时可见；`contentHeight` 取自 `valueColumn` 位置器，只读 |
| `pluginValuesScrollBar` | 数值列表滚动条（`ScrollBar` 附在 `pluginValuesPanel` 上，`policy: AsNeeded`），句柄取 `Theme` 令牌且常驻可见，无交互 |
| `pluginValuesEmpty` | 数值空态面板（「该插件尚未注册数值」），`selectedValues` 为空时可见，只读 |
| `eventWaveSparkline` / `eventWavePreviewEmpty` | 「强度预览」（`pages/plugin/EventMappingPanel.qml`）：点取 `waveBridge.wavePoints(<选中波形名>)` 的 `strength`（每帧 4 个 25ms 子单元，0~100，`maxValue: 100`），hint 显示波形名与帧数 |

「触发事件」表单三个可写控件经 `EventBridge::setEventConfig(module, eventId, wave, merge, weight, frames, dataType)` 写入，回显读 `EventBridge` 的 `events[]`；「激活窗口（秒）」乘 10 换算成 `frames`（1 秒 = 10 帧，1 帧 = 100ms），类型写 `strength` / `percent` / `wave`。

关于页（`pages/AboutPage.qml`）：头部图标 + 应用名 + 三个 shields 徽标（同一套远程参数与 `color`、`style=flat`，色值取 `badgeColor`）与副标题；正文用 `textFormat: Text.MarkdownText` 渲染 `introBlocks`（按空行分段的 `qsTr`），Markdown 不支持图片，故图标与徽标在头部用 `Image` 排布。

| objectName | 行为 |
| --- | --- |
| `aboutScrollView` | 页面滚动容器（窗口高度不足时整页滚动，`ScrollBar.AsNeeded`） |
| `aboutBrandBlock` | 头部整块（居中）：图标 → 应用名 → 徽标行 → 副标题 |
| `aboutAppIcon` | 应用图标，源 `qrc:/icon/assets/icon/dglab-client-128.png`（QRC 资源，离线可用）；边长取 `Metrics.spacing3xl * 3` |
| `aboutAppTitle` | 应用名（`app.appName`，`Typography.fontTitle` 加粗，超长右侧省略） |
| `aboutBadgeRow` / `aboutVersionBadge` / `aboutLicenseBadge` / `aboutStarsBadge` | 三个 shields 徽标（版本 / 许可证 / Stars），URL 同项目 README；`visible: status === Image.Ready`，失败时隐藏（`Row` 只算可见项）；高 `ComponentStyle.statusBadgeHeight`，解码依赖 `imageformats/qsvg` 与 `windeployqt` 随 `Qt6Svg` 部署 |
| `aboutSubtitleText` | 一句副标题（Qt/QML 桌面客户端 · 自建中转 · 郊狼 V3 蓝牙直连），与 README 副标题同义 |
| `aboutIntroText` | 正文（`Text.MarkdownText`，色 `Theme.textSecondary`、`linkColor` 取 `Theme.accent`）：定位与功能介绍——连设备的两条路径、强度与波形、规则与事件、插件与市场、迷你窗与托盘、主题 |
| `aboutLicenseText` | 许可证叙述：GPL-3.0-only |
| `aboutDependenciesText` | 第三方依赖叙述：Qt 6 |
| `aboutRepositoryText` | 仓库地址 |

历史条目 `aboutVersionText` / `aboutDescriptionText` 已移除：版本号改由页头副标题 `v<版本>`（`app.appVersion`）承载，介绍改由 `aboutIntroText` 承载。

一次性反馈与常驻摘要分工：一次性结果文案一律走 `app.showToast()`；状态栏只显示 QML 侧组合的常驻摘要。

反馈分两档，避免「操作完成却没回执」与「明显变化还弹 Toast」两头都踩：

| 情况 | 处理 | 例子 |
| --- | --- | --- |
| 成功且界面本身有明显变化 | **不弹** Toast，靠界面变化回执 | 切换主题、启停通道、保存波形、启用插件 |
| 成功但界面无变化 | 弹 Toast（`StatusInfo` / `StatusSuccess`） | 发送波形（通道与秒数）、导出日志（完整路径）、保存自定义主题 |
| 失败 | **一律**弹 Toast（`StatusDanger`），有就地位置时同时显示红字原因 | 波形保存/发送失败、插件加载失败 |

对话框：

下列对话框（`dialogs/` 8 个、`ConfirmDialog`、`ConfigPage` 两个主题对话框、两个 `AppColorDialog`）全部继承 `components/AppDialog.qml`，`title` 即标题行，底色 / 描边 / 遮罩 / 尺寸钳制由 `AppDialog` 提供；例外是规则编辑器——`RuleEditorDialog.qml` 根是独立 `Window`，把 `RuleDiscardDialog` 声明在内部。

| objectName | 行为 |
| --- | --- |
| `ruleEditorDialog` | **独立顶层窗口**（根 `Window`，原生标题栏），默认尺寸取 `ComponentStyle.dialogRuleEditorWidth/Height`，最小尺寸取 `dialogRuleEditorMinWidth/MinHeight`（900×600）由 `Window.minimumWidth/minimumHeight` 生效；打开经 `UiConnector::open_dialog()` 调 `show()`（最小化先 `showNormal()`），不做 `ApplicationModal`；关闭走 `UiConnector::eventFilter` 的 `QEvent::Close`（× 与 `ruleEditorCloseButton`），有改动时否决并弹三选确认 |
| `ruleDiscardDialog` / `ruleDiscardSaveButton` / `ruleDiscardDiscardButton` / `ruleDiscardCancelButton` | 三选确认（`dialogs/RuleDiscardDialog.qml`，继承 `AppDialog`，`closePolicy: NoAutoClose`，正文由 `UiConnector` 写入）：「保存并关闭」= `RuleGraphBridge::save()` 全成功才关，否则 `statusMessage` 弹 danger Toast；「放弃改动」= `RuleGraphBridge::discardChanges()`；「取消」只收起；键位由 `UiConnector::eventFilter` 接管 |
| `ruleGraphTitle` / `ruleBackToTopButton` | 标题栏图名（总图 / 插件图）与「返回总图」（仅插件图可见，调 `ruleGraph.loadPluginGraph("")`，处理器未迁 C++） |
| `ruleCanvas` / `ruleZoomLabel` | 画布根项（C++ 通过它读写 `panX`/`panY`/`zoom`）与左下缩放百分比标签（纯绑定 `zoom`） |
| `ruleFitViewButton` | 适配视图：点击由 C++ 连接，按节点包围盒重置缩放与平移；无节点时回到 1.0 居中 |
| `ruleChannelDeviceCombo` | 通道节点目标设备下拉：模型 `ruleGraph.channelDeviceOptions`（第 0 项「跟随默认设备」，其余同 `DeviceController::outputDeviceTargets()`），切换调 `ruleGraph.setChannelDeviceTargetByIndex(nodeId, index)` |
| `ruleDeleteEdgeMenu` | 右键菜单「删除此连线」：仅当 `canvas.contextEdgeId > 0` 时生成（`Repeater` 条件构建），`onTriggered` 调 `ruleGraph.deleteEdge()` |
| `confirmDialog` / `confirmAcceptButton` / `confirmCancelButton` | 通用确认弹层（`components/ConfirmDialog.qml`，主窗口内 `Popup`）：`UiConnector::ask_confirm()` 填内容并打开；键盘由 `UiConnector::eventFilter` 接管（Enter 确认、Esc 取消）；主窗口隐藏或最小化时 `ask_confirm()` 先 `show()` / `showNormal()` + `raise()` + `requestActivate()` |
| `ipSelectDialog` | IP 选择对话框（`dialogs/IpSelectDialog.qml`）：左右两列维护黑/白名单、下方列候选网卡；`pendingIp` 存待写入地址，Esc / 遮罩取消，Enter 确定（`UiConnector::eventFilter`） |
| `ipBlacklistList` / `ipWhitelistList` | 黑名单 / 白名单列表，模型为 `device.ipSelector.blacklist` / `whitelist` |
| `ipBlacklistRemoveClick` / `ipWhitelistRemoveClick` | 行内「删除」（`keyword` 属性，`AppButton.danger` + `outline`）：删关键词并刷新候选；热区由 `watch_items` 扫描 |
| `ipBlacklistField` / `ipWhitelistField` / `ipBlacklistAddButton` / `ipWhitelistAddButton` | 关键词输入框与「添加」：空白弹一次 `warning` Toast，重复不写入 |
| `ipCandidateList` / `ipCandidateClick` | 候选网卡列表（名称 / 描述 / 地址）与行热区（`address` 属性）：点击写入 `dialog.pendingIp`，描边转 `accent` |
| `ipCandidateSelectedBadge` / `ipCandidateEmpty` | 选中态徽标与无可用网卡时的空态文案：只读 |
| `ipSelectActiveText` | 对话框内「当前使用：<activeIp>」提示行：只读绑定 `device.ipSelector.activeIp` |
| `ipSelectConfirmButton` / `ipSelectCancelButton` / `ipSelectAutoButton` | 确定（写回地址栏 + `app.websocket.ip`、刷新二维码载荷，落 `app.network.selected_ip`）/ 取消 / 恢复自动（清手动选中并按名单重选）；未选中时 `确定` 置灰 |
| `waveSelectDialog` / `waveLibraryList` | 波形库对话框与列表；`waveSelectCloseButton` 关闭 |
| `waveSelectClick` | 行热区（`waveName` 属性）：指派该波形到目标通道并关闭对话框；委托热区由 `watch_items` 扫描 |
| `waveDeleteClick` | 行内删除（`waveName` 属性，`AppButton.danger`）：先经 `confirmDialog` 确认，内置官方波形被 C++ 拒绝并弹 Toast（`「X」是内置官方波形，不可删除`） |
| `waveCurrentABadge` / `waveCurrentBBadge` | 「当前 A / 当前 B」徽标（`StatusBadge` level 0），按 `waveBridge.currentA/currentB` 显示 |
| `waveLibraryEmptyText` | 波形库空态文案，`waveBridge.waves` 为空时可见 |
| `waveSelectCreateButton` | 关闭波形库并新建波形（打开编辑器） |
| `waveSelectFilterClearButton` | 清除筛选标签按键 |
| `waveSelectFilterModeOrButton` / `waveSelectFilterModeAndButton` | 筛选模式选择按键 |
| `waveSelectFilterTagList` | 提供筛选标签选择 |
| `waveSelectFilterTag` | 筛选标签，选择切换标签的筛选选中状态 |
| `waveExportDialog` | 导出对话框（`dialogs/WaveExportDialog.qml`）：先选格式（JSON / .pulse / zip）与范围，确认后由 C++ 开系统保存框；`waveExportFormatSegment` / `waveExportScopeSegment` 的 `selected(index)` 由 `UiConnector` 接 `WaveBridge::setExportFormat` / `setExportScope`，`currentIndex` 反向绑 `exportFormatIndex` / `exportScopeIndex` |
| `waveExportHintText` / `waveExportConfirmButton` / `waveExportCancelButton` | 说明行（绑 `waveBridge.exportHint`，可导出 `textMuted` / 否则 `warning`）、导出（`enabled: waveBridge.exportAllowed`，`.pulse` + 全部、zip + 当前等组合置灰并给改选提示）/ 取消 |
| `waveConflictDialog` | 冲突对话框（`dialogs/WaveConflictDialog.qml`，`closePolicy: Popup.NoAutoClose`）：列出重名；`on_wave_conflict_requested()` 打开前把建议名写进输入框 |
| `waveConflictRenameField` | 新名称输入框：`enabled: waveBridge.conflictCount === 1`（多条按序号自动生成） |
| `waveConflictOverwriteButton` / `waveConflictRenameButton` / `waveConflictSkipButton` | 覆盖（`danger` + `outline`，同名官方波形仍被拒）/ 重命名（`primary`）/ 跳过：整批生效，结果走 `importFinished` 汇总 Toast |
| `waveImportFileDialog` / `waveExportFileDialog` | 系统文件对话框（`MainWindow.qml` 内的 `FileDialog`，`import QtQuick.Dialogs`）：只挑路径，读写由 `WaveLibrary` 完成；导入过滤器含 `.json` / `.pulse` / `.zip`，导出按格式切后缀（`exportToFile` 先去掉已知扩展名再补）；`accepted` 经 `on_wave_import_file_accepted()` / `on_wave_export_file_accepted()` 交给 `WaveBridge`，建议路径由 C++ 写进 `currentFile` |
| `waveTagDialog` | 标签选择器（`dialogs/WaveTagDialog.qml`）：标签按 `waveBridge.tagCategories` 分组；内置标签带锁不可删；内置表挂载的标签（`locked=true`）显示「锁定」且禁用；勾选即写入，取消只从波形移除；Esc 经 `UiConnector::eventFilter` 收起 |
| `waveTagDialogList` / `waveTagToggleClick` / `waveTagDeleteClick` | 分组容器（`Flickable` 内 `Column`，`watch_items` 扫按钮）、标签行热区（`tagName`，勾选 / 取消，`locked` 禁用）与行内删除（`tagName`）：删除在用标签先经 `confirmDialog` 确认「N 个波形正在使用该标签」 |
| `waveTagDialogNewField` / `waveTagDialogCreateButton` | 新建标签输入框（占位带 `tagMaxLength`）与「新建并勾选」→ `on_wave_tag_create_clicked()`：空名忽略，超长与失败经 `operationFailed` 弹 Toast |
| `waveTagDialogCloseButton` | 「完成」：关闭对话框并调用 `WaveBridge::endTagEdit()` 清掉编辑目标 |
| `waveEditorDialog` | 波形编辑器；`closePolicy: Popup.NoAutoClose`，关闭只走按钮，由 C++ 判断 `draftDirty` 后先弹确认 |
| `waveEditorCloseButton` | 关闭编辑器：草稿未保存时先弹确认，取消则对话框保持打开 |
| `waveEditorStatusLine` | 状态行：`waveBridge.lastError` 非空显示红字；否则 `draftDirty` 显示「草稿未保存」，已存显示「已保存」 |
| `waveNameField` / `waveSaveButton` | 波形名称输入与保存；成败由 `lastError` + 状态行承担，保存成功不弹 Toast |
| `waveSendAButton` / `waveSendBButton` | 发送草稿：`WaveBridge::draftSent` 按链路弹「已发送（通道与秒数）」或「未连接设备，波形未下发」；`app.wave.protocol` 下缺帧经 `lastError` 弹 danger Toast |
| `waveAddSectionButton` / `waveRemoveSectionButton` / `waveApplySectionButton` / `waveApplyRawButton` | 段落增删、应用段落参数、应用原始帧 |
| `waveSectionList` / `waveSectionClick` | 段落列表与行热区（`sectionIndex` 属性） |
| `waveRawFramesArea` | 原始 V3 帧文本域（每行一个 8 字节 HEX；空白、逗号、分号、`:`、`-`、`_` 分隔与 `0x` 前缀被去掉，非法帧丢弃） |
| `waveSection{Duration,FreqStart,FreqEnd,StrengthStart,StrengthEnd}Spin` | 段落参数输入（`Binding` 回写选中段落） |
| `updateDialog` | 更新对话框（`dialogs/UpdateDialog.qml`）：`modal`，可 Esc / 点遮罩 / 「关闭」收起；关闭只隐藏，进度存在 `UpdateBridge`，重开继续 |
| `updateDialogVersionText` / `updateDialogUpdateBadge` | 当前版本行与「新版本 v<remote_version>」徽标（`hasUpdate` 时可见）：只读 |
| `updateDialogReleaseNotes` / `updateDialogReleaseNotesEmpty` | `release_notes` 全文（`Flickable` 内，`contentHeight` 取 `Column` 位置器，不设行数上限、不 elide）与空说明占位 |
| `updateDialogNotesScrollBar` | 更新说明滚动条（`ScrollBar` 附在同一 `Flickable` 上，`policy: AsNeeded`），句柄取 `Theme.textSecondary` / 按下 `Theme.accent`，宽与圆角取 `Metrics` |
| `updateDialogErrorText` | `error_message` 非空时以危险色显示错误行 |
| `updateDialogProgress` | 下载进度条：`downloading` 时可见，值取 `progress` |
| `updateDialogCheckButton` / `updateDialogDownloadButton` / `updateDialogApplyButton` | 检查 / 下载（`hasUpdate` 且未就绪时可见，下载中置灰）/ 重启并安装（`ready_to_install` 时可见，`danger` + `outline`，先经 `confirmDialog`） |
| `updateDialogReleaseUrlButton` / `updateDialogCloseButton` | 查看完整说明（`release_url` 非空时可见，调 `open_release_url()`）/ 关闭（`UiConnector::on_update_dialog_close_clicked()`） |
| `noticeDialog` | 注意事项对话框（`dialogs/NoticeDialog.qml`）：由 `NoticeBridge::notice_requested` 请求、`UiConnector::on_notice_requested()` 打开；`closePolicy: Popup.NoAutoClose`，只认「我知道了」 |
| `noticeDialogLevelBadge` / `noticeDialogBodyText` / `noticeDialogScrollBar` | 等级徽标（`warn` / `error` / 其它）、正文（`Flickable` 内滚动）与滚动条：只读绑 `notice` |
| `noticeDialogConfirmButton` | 「我知道了」→ `UiConnector::on_notice_confirm_clicked()`：notice id 写进 `user.json` 的 `app.notice_acknowledged` 并关闭 |

## 样式令牌（style/ 单例）

| 单例 | 职责 |
| --- | --- |
| `Metrics` | 间距刻度、圆角、描边、导航宽度、卡片内边距、按钮高度 |
| `Typography` | 五档字号：`fontBody` / `fontSubtitle` / `fontHeading` / `fontTitle` / `fontDisplay`，另加等宽字体族 `fontMonoFamily` |
| `Responsive` | 窗口断点（`isCompactNav` / `isNarrow`）与最小窗口尺寸 |
| `ComponentStyle` | 通道卡片、波形预览、规则节点编辑器、主题色块等组件专属度量 |
| `Theme`（C++） | 全部颜色令牌 |

新增样式：颜色补进 `ThemeManager`，字号补进 `Typography`，间距/圆角补进 `Metrics`，断点补进 `Responsive`，组件度量补进 `ComponentStyle`，页面不留字面量。

> `QT_QML_SINGLETON_TYPE` 是**逐文件**属性，一个 `set_source_files_properties()` 写多组同名属性只有最后一组生效；故 `CMakeLists.txt` 里一个单例一条调用。

## 输入控件约定

Qt 原生输入控件不随 `Theme` 变化，输入类控件统一使用 `components/` 下的封装：

| 控件 | 基于 | 说明 |
| --- | --- | --- |
| `AppSpinBox` | `SpinBox` | 内容区 / 上下指示器 / 背景全部取 `Theme` 令牌 |
| `AppTextField` | `TextField` | 文字 / 占位符 / 选区 / 背景主题化，聚焦描边转 `accent` |
| `AppTextArea` | `TextArea` | 同 `AppTextField`，用于表达式等长文本 |
| `AppComboBox` | `ComboBox` | 内容区 / 指示器 / 弹层 / 委托全部主题化 |
| `AppCheckBox` | `CheckBox` | 指示器与文字主题化，选中态用 `accent` |
| `AppButton` | `Button` | 三态：`primary` 实心强调、`danger` 实心危险、`outline` 透明底 + 语义色描边（可与 `danger` / `primary` 组合） |

- 控件只读 `Theme` / `Metrics` / `Typography` / `ComponentStyle`，不写任何颜色字面量。
- 新增输入控件先在此目录封装，尺寸常量补进 `ComponentStyle`，再替换页面中的原生控件。
- 主题令牌、预设配色与对比度约束见 [docs/theme.md](../../docs/theme.md)。

## 展示与容器组件

除输入控件外，`components/` 还提供以下展示/容器组件，同样只读令牌、不写信号处理器：

| 控件 | 基于 | 说明 |
| --- | --- | --- |
| `GlassCard` | `Rectangle` | 卡片容器：统一背景 / 圆角 / 描边 / 内边距，内容走默认属性 |
| `NavButton` | `Button` | 左侧导航按钮，`selected` 绑定选中态（不使用内部 `checked`） |
| `PageHeader` | `Item` | 页面标题行：标题 + 副标题 + 右侧操作区（默认属性槽） |
| `StatusBadge` | `Rectangle` | 状态徽标：level 0 信息 / 1 成功 / 2 警示 / 3 危险，纯展示 |
| `Toast` | `Rectangle` | 右下角一次性反馈浮层，绑定 `app.toastText` / `app.toastLevel` |
| `AppDialog` | `Dialog` | 对话框基类：`surface` 底 + `border` 描边、`Metrics.scrimOpacity` 遮罩、`spacingMd` 内边距、共用标题行（`title`，`fontSubtitle` + `textPrimary`）；实际尺寸按 `preferredWidth` / `preferredHeight` 由 `Overlay.overlay` 钳制 |
| `AppMenu` | `Menu` | 主题化菜单：底色 / 描边 / 圆角 / 内边距取 `Theme` 与 `Metrics`；项配色与分隔线经 `palette`（`windowText` / `light` / `midlight` / `mid`）下传，`MenuItem` 与 `MenuSeparator` 无需改样式；`Menu.delegate` 只用于 `Action` |
| `ConfirmDialog` | `AppDialog` | 通用确认弹层，`closePolicy: NoAutoClose`，供 `ask_confirm` 复用 |
| `WavePreview` | `Item` | 波形预览：强度曲线（`accent`）+ 频率曲线（`secondary`），空态显示「无波形」 |

- 上述组件均无 `onXxx` / `Connections`，交互统一由 `UiConnector` 按 `objectName` 建立。
- 新增展示组件优先放入 `components/`，专属组件放页面目录；样式一律引用令牌。
- **对话框一律继承 `components/AppDialog.qml`**：不要各写 `background` / `Overlay.modal` / `width` 钳制——Basic 样式默认底色不随主题变化，只有 `AppDialog` 取 `Theme.surface` / `Theme.border`；`ConfigPage` 的两个对话框同样继承。规则编辑器例外：独立 `Window`（`minimumWidth` / `minimumHeight` 由 `ComponentStyle` 给定），确认弹层仍用 `AppDialog`。

### 组件库补充

| 控件 | 用途 | 关键属性 / 信号 |
| --- | --- | --- |
| `AppSwitch` | 主题化开关（继承 `Switch`） | `checked`、`toggled()`（继承自 `Switch` / `AbstractButton`） |
| `AppSlider` | 连续值滑杆，可在右侧显示当前值 | `value` / `from` / `to`（`Slider` 别名）、`step`、`showValue`、`valueText`、`moved()` |
| `AppTabs` | 顶部标签页切换条（`Row` + `Repeater`） | `model`、`currentIndex`、`tabClicked(index)` |
| `AppChip` | 可选中标签片，用于筛选或状态片段 | `text`、`checked`、`clicked()` |
| `AppCard` | 带横幅 / 标题 / 副标题 / 标签 / 状态与操作区的卡片 | `title`、`subtitle`、`banner`、`tags`、`status`、`actions`、`hasBanner`、`bannerReady`（`Image` 真 `Ready`）；布局只认 `hasBanner`，高度取 `min(内容自然高度, 可用高度)` |
| `AppField` | 表单行：标签 + 提示 + 内容槽 | `label`、`hint`、默认属性槽 `contentData` |
| `AppSparkline` | 迷你曲线，接受原始点或帧数据 | `points`、`frames`、`maxValue`、`showAxisLabels` |
| `AppStatusButton` | 带状态点的按钮（0 信息 / 1 成功 / 2 警示 / 3 危险） | `statusLevel`、`clicked()`（继承 `Button`） |
| `AppSegment` | 分段选择器 | `model`、`currentIndex`、`selected(index)` |

## 信号连接约定

- QML 不写 `onClicked` / `Connections` / `onXxx`；所有交互由 `UiConnector` 在 `engine.load()` 之后按 `objectName` 连接。
- 新增交互控件必须同步更新 `UiConnector` 与本文件的 objectName 表。
- 列表/中继器委托（如 `themePresetList` 的 `themePresetClick`）不在 `QObject::children()`：`UiConnector::watch_items()` 沿 `QQuickItem::childItems()` 扫描热区并在 `childrenChanged` 后重扫。
- 用户可编辑但需要回灌的控件（如波形段落参数 `SpinBox`）使用 `Binding` 元素回写，避免用户操作破坏绑定。

桥接信号 → 反馈路由（`UiConnector` 构造期连接，QML 不参与）：

| 信号 | 反馈 |
| --- | --- |
| `WaveBridge::draftSent(channel, seconds)` | 先看 `device.outputReady`：可用 → Toast（info）`已发送到通道 A（3 秒）`；否则 Toast（warning）`通道 A 未连接设备，波形未下发`；`draftSent` 不代表设备已收到 |
| `WaveBridge::draftChanged` + `lastError` 由空转非空 | Toast（danger）：失败原因；编辑器状态行同时显示红字 |
| `WaveBridge::importConflictRequested(count)` | 打开 `waveConflictDialog` 并写入建议名称，不弹 Toast |
| `WaveBridge::importFinished(summary, clean)` | Toast（info / warning）：一条汇总文案，含跳过与缺帧原因摘要 |
| `WaveBridge::exportFinished(summary)` / `WaveBridge::operationFailed(message)` | Toast（info）导出路径与缺帧说明 / Toast（danger）导入导出、标签新建与删除的失败原因 |
| `ModuleBridge::pluginToggled(file, ok, error)` | `ok` 不弹（徽标变化）；失败弹 Toast（danger，含文件名与原因） |
| `MarketBridge::installFinished(id, ok, error)` | `ok` 不弹（`statusText` / `actionText` / 进度已变）；失败弹 danger Toast，原因同时写在卡片 `status` 行 |
| `MarketBridge::refreshFinished(ok, error)` | 失败弹 Toast（danger）且 `marketErrorText` 就地显示；成功不弹 |
| `LogBridge::exportChanged` | Toast（info）：`日志已导出：<path>`，路径取 `lastExportPath` |
| `LogBridge::statusMessage` | 仅导出失败时发出 → Toast（danger） |
| `UpdateBridge::toast_requested(message, level)` | 直接映射 `app.showToast(message, level)`：新版本 / 已最新 / 下载完成 / 各类错误 |
| 自定义主题保存按钮 | Toast（success）：已保存并应用；预设主题切换不弹 |

新增「操作完成但界面无变化」的按钮时，按上表补一条桥接信号与 Toast，不要在 QML 里写处理器。

## 信号处理器例外

默认规则不变：QML **不写** `onClicked` / `Connections` / `onXxx`。例外三类：依赖指针手势或逐帧回调的视图、由窗口事件决定的关闭语义（下表登记），以及插件中心遗留的待迁移处理器。

| 例外位置 | 原因 | 约束 |
| --- | --- | --- |
| `dialogs/RuleEditorDialog.qml` 画布 `MouseArea` 的 `onPressed` / `onPositionChanged` / `onReleased` / `onWheel` / `Keys.onPressed` | 拖动、拉线、缩放、平移与快捷键是纯指针/键盘手势，无法用 `objectName` + C++ 连接表达 | 只改视图属性（`panX` / `panY` / `zoom` / 增量）或调 `ruleGraph`；模型改动全在 C++（松手才 `moveNode`） |
| 同文件画布右键菜单的 6 个 `MenuItem.onTriggered`（含 `ruleDeleteEdgeMenu` 删除连线） | 菜单由手势弹出，需读画布缩放/平移换算世界坐标 | 只调 `ruleGraph` |
| 同文件 14 个 `onClicked`：调色板 11 个 `AppButton`（`ruleAddAdd`/`ruleAddSub`/`ruleAddMul`/`ruleAddDiv`/`ruleAddAbs`/`ruleAddSquare`/`ruleAddSqrt`/`ruleAddExpr`/`ruleAddRule`/`ruleAddChannelA`/`ruleAddChannelB`）、两个列表委托的 `MouseArea`、`ruleBackToTopButton` | 遗留：可用 `objectName` + `connect_clicked` 迁到 C++ | 只调 `ruleGraph`（`addOperatorNode`/`addAdvancedNode`/`addRuleNode`/`addChannelNode`/`addPluginOutputNode`/`addModuleNode`/`loadPluginGraph`）；不得照抄 |
| 同文件检查器 6 个：`onEditingFinished`（`nameField` / `expressionArea`）、`onActivated`（`modeCombo`、`ruleChannelDeviceCombo`）、`onClicked`（勾选、「应用表达式」） | 遗留：控件由 `Loader` 动态创建，`UiConnector::attach()` 拿不到；`ruleSaveButton` 已迁 | 只调 `ruleGraph` |
| `MiniWindow.qml` 标题条 `MouseArea` 的 `onPressed` / `onPositionChanged` | 无边框拖动只能由指针按下与位移驱动，无法用 `objectName` + C++ 连接表达 | 只改 `Window.x/y`：优先 `Window.startSystemMove()`，否则按窗口坐标 + 相对坐标反推屏幕坐标；`dragArea.enabled` 断锁定态，落盘在 C++（`UiConnector` 400 ms 计时器） |
| `MainWindow.qml` 的 `onClosing` | 窗口关闭是窗口事件，`close.accepted` 与「隐藏而非销毁」必须在回调内决定 | 只调 `tray.handleMainWindowClose()`，判定全在 `TrayController` |
| `components/AppTagStrip.qml` 标签条 `MouseArea` 的 `onWheel` | 滚轮是纯指针事件，无法用 `objectName` + C++ 连接表达；标签全可见时直接返回、不接管 | 只改 `root.requestedOffset`（经 `clampOffset` 夹两端） |
| 同文件 `onPressed` | 拖动须记住指针起点与被按下时的偏移 | 只记录 `pressX` / `pressOffset` |
| 同文件 `onPositionChanged` | 位移须逐帧跟随指针；与 `onPressed` 构成一处拖动 | 只在 `mouse.pressed` 时改 `root.requestedOffset` 并夹两端 |
| `pages/WavePage.qml` 的 4 个处理器：`MouseArea` 的 `onDoubleClicked`（改名）、`onEditingFinished`（`AppTextField` 提交）、`DragHandler` 的 `onActiveChanged` / `onActiveTranslationChanged` | 纯指针手势，无法用 `objectName` + C++ 连接表达 | 只改视图状态（`expandedCategories` / `expandedWaves` / `renamingCategory` / `categoryDrag`）或调 `waveBridge`（`renameTagCategory` / `moveTagCategory`）；其余由 C++ 按 `objectName` 连接，松手经 `Qt.callLater` 提交一次 `moveTagCategory` |

新增例外时必须同时更新本表，并在代码注释中写明"为何不能用 objectName + C++ 连接实现"。

复核口径：全量扫描 `src/ui/qml` 的 `\b(on[A-Z][A-Za-z]*|Connections)\s*:` 命中 66 处（`pages/WavePage.qml` 新增 4 处指针手势，`dialogs/WaveTagDialog.qml` 为 0 处），其余交互仍由 C++ 按 `objectName` 连接，按文件分组：

- `dialogs/RuleEditorDialog.qml` 31 处：画布手势 5、右键菜单 6、左栏添加类 14、检查器 6（含通道节点目标设备下拉），即上表四行。
- `pages/PluginCenterPage.qml` 9 处、`pages/plugin/PluginDetail.qml` 3 处、`pages/plugin/EventMappingPanel.qml` 5 处、`pages/plugin/PluginCard.qml` 3 处：插件中心遗留的页面级处理器（`onTextChanged` / `onActivated` / `onSelected` / `SpinBox.onValueModified` / `onClicked` / `onOpenDetail` / `onToggleEnabled` / `onBack`），待迁移。
- `pages/home/DashboardPluginCard.qml` 1 处：插件卡行热区点击（委托由 `Repeater` 生成）只调 `app.openPluginDetail(fileName)`，导航与定位在 C++（`AppBridge` + `UiConnector::on_plugin_detail_requested()`），属待迁移。
- `pages/WavePage.qml` 4 处：`onDoubleClicked` 1、`onEditingFinished` 1、`DragHandler` 的 `onActiveChanged` / `onActiveTranslationChanged` 2，即上表一行。
- `MiniWindow.qml` 2 处（`onPressed` / `onPositionChanged`）与 `MainWindow.qml` 1 处（`onClosing`）：即上表两行。
- `components/` 7 处：`AppTabs` / `AppSlider` / `AppSegment` / `AppChip` 各 1（转发自身鼠标事件为 `tabClicked` / `moved` / `selected` / `clicked`），`AppTagStrip` 3 处（`onWheel` / `onPressed` / `onPositionChanged`）。

`Connections {` 与 `Behavior {` 全量为 0。

## 扩展点与注意事项

- **新增页面**：`qml/pages/` 新增文件 → 加入 `CMakeLists.txt` 的 `QML_FILES` → `MainWindow.qml` 页面栈追加 → 在 `AppBridge::Page` 与 `UiConnector` 登记。
- **新增组件**：放 `qml/components/`（通用）或页面目录（专属）；样式一律引用令牌。
- **命名约定**：QML 内部 id / 属性用 `camelCase`；`objectName` 面向 C++ 连接，须与 `UiConnector` 中的字符串一致。
- **迁移状态**：界面已整体迁移到 QML；旧 Widgets 界面、`.ui` 文件与 `qcss` 样式表均已移除（见 [CHANGELOG.md](../../CHANGELOG.md)）。
