# 头文件目录（include）

本目录包含项目的全部公共头文件（`.h` 及模板实现 `.hpp`），按功能分层组织，与 `src/` 一一对应。

| 子目录 | 分类 | 说明 |
| --- | --- | --- |
| `core/` | 核心基础设施 | 配置系统（AppConfig / ConfigManager / MultiConfigManager / 结构体 / 默认配置）、日志系统（DebugLog、Console、LogExporter）；模块 `Dglab.Core` 的 GMF 头集合与门面头也在这里 |
| `event/` | 事件引擎 | 已迁到模块 `Dglab.Event` + `Dglab.EventModel`：只剩两份 GMF 头集合（`DglabEventHeaders.hpp`、`DglabEventModelHeaders.hpp`）、门面头 `EventMath.h`、规则层取数桥 `EventRuleBridge.hpp`；其余事件头（含 `EventDefinition.h`）全部删除 |
| `rule/` | 规则引擎 | 已迁到模块 `Dglab.Rule`：只剩 GMF 头集合 `DglabRuleHeaders.hpp`、门面头 `RuleGraph.h`、QJSEngine 求值桥 `RuleExpression.hpp`（常规 TU，不能进模块）；`Rule` / `RuleManager` 的头与 `RuleManager_impl.hpp` 已删除 |
| `module/` | 数值模块 | 已迁到模块 `Dglab.Module`：只剩 GMF 头集合 `DglabModuleHeaders.hpp` 与**永久桥接** `ModuleValue.h`（普通头，随插件一起编译）；`Module` / `ModuleManager` / `DataListener` 的头已删除 |
| `wave/` | 波形 | 已迁到模块 `Dglab.Wave`：只剩 GMF 头集合 `DglabWaveHeaders.hpp` 与两个门面头 `Wave.h` / `WaveLibrary.h`；TagCatalog / TagRule / WaveImportExport 的头已删除 |
| `ble/` | 蓝牙 | 已迁到模块 `Dglab.Ble`（9 分区，6 个 Q_OBJECT）：只剩 GMF 头集合 `DglabBleHeaders.hpp` 与门面头 `IOutputDevice.h`；其余 8 个头已删除 |
| `device/` | 设备数值桥 | 已迁到模块 `Dglab.Device`：只剩 GMF 头集合 `DglabDeviceHeaders.hpp`（原 `DeviceValueBridge.h` 已删除） |
| `net/` | 网络 | 已迁到模块 `Dglab.Net`：只剩 GMF 头集合 `DglabNetHeaders.hpp`（`DglabRelayServer/IpSelector` 头已删除） |
| `plugin/` | 插件接口 | `IPlugin`、`PluginHost`、`PathFinder`、`PythonRunner`、`plugin_export.h`（宿主专用的 `PluginMeta.h` 已随 Module 层迁移删除，声明只在 `Dglab.Module:PluginMeta`） |
| `ui/` | 界面层 | **保持常规头文件形态**（16 个桥接类，不迁入模块）：MSVC 19.52 把 Q_OBJECT 桥接类导出为模块接口单元时报 C1001，见 docs/architecture.md 的「分层与模块」 |

> 说明：`include/` 下除分类子目录外不再存放散落文件（仅保留本说明文件）。

## 目录结构

```text
include/
├── core/     # 配置系统 + 日志系统
├── rule/     # 规则引擎 + 规则图
├── module/   # 数值模块 + 数据接收器
├── wave/     # 波形模型与库
├── ble/      # 输出设备接口 + 郊狼 V3 / 负鼠 V1 蓝牙直连、爪印 V1.1 输入侧直连
├── device/   # 设备数值桥（爪印通知 → 数值模块 paw）
├── net/      # 应用内 WebSocket 中转服务与网卡地址选择器
├── plugin/   # 插件接口
├── ui/       # 界面桥接对象
└── README.md # 本说明文件
```

## 一、core/

