# 架构

DG-LAB-Client 是单体桌面应用，C++23 + Qt6/QML，按层划分目录、依赖单向向下。功能与操作见 [features.md](features.md)，数据格式与规则见 [reference.md](reference.md)，插件接口见 [plugin-development.md](plugin-development.md)。

## 项目定位

一个基于 Qt/QML 的 DG-LAB 桌面客户端。应用自身托管 WebSocket 中转服务（V3 / V4）供 DG-LAB APP 扫码配对，同时支持郊狼 V3 蓝牙直连；主路径是从外部程序（游戏、传感器、无线按钮）取数，经规则引擎与事件映射换算成强度与波形后下发。版本号以 `config/main.json` 的 `app.version` 为唯一来源，构建时由 CMake 注入。

- **C++ 主程序**：界面桥接、多级配置（main / system / user）、规则与规则图、波形库、日志与传输调度。
- **内置 WebSocket 中转服务**：`DglabRelayServer` 托管 V3（端口 9999）/ V4（端口 9998）中转，下发强度 / 波形 / 清除指令并接收回传。配对二维码由内嵌 `qrcodegen` 生成，载荷为 `https://www.dungeon-lab.com/app-download.php#DGLAB-SOCKET#ws://<局域网 IP>:<V3 端口>/<终端 ID>`，端口固定取 V3；载荷缺官网下载地址或 `DGLAB-SOCKET` 标签时 APP 无法识别。
- **规则引擎**：加载带占位符 `{}` 的 JSON 规则文件，运行时填入参数生成命令；规则可指定通道（A / B）、模式（0~4）与值表达式。
- **数据扩展**：动态库插件（`plugins/`）从外部源取数，独立构建与分发，app 安装包不含插件（见 [distribution.md](distribution.md)）。主程序只扫描 `<程序目录>/plugins/`、接收数值并按规则处理，不解释数值含义。

## 分层与模块

九个 C++20 模块加 Ui 层（16 个桥接类，常规头 + TU）：

| 模块 | 分区 | 说明 |
| --- | --- | --- |
| `Dglab.Core` | 13：AppConfig、AppConfigUtils、AppPaths、ConfigManager、ConfigStructs、Console、DebugLog、DebugLogUtils、DefaultConfigs、LogExporter、MultiConfigManager、ProcessChecker、UpdateManager | 配置与日志，2 个 Q_OBJECT 分区 |
| `Dglab.EventModel` | 1：EventDefinition | 事件 schema，独立成模块以断开 Event 与 Module 的依赖 |
| `Dglab.Event` | 4：EventEngine、EventMapping、EventMath、EventRuntime | 事件引擎与事件映射 |
| `Dglab.Module` | 4：DataListener、Module、ModuleManager、PluginMeta | 数值管理与插件宿主 |
| `Dglab.Rule` | 2：Rule、RuleManager | 规则与规则图 |
| `Dglab.Wave` | 5：TagCatalog、TagRule、Wave、WaveImportExport、WaveLibrary | 波形库与标签 |
| `Dglab.Ble` | 8：BleDeviceManager、CivetBleController、CivetFrames、IOutputDevice、OpossumBleController、OpossumFrames、PawFrames、PawPrintsBleController | 蓝牙驱动，`Qt::Bluetooth` 为 PUBLIC 链接 |
| `Dglab.Device` | 2：DeviceValueBridge、OutputSafetyPolicy | 设备数值桥与下发安全策略 |
| `Dglab.Net` | 2：DglabRelayServer、IpSelector | 中转服务与网卡地址选择，`Qt::WebSockets` 为 PUBLIC 链接 |

共 41 个分区，其中 14 个是 Q_OBJECT 分区。模块间依赖边与分区名单见 [module-graph.json](module-graph.json)：`modules[]` 给模块名与分区，`edges[]` 给依赖（仅实现级依赖标 `kind: impl`），另有排除项、长期保留项与已知问题三个短块。

文件布局：

- `modules/<layer>/Dglab.<Layer>.cppm`：聚合接口单元，`export module Dglab.<Layer>;` 内只有 `export import :<Name>;`，消费方 `import Dglab.<层>;` 即取该层全部分区。
- `modules/<layer>/<Name>.cppm`：分区接口单元 `export module Dglab.<Layer>:<Name>;`。
- `src/<layer>/<Name>.cpp`：同名分区的实现单元，主模块实现单元 `module Dglab.<Layer>;` 加 `import :<Name>;`，不再 include 自己的接口。
- `include/<layer>/Dglab<Layer>Headers.hpp`：该模块的 GMF 头集合，每个模块一份。

