# 源代码目录 (src)

本目录包含项目的全部 C++ 源文件（`.cpp`），按功能分层组织；程序入口 `main.cpp` 位于项目根目录。

| 子目录 | 分类 | 说明 |
| --- | --- | --- |
| `core/` | 核心基础设施 | 配置系统（AppConfig / ConfigManager / MultiConfigManager / 结构体 / 默认配置）与日志系统（DebugLog、Console、LogExporter） |
| `rule/` | 规则引擎 | 规则实体与规则管理器（`Rule`/`RuleManager`），以及可视化规则图模型（`RuleGraph`） |
| `module/` | 数值模块 | 数值模型与调度（`ModuleValue`/`Module`/`ModuleManager`，同时是插件宿主）、通用数据接收器 `DataListener` |
| `wave/` | 波形 | 波形模型 `Wave`（V3 八字节帧）与波形库 `WaveLibrary` |
| `ble/` | 蓝牙 | 输出设备接口 `IOutputDevice`、郊狼 V3 蓝牙直连 `CoyoteBleController`（兼扫描入口）、负鼠 V1 蓝牙直连 `OpossumBleController`，以及爪印 V1.1 / 灵猫 V1 两个输入侧直连 `PawPrintsBleController`、`CivetBleController` |
| `device/` | 设备数值桥 | 输入类设备通知 → 数值模块：`DeviceValueBridge`（爪印 → `paw` 模块、灵猫气压 → `civet` 模块，含两个模块的内置事件声明与气压阈值抑制） |
| `net/` | 网络 | 应用内 DG-LAB WebSocket 中转服务 `DglabRelayServer`（V3 / V4）与局域网地址选择器 `IpSelector` |
| `ui/` | 界面层（C++ 侧） | 桥接对象（`AppBridge`/`DeviceController`/`HomeBridge`/`ModuleBridge`/`WaveBridge`/`RuleGraphBridge`/`LogBridge`）、主题令牌 `ThemeManager`、二维码 `QrImageProvider`、QML 连接集中点 `UiConnector`，以及 QML 文件 `qml/` |

> 说明：`src/` 下除分类子目录外不再存放散落文件。

## 目录结构

```text
src/
├── core/     # 配置系统 + 日志系统 + 工具类
├── rule/     # 规则引擎 + 规则图模型
├── module/   # 数值模块与插件宿主 + 数据接收器
├── wave/     # 波形模型与波形库
├── ble/      # 输出设备接口 + 郊狼 V3 / 负鼠 V1 蓝牙直连 + 爪印 V1.1 / 灵猫 V1 输入侧直连
├── device/   # 设备数值桥（爪印 → 数值模块 paw，灵猫 → 数值模块 civet）
├── net/      # 应用内 WebSocket 中转服务（V3 / V4）与网卡地址选择器
├── ui/       # 界面桥接对象 + QML 界面
└── README.md # 本说明文件
```

## 分层与依赖方向

依赖是单向的，避免循环依赖：

```text
core   ->  （不依赖其他层）
module ->  core
rule   ->  core, module
wave   ->  core
net    ->  core
ble    ->  core
ui     ->  core, module, rule, wave, net, ble
```

规则引擎产生命令时只依赖 `ui/DeviceController` 暴露的下发接口（由 `main.cpp` 注入），传输实现（`net` 的 V3/V4 或 `ble`）可替换而不影响规则层。

## 一、core/ —— 核心基础设施

配置系统与日志系统，是其他所有层的基础。

| 文件 | 描述 |
| --- | --- |
| `AppConfig.cpp` | 应用配置主类（单例）：初始化、读写（点分路径）、监听器、批量操作、导入导出，内部集成 `MultiConfigManager` |
| `ConfigManager.cpp` | 单个 JSON 配置文件的加载/保存/键值访问/合并补丁/删除与变更通知（递归互斥锁） |
| `MultiConfigManager.cpp` | 多配置文件管理：按 `__priority` 排序合并、优先级冲突检测、热重载 |
| `ConfigStructs.cpp` | `MainConfig`/`SystemConfig`/`UserConfig` 与 JSON 互转、字段校验 |
| `DefaultConfigs.cpp` | 默认配置提供（`main`/`system`/`user`） |
| `DebugLog.cpp` | 日志核心（单例）：模块级等级过滤、多输出通道、线程安全写入，`LOG_MODULE` 宏 |
| `Console.cpp` | Windows 调试控制台（UTF-8、字体、标准流重定向） |
| `LogExporter.cpp` | 自动日志（分片轮转、数量/大小上限）与手动日志导出，设置持久化到 `user.json` |
| `ProcessChecker.cpp` | 跨平台进程存在性检查（供 GSI 插件判断游戏是否运行） |
| `UpdateManager.cpp` | 自动更新：拉取 GitHub Releases 的 `manifest.json`、点分段版本比较、按平台选择更新包并下载、SHA256 校验、生成并执行跨平台更新脚本 |