| 文件 | 描述 |
| --- | --- |
| `DglabCoreHeaders.hpp` | `Dglab.Core` 的 GMF 头集合唯一来源：任何 import `Dglab.Core` 的编译单元都要先 include 它（见 [../docs/architecture.md](../docs/architecture.md)「模块与分区」） |
| `DebugLog_macros.hpp` | `LOG_MODULE(...)` 的唯一出处（不含任何 include，模块单元的 GMF 与门面头都 include 它） |
| `DebugLog.h` | 门面头：`import Dglab.Core` + `LOG_MODULE` 宏（`DebugLog` / `LogSink` / `DebugLogUtil` 已迁到模块 `Dglab.Core`；调试控制台、进程检查与日志工具三个头文件随之删除，见 [../docs/architecture.md](../docs/architecture.md) 的「模块与分区」） |
| `AppConfig_macros.hpp` | `BEGIN_FIELD_MAP` / `FIELD` / `END_FIELD_MAP` 的唯一出处（零 include，宏不随模块导出） |
| `LogExporter.h` | 门面头：`LogExporter` 已迁到模块 `Dglab.Core`，这里只留 `import Dglab.Core;`（被未迁移的 `include/ui/LogBridge.h` 包含） |
| `UpdateManager.h` | 门面头：`UpdateManager` 已迁到模块 `Dglab.Core`（首个 Q_OBJECT 分区，元对象由构建期 moc 生成为 `.inc`），这里只留 `#include "DglabCoreHeaders.hpp"` + `import Dglab.Core;` |

> 其余 core 头（AppConfig / AppConfigUtils / ConfigManager / MultiConfigManager / ConfigStructs / DefaultConfigs / Console / ProcessChecker / DebugLog_utils）已随迁移删除，声明与模板实现都在 `modules/core/` 下的 `.cppm` 里，见 [../docs/architecture.md](../docs/architecture.md) 的「模块与分区」。

## 二、rule/

| 文件 | 描述 |
| --- | --- |
| `Rule.h` | 规则实体：占位符、`valuePattern`、父级（通道/规则）与模式 |
| `RuleManager.h` / `RuleManager_impl.hpp` | 规则文件管理、规则增删改查、级联触发、`evaluate_command` 模板 |
| `RuleGraph.h` | 规则图节点/连线模型与规则 JSON 双向转换 |

## 三、module/

| 文件              | 描述                                          |
| ----------------- | --------------------------------------------- |
| `ModuleValue.h`   | 数值模型（周期、最值、钳制、JSON 互转）       |
| `Module.h`        | 模块（数值集合与通道挂载）                    |
| `ModuleManager.h` | 数值调度、变化推送、插件宿主（`IPluginHost`） |
| `DataListener.h`  | 通用数据接收器与解析器接口                    |

> 本层是**数值模块**（规则与事件引擎订阅的命名数值通道），不是**插件**：插件契约在 `plugin/`，插件源码在 `plugins/`，两者的区别见 [../docs/architecture.md](../docs/architecture.md) 的「术语：插件与数值模块」。

## 四、wave/ · ble/ · net/ · device/

| 文件 | 描述 |
| --- | --- |
| `wave/Wave.h` | V3 波形模型（段落 → 八字节帧） |
| `wave/WaveLibrary.h` | 波形库与 A/B 当前波形 |
| `ble/IOutputDevice.h` | 输出设备抽象接口（连接状态、电量、强度下发与回显、波形下发与进度、软上限、三个接口信号） |
| `ble/CoyoteBleController.h` | 郊狼 V3 蓝牙直连（B0/BF/B1），实现 `IOutputDevice`；兼任扫描与连接入口，负鼠型号转交负鼠驱动 |
| `ble/OpossumBleController.h` | 负鼠振动控制器 V1 蓝牙直连（B0/B3/B2），实现 `IOutputDevice`，驱动支持程度固定为实验性 |
| `ble/OpossumFrames.h` | 负鼠指令构造纯函数（B0 / B3 / B2 两形态）与郊狼 V3 帧 → 负鼠强度字节转换 |
| `ble/PawPrintsBleController.h` | 爪印无线按钮传感器 V1.1 输入侧蓝牙直连（50 指令 + 51/5A/5B/5C/D0/F1 通知），**不实现 `IOutputDevice`**，驱动支持程度固定为实验性 |
| `ble/PawFrames.h` | 爪印 50 指令构造与 51/5A/5B/5C/D0/F1 解析纯函数，含 F1 阈值的 `/2` 展示换算 |
| `ble/CivetBleController.h` | 灵猫边缘控制传感器 V1 输入侧蓝牙直连（50 指令 + D0 气压 + 0x1500 电量），**不实现 `IOutputDevice`**，驱动支持程度固定为实验性 |
| `ble/CivetFrames.h` | 灵猫 50 / 66 指令构造与 D0 气压宽容解析（第 8、9 字节小端 ÷ 100 = kPa）纯函数，含电量 1 字节百分比 |
| `device/DglabDeviceHeaders.hpp` | 模块 `Dglab.Device` 的 GMF 头集合；原 `DeviceValueBridge.h` 已删除（分区 `:DeviceValueBridge`） |
| `net/DglabNetHeaders.hpp` | 模块 `Dglab.Net` 的 GMF 头集合；原 `DglabRelayServer.h` / `IpSelector.h` 已删除（分区 `:DglabRelayServer` / `:IpSelector`） |
| `net/IpSelector.h` | 局域网地址选择器（候选网卡枚举、黑/白名单、手动选中地址，QML 侧经 `device.ipSelector` 读取） |