留在模块外的结构：

- **Ui 层 16 个桥接类**：常规头 + 常规 TU，`Dglab.Ui` 不建立。含 AppBridge、EventBridge、LogBridge、NoticeBridge、ThemeManager、UpdateBridge、MarketBridge、ModuleBridge、ModuleBannerImageProvider 等。
- **`ModuleValue`**：`include/module/ModuleValue.h` 是常驻声明头；`src/module/ModuleValue.cpp` 宿主侧编入独立静态库 `dglab_module_value` 并由 `dglab_modules` 公开链接，插件侧由 `dgl_add_plugin` 单独编入，两边各自持有实现。
- **`RuleExpression`**：`include/rule/RuleExpression.hpp` 与 `src/rule/RuleExpression.cpp`，常规 TU。
- **门面头**：`DebugLog.h`、`LogExporter.h`、`UpdateManager.h`、`RuleGraph.h`、`Wave.h`、`WaveLibrary.h`、`EventMath.h`、`IOutputDevice.h`、`device/DglabDevice.h` 的包含者是 Ui 层头 / 源与测试。门面头内容是「GMF 头集合 include → `import Dglab.<层>;`」，任何模块单元的 GMF 都不 include 它。

桥接：

- **插件 C ABI 头**：`include/plugin/*.h` 与 `PluginExport.h` 是宿主与插件之间的二进制接口，插件由第三方独立编译，不随模块化改动。
- **宏**：`LOG_MODULE(...)` 只在 `include/core/DebugLog_macros.hpp` 定义（该头不含 include），`BEGIN_FIELD_MAP` / `FIELD` / `END_FIELD_MAP` 在 `AppConfig_utils.hpp`。宏不随模块导出，靠 `#include` 取得；模块实现单元在 GMF 里 include 它。
- **Qt 与第三方头**：nlohmann/json、miniz、qrcodegen 与 Qt 头都写在 `.cppm` 的 global module fragment 里 `#include`；本仓库不提供 `import Qt6.Core` 或 `import std`。
- **导出接口暴露外部类型**：导出声明里出现 Qt 或 nlohmann 类型时，消费方自行 include 同版本头文件。`include/core/DglabCoreHeaders.hpp` 是 `Dglab.Core` 的 GMF 头集合（含 `<nlohmann/json.hpp>`），任何 import `Dglab.Core` 的编译单元先 include 它再 import。
- **EventDefinition 的类型来源**：事件 schema 在 `Dglab.EventModel:EventDefinition` 分区；`Dglab.Event` 用 `export import Dglab.EventModel;` 转出，`Dglab.Module:PluginMeta` 直接 import 该模块。
- **GMF 头集合规则**（`scripts/check_module_gmf.py` 核对）：每个模块单元都要 include 自己模块的 `Dglab<Layer>Headers.hpp`（传递包含也算）；单元里 `import Dglab.X;` 就要能到达 `DglabXHeaders.hpp`；门面头不出现在任何模块单元的 GMF 里。脚本非 0 退出即违规，逐条打印文件与缺失的头；它是 `dglab_modules` 的构建依赖，三平台 CI 各有一道显式执行。

## 目录结构

```
DG-LAB-Client/
├── .github/workflows/          # CI/CD：Windows / Linux / macOS 构建与发布
├── assets/                     # 界面静态资源（图片、图标、官方波形数据）
├── cmake/                      # CMake 辅助脚本（模块 moc 接线、插件、Qt 部署）
├── config/                     # 默认配置：main / system / user 与 rules/、waves/（见 config/README.md）
├── docs/                       # 开发文档
├── include/                    # C++ 公共头文件，按 core / event / module / rule / wave / ble / device / net / plugin / ui 分层（见 include/README.md）
├── licenses/                   # 第三方许可证文本（LGPLv3）
├── modules/                    # C++20 模块接口单元（.cppm，见 modules/README.md）
├── packaging/                  # Linux / macOS 桌面快捷方式
├── plugins/                    # 动态库插件源码
├── python/                     # 可选 Python 资源目录（插件脚本随插件分发，宿主不内置脚本）
├── screenshot/                 # 文档用截图
├── src/                        # C++ 源文件，与 include/ 一一对应（见 src/README.md）
│   └── ui/qml/                 # QML 界面：MainWindow、pages/、home/、dialogs/、components/、style/
├── third_party/                # 第三方文件
├── CHANGELOG.md                # 更新日志
├── CMakeLists.txt              # 主构建脚本（配套 CMakePresets.json、cmake/）
├── CONTRIBUTING.md             # 贡献指南（配套 CodingStyle.md、CODE_OF_CONDUCT.md）
├── DGLABClient.qrc             # Qt 资源清单
├── LICENSE                     # 许可证（GPL-3.0-only）
├── NOTICE                      # 第三方组件声明
├── README.md                   # 仓库首页
└── main.cpp                    # 程序入口
```