## 二、rule/ —— 规则引擎与规则图

| 文件 | 描述 |
| --- | --- |
| `Rule.cpp` | 单条规则：占位符解析、`valuePattern` 求值（QJSEngine，支持 JS 表达式）、模式钳位与命令生成 |
| `RuleManager.cpp` | 规则文件扫描/加载/保存、规则增删改查、引用索引、级联触发（含深度保护）、通道启用、结果推送 |
| `RuleGraph.cpp` | 可视化规则图：节点（规则 / 模块源 / 运算符 / 高级 / 通道输出）与连线模型、规则 JSON 双向转换、侧车文件读写 |

## 三、module/ —— 数值模块与插件宿主

> 本层是**数值模块**（规则/事件引擎订阅的命名数值通道），不是**插件**：插件契约头在 `include/plugin/`，插件源码在 `plugins/`。

| 文件 | 描述 |
| --- | --- |
| `ModuleValue.cpp` | 单个可查询数值：查询周期枚举、可选最小/最大值（写入自动钳制） |
| `Module.cpp` | 一个模块（一组数值）与通道挂载关系 |
| `ModuleManager.cpp` | 模块注册、以最短周期为基准的调度轮询、数值变化推送；插件宿主（扫描/加载/卸载、版本与依赖校验、日志转发、`IPluginHost` 能力） |
| `DataListener.cpp` | 通用数据接收器（TCP HTTP POST / UDP），按 `source+type` 分发，含解析器抽象 |
| `PluginMeta.cpp` | 插件展示元数据侧车（`plugin.json`）：读取名称/作者/简介/头图/版本/标签，字段全部可选，缺失或坏 JSON 时回退到既有展示名称。接口头在插件契约侧 `include/plugin/PluginMeta.h` |

## 四、wave/ —— 波形