## 五、plugin/

| 文件              | 描述                                                       |
| ----------------- | ---------------------------------------------------------- |
| `IPlugin.h`       | 插件纯虚基类与生命周期/自描述接口                          |
| `PluginHost.h`    | 宿主上下文接口（数值注册、数据接收、配置读写、通知、周期） |
| `plugin_export.h` | 导出宏与 API 版本                                          |
| `PluginMeta.h`    | 插件展示元数据侧车（`plugin.json`）的解析结果与读取函数    |

## 六、ui/

| 文件 | 描述 |
| --- | --- |
| `ThemeManager.h` | 主题令牌（QML 单例 `Theme`） |
| `AppBridge.h` | 应用信息与页面导航 |
| `DeviceController.h` | 内置中转服务、二维码载荷与展示文本、指令下发与回传 |
| `HomeBridge.h` | 首页通道面板数据 |
| `ModuleBridge.h` | 模块页数据与操作 |
| `WaveBridge.h` | 波形库与波形编辑器草稿 |
| `RuleGraphBridge.h` | 规则图编辑器桥接 |
| `LogBridge.h` | 界面日志收集与导出 |
| `QrImageProvider.h` | 二维码图像提供者（载荷为官方终端二维码协议格式） |
| `ModuleBannerImageProvider.h` | 插件侧车头图提供者（`image://modulebanner`，id 只接受「插件文件名 + 纯文件名」两段） |
| `UiConnector.h` | QML↔C++ 连接集中点 |
| `UpdateBridge.h` | 更新界面桥接（QML 上下文属性 `updateBridge`） |
| `TrayController.h` | 系统托盘：图标与三项菜单（显示主窗口 / 显示迷你窗 / 退出）、主窗口关闭落点 |

## 关键协议与约定

以下内容原先是各头文件里的长注释，现集中在此，代码中只保留简短说明。

### 中转服务消息（`net/DglabRelayServer.h`）

| 版本 | 默认端口 | 配对模型 | 消息 |
| --- | --- | --- | --- |
| V3 | 9999 | 单控制方 ↔ 单被控方 | `bind` / `heartbeat` / `break` / `msg`（`strength-通道+模式+值`、`pulse-通道:[...]`、`clear-通道`） |
| V4 | 9998 | 控制方（clientId）+ 多个被控方（tid） | `hello` / `client_attached` / `controller_attached` / `message`（RPC，如 `device.op`） |