## 界面层与配置层

- **QML 界面层**：`Dglab` QML 模块含主窗口、页面、组件与对话框；样式令牌集中在 `style/` 单例（间距 / 字号 / 断点 / 组件度量）与 C++ 的 `Theme` 单例（颜色，预设主题与自定义主 / 副色）。QML 不写信号处理器，交互由 C++ 的 `UiConnector` 按 `objectName` 集中连接，画布类手势是登记在案的例外。控件契约见 [src/ui/README.md](../src/ui/README.md)。
- **配置系统**：`MultiConfigManager` 管理多个 JSON 配置文件（main / user / system），支持优先级覆盖、文件监听式热重载与变更监听；配置项经 `ConfigValue<T>` 或 `ConfigObject<T>` 包装，提供类型安全访问与缓存。

## 数据流

数值到设备是一条单向链，层与层之间只经接口相连：

1. **入口**：插件（`IPlugin`）经宿主注入的 `DataListener` 接收外部推送；蓝牙输入设备由驱动把通知帧解析成数值。
2. **数值**：`ModuleManager` 按查询周期调度，变化时发 `value_changed`，写入自动钳制到数值声明的范围。
3. **计算**：规则引擎（`RuleManager` / `RuleGraph`）与事件引擎（`EventEngine` + `EventRuntime`）订阅数值变化，分别产出通道命令与每帧强度，两者都不反向依赖 UI。
4. **合并**：`DeviceController` 用 `ChannelOutputState` 取规则最近值与事件输出的较大值，按 `min(limit, safety)` 钳制，相同值不重复下发。
5. **安全策略**：合并结果不直接下发，先登记为目标值，由 `OutputSafetyPolicy` 按「端点 × 通道」推进后再出手——端点初次连接与断开重连后从 0 斜坡爬到目标值，正常变化受 `max_instant_delta` 限制（超阈值先阶跃一个阈值，再斜坡收敛），见下文「下发安全策略」。
6. **输出**：所有已连接设备同时收到命令——蓝牙 `IOutputDevice` 实现（郊狼 / 负鼠），或内置中转服务 `DglabRelayServer` 转给 DG-LAB APP。
7. **呈现**：`UiConnector` 按 `objectName` 把 QML 控件连到桥接对象。

`main.cpp` 是组合根：装配配置、日志、模块管理器、事件运行时、设备控制器与桥接对象，事件层因此不需要认识界面层。

**版本注意事项（NoticeBridge）**：升级后需要告知用户的变化走一套「只提示一次」的机制，载体是随 Qt 资源打包的 `assets/notices.json`。资源缺失、JSON 解析失败、字段类型不对都只记一条 WARN 并当作没有注意事项，不阻塞启动；「无内容」按关键字段判定（`notices` 为空数组，或条目缺 `level` / `title` / `body` 之一或为空）。结构只增不改，未知字段一律忽略。

## 配置系统

三个配置文件，优先级从低到高：

- `main.json`：主配置，优先级 0
- `system.json`：系统配置，优先级 1
- `user.json`：用户配置，优先级 2