| 文件 | 描述 |
| --- | --- |
| `Wave.cpp` | 波形模型：`name` / `source` / `raw` / `sections` 与 V2、V3 两套帧；段落生成 V3 帧、HEX 规范化与校验、JSON 互转。字段规范见 [docs/reference.md](../docs/reference.md#波形数据) |
| `WaveLibrary.cpp` | 波形库（`config/waves/waves.json`）：列表 / 保存 / 删除、A/B 通道当前波形；启动加载只读资源 `assets/waves/official_waves.json` 里的官方波形（不可删改），发送帧按 `app.wave.protocol`（缺省 v3）选择 |

## 五、ble/ 与 device/ —— 蓝牙直连与设备数值桥

| 文件 | 描述 |
| --- | --- |
| `CoyoteBleController.cpp` | 郊狼 V3 蓝牙：扫描 / 连接入口与型号识别（`kModelTable`），负鼠 / 爪印 / 灵猫的连接转交各自控制器；以 `IOutputDevice` 适配方法对外。协议见 [docs/reference.md](../docs/reference.md#设备协议) |
| `OpossumBleController.cpp` | 负鼠振动控制器 V1（`IOutputDevice`，`device_type()=opossum`、固定实验性）：B0 / B3 强度与 B2 屏幕同步，回执与电量。协议见 [docs/reference.md](../docs/reference.md#设备协议) |
| `OpossumFrames.h`（include 侧） | 负鼠指令构造纯函数：`build_b0()` / `build_b3()` / `build_b2()` / `build_b2_short()` / `wave_bytes_from_v3_frame()`；测试目标 `opossum_frames_test` |
| `PawPrintsBleController.cpp` | 爪印无线按钮传感器 V1.1 输入侧（纯 `QObject`，**不实现 `IOutputDevice`**，实验性）：50 指令 + 回执解析，转成触发 / 参数 / 物理量信号。协议见 [docs/reference.md](../docs/reference.md#设备协议) |
| `DeviceValueBridge.cpp` | 设备数值桥：注册 `paw` / `civet` 数值与内置事件（`paw_values` / `civet_values`），输入设备信号经 `ModuleManager::set_value` 写成数值。数值口径与事件见 [docs/reference.md](../docs/reference.md#内置设备声明) |
| `CivetBleController.cpp` | 灵猫边缘控制传感器 V1 输入侧（纯 `QObject`，**不实现 `IOutputDevice`**，实验性）：50 指令开气压上报、D0 解析与气压归零。协议见 [docs/reference.md](../docs/reference.md#设备协议) |
| `CivetFrames.h`（include 侧） | 灵猫协议纯函数：50 / 66 指令构造与 D0 解析（`parse_report()` / `pressure_kpa()` / `battery_percent()`）；测试目标 `civet_device_test` |
| `PawFrames.h`（include 侧） | 爪印协议纯函数：50 指令构造、消息解析与阈值换算（`build_config()` / `parse_message()` / `halve_threshold()`）；测试目标 `paw_device_test` |

## 六、net/ —— 应用内 WebSocket 中转服务

| 文件 | 描述 |
| --- | --- |
| `IpSelector.cpp` | 局域网地址选择器：候选网卡枚举（已启用、运行中、非回环）、黑白名单过滤与手动选中，持久化到 `app.network.*`；`active_ip()` 是 `DeviceController::detect_lan_ip()` 的唯一来源 |
| `DglabRelayServer.cpp` | 应用内托管的 V3 / V4 中转服务：clientId 分配、配对、心跳、指令与回传解析、`device.op` 下发；配对载荷由 `pairing_url()` 拼装。协议见 [docs/reference.md](../docs/reference.md#设备协议) |

## 七、ui/ —— 界面层（C++ 侧与 QML）

C++ 侧提供桥接对象与连接集中点，QML 只做绑定与渲染；界面层说明、objectName 契约与"信号处理器例外"见 [ui/README.md](ui/README.md)。

| 文件 | 描述 |
| --- | --- |
| `ThemeManager.cpp` | 主题令牌，注册为 QML 单例 `Theme`；令牌与预设见 [docs/theme.md](../docs/theme.md) |
| `AppBridge.cpp` | 应用信息与页面导航、状态栏文本 |
| `DeviceController.cpp` | 启停内置中转服务、二维码载荷 `pairingUrl`（官方格式）与展示文本 `pairingUrlText`、强度/波形/清除下发与回传转发；事件输出（`set_event_output()`）与规则命令按通道合并 |
| `HomeBridge.cpp` | 首页 A/B 通道强度、上限、启用状态、模块与规则摘要 |
| `ModuleBridge.cpp` | 模块页卡片、统一查询周期、选中模块数值 |
| `WaveBridge.cpp` | 波形库、A/B 当前波形与预览点、波形编辑器草稿；`protocol` 读写 `app.wave.protocol`，发送按协议取 V2 / V3 帧，目标版本缺帧时写 `lastError` 并拒发（不回落另一版本） |
| `RuleGraphBridge.cpp` | 规则图节点/连线数据、模块数值面板、节点编辑与保存写回 |
| `LogBridge.cpp` | 界面日志收集、级别过滤与导出 |
| `QrImageProvider.cpp` | 由内嵌 `qrcodegen` 生成配对二维码（`image://dglabqr`）；载荷为官方终端二维码协议格式（约 117 字符，版本按内容自动提升到 7） |
| `ModuleBannerImageProvider.cpp` | 插件侧车头图提供者：按 `image://modulebanner/<插件文件名>/<头图文件名>` 解析 `<插件扫描目录>/<dll 主干名>/<头图文件名>` |
| `UiConnector.cpp` | 按 `objectName` 集中建立 QML 与 C++ 连接（含动态委托热区扫描） |
| `UpdateBridge.cpp` | 更新界面桥接：检查 / 下载 / 安装状态、下载进度与错误；安装经 `confirmDialog` 二次确认后调用 `UpdateManager` |
| `qml/` | QML 界面：`MainWindow`、`pages/`、`home/`、`dialogs/`、`components/`、`style/` |

## 编译依赖

- **C++20** 或更高版本
- **Qt 6**（Core、Gui、Network、Qml、Quick、QuickControls2、QuickDialogs2、WebSockets、Bluetooth）
- **nlohmann/json**（配置与规则解析，仅头文件）
- **qrcodegen**（`third_party/qrcodegen`，MIT，二维码生成）
- **Python**（可选，仅插件自带的 Python 脚本需要；游戏目录查找由插件 SDK 的 `dglab_find_game_dir` 完成，不依赖本机 Python）