服务由应用自身托管，取代原先「Python Bridge + Node 官方 V2 后端」的链路：DG-LAB APP 扫码接入后，应用直接与 APP 配对并下发强度/波形指令。外部协议参考 [dungeonlab-open/dglab-websocket-server/README_CN.md](https://github.com/dungeonlab-open/dglab-websocket-server/blob/main/README_CN.md) 。

二维码载荷由 `DglabRelayServer::pairing_url()` 按官方「终端二维码协议」拼成：`https://www.dungeon-lab.com/app-download.php#DGLAB-SOCKET#ws://<局域网 IP>:<V3 端口>/<终端 ID>`，恰好两个 `#`、SOCKET 地址后不带额外路径，缺少官网下载地址或 `DGLAB-SOCKET` 标签时 APP 无法识别。`pairing_url_display()` 返回同一条连接去掉前缀后的短地址供界面展示；`v4_pairing_url()` 保留（V4 端口仍在监听），但不出现在二维码里。

### 郊狼 V3 蓝牙（`ble/CoyoteBleController.h`）

- GATT：服务 `0x180C`（写 `0x150A`、通知 `0x150B`）；电量服务 `0x180A`（读/通知 `0x1500`）。
- `B0`：每 100ms 写入 —— 序列号 + 强度解读方式 + 双通道强度 + 双通道各 4 组频率/强度。
- `BF`：软上限与频率/强度平衡参数，**重连后必须重写**。
- `B1`：主机回传序列号 + 双通道实际强度。
- 型号识别：按蓝牙名前缀 `47L1xxxx` 分类，映射表是 `CoyoteBleController.cpp` 匿名命名空间的 `kModelTable`（型号段 / 显示名 / 驱动是否已实现 / 是否经实机验证 / 输出能力 / 类型标识 / 行内提示覆盖）——`47L120` 爪印 V1.1（已实现、未验证、纯输入设备）、`47L120100` 爪印 V1.0（固件过旧，不可连接，行内提示「需先升级固件」）、`47L121` 郊狼 V3（已实现且验证）、`47L124` 灵猫（已实现、未验证、纯输入设备，行内提示「实验性驱动已实现，未经实机验证」）、`47L127` 负鼠（已实现、未验证）；前缀按「先长后短」匹配，V1.0 必须先命中。GATT 与郊狼 V3 相同的设备靠名字区分，未登记前缀一律标记「暂不支持（型号 xxx）」并在 `connectDevice()` 前拒绝连接，避免写入语义不匹配的指令；非 `47L1` 前缀沿用不限定型号的既有行为（可连接）。型号识别的回退顺序是「名称命中型号表 → 该 MAC 记忆的型号（`app.devices.<MAC>.model`）→ 未知但可连接」，连接后型号仍未识别时按通知帧首字节反推一次（`B1` 郊狼、`B3` 负鼠、`51` / `5A` / `5B` / `5C` 爪印，`D0` 在爪印与灵猫之间歧义不猜）；首次识别成功即写回记忆。驱动已实现但未验证的型号按「实验性」展示且可连接，行内提示区分「实验性驱动已实现，未经实机验证」与「暂不可连接（驱动尚未实现）」。
- 扫描入口：扫描仍由本类统一做（结果按 MAC 去重），输出设备的驱动实例由 `BleDeviceManager` 按识别出的型号创建并以 MAC 登记（郊狼 `CoyoteBleDevice` / 负鼠 `OpossumBleController`），爪印型号转交 `PawPrintsBleController`，灵猫型号转交 `CivetBleController`；任意数量的输出设备可同时在线，连接一台不会断开任何其它设备。界面上的连接状态、电量、强度与状态文案读的是默认设备（用户覆盖 → 郊狼 > 负鼠 → 同类型先连接者）的一份只读快照，每台设备各自维护自己的状态。
- 输出设备接口：`IOutputDevice` 是上层唯一的设备依赖（连接状态、电量、`strength_a/b`、`wave_sending/frame/frames`、`set_strength` / `play_wave` / `stop_wave` / `apply_limits`，以及 `outputStateChanged` / `outputStrengthChanged` / `outputWaveChanged` 三个信号）。`CoyoteBleController` 以上述既有信号转发接口信号，发射时机与次数不变。

外部协议参考 [coyote/v3/README_CN.md](https://github.com/dungeonlab-open/dglab-bluetooth-protocol/blob/main/coyote/v3/README_CN.md)。

### 负鼠振动控制器 V1（`ble/OpossumBleController.h`）

- GATT 与郊狼 V3 相同：服务 `0x180C`（写 `0x150A`、通知 `0x150B`）；电量服务 `0x180A`（读/通知 `0x1500`）。
- `B0`：每 100ms 写入 20 字节 —— 头 + 7 字节 0 + A 通道 4 字节 + 4 字节 0 + B 通道 4 字节；每字节代表 25ms，量程 0~100，**任一字节越界则该通道 4 字节整条弃用**（写全 0 静音），另一通道不受影响。
- `B3`：3 字节 —— 头 + A 通道强度 + B 通道强度，量程 0~200，`0xFF` 表示该通道不改。相对增减（模式 0/1 与连续增减 3/4）按设备回传强度折算成绝对值后再钳制。
- `B2`：唯一用途是刷新设备屏幕上的通道强度显示（24 字节 = 头 + 21 字节固定段 + A + B）。文档同时标称写特征最长 20 字节，两者冲突：先按 24 字节写并等写入回执，失败（无写入回执能力 / 回执超时 / 服务错误）则截断到 20 字节重试一次，再失败则把 `screen_sync_available_` 置 false 并只记一条 WARN，B0 / B3 不受影响。界面经 `ble.screenSyncAvailable` 显示「屏幕强度同步不可用」。
- 通知：`B3` 为强度回执（含物理按键造成的改变），收到后立刻补发 B2；`D0` 为 16 字节按键状态集，本版未接入输入侧，只在 DEBUG 记一次说明。
- 波形：郊狼 V3 帧是「频率 4B + 强度 4B」，负鼠只要强度，因此取第 4~7 字节重打包成 B0 的 4 个强度字节，频率信息丢弃（有损转换）；帧不足八字节或非 HEX 时跳过该帧并静音。
- 波形进度：B0 无回执，每次 B0 写入后主动发 `outputWaveChanged`，事件波形按此节奏推进。
- 实验性：驱动已实现但**没有实机验证**，`support_state()` 固定返回实验性，连接成功后按 `app.devices.<MAC>.experimental_notice_shown` 弹一次性提示。

### 爪印无线按钮传感器 V1.1（`ble/PawPrintsBleController.h`）

- GATT 与郊狼 V3 相同：服务 `0x180C`（写 `0x150A`、通知 `0x150B`）；**没有 `0x180A` 电量服务**，电量由 `51` 消息携带。
- 纯输入设备：不继承 `IOutputDevice`，不参与通道下发与默认设备评选；扫描与连接入口仍由 `CoyoteBleController` 统一负责，`47L120` 型号的写入交给本驱动。
- `50`：17 字节 = 头 + 主指示灯颜色 + 15 字节触发模式设置。**连上后必须立刻写**（协议要求，否则设备可能断开）；写入后等 `51` 回执，无回执则重试一次（共 2 次），仍失败记 `LOG_ERROR` 并经 `errorOccurred` 提示。断连重连走同一条 `write_config()`。
- 缺省 50 配置：指示灯色 `0x01`（黄），触发模式 `0x05`（按下/抬起＋加速度/角度），按下/抬起事件 ID `0x01`，按下时参数立刻 +255、抬起时立刻 −255，加速度/角度触发事件 ID 填 0（不启用）。构造细节见 `PawFrames.h` 的 `build_config()` / `trigger_settings_button()`。
- 通知：`51` 指示灯色/设备类型（爪印 V1.1 = `0x03`）/电量，`5A` 触发＋参数，`5B` 取消触发，`5C` 参数变化，`D0` 10Hz 全量物理数据，`F1` 自检角度阈值（有符号 2 字节，展示时 `/2`）。
- 数值桥（`device/DeviceValueBridge.h`）：把上述通知写成 `paw` 模块的数值，全部经 `ModuleManager::set_value`（自动钳制并触发 `value_changed`）。
- 文档矛盾的处理：外部电压触发（`0x0F`）的参数映射公式与示例 HEX 互相矛盾，本版**不实现该模式的参数换算**，只把原始参数原样上报（映射公式待上游确认）；`F1` 阈值 `/2` 后的取整规则未定，只做展示与数值上报，不做阈值判定逻辑；`5A/5B/5C` 无时序约束，按到达即处理。
- 实验性：驱动已实现但**没有实机验证**，型号行按「实验性」展示且可连接，首次连接成功按 `app.devices.<MAC>.experimental_notice_shown` 弹一次性提示。
- 外部协议参考 [paw-prints/README_CN.md](https://github.com/dungeonlab-open/dglab-bluetooth-protocol/blob/main/paw-prints/README_CN.md)。

### 灵猫边缘控制传感器 V1（`ble/CivetBleController.h`）

- GATT：服务 `0x180C`（写 `0x150A`，文档标称最长 24 字节；通知 `0x150B`）；电量服务 `0x180A`（读/通知 `0x1500`，1 字节百分比）。广播名 `47L124000`，开机后需连按 5 次开机按钮才可被搜到。
- 纯输入设备：不继承 `IOutputDevice`，不参与通道下发与默认设备评选；扫描与连接入口仍由 `CoyoteBleController` 统一负责，`47L124` 型号的写入交给本驱动。
- `50`：17 字节 = 头 `0x50` + 指示灯颜色 `0x01` + 启动/停止（`0xD0` 开启气压上报 / `0x00` 停止）+ 14 字节 `0x00` 填充。服务发现完成后立刻写启动形态；协议没有定义 50 的回执，以**首帧 `D0` 视为生效**，无上报则重试一次（共 2 次），仍失败记 `LOG_ERROR` 并经 `errorOccurred` 提示。断连重连走同一条 `write_report_command()`。
- `D0`：气压上报，文档标称 17 字节 / 100ms。**气压 = 第 8、9 字节 int16 小端 ÷ 100（kPa）**，数值桥里以 `0.01 kPa` 整数（即原始值）上报。文档示例串实际只有 15 字节，因此解析按实际长度宽容：长度 ≥ 10 字节才取第 8、9 字节，不足 10 字节整帧丢弃并记一次 WARN（同时计数 `dropped_reports`）。
- `66`：气压读值重置 / 屏幕显示方向翻转。正文标称 13 字节，示例的字面值把重置值写成 `00 02`（与正文的 int16 写法顺序不一致），因此按「13 字节 → 失败回退 14 字节」两形态给出，两次都失败只记 WARN，不影响气压主路径。本版只提供重置接口 `resetPressureZero()`，**没有屏幕方向翻转的界面**。
- 数值桥（`device/DeviceValueBridge.h`）：`pressure`（单位 0.01 kPa）、`battery`（0~100）、`raw`（原始 int16，便于排查），全部经 `ModuleManager::set_value`。气压 10Hz 上报只在变化达到 `app.devices.civet.pressure_epsilon`（缺省 10，即 0.1 kPa）时才写 `pressure` / `raw`，其余丢弃并计数，避免以 10Hz 触发规则求值。内置事件只有 `pressure_rise` / `pressure_drop`（`compare` 为 increase / decrease，阈值 1），阈值判定交给规则配置。
- 未验证项：采样率、量程与温补文档未给，**不做量程假设与温补**，只做线性换算并原样上报（量程与温补待上游确认）。
- 实验性：驱动已实现但**没有实机验证**，型号行按「实验性」展示且可连接，首次连接成功按 `app.devices.<MAC>.experimental_notice_shown` 弹一次性提示。
- 外部协议参考 [civet-edging-sensor/README_CN.md](https://github.com/dungeonlab-open/dglab-bluetooth-protocol/blob/main/civet-edging-sensor/README_CN.md)。

### V3 波形帧（`wave/Wave.h`）

一条 V3 数据为 8 字节 HEX，代表 100ms：

```text
[频率1][频率2][频率3][频率4][强度1][强度2][强度3][强度4]
```

前 4 字节为 4 个 25ms 子单元的频率（10~240），后 4 字节为对应强度（0~100）。

### 数据接收信封（`module/DataListener.h`）

数据包信封格式为 `{"source": "<模块名>", "type": "<信息类型>", "data": {...}}`；缺少信封字段时回退到默认来源（`set_default_source` / `set_default_type`）。本类单实例监听单个端口（TCP HTTP POST 或 UDP），解析为 JSON 后按 `source + type` 分发。面向单线程事件循环使用，处理器注册表不做线程安全保护。

### 规则图节点与连线（`rule/RuleGraph.h`）

| 节点类型 | 语义 |
| --- | --- |
| `Rule` | 规则节点：输入端口数量 = `valuePattern` 中 `{}` 的个数，带内容的 `{}` 显示名称 |
| `Module` | 模块源节点：来自某个已启用模块的数值 |
| `Operator` | 基础运算节点：`+ - * /`（结果向下取整） |
| `Advanced` | 高级节点：`abs` / `square` / `sqrt` / `expression`（自定义表达式） |
| `Channel` | 通道输出节点：`A` / `B`（单输入，同一通道只允许一个来源） |
| `pluginOutput` | 插件输出节点：只在总规则图出现、无输入端口，带 `pluginId`（归属插件）与 `references`（恒为一条 `plugin:<插件标识>`），取值 = 对应插件图默认输出的求值结果 |
| `defaultOutput` | 默认输出节点：每个插件规则图恰好一个、单输入（本图唯一出口），带 `pluginId` 与 `references`（引用它的图标识，如 `["top"]`） |

求值顺序为先插件图（默认输出节点的上游子图）、后总规则图（插件输出节点 → 通道节点，通道启用时下发绝对强度）；口径与规则节点的 `valuePattern` 一致，详见 [docs/reference.md](../docs/reference.md#规则图)。

连线方向为「源（输出）→ 消费端（输入端口）」。规则节点被其它节点引用时写为 `{rule:序号}`，模块源节点写为 `{id:值ID(名称)}`，运算符/高级节点生成 JS 子表达式（`valuePattern` 由 QJSEngine 求值，天然支持 `Math.*`）。

### 界面连接约定（`ui/UiConnector.h`）

QML 不写信号处理器（`onClicked` / `Connections`），每个交互控件都有稳定的 `objectName`，加载完成后由 `UiConnector` 按 `objectName` 显式建立连接。详见 [src/ui/README.md](../src/ui/README.md)。

### 插件约定（`plugin/IPlugin.h`）

插件实例由插件内部 `new`，宿主仅调用 `destroy_plugin` 销毁；禁止跨模块 `new` / `delete`，插件内禁止使用静态全局变量。所有可能失败的操作返回错误码而非抛出异常。详见 [plugins/README.md](../plugins/README.md)。

### 更新清单与版本比较（`core/UpdateManager.h`）

清单固定从 `https://github.com/CrimsonSeraph/DG-LAB-Client/releases/latest/download/manifest.json` 拉取，结构为：

```json
{
    "version": "2.4.0",
    "release_notes": "...",
    "platforms": {
        "windows": { "file": "...", "sha256": "..." },
        "macos": { "file": "...", "sha256": "..." },
        "linux": { "file": "...", "sha256": "..." }
    }
}
```

## 依赖关系

- **Qt 6**：Core / Gui / Network / Qml / Quick / QuickControls2 / QuickDialogs2 / WebSockets / Bluetooth / Widgets（托盘菜单 `QSystemTrayIcon` / `QMenu`）
- **nlohmann/json**：配置、规则与规则图
- **qrcodegen**（`third_party/qrcodegen`）：二维码生成
- **C++20**：模板与概念要求（`ConfigSerializable` 等）

## 设计要点

- **分层单向依赖**：`core` 无依赖；`module`/`rule`/`wave`/`net`/`ble` 依赖 `core`；`ui` 依赖全部。规则层通过 `DeviceController` 完成下发，不反向依赖传输实现。
- **配置系统**：多级配置（main/system/user）优先级合并、类型安全包装、热重载与变更监听。
- **日志系统**：模块级过滤、多输出通道（控制台 / 界面 / 自动日志文件）、线程安全；界面通过 `LogBridge` 注册独立通道。
- **规则引擎**：`valuePattern` 由 QJSEngine 求值，因此支持任意 JS 表达式（规则图的高级节点即生成 `Math.*` 子表达式）；规则间通过 `{rule:xx}` 引用并级联触发，带深度保护。
- **传输与蓝牙**：`DglabRelayServer` 由应用自身托管中转服务（无需 Node/Python）；`CoyoteBleController` 按官方 V3 蓝牙协议直连设备。
- **界面层**：QML 只做属性绑定与渲染，交互由 `UiConnector` 在 C++ 侧按 `objectName` 连接；画布类手势为登记在案的例外。