高优先级的同路径配置项覆盖低优先级。`__priority` 字段定义该文件的优先级。配置文件缺失时从默认配置（`DefaultConfigs.cpp`）加载并在运行时生成；JSON 损坏、缺 `version` / `DGLABClient` 检查字段或端口越界时按损坏处理，保留上一份有效配置并记 WARN，不改写磁盘上的文件。`version` 与 `DGLABClient` 是检查字段，内容随意。`app.ui.theme` 存当前主题模式。配置相关问题见 [faq.md](faq.md#配置问题)。

```json
{
    "__priority": 0,
    "app": {
        "name": "DG-LAB-Client",
        "version": "1.0.0",
        "debug": false,
        "log": { "console_level": 0, "only_type_info": false, "ui_log_level": 0 },
        "ui": { "theme": "classic" }
    },
    "python": { "path": "python" },
    "rule": { "path": "./config/rules", "key": "rule" },
    "version": "1.0",
    "DGLABClient": "DG-LAB-Client"
}
```

**热重载**是「重读 + 通知」：三个文件各用 `QFileSystemWatcher` 监听文件与其所在目录，外部写入后去抖 300 ms，由同一个 `ConfigManager` 实例调 `reload()` 整体替换内存数据，再沿 listener 链下发（`notify_listeners` → 该配置对象的 `invalidate_cache()` + `notify_config_changed("main"/"system"/"user")`；每次通知还会带发「all」桶，`save_all()` / `reload_all()` 另发一次全量）。`app.devices.<MAC>.*` 与 `app.channels.<A|B>.*` 都是普通配置键，外部手改后约 0.4 s 生效。`DeviceController` 不自带 mtime 快照与轮询定时器，`limits_for()` 直接读配置，订阅「all」变更后比对并广播通道上限。`load()` 是幂等的首次加载，`AppConfig::reload_all()` 走 `reload()` 的真重读链路。

三条行为边界：

- **失败保留**：解析不合规时不动内存数据，记 WARN 并保留上一份有效配置，磁盘上的坏文件原样留在盘上。
- **自写抑制**：`save()` 记下写出的内容与时刻，紧随其后的监听事件读到相同内容即丢弃，避免「保存 → 重读 → 再通知」的循环。
- **删除后重建**：文件级 watch 在删除时会被 Qt 丢掉，目录级事件负责把文件与目录重新 `addPath` 回来。

**保存**另做一次三方合并，基准是最后一次从磁盘读到的内容（自身写盘不更新基准）：外部新增的键并入内存；内存新增的键必定保留（基准与磁盘都没有它，磁盘侧缺失不构成删除，`app.devices.<MAC>` 这类运行期创建的子树靠这条保留）；双方都改过的叶子保留应用值；只有「基准里存在且内存未改」的键才跟随磁盘删除；磁盘删除了内存也改过的键时保留内存值并记一条 WARN。外部整份覆盖文件后，0.3 s 去抖内的 `reload()` 会整体替换，删除照常生效。写盘后回读校验，磁盘确实拿到这份内容才记成已同步；写失败或内容不一致时 `save()` 返回 false 且不更新同步基准。

## 关键架构决策

- **主题与令牌**：默认 `classic`（DefaultConfigs、出厂 `config/user.json` 与 ThemeManager 回退值三处一致）。颜色只走 `Theme` 令牌，QML 不出现颜色字面量；令牌清单见 [theme.md](theme.md)。
- **插件侧车元数据**：展示元数据在 `<exe>/plugins/<dll 主干名>/plugin.json`（源码侧 `plugins/<name>/meta/`，经 `dgl_add_plugin(META_DIR ...)` 部署）。展示名与模块标识分离，`IPlugin::name()` 是模块标识，规则引用依赖它。侧车另含 `sdk`（所需 SDK 版本，缺失按不兼容处理）、`requires.paths`（所需外部程序与查找线索，驱动插件面板的路径输入框）与 `config`（配置默认值）。
- **SDK 版本门禁**：`DGLAB_SDK_VERSION` 与 `PLUGIN_API_VERSION` 都是三段语义版本，判定为 major 相等且 minor 不小于要求、patch 忽略（`dglab_version_compatible` / `dglab_sdk_satisfies`）。侧车 `sdk` 不满足时 `ModuleManager` 把插件置为 `Disabled` 并记录原因，启用被拒且不加载动态库；市场清单的 `sdk` 不兼容时卡片提示、安装前确认，安装后仍由本地门禁禁用。
- **插件配置**：每个插件一份 `<配置目录>/plugins/<插件id>.json`（扁平键值对象，`QSaveFile` 原子写）。`ModuleManager` 为每个插件建立独立 `IPluginHost` 代理：`app.` 前缀键仍走宿主 `AppConfig`，其余短键（`paths.game_dir`、`port` 等）读写该文件；写后由 `plugin_config_notify` 调 `IPlugin::on_config_changed(key)`。旧 `user.json` 中的插件键由插件首次读取时迁入。
- **事件模型**：声明在侧车 `events`，触发由宿主按「已注册数值 + compare」判定，映射存 `user.json`；事件只产出数值，走向与强度由规则决定；事件不落 `enabled`，只由级联决定；`dataType` 取 strength / percent / wave；无子选项事件用隐式子选项 id `default`。见 [reference.md](reference.md#事件声明与映射)。
- **通道上限**：`app.channels.<A|B>.{limit,safety}` 是通道级全局配置，首次读取从旧 per-plugin 值迁移一次；界面显示与下发都取 `min(limit, safety)`。
- **下发安全策略**：`OutputSafetyPolicy`（`Dglab.Device` 的分区 `:OutputSafetyPolicy`，纯计算、不依赖 Qt）按「端点 × 通道」维护下发状态，端点标识是 `ble:<归一化 MAC>` 或 `ws:app`。合并后的强度不再直接下发，而是登记为目标值，由 50 ms tick 的 `DeviceController::tick_output_safety()` 推进，`dispatch_channel_value()` 是唯一出口。端点初次连接、断开重连（蓝牙链路上下线、中转客户端数 0↔N）后一律从 0 斜坡爬到目标值，不论目标值多大都不瞬间到位；连上之后的正常变化在阈值内瞬时生效，超出 `max_instant_delta` 时先阶跃「阈值」再按 `ramp_step` 收敛——10 → 50 且阈值 20 时先到 30，再逐格升到 50。配置键 `app.channels.<A|B>.ramp.{enabled,reconnect_from_zero,limit_decrease,max_instant_delta,ramp_step,tick_ms}`，缺省 `true / true / true / 20 / 1 / 50`；`limit_decrease=false` 时下降不受阈值限制，`enabled=false` 时直通。定时器周期取两通道 `tick_ms` 的较大值。
- **规则图**：插件级规则图存 `config/rules/plugin_<插件标识>.json`，总图存 `config/rules/rules.json` 的 `graph` 字段；节点类型 `pluginOutput`（仅总图）与 `defaultOutput`（每插件图唯一，不可增删）；求值先插件图后总图；启用级联按 `channel:A/B` 与 `graph:top|plugin:<id>` 生效。见 [reference.md](reference.md#规则图)。
- **设备分发**：应用只做收集、处理与分发，向所有已连接设备同时下发，插件配置不选设备。蓝牙输出按「扫描入口 + 链路管理」两段组织：`CoyoteBleController` 只做发现与型号识别（按 MAC 去重），`BleDeviceManager` 按型号为每台设备创建驱动实例（郊狼 `CoyoteBleDevice` / 负鼠 `OpossumBleController`）并以 MAC 为键登记；任意数量可同时在线，断开只销毁该 MAC 的实例。每台设备的连接状态、电量、强度回执与波形进度都是实例自己的状态，界面读默认设备的一份只读快照。
- **连接状态口径**：蓝牙链路数加 App WebSocket 在线客户端数（`DglabRelayServer::client_count()` → `DeviceController::appClientCount`），任一连接即「已连接设备 ×N」。多台蓝牙设备同时在线时界面仍按 1 计，按台计数在设备管理页（`ble.connectedLinks` 给全部已连接设备）。
- **图标**：Font Awesome Free 7.3.1 两个字重入库加 `AppIcon` 组件；FA7 两字重共用族名，solid 图标要显式指定 `font.weight`（solid = Black）。
- **波形库**：官方波形是只读资源（`assets/waves/official_waves.json`），`Wave` 同时持有 `raw` 与两种协议的帧（`frames_v2` / `frames_v3`），`app.wave.protocol` 决定发送用哪套，缺帧拒发。见 [reference.md](reference.md#波形数据)。
- **波形导入导出**：JSON / `.pulse` / `.zip`（vendor miniz，读取支持 store 与 deflate，含路径穿越与大小上限拦截）。
- **波形标签**：标签库分两层，内置为代码常量，自定义存 `config/waves/tags.json`；官方波形的标签是用户侧叠加数据（`official_wave_tags` 段）。
- **输出设备接口**：`IOutputDevice` 抽象加 `47L1` 型号识别（未支持型号拒绝连接）与每通道输出目标 `app.output.<A|B>.target`；事件波形（`dataType=wave`）按设备实际写入帧数推进。设备实例由链路管理器动态注入 `DeviceController::attach_output()`，销毁时经 `detach_output()` 移出（另有 `QObject::destroyed` 兜底）。
- **默认设备与上下限**：评选在 `include/ble/BleDeviceManager.h` 的 `pick_default_device()`（用户覆盖 → 郊狼 > 负鼠 > 同类型先连接者），`DeviceController` 与 `ble` 快照共用同一份实现；上下限集中在 `limits_for(mac, channel)`。见 [features.md](features.md#默认设备)。

## 构建依赖

- **编译器**：按 C++23 编译，并要求支持 C++20 模块（GCC 14+、Clang 20+、MSVC 19.4+）。模块门槛由模块扫描与模块单元编译决定，不随语言标准变化，缘由见下文「C++20 模块」。
- **编码选项**：源码是 UTF-8 无 BOM，由于 cl 默认按 CP936 解码，因此 CMakeLists 对 MSVC 全局加 `/utf-8`。
- **CMake**：3.28 及以上（`CMAKE_CXX_SCAN_FOR_MODULES` 依赖扫描自 3.28 起覆盖各生成器）。
- **Qt 6**：**推荐使用 Qt 6.12.1**，Windows 平台仍然可以使用 Qt 6.9.3，但 **Linux 无法使用**，需切换至更高版本。Core、Gui、Network、Qml、Quick、QuickControls2、QuickDialogs2、WebSockets、Bluetooth、Widgets（系统托盘菜单）、Concurrent。
- **Python**（可选）：只用于打包第三方 Python 包（`PYTHON_PACKAGES_DIR`）。插件自带的 Python 脚本由宿主配置 `python.path` 指定的解释器执行，构建时不需要 Python。

| 平台 | 编译器 | 说明 |
| --- | --- | --- |
| Windows | MSVC 19.4+（14.4x 工具集） | VS 与 Ninja 两种生成器都可用 |
| Linux | LLVM Clang 20+ | GCC 14 有模块缺陷（gcc bug 118049，`conflicting global module declaration`） |
| macOS | Homebrew LLVM Clang | AppleClang 不支持：CMake 的模块扫描只认 Clang / GCC / MSVC 三个编译器 ID，`find_package(Qt6)` 时即报「compiler does not provide a way to discover the import graph dependencies」，CMakeLists 对此显式报错 |

macOS 构建单一架构（arm64）：clang 的 `-fmodule-output` 不能与多个 `-arch` 同用，通用二进制无法构建。

CI 的 Linux 任务装 `clang-20` 并设 `CC/CXX`，macOS 任务 `brew install llvm` 后把 `CC/CXX` 指向 `$(brew --prefix llvm)/bin/clang(++)`。CI 的 Windows 任务用 VS 生成器，Linux / macOS 任务用 Ninja。

第三方库：

- **[nlohmann/json](https://github.com/nlohmann/json)** 3.12.0：JSON 解析，单头文件在 `third_party/nlohmann/include/nlohmann/json.hpp`；CMake 配置期断言版本为 3.12.0，版本漂移在配置时报错（见 [third_party/nlohmann/README.md](../third_party/nlohmann/README.md)）。
- **[miniz](https://github.com/richgel999/miniz)** 3.0.2：zip 归档读写，单文件 amalgamation 在 `third_party/miniz/`，以 `add_library(miniz STATIC ...)` 单独编译（见 [third_party/miniz/README.md](../third_party/miniz/README.md)）。
- **[qrcodegen](https://github.com/nayuki/QR-Code-generator)**（master）：应用内生成配对二维码，C++ 实现在 `third_party/qrcodegen/`，许可声明内嵌于源文件头部。
- **[glm](https://github.com/g-truc/glm)** 1.0.1：UnityResolve-V3 的数学类型依赖，以 **git 子模块** 放在 `third_party/glm`，固定到 commit `0af55ccecd98d4e5a8d1fad7de25ba429d60e863`；新克隆或未初始化的检出需先 `git submodule update --init third_party/glm`，否则配置期报缺 glm 并 `FATAL_ERROR`。
- **UnityResolve-V3 的本地修改**：`third_party/UnityResolve/UnityResolve.hpp` 在 commit `5b3cba74` 之上有本地改动：
    - 删除 `explicit(false) operator const T()` 重载：MSVC 视其与 `operator T()` 同签名，报 C2373 / C2333。
    - `invoke_dyn_library` 的指针缓存加 `std::mutex`，key 由 `std::string_view` 改为 `std::string`。
    - 类型、类、字段、方法加载路径在解引用 `std::optional` 前判空；IL2CPP 方法地址为 0 时跳过该方法。
    - 静态字段读取统一走 `unity::field_static_get`（`src/plugin/UnitySDK.cpp` 的 `read_field`）。
    - Mono 侧 `mono_type_get_object` 按 `(MonoDomain*, MonoType*)` 两参调用，且只在 `UnityType::type()` 首次需要时创建（载入期不为全部类型建托管 Type）。
    - 线程归属按线程记录：Mono 的 `thread_attach` 对已附加线程（Unity 主线程）不接管，`thread_detach` 只释放本库附加的线程，并传入 `mono_thread_current()` 的句柄；IL2CPP 侧走 `il2cpp_thread_current` + `il2cpp_thread_detach`。
    - 字段 / 方法枚举循环对空指针跳过（含 `mono_class_get_methods` 返回尾项时的 `mono_method_signature(nullptr)`）。
    - 程序集名查找接受带或不带 `.dll` 后缀（Mono 的 image 名不带后缀，IL2CPP 带）。
    - `unload()` 一并清理类表。
    - 三处 `std::ranges::to<...>` 改为显式容器构造，兼容 Clang 20 搭配 Ubuntu 22.04 的 libstdc++ 12（尚无 C++23 `ranges::to`）。
    - `String::local()` 的 `wstring_convert` 在 Clang / GCC 下局部屏蔽弃用警告，保留原有跨平台转换语义。

四个组件均为 MIT，许可文本分别在其源码目录（`third_party/nlohmann/LICENSE.MIT`、`third_party/miniz/LICENSE`，qrcodegen 内嵌，glm 随子模块上游仓库自带）；Qt 的 LGPLv3 文本在 `licenses/LICENSE.LGPLv3`。完整清单见 [NOTICE.md](../NOTICE.md)。

## C++20 模块

项目以 C++23 编译，最低使用 GCC 14 / Clang 20 / MSVC 19.4。

构建开关：`CMakeLists.txt` 里 `set(CMAKE_CXX_SCAN_FOR_MODULES ON)`。打开后构建系统为每个模块单元先编出 IFC（二进制接口单元），引用方拿 IFC 编译。

**实现单元是主模块实现单元**：`src/<层>/<Name>.cpp` 开头写 `module Dglab.<层>;`，并 `import :<分区>;` 取本分区声明。VS 与 Ninja 生成器都按这一形态构建。

模块单元的三条约定：

- **只有接口单元进 `FILE_SET CXX_MODULES`**，实现单元是同目标的普通源文件。
- **Qt / 第三方 / 系统头写在 `module;` global module fragment 里 `#include`**。
- **GMF 里不出现 import**，门面头不进 GMF。

**Q_OBJECT 分区**：moc 不认模块，元对象代码由构建期 `Qt6::moc -i <Name>.cppm` 生成 `.inc`，并入同名分区的实现单元。

依赖环检查：`python scripts/check_module_cycles.py`（已接进 `dglab_check_module_gmf` 与三平台 CI，非 0 退出即违规）。CMake 的模块依赖图按提供者单元建边，`import Dglab.X;` 指向 X 的全部单元，两个模块的单元互相 import 即成环；出现该报错时合并强耦合分区，或把具体类型从接口签名挪走（参数改 `QObject*`，实现单元再 `qobject_cast` 还原）。

## 构建与运行

```bash
git clone --recurse-submodules https://github.com/CrimsonSeraph/DG-LAB-Client.git
cd DG-LAB-Client
mkdir build && cd build
cmake .. -DCMAKE_BUILD_TYPE=Release -DCMAKE_PREFIX_PATH=/path/to/qt
cmake --build . --config Release
```

- `-DPYTHON_PACKAGES_DIR=path/to/site-packages` 指定要打包的第三方 Python 包目录（可选，供 CI 使用）。
- 可执行文件在 `build/Release`（Windows）或 `build`（Linux / macOS）。`dglab_plugin_sdk` 共享库与可执行文件同级；`config/`（含 main / system / user 与 `rules/`、`waves/`）、`assets/`、`python/`（可选）在 Windows / Linux 上也与可执行文件同级，macOS bundle 里落 `Contents/Resources/`。Qt 运行时由构建后自动部署，`POST_BUILD` 与安装规则负责复制这些目录，运行期按资源根解析（见 [distribution.md](distribution.md#运行期路径解析)）。
- 安装包：`cpack`，产物在 `build/`（按平台的 .exe / .dmg / .deb 等）。

编译与运行的常见问题见 [faq.md](faq.md#编译与运行)。

## 单元测试

裸断言测试，由 `DGLAB_BUILD_TESTS` 控制，默认 OFF。测试程序落在构建目录的 `tests/` 下（多配置生成器再追加配置子目录，如 `build/tests/Release`），不在应用输出目录，也不在 `install()` 清单里。

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DCMAKE_PREFIX_PATH=/path/to/qt -DDGLAB_BUILD_TESTS=ON
cmake --build build --config Release
ctest -C Release --output-on-failure --test-dir build
```

17 个目标：`event_engine` / `rule_graph_eval` / `event_engine_module` / `event_merge` / `event_wave` / `opossum_frames` / `output_safety` / `device_link` / `paw_device` / `civet_device` / `input_link` / `model_recognition` / `wave_library` / `wave_import_export` / `wave_zip` / `wave_tag` / `config_reload`。未启用测试时 `ctest` 报 `No tests were found`。Windows 上加载 Qt DLL 所需的环境变量由 CMake 从 `Qt6::Core` 的导入位置推导后写进 `ctest` 环境。三个平台的 CI 都带 `-DDGLAB_BUILD_TESTS=ON` 构建并执行 `ctest`，测试失败即工作流失败。

## 插件构建

插件与应用是两条独立的构建线：每个插件自带 `plugins/<插件>/CMakeLists.txt`，由 `DGLAB_BUILD_PLUGINS` 控制，默认 OFF。OFF 时不进 `plugins/` 子目录，插件 `install()` 规则不存在，安装包里没有 `module/`；插件版本由 [distribution.md](distribution.md) 的插件线单独发布。

```bash
# 连宿主一起构建，插件动态库与侧车 POST_BUILD 复制到 <输出目录>/module/
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DCMAKE_PREFIX_PATH=/path/to/qt -DDGLAB_BUILD_PLUGINS=ON
cmake --build build --config Release

# 只编某一个插件（宿主不必整体编译）
cmake --build build --target dgl_gsi_plugin --config Release
```

- 新增插件目录不需要改根脚本：根 `CMakeLists.txt` 用 `file(GLOB ... CONFIGURE_DEPENDS)` 扫描 `plugins/*/CMakeLists.txt` 并 `add_subdirectory`。
- `dgl_add_plugin` 的路径基准：宿主侧公共源码与头（`src/module/ModuleValue.cpp`、`include/plugin`、`include/module`）用 `${PROJECT_SOURCE_DIR}` 解析；`META_DIR` 相对插件自身目录解析。
- `dglab_plugin_sdk` 与插件无关地随应用分发：插件动态库运行时绑定宿主进程里的那一份，插件 zip 不带 SDK。

## 自动化构建

GitHub Actions 在推送到 `main` 或创建 `v` 开头的标签时，于 Ubuntu、Windows、macOS 构建并打包：

- **Windows**：NSIS 安装程序（`.exe`）与 ZIP
- **macOS**：DMG 与 TGZ
- **Linux**：DEB、RPM 与 AppImage

产物在仓库 Actions 页面与 Releases 页面。

## 验收清单

提交前核对：

1. `cmake --build build --config Release` 0 error；带 `-DDGLAB_BUILD_TESTS=ON` 配置时 `ctest -C Release --test-dir build` 17/17 全绿。
2. 以 `QT_FORCE_STDERR_LOGGING=1 QT_ASSUME_STDERR_HAS_CONSOLE=1` 启动，`err.txt` 与 `out.txt` 均 0 字节。
3. 文档同步项已更新（接口、字段、objectName、节点表）。
4. 数据落盘位置正确（`user.json` 的 `app.channels.*`、`app.plugins.<模块>.events.*`、`config/rules/*.json`）。
5. `python scripts/check_module_gmf.py` 与 `python scripts/check_module_cycles.py` 返回 0。

## 开发约束

**QML 与布局**

- 位置器 / 布局（Column / Row / Grid / ColumnLayout…）的 `implicitWidth` / `implicitHeight` 只读，可写的是 Item / Rectangle。写错会让整个页面类型不可用、主界面加载失败，qmllint 不报。
- 位置器只有作为 `Flickable.contentHeight` 的来源时才可靠；读布局的 implicit 尺寸会得到 0 或时序不确定值。
- 布局内子项用 `Layout.*` 附加属性，位置器内子项必须用 `width: parent.width`；换容器时逐个核对。
- 导航是 C++ 驱动的：`AppBridge::Page` 加 `UiConnector::nav_bindings()` 的 objectName 映射；QML 导航按钮不写 onClicked，页内按钮可以写。
- 侧车 `banner` 有两种写法，判定只在 `ModuleBridge::bannerSource()` 里做一次（QML 不拼路径、不判 scheme）：绝对 http(s) URL 原样返回，由 `Image` 直接联网加载，不拼插件目录也不进提供器的 id 校验；纯文件名拼成 `image://modulebanner/<插件文件名>/<banner>`，由 `ModuleBannerImageProvider` 按 `<插件扫描目录>/<dll 主干名>/<banner>` 解析。空串、带路径分隔符的文件名、非 http(s) 的 URL 与读不到的文件都按无图处理，卡片与详情页保持空态。
