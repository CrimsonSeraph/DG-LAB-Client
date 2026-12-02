# 架构

DG-LAB-Client 是单体桌面应用，按层划分目录、依赖单向向下。本文说明分层、目录、数据流、已落地的架构决策与开发陷阱；功能与操作见 [features.md](features.md)，设备见 [devices.md](devices.md)。

## 项目定位

一个基于 Qt/QML 的 DG-LAB 桌面客户端。项目采用 C++20 编写，**应用自身托管 WebSocket 中转服务**（V3/V4）供 DG-LAB APP 扫码配对，无需 Node 或 Python 进程；同时支持郊狼 V3 蓝牙直连。实现了多级配置管理、模块化日志、波形库与可视化规则图（ComfyUI / UE 蓝图风格）等功能。版本号以 `config/main.json` 的 `app.version` 为唯一来源，构建时由 CMake 注入。

DG-LAB-Client 是一个为 DG-LAB（地牢实验室）设备设计的桌面客户端工具，核心目标是从外部程序（如游戏、传感器等）获取数据，经过可配置的规则引擎计算后，向 DG-LAB 的 WebSocket 服务或蓝牙设备发送强度调节、波形输出等指令。

项目采用 **C++20 + Qt6/QML** 实现，分为 `core`（配置/日志）、`module`（数值与插件）、`rule`（规则与规则图）、`wave`（波形）、`ble`（蓝牙）、`net`（WebSocket 中转）与 `ui`（界面桥接 + QML）七层，依赖单向。整体架构如下:

- **C++ 主程序**: 负责界面桥接、多级配置（main/system/user）、规则与规则图、波形库、日志系统与传输调度。
- **内置 WebSocket 中转服务**: 应用自身托管 DG-LAB 中转服务（V3 端口 9999 / V4 端口 9998），由 DG-LAB APP 扫码配对，应用直接下发强度/波形/清除指令并接收回传；配对二维码由内嵌 `qrcodegen` 生成，载荷按官方终端二维码协议拼成 `https://www.dungeon-lab.com/app-download.php#DGLAB-SOCKET#ws://<局域网 IP>:<V3 端口>/<终端 ID>`（恰好两个 `#`，SOCKET 地址后不带额外路径），缺少官网下载地址或 `DGLAB-SOCKET` 标签时 APP 无法识别。`Bridge.py` / `WebSocketCore.py` 已退出 WebSocket 链路，Python 不再是宿主依赖：游戏目录查找由插件 SDK 的 `dglab_find_game_dir` 承担，`python/` 目录只留给插件自带的脚本。
- **规则引擎**: 支持加载带占位符 `{}` 的 JSON 规则文件，动态填入参数（例如从外部数据模块接收的数值），生成最终命令。规则可指定通道（A/B）、模式（0~4）和值计算表达式（支持四则运算、括号）。
- **数据扩展机制（插件化）**: 通过动态库插件（`plugins/`）从不同外部源获取数据——仓库自带 CS2 GSI 与战争雷霆两个插件源码，插件**独立构建与分发**（app 安装包不含插件，由 `plugin-release.yml` 单独发布，详见 [distribution.md](distribution.md)），主程序仅负责扫描 `<程序目录>/plugins/`、接收数值序列并按规则处理，不关心数据具体含义。

## 界面层与配置层

- **QML 界面层** `Dglab` QML 模块包含主窗口、页面、组件与对话框，样式令牌集中在 `style/` 单例（间距/字号/断点/组件度量）与 C++ 的 `Theme` 单例（颜色，支持 17 套预设与自定义主/副色，令牌与对比度说明见 [docs/theme.md](theme.md)）；QML 默认不写信号处理器，交互由 C++ 的 `UiConnector` 按 `objectName` 集中连接（画布类手势为登记在案的例外）。详见 [src/ui/README.md](../src/ui/README.md)。

- **配置系统** 采用 `MultiConfigManager` 管理多个 JSON 配置文件（main/user/system），支持优先级覆盖、文件监听式热重载（真重读 + 既有一致性通知链）、配置变更监听。配置项通过 `ConfigValue<T>` 或 `ConfigObject<T>` 包装，提供类型安全访问和缓存。

## 目录结构

```
DG-LAB-Client/
├── .github/workflows/          # CI/CD：Windows / Linux / macOS 构建与发布
├── assets/                     # 界面静态资源（图片、图标）
├── cmake/                      # CMake 辅助脚本（Qt 部署）
├── config/                     # 默认配置：main / system / user 与 rules/（见 config/README.md）
├── docs/                       # 开发文档（主题令牌、预设配色与对比度）
├── include/                    # C++ 公共头文件，按 core / rule / module / wave / ble / net / plugin / ui 分层（见 include/README.md）
├── licenses/                   # 第三方许可证文本（LGPLv3）
├── modules/                    # C++20 模块接口单元（.cppm）：modules/<layer>/<Name>.cppm，实现单元仍在 src/<layer>/
├── packaging/                  # Linux/macOS 桌面快捷
├── plugins/                    # 动态库插件源码：gsi、warthunder（各自带 CMakeLists，默认不随 app 构建，见 plugins/README.md）
├── python/                     # 可选 Python 资源目录（插件脚本随插件分发，宿主不内置脚本）
├── screenshot/                 # 文档用截图（pages：当前界面四页）
├── src/                        # C++ 源文件，与 include/ 一一对应（见 src/README.md）
│   └── ui/qml/                 # QML 界面：MainWindow、pages/、home/、dialogs/、components/、style/
├── third_party/miniz/          # 内嵌 zip 归档读写库（MIT，单文件 amalgamation）
├── third_party/qrcodegen/      # 内嵌二维码生成库（MIT）
├── CHANGELOG.md                # 更新日志
├── CMakeLists.txt              # 主构建脚本（配套 CMakePresets.json、qt.cmake、cmake/）
├── CONTRIBUTING.md             # 贡献指南（配套 CodingStyle.md、CODE_OF_CONDUCT.md）
├── DGLABClient.qrc             # Qt 资源清单
├── LICENSE                     # 许可证（GPL-3.0-only）
├── NOTICE                      # 第三方组件声明
├── README.md                   # 本文件
└── main.cpp                    # 程序入口
```

## 术语：插件与数值模块

仓库里 **插件（plugin）** 与 **数值模块（module）** 是两件事，名字相近但不是同义词：

| 维度 | 插件（plugin） | 数值模块（module） |
| --- | --- | --- |
| 是什么 | 动态库扩展，实现 `IPlugin` 契约，由 `QLibrary` 在运行时加载 | 规则与事件引擎订阅的命名数值通道（如 `cs2`、`paw_430C`、`civet_430C`） |
| 源码位置 | `plugins/<name>/`（各自带 `CMakeLists.txt` 与 `meta/plugin.json`） | `include/module/` 与 `src/module/`；C++20 模块迁移完成后并入 `Dglab.Module` |
| 契约头 / 接口 | `include/plugin/`：`IPlugin.h`、`PluginHost.h`、`plugin_export.h`、`PluginMeta.h`、`PathFinder.h`、`PythonRunner.h` | `include/module/`：`ModuleValue.h`、`Module.h`、`ModuleManager.h`、`DataListener.h` |
| 二进制形态 | `dglab_plugin_sdk` 共享库只导出 C ABI；插件动态库落在 `<程序目录>/plugins/`（运行期目录已硬切到 `plugins/`，不回退旧目录） | 编进宿主可执行文件（`ModuleManager` 等），没有独立二进制 |
| 数值来源 | 插件只是数值的提供方之一 | 来源可以是插件，也可以是**内置蓝牙设备**：`src/device/DeviceValueBridge.cpp` 用 `ModuleManager::register_module_values` 注册 `paw_` / `civet_` 数值 |

**一句话规则**：新代码里「插件」只能用 plugin 相关标识（`plugin/`、`plugins/`、`DGLAB_BUILD_PLUGINS`、`dgl_*_plugin`），「数值模块」只能用 module 相关标识（`module/`、`ModuleValue`、`ModuleManager`、`Dglab.Module`），两者不得互相借用命名。

`PluginMeta.h` 的归位就是按这条做的：它是插件侧车 `plugin.json` 的解析结果，属于 **plugin** 侧，因此从 `include/module/` 移到 `include/plugin/`（包含者改成路径限定的 `#include "plugin/PluginMeta.h"`）。迁移登记里 `Dglab.Module:PluginMeta` 分区仍然存在——实现单元是 `src/module/PluginMeta.cpp`，只是它的接口头放在 plugin/ 下。

## 模块与分区

**阶段 12：彻底消除模块依赖环**——三组「同一模块内两个分区互相调用」的强耦合分区各自合并为一个分区：`BleDeviceManager` ⇄ `CoyoteBleController` 并为 `:BleDeviceManager`（同时容纳 `CoyoteBleDevice`）、`EventMapping` ⇄ `EventConflict` 并为 `:EventMapping`、`RuleManager` ⇄ `RuleGraph` 并为 `:RuleManager`。合并零语义改动：类、信号、函数签名一律不动，被并入分区的声明整体搬进保留分区的接口单元并**保持 export**，两个实现单元同时并成一个 `.cpp`（同一分区放两个实现单元时，两者都要 `import :<分区>` 才能看到声明，CMake 的模块图里就出现 impl⇄impl 边，环只是换个位置）。分区总数 **42 → 39**（Core 12 / EventModel 1 / Event 4 / Module 4 / Rule 2 / Wave 5 / Ble 8 / Device 1 / Net 2），Q_OBJECT 分区 **15 → 14**（Ble 6 → 5：`moc_CoyoteBleController.inc` 并入 `moc_BleDeviceManager.inc`，一次 `moc -i` 为一个接口单元里 3 个 Q_OBJECT 类生成元对象）。`python scripts/check_module_cycles.py` 返回 0，`DGLAB_STRICT_MODULE_CYCLES` 默认改为 **ON**（环回归直接构建失败）。**Ninja 生成器当时仍不可用，但原因不再是环**（这条已清零：把实现单元改写成主模块实现单元即可，见迁移遗留清单第 13 条）。以下为阶段 11 及更早的历史记录：

**阶段 11：迁移收尾完成**——模块化落定为「核心半边进模块、界面半边保持常规头」的最终形态。进模块的 9 个模块共 **42 个分区**（Core 12 / Event 5 / EventModel 1 / Module 4 / Rule 3 / Wave 5 / Ble 9 / Device 1 / Net 2），其中 **15 个 Q_OBJECT 分区（Core 1：UpdateManager；Event 1：EventRuntime；Module 2：ModuleManager / DataListener；Rule 1：RuleManager；Wave 1：WaveLibrary；Ble 6：IOutputDevice / CoyoteBleController / OpossumBleController / PawPrintsBleController / CivetBleController / BleDeviceManager；Device 1：DeviceValueBridge；Net 2：DglabRelayServer / IpSelector）**，各用一次 `dglab_add_module_moc`（moc 产物 15 个 .inc，与 Q_OBJECT 分区数一致）。不进模块的有三类：**Ui 层整层**（MSVC C1001，permanent）、**ModuleValue 永久桥接**（要随插件编译）、**RuleExpression 的 QJSEngine 求值**（MSVC C1001，permanent）。本轮还做了三件收尾：台账定稿（debt 全部清零，剩 11 条 permanent）、构建期两道防线（编译器门槛 + `scripts/check_module_gmf.py` 挂到 `dglab_modules` 依赖与三平台 CI）、宿主包含路径收窄（删掉 `include/net`、`include/device`）。以下为阶段 10 及更早的历史记录：

**阶段 10：Ui 层不迁入模块（MSVC 19.52 编译器阻断，permanent）**——`include/ui/` 的 16 个头与 `src/ui/` 的 16 个常规 TU **保持原样**，不建 `Dglab.Ui`。原因不是设计取舍，而是编译器崩溃：把 Ui 的 Q_OBJECT 类作为模块接口单元导出时，MSVC 19.52 报 `error C1001: Internal compiler error`（`module/utilities.h:51`，报错位置指向 `.cppm` 的 EOF，具误导性），且命中集合会随类内容扩张（至少 9 个类复现）。另一个结构性死结是：Ui 的类在声明里引用其它模块类型（`EventRuntime*`、`UpdateManager*`、`LogLevel`），而「re-export 头不能含 import」与「模块 GMF 不能含 import」互相矛盾，Ui 层不存在无 import 的 re-export 形态。**本条为 permanent，阶段 11 不得清零**，只在 MSVC 主版本升级后复测。详见下方「迁移遗留清单」的分类台账。已迁模块仍为 9 个（Core 12 / Event 5 / EventModel 1 / Module 4 / Rule 3 / Wave 5 / Ble 9 / Device 1 / Net 2 个分区）。以下为阶段 9 及更早的历史记录：

**阶段 9：Device 与 Net 已迁移**——`Dglab.Device`（1 分区：DeviceValueBridge，Q_OBJECT）与 `Dglab.Net`（2 分区：DglabRelayServer、IpSelector，都是 Q_OBJECT）进模块，共 3 次 `dglab_add_module_moc`。Device 的声明直接用到 Ble/Event 类型（`PawPrintsBleController*`、`EventRuntime*`、`EventDefinition`、`ModuleValue`），因此接口 import `Dglab.Ble` + `Dglab.Event`；Net 的声明里出现 `QWebSocket*` / `QWebSocketServer*`，所以 **Qt::WebSockets 提为 PUBLIC**，Qt WebSockets 头进入 Net 的 GMF 头集合。三个头（`include/device/DeviceValueBridge.h`、`include/net/{DglabRelayServer,IpSelector}.h`）的包含者全是 .cpp/测试，因此直接删除、不留门面；未迁移头里的 3 条前向声明（`class DglabRelayServer; class IpSelector;` 等）一并清掉。已迁模块共 15 个（Core 12 / Event 6 / EventModel 1 / Module 4 / Rule 3 / Wave 5 / Ble 9 / Device 1 / Net 2 个分区）。以下为阶段 8 及更早的历史记录：

**阶段 8：Ble 层已迁移**——蓝牙层 9 个分区（CivetFrames、OpossumFrames、PawFrames、IOutputDevice、CoyoteBleController、OpossumBleController、PawPrintsBleController、CivetBleController、BleDeviceManager）进模块 `Dglab.Ble`，其中 **6 个是 Q_OBJECT**（IOutputDevice / 4 个控制器 / BleDeviceManager），共 6 次 `dglab_add_module_moc`；Qt Bluetooth 类型出现在声明里，`dglab_modules` 的 **Qt::Bluetooth 是 PUBLIC**。接口级零外部模块依赖，只有实现单元 import `Dglab.Core`。为断开 BleDeviceManager ↔ CoyoteBleController/OpossumBleController 的接口环，把两个只在本类里用的私有辅助 `watch_coyote` / `watch_opossum`（各两条 `connect`）按调用点内联，类成员与信号签名未变。已迁模块共 13 个（Core 12 / Event 6 / EventModel 1 / Module 4 / Rule 3 / Wave 5 / Ble 9 个分区）。以下为阶段 7 及更早的历史记录：

**阶段 7：Wave 层已迁移**——波形层 5 个分区（Wave、TagCatalog、TagRule、WaveImportExport、WaveLibrary）进模块 `Dglab.Wave`，WaveLibrary 是第六个 Q_OBJECT 分区；**接口级零外部模块依赖**（不 import Core/Module/Rule/EventModel），只有实现单元 `WaveLibrary.cpp` import `Dglab.Core` 取 AppConfig，miniz（`<miniz.h>`）只出现在实现单元 `WaveImportExport.cpp` 的 GMF 里。已迁模块共 12 个（Core 12 / Event 6 / EventModel 1 / Module 4 / Rule 3 / Wave 5 个分区）。以下为阶段 6 及更早的历史记录：

**阶段 6：Rule 层已迁移**——规则层 3 个分区（Rule、RuleGraph、RuleManager）进模块 `Dglab.Rule`，RuleManager 是第五个 Q_OBJECT 分区。迁完后 **EventRuleBridge 已删除**：EventRuntime 的实现单元直接 `import Dglab.Rule;` 调 `RuleManager::instance()`；`dglab_modules` 的过渡包含路径也清掉了 `include/rule`。已迁模块共 11 个：Core 12 个分区、Event 6 个、EventModel 1 个、Module 4 个、Rule 3 个。一个额外发现：`<QJSEngine>` 不能进模块单元的 GMF（MSVC 19.52 在 IFC 收尾阶段 `error C1001`），规则表达式求值因此抽到常规 TU `src/rule/RuleExpression.cpp`。已迁移的分区由聚合单元 `modules/<层>/Dglab.<层>.cppm` 汇总、由静态库 `dglab_modules`（`FILE_SET CXX_MODULES`）承载；其它层仍是 `.h`/`.hpp` + `.cpp`，通过门面头（见下方「桥接路径」）继续使用模块里的类型。

模块一层一个，层内一个类一个分区，接口单元按层汇总：

| 模块 | 层目录 | 分区数 | 已迁移 | 分区 |
| --- | --- | --- | --- | --- |
| `Dglab.Core` | `src/core` | 12 | 12 | AppConfig\*、AppConfigUtils\*、ConfigManager\*、MultiConfigManager\*、ConfigStructs\*、DefaultConfigs\*、Console\*、DebugLog\*、DebugLogUtils\*、LogExporter\*、ProcessChecker\*、UpdateManager\* |
| `Dglab.EventModel` | `src/event` | 1 | 1 | EventDefinition\*（事件 schema：比较方式、触发条件、子选项、事件声明与三个解析函数；独立模块，供 `Dglab.Module` 与 `Dglab.Event` 共同依赖） |
| `Dglab.Event` | `src/event` | 4 | 4 | EventMapping\*（含「设为」互斥检测）、EventMath\*、EventEngine\*、EventRuntime\*（Q_OBJECT）；事件 schema 由 `Dglab.EventModel` 转发导出（`export import Dglab.EventModel;`），`import Dglab.Event` 仍能拿到完整事件 API |
| `Dglab.Module` | `src/module` | 4 | 4 | Module\*、PluginMeta\*、DataListener\*（Q_OBJECT）、ModuleManager\*（Q_OBJECT）；**ModuleValue = 永久桥接**（普通头 + 常规 TU，随插件一起编译，不迁） |
| `Dglab.Rule` | `src/rule` | 2 | 2 | Rule\*、RuleManager\*（Q_OBJECT；规则图模型 `RuleGraph` / `GraphNode` / `GraphDependency` 的声明在同一分区里）；表达式求值（QJSEngine）留在常规 TU `src/rule/RuleExpression.cpp` |
| `Dglab.Wave` | `src/wave` | 5 | 5 | Wave\*、TagCatalog\*、TagRule\*、WaveImportExport\*、WaveLibrary\*（Q_OBJECT）；miniz 只在实现单元 |
| `Dglab.Ble` | `src/ble` | 8 | 8 | CivetFrames\*、OpossumFrames\*、PawFrames\*、IOutputDevice\*（Q_OBJECT）、OpossumBleController\*（Q_OBJECT）、PawPrintsBleController\*（Q_OBJECT）、CivetBleController\*（Q_OBJECT）、BleDeviceManager\*（Q_OBJECT；`CoyoteBleController` 与 `CoyoteBleDevice` 的声明在同一分区里） |
| `Dglab.Device` | `src/device` | 1 | 1 | DeviceValueBridge\*（Q_OBJECT） |
| `Dglab.Net` | `src/net` | 2 | 2 | DglabRelayServer\*（Q_OBJECT）、IpSelector\*（Q_OBJECT） |
| `Dglab.Ui` | `src/ui` | 16 | **excluded** | 16 个桥接类保持头文件 + 常规 TU：ThemeManager、AppBridge、UiConnector、TrayController、DeviceController、HomeBridge、ModuleBridge、MarketBridge、ModuleBannerImageProvider、WaveBridge、QrImageProvider、RuleGraphBridge、LogBridge、EventBridge、UpdateBridge、NoticeBridge。**不迁入模块**：MSVC 19.52 的 C1001（分类台账第 8 条，permanent） |

### 最终形态总结（阶段 11）

| 层 | 形态 | 说明 |
| --- | --- | --- |
| Core（12 分区） | **模块** `Dglab.Core` | 含 2 个 Q_OBJECT（UpdateManager 及 Console/DebugLog 等）；GMF 集合 `include/core/DglabCoreHeaders.hpp` |
| Event（4）+ EventModel（1） | **模块** `Dglab.Event` / `Dglab.EventModel` | EventRuntime 是 Q_OBJECT；schema 单独成模块以断开与 Module 的环 |
| Module（4） | **模块** `Dglab.Module` | ModuleManager / DataListener 是 Q_OBJECT；`ModuleValue` 留作**永久桥接** |
| Rule（2） | **模块** `Dglab.Rule` | RuleManager 是 Q_OBJECT；`RuleExpression`（QJSEngine）留在常规 TU |
| Wave（5） | **模块** `Dglab.Wave` | WaveLibrary 是 Q_OBJECT；两个门面头因 Ui 层永不解除而永久保留 |
| Ble（8） | **模块** `Dglab.Ble` | 5 个 Q_OBJECT；`Qt::Bluetooth` PUBLIC |
| Device（1）/ Net（2） | **模块** `Dglab.Device` / `Dglab.Net` | 3 个 Q_OBJECT；`Qt::WebSockets` PUBLIC |
| Ui（16） | **常规头 + TU** | MSVC C1001（permanent），`Dglab.Ui` 标 excluded |

不可迁的三种边界（都记为 permanent，阶段 11 之后也不应再尝试）：`ModuleValue`（插件契约要它随插件编译）、`RuleExpression`（`<QJSEngine>` 进模块 GMF 崩 C1001）、Ui 层（Q_OBJECT 桥接类作为模块接口单元崩 C1001，且 re-export 形态受 import 规则限制不成立）。

\* 为已迁移分区（`status = migrated`、`phase = 1|2`）：接口单元在 `modules/core/DebugLog.cppm` 这一类文件里，实现单元是同名 `.cpp`，原来的 `include/core/*.h` 已删除（`DebugLog.h` 例外，见「桥接路径」）。其余分区的 `status` 仍是 `planned`。

**文件布局规则**

- `modules/<layer>/Dglab.<Layer>.cppm`：接口单元 `export module Dglab.<Layer>;`，内部只有 `export import :<Name>;` 把本层分区汇总出去——消费方只需 `import Dglab.<层>;`（例如 `import Dglab.Ble;` 就拿到该层全部分区）。
- `modules/<layer>/<Name>.cppm`：分区接口单元 `export module Dglab.<Layer>:<Name>;`。
- `src/<layer>/<Name>.cpp`：同名分区的实现单元 `module Dglab.<Layer>:<Name>;`，不再 `#include` 自己的接口。
- 一个分区迁完之后删掉 `include/<layer>/<Name>.h`；`_impl.hpp`（模板与内联实现）与 `_utils.hpp`（辅助模板）并入该分区的接口单元，不再单独存在。**阶段 1 已按此删除 `include/core/Console.h`、`include/core/ProcessChecker.h`、`include/core/DebugLog_utils.hpp`；`include/core/DebugLog.h` 降级为门面头；Ui 层永久不迁入模块（阶段 10），它的最后消费者是 Ui 头与测试，因此这类门面头按台账判据为 **permanent**，不再计划清除。**

**桥接路径**（哪些东西不迁）

- **插件 C ABI 头文件永久保留**：`include/plugin/*.h` 与 `plugin_export.h` 是宿主与插件之间的二进制接口，插件由第三方独立编译，不随模块化改动。
- **门面头（facade header）兜住未迁移的代码**：`include/core/DebugLog.h` 现在只有三步——`#include "DglabCoreHeaders.hpp"`（GMF 头集合）、`import Dglab.Core;`、`#include "DebugLog_macros.hpp"`。44 个仍以 `#include "DebugLog.h"` 使用日志的头/源文件（`AppConfig.h` 链、`LogBridge.h`、各层 `.cpp`）因此一行都不用改。门面头**绝不能**被模块的 GMF include（GMF 内不允许出现 `import`）。
- **GMF 头集合每个模块一份**：`include/core/DglabCoreHeaders.hpp` 是 Dglab.Core 的、`include/event/DglabEventHeaders.hpp` 是 Dglab.Event 的 GMF 头集合唯一来源（只有 include 段、不含 import），该模块的单元与门面头都 include 对应那一份；新增分区要用的 GMF 头加到本模块那一份里，不要另抄。同时 import 两个模块的编译单元把两份都 include（顺序：两份都就位，再 import）。
- **EventDefinition 是「根分区 re-export」的例外**：它的类型仍定义在普通头 `include/event/EventDefinition.h`（全局模块），`modules/event/EventDefinition.cppm` 只写 `export using ::…`，实现 `src/event/EventDefinition.cpp` 也仍是常规 TU。原因是未迁移的 `include/plugin/PluginMeta.h` 与 `include/device/DeviceValueBridge.h` 按值持有这些类型，而 PluginMeta.h 又会经 `include/module/ModuleManager.h` 进入 EventEngine / EventRuntime 实现单元的 GMF——GMF 里不允许出现 import，所以这一层不能做成门面头。对应的取舍是：`include/event/EventMath.h` 保持门面头（只有未迁移的 `include/ui/DeviceController.h` 用），另外 `include/event/{EventMapping,EventConflict,EventEngine,EventRuntime}.h` 已删除（包含者都是 .cpp）。
- **~~规则层取数桥~~（已在阶段 6 清零）**：EventRuntime 现在作为实现单元直接 `import Dglab.Rule;`；原 `EventRuleBridge` 两文件已删除。另外规则表达式求值（`<QJSEngine>`）单独留在常规 TU `src/rule/RuleExpression.cpp`——它进模块单元的 GMF 会让 MSVC 19.52 崩在 IFC 收尾（`error C1001`）。
- **宏只有一处定义**：`include/core/DebugLog_macros.hpp` 只放 `LOG_MODULE(...)`、不含任何 include，因此模块实现单元可以在 GMF 里 include 它（GMF 允许 `#include`，宏在模块 purview 里依然可见），门面头也只是 include 它。**不要在模块单元里手工展开宏体**——那会让日志判定出现第二份真相。
- **宏不随模块导出，但要能在模块单元里用**：宏仍靠 `#include` 取得——`LOG_MODULE(...)` 走 `include/core/DebugLog_macros.hpp`（模块实现单元在 GMF 里 include 它），`BEGIN_FIELD_MAP` / `FIELD` / `END_FIELD_MAP` 走 `AppConfig_utils.hpp`（该头因此保留）。
- **moc / Q_OBJECT 已通过闸门**（`gate.status = passed`，实测 Qt 6.9.3 + MSVC 19.52 + CMake 4.3.2）：Q_OBJECT 类可以作为分区导出，一个分区一对单元——`<Name>.cppm` 只放声明，`<Name>.cpp` 放成员定义并在末尾 `#include "moc_<Name>.inc"`（`moc -i` 的原始输出）。实现单元必须在 `module` 声明后显式 `import :<Name>;`，GMF 里必须先 include `<QObject>`、`<QtCore/qmetatype.h>`、`<QtCore/qtmochelpers.h>`、`<QtCore/qxptype_traits.h>`、`<memory>`，接口单元与实现单元都要写进同一个 `FILE_SET CXX_MODULES`。硬规则与失败模式见 [build.md](build.md) 的「常见错误（C++20 模块）」与「新增一个带 moc 的分区」；不可迁的边界见下方「迁移遗留清单」。落地封装是 `cmake/Modules.cmake` 的 `dglab_add_module_moc(<目标> <接口单元> <生成的 .inc>)`：它跑 `Qt6::moc -i`、建依赖目标、把构建目录推进包含路径，并对接口单元设 `SKIP_AUTOMOC`（否则目标级 `CMAKE_AUTOMOC` 会报 `AutoMoc error`）。首个使用者是 `Dglab.Core:UpdateManager`。新增步骤见 [build.md](build.md) 的「新增一个带 moc 的分区」。
- **第三方不动**：nlohmann/json、miniz、qrcodegen 仍按现有 include / 静态库方式使用，Qt 头同理，全部写在 `.cppm` 的 global module fragment 里。

**阶段 1 实测到的四条 MSVC 约束**（Qt 6.9.3 + MSVC 19.52 + CMake 4.3.2，均为踩到后修正过）：

1. **GMF 里的头会随 BMI 一起到消费方**：若某个头在 `import` 之后才被文本包含，同一份声明会被算成两个实体，报出 `QTextStream` / `QCborTag` / `std::_Stop_callback_base` 这类「重定义」。**硬规则：任何 import Dglab.Core 的编译单元（含 Dglab.Core 自己的实现单元、含其它模块的单元）都必须在本模块的 GMF 头集合 `include/core/DglabCoreHeaders.hpp` 就位之后再 import。** 门面头就是 `#include "DglabCoreHeaders.hpp"` → `import Dglab.Core;` → `#include "DebugLog_macros.hpp"` 这个顺序。
2. **接口单元里的 `thread_local` 不能留**：它会被实例化进每个 import 本模块的 TU，而 MSVC 不为这些 TU 拉入 `__tlregdtor`，链接期 `LNK2001`。做法：带线程局部状态的辅助函数改为在实现单元定义——`DebugLogUtils.cpp` 承载 `should_log_once` 的去重表。
3. **模块实现单元里拿不到宏**：宏不随模块导出，`LOG_MODULE` 要在 GMF 里 `#include "core/DebugLog_macros.hpp"` 才拿得到（`Console.cpp` 即此用法）；手工展开宏体会让日志判定逻辑出现第二份真相。
4. **`<windows.h>` 只进实现单元的 GMF**（`Console.cpp`、`DebugLog.cpp`）：实现单元不产出 BMI，宏与类型不外溢；接口单元只用 `#ifdef _WIN32` 保持同一套条件成员声明，`<iostream>` 同理。

模块与分区清单、模块间依赖边落在 [module-graph.json](module-graph.json)，它只做速查：`modules[]` 给模块名与分区名单，`edges[]` 给模块间依赖（仅实现级依赖标 `kind: impl`），另有 `excluded` / `permanent` / `knownIssues` 三个短块。桥接清单、判据与历史细节见本节正文与下方「迁移遗留清单」。构建侧的门槛与开关见 [build.md](build.md) 的「C++20 模块」。

### 迁移遗留清单（阶段性债）

模块化迁移为了「先让边界立起来、再逐层收口」，中间产生了一批临时结构。它们**不是**目标形态，全部记在这里，避免后续阶段（尤其阶段 11 收尾）漏项。**阶段 11 收尾时必须全部清零**，清零判据写在每一条后面，都可用一条命令核对。

> 阶段编号沿用本节的迁移顺序：0 门槛 / 1–2 Core 基础 / 3 UpdateManager / 4 Event / 5 Module / 6 Rule / 7 Wave / 8 Ble / 9 Device / 10 Net + Ui / 11 收尾清理。若后续调整顺序，以 [module-graph.json](module-graph.json) 的 `modules[]` 次序为准。

| # | 遗留项 | 现状 | 为什么这么绕 | 解除条件（阶段） | 清零判据 |
| --- | --- | --- | --- | --- | --- |
| 1 | 7 个门面头 | 头文件里只有三行：GMF 头集合 → `import Dglab.<层>;` →（必要时）宏头 | 未迁移的头/源仍以 `#include "<层>/<Name>.h"` 取类型；宏不随模块导出，也只能靠头 | 见下方逐条 | `grep -rln '^import ' include/` 输出为空 |
| 2 | ~~`EventDefinition` 的 re-export 形态~~ **已清零（阶段 5）** | 事件 schema 已独立成模块 `Dglab.EventModel`（`modules/eventmodel/{Dglab.EventModel,EventDefinition}.cppm` + `src/event/EventDefinition.cpp` 实现单元）：原来的 `include/event/EventDefinition.h` 普通头、`Dglab.Event:EventDefinition` 分区与 `export using` 形态都已删除。`Dglab.Module:PluginMeta` 直接 `import Dglab.EventModel;` 取类型，`Dglab.Event` 用 `export import Dglab.EventModel;` 保持「import Dglab.Event 就能拿到事件 schema」 | 为什么当初这么绕：`PluginMeta.h` 按值持有 `std::vector<EventDefinition>`，而它要经 `ModuleManager.h` 进模块单元的 GMF（GMF 不允许 import），所以 schema 只能留在全局模块 | 阶段 5 已完成 | `ls include/event/` 不再有 `EventDefinition.h`（已满足） |
| 3 | ~~规则层取数桥 `include/event/EventRuleBridge.hpp` + `src/event/EventRuleBridge.cpp`~~ **已清零（阶段 6）** | 两个文件已删除；`src/event/EventRuntime.cpp` 作为实现单元直接 `import Dglab.Rule;` 并调用 `RuleManager::instance().get_cascade_enabled_events()` / `RuleManager::cascade_changed`，行为与原桥一致 | 为什么当初这么绕：`RuleManager.h` 是含 import 的门面，不能进模块单元的 GMF | 阶段 6 已完成 | 两个文件不存在、`grep -rn rule_cascade_enabled_events` 为空（已满足） |
| 4 | ~~`include/plugin/PluginMeta.h` 的位置~~ **已清零（阶段 5）** | 该头已删除，`PluginMeta` 只作为 `Dglab.Module:PluginMeta` 分区存在（`modules/module/PluginMeta.cppm` + `src/module/PluginMeta.cpp`）。`include/plugin/` 现在只剩真正的插件契约：`IPlugin.h`、`PluginHost.h`、`PathFinder.h`、`PythonRunner.h`、`plugin_export.h` | 为什么当初这么绕：宿主专用的侧车元数据被放在插件 SDK 的 PUBLIC 包含目录里，沿用旧的「模块/插件」混称 | 阶段 5 已完成 | `ls include/plugin/` 不含 `PluginMeta.h`（已满足） |
| 5 | `dglab_modules` 的过渡包含路径 | `target_include_directories(dglab_modules PUBLIC …)` 现只剩 3 条：`include/module`（永久桥接 `ModuleValue.h`）、`include/plugin`（`PluginHost.h` 内部的裸 `IPlugin.h`）、`third_party/miniz`（`ModuleManager.cpp` 与 `WaveImportExport.cpp` 的 GMF 用 `miniz.h`） | 这几层的头用**裸文件名**互相包含，模块单元的 GMF 需要能直接 include 它们；`include/wave` 已在阶段 7 删除 | `include/module`、`include/plugin` → 阶段 11 复核（插件契约层与永久桥接决定去留）；`third_party/miniz` → 阶段 11（两处使用随模块单元长期存在，可能转 permanent） | 过渡项只剩 `include/module`、`include/plugin`、`third_party/miniz` |
| 6 | 未覆盖的 CI | Linux / macOS 上的模块构建从未实跑（`gate.untested` 记录的同一件事）；编译器门槛 GCC ≥ 14 / Clang ≥ 16 只写在 CMake 里，没有平台真正编过模块 | 本地只有 MSVC 19.52 + Qt 6.9.3；跨平台验证需要 CI 机器 | 阶段 11：三平台 CI 都要编过 `dglab_modules`（至少构建该目标，不必跑全部测试） | 三个 `build-*.yml` 都构建过 `dglab_modules` 且为绿 |
| 7 | ~~**`BleDeviceManager` 的 `watch_coyote` / `watch_opossum` 两个私有辅助**（阶段 8 内联） | 两个辅助的**函数体**已按调用点内联进 `open_link(...)` 的两处分支（coyote / opossum 各 2~3 条 `connect`），类里不再有这两个成员；接口里也不再出现 `CoyoteBleDevice*` / `OpossumBleController*` 之外的控制器类型 | 前向声明断环 → MSVC 把同名类型算成两个实体（`cannot convert 'BleDeviceManager *' to 'BleDeviceManager *'`）；双向 `import` → `MSB8086 Cyclic build dependency`。二者都不可行，内联是当时唯一能保持类成员/信号签名不变的解法 | 解除条件（阶段 11 复核，或更早）：把设备类型从 `BleDeviceManager` 接口里彻底解耦——例如让 `watch_*` 改吃 `QObject*` + 运行期 `qobject_cast`，或把 `CoyoteBleDevice` 拆成独立分区（阶段 8 曾评估：需同时拆 1245 行的 `CoyoteBleController.cpp`） | `grep -n 'watch_coyote' modules/ble/（另有 watch_opossum）` 只剩注释，且两处内联的 `connect` 回到具名函数里 |
| 8 | **Ui 层的 16 个桥接类不进模块**（阶段 10，**permanent**） | `include/ui/` 16 个真实头 + `src/ui/` 16 个常规 TU 保持原样，`Dglab.Ui` 不建立；`module-graph.json` 里 `Dglab.Ui` 标 `excluded` | **编译器崩溃**：把 Ui 的 Q_OBJECT 类导出为模块接口单元时 `error C1001: Internal compiler error`（编译器文件 `module/utilities.h:51`；报错位置指向 `.cppm` 的 EOF，具误导性）。工具集：`cl 19.52.37029` / MSVC 14.52.37025、Qt 6.9.3、CMake 4.3.2。**命中清单（会随类内容扩张，不是固定 6 个）**：AppBridge、EventBridge、LogBridge、NoticeBridge、ThemeManager、UpdateBridge、MarketBridge、ModuleBridge、ModuleBannerImageProvider | **阶段 11 不得清零**。复测条件：MSVC **主版本**升级后，把任一命中类改成真分区试编一次；若 ICE 消失可逐步迁回 | 复测前：`grep -c 'modules/ui' CMakeLists.txt` 为 0（Ui 层不进 FILE_SET），且 `include/ui/*.h` 数量为 16 |
| | ↑ 上述 permanent 的**已排除假设**（逐条对照实验） | ① **GMF 头集合裁剪**：把 Ui 集合砍到只剩 Qt 基础头（8 个模块集合全部注释）→ 仍 ICE；② **去掉 Qt Quick/Widgets 头**（`<QQuickWindow>`/`<QQuickImageProvider>`/`<QSystemTrayIcon>`）→ 仍 ICE；③ **`Q_ENUM` 有无**：只有 AppBridge 用（2 处），另外 5 个没有也 ICE；④ **`Q_PROPERTY` 数量相关性**：NoticeBridge 仅 4 个属性却崩，WaveBridge 38 个、HomeBridge 28 个却正常；⑤ **是否 import 其它模块**：HomeBridge 无 import 正常，LogBridge import 了 `Dglab.Core` 却崩 | | | |
| | ↑ 上述 permanent 的**第二个结构性死结** | 方案 A（退回 re-export 形态）也失败：Ui 的类在**声明里**按指针/值引用其它模块的类型（`EventRuntime*`、`UpdateManager*`、`LogLevel`），而「re-export 头不能含 import」与「模块 GMF 不能含 import」互相矛盾——Ui 层不存在「无 import 的 re-export 头」。这与 `EventDefinition`（阶段 5 的 re-export，只依赖 Qt 与标准库）的本质区别。附带事实：ICE 命中集合比最初 6 个更宽（ModuleBannerImageProvider、ModuleBridge 随后也崩） | | | |
| | ↑ 上述 permanent 的**为什么接受** | Ui 是**叶子层**：没有任何模块的接口 import `Dglab.Ui`，模块化收益最小；它本身就是模块化的受益方（16 个头里的 import/门面头都是「从别的模块取类型」）。保持常规头 + TU 对功能、构建、QML 契约零影响 | | | |
| 12 | ~~**模块依赖图仍有 3 组分区级环**~~ **已清零（阶段 12，本任务）** | 三组环全部用「合并强耦合分区」消除：`:BleDeviceManager`（含 `CoyoteBleController` / `CoyoteBleDevice`）、`:EventMapping`（含 `EventConflict` 的「设为」互斥检测）、`:RuleManager`（含规则图模型）。合并后每个分区只剩**一个**实现单元，`import :<分区>` 只指向自己的接口单元，impl⇄impl 边不再存在 | （历史成因）CMake 的模块依赖图里一个分区名由接口与实现两个提供者共同提供，「A.iface → B」会指向 B 的实现，配上「B.impl → A」就成环；VS 生成器不执行该检查 | 阶段 12（本任务）已完成 | `python scripts/check_module_cycles.py` 返回 0（已满足：83 个单元 / 843 条 import 边无环），且 `DGLAB_STRICT_MODULE_CYCLES` 默认 ON |
| 13 | ~~**Ninja 生成器无法构建本仓库的模块分区**~~ **已解决：实现单元必须是主模块实现单元**（阶段 12 记为 permanent，本任务改判为实现约定） | 环清零后 Ninja 仍在 `cmake_ninja_dyndep` 阶段失败，两个报错是同一个根因：实现单元写成了**分区实现单元** `module Dglab.X:Y;`。① CMake 把「提供 `Dglab.X:Y` 又 `import :Y;`」判成自环；② 不 import 则 MSVC 的 `/scanDependencies` 给接口与实现各报一个同名 BMI（`Dglab.X-Y.ifc`），Ninja 报 `multiple rules generate …ifc`。改成主模块实现单元 `module Dglab.X;`（自己 `import :<分区>;` 取本分区声明）后两个报错都消失：一个单元只产出一个 BMI，也不再「既提供又 import 同一分区」。配套约束是 CMake 的 `FILE_SET CXX_MODULES` 只收接口单元，实现单元作为 `dglab_modules` 的普通源文件编译 | **实现约定**（不再是工具链限制） | 新增或修改实现单元时：`src/<层>/*.cpp` 写 `module Dglab.<层>;` + 需要的 `import :<分区>;`，并列进 `dglab_modules` 的普通源列表；`scripts/check_module_gmf.py` 对这个形态有守卫（分区实现单元直接判违规），`scripts/check_module_cycles.py` 把实现单元的 import 边纳入依赖图 | `cmake -G Ninja` 全量配置 + 构建 0 error（VS 生成器同样 0 error），两套脚本返回 0；规则说明见 docs/build.md 的「实现单元的形态」 |


**台账定稿（阶段 11，阶段 12 追加第 12、13 条）**：下表是最终状态 —— **debt 0 条**（第 12 条的三组分区级环已在本任务清零），**permanent 11 条**（第 13 条原记为 permanent，已在本任务改判为「实现单元必须是主模块实现单元」的实现约定：Ninja 生成器因此可用）。之所以把大批「门面头 / 过渡包含路径」从 debt 改判 permanent：它们的最后消费者是 **Ui 层与测试**，而 Ui 层已永久排除（阶段 10），这些结构因此不会再有解除条件。

| # | 条目 | 分类 | 终态判据 |
| --- | --- | --- | --- |
| 1 | 8 个门面头（DebugLog.h / LogExporter.h / UpdateManager.h / RuleGraph.h / Wave.h / WaveLibrary.h / EventMath.h / IOutputDevice.h） | **permanent** | 逐个 grep 确认：前 6 个的包含者只有 `include/ui/*.h` 与 `src/ui/*.cpp`；`EventMath.h` 只被 `include/ui/DeviceController.h` 包含；`IOutputDevice.h` 只被 `src/ui/DeviceController.cpp` 与 `tests/StubOutputDevice.h` 包含。Ui 层永久不进模块 → 门面头永久需要 |
| 2 | EventDefinition re-export | 已清零（阶段 5） | 事件 schema 是独立模块 `Dglab.EventModel` |
| 3 | EventRuleBridge 两文件 | 已清零（阶段 6） | EventRuntime 直接 `import Dglab.Rule;` |
| 4 | include/plugin/PluginMeta.h 位置 | 已清零（阶段 5） | 声明只在 `Dglab.Module:PluginMeta` |
| 5 | `dglab_modules` 过渡包含路径：`include/module`、`include/plugin`、`third_party/miniz` | **permanent** | `include/module`：`ModuleValue.h` 是永久桥接；`include/plugin`：`PluginHost.h` 内部以裸名 include `IPlugin.h`（插件契约层不迁）；`third_party/miniz`：`ModuleManager.cpp` 与 `WaveImportExport.cpp` 的实现单元 GMF 都用 `miniz.h` |
| 6 | 未覆盖的 Linux/macOS 模块 CI | **permanent**（原 debt） | 三平台 CI 已加入 GMF 检查步骤；但「在 Linux/macOS 上真正编过模块」仍需一次真实发版验证——本轮不具备条件，转 permanent 并在发版后复核 |
| 7 | BleDeviceManager 的 watch_coyote / watch_opossum | **已清零（阶段 11）** | 两个辅助恢复为**私有成员函数**，参数改成 `QObject*`（接口不再出现控制器类型 → 环消失），实现里用 `qobject_cast` 还原原 connect；ble 六个测试全绿 |
| 8 | Ui 层 16 个桥接类不进模块 | **permanent** | MSVC C1001（详见该条） |
| 9 | `ModuleValue` 永久桥接 | **permanent** | 插件契约要求它随插件编译 |
| 10 | `RuleExpression`（QJSEngine） | **permanent** | `<QJSEngine>` 进模块 GMF 崩 C1001 |
| 11 | 编译器门槛 + GMF 检查脚本 | **permanent（正向资产）** | 不是债：它们是防线。CMake 门槛拦旧编译器，`scripts/check_module_gmf.py` 挂到 `dglab_modules` 依赖与三平台 CI |
| 12 | 模块依赖图的 3 组分区级环 | **已清零（阶段 12）** | 三组环用「合并强耦合分区」消除（Ble / Event / Rule 各并为单分区 + 单实现单元）；`scripts/check_module_cycles.py` 返回 0，`DGLAB_STRICT_MODULE_CYCLES` 默认 ON 挡住回归 |
| 13 | Ninja 生成器无法构建模块分区（CMake + MSVC 限制） | **permanent（工具链）** | 实现单元必须 import 自己的分区（MSVC 要求），CMake 判成自环；去掉后 MSVC 又给实现单元报同名 BMI，Ninja 报 `multiple rules generate`。两者都能用两文件最小工程复现，与本仓库代码无关。验收以 VS 生成器为准 |

**分类台账（debt vs permanent）**：阶段 11 只能清 **debt**；标注 **permanent** 的是长期结构，误删会破坏构建或插件契约，必须保留。

| 项 | 分类 | 判据 |
| --- | --- | --- |
| 7 个门面头（见下表） | **debt** | 未迁移的头/源还在 `#include` 它们；对应层迁移后逐个删除 |
| `EventDefinition` re-export 形态 | 已清零（阶段 5） | 事件 schema 已是独立模块 `Dglab.EventModel` |
| `EventRuleBridge` 两文件 | 已清零（阶段 6） | EventRuntime 直接 `import Dglab.Rule;` |
| `include/plugin/PluginMeta.h` 的位置 | 已清零（阶段 5） | 声明只在 `Dglab.Module:PluginMeta` |
| `dglab_modules` 过渡包含路径（`include/module`、`include/plugin`、`third_party/miniz`） | **debt**（其中 `third_party/miniz` 可能转 permanent） | `include/module`/`include/plugin` 随插件契约层迁移消失；miniz 的两处使用（`ModuleManager.cpp`、`WaveImportExport.cpp`）都在模块单元里长期存在，阶段 11 复核后若确认无法移除即标 permanent |
| 未覆盖的 Linux/macOS 模块 CI | **debt** | 阶段 11 让三平台 CI 都编过 `dglab_modules` |
| **BleDeviceManager 的 watch_coyote / watch_opossum 内联**（第 7 条） | **debt** | 为断开与控制器分区的接口环而内联；解除条件见第 7 条（接口解耦或拆分区） |
| **`ModuleValue`（永久桥接）** | **permanent** | `include/module/ModuleValue.h` + `src/module/ModuleValue.cpp` 必须与每个插件一起编译（`cmake/Plugins.cmake` 直接引用），插件侧构造数值要用它；迁进模块会让插件依赖宿主 BMI，与插件 C ABI 隔离原则冲突。**阶段 11 不得删除、不得迁移** |
| **`include/rule/RuleExpression.hpp` + `src/rule/RuleExpression.cpp`** | **permanent** | `<QJSEngine>` 进模块单元的 GMF 会让 MSVC 19.52 崩在 IFC 收尾（`error C1001`，见 [build.md](build.md) 常见错误表）；只要编译器/Qt 现状不变，表达式求值就必须留在常规 TU。阶段 11 只能复核「是否已有新编译器修复」，不能直接搬进模块 |
| **Ui 层 16 个桥接类不进模块**（第 8 条） | **permanent** | MSVC 19.52 C1001；Ui 是叶子层，收益最小；阶段 11 不得清零，只在 MSVC 主版本升级后复测 |
| **模块依赖图的 3 组分区级环**（第 12 条） | 已清零（阶段 12） | 三组强耦合分区各并为单分区 + 单实现单元；`scripts/check_module_cycles.py` 返回 0，`DGLAB_STRICT_MODULE_CYCLES` 默认 ON |
| ~~**Ninja 生成器无法构建模块分区**~~（第 13 条，已解决） | **实现约定** | 根因是实现单元的形态，不是工具链缺陷：写成主模块实现单元 `module Dglab.X;` 并显式 `import :<分区>;` 后，Ninja 与 VS 生成器都能全量构建（0 error）。约束已固化进 `scripts/check_module_gmf.py` 的守卫 |

**第 1 条逐条展开（门面头与它的包含者）**

| 门面头 | 未迁移的头包含者 | 其它包含者 | 解除条件 | 清零判据 |
| --- | --- | --- | --- | --- |
| `include/core/DebugLog.h` | `include/ui/LogBridge.h` | 29 个 `.cpp` | Ui 层迁移（阶段 10）：`LogBridge` 进模块、`.cpp` 改成 `import Dglab.Core;` + `#include "core/DebugLog_macros.hpp"` | 该文件不存在，且 `grep -rn 'LOG_MODULE' include/` 只剩宏头 |
| `include/core/LogExporter.h` | `include/ui/LogBridge.h` | 无 | 同上（阶段 10） | 该文件不存在 |
| `include/core/UpdateManager.h` | `include/ui/UpdateBridge.h` | `main.cpp`、`src/ui/UpdateBridge.cpp` | Ui 层迁移（阶段 10）：`UpdateBridge` 进模块并 import | 该文件不存在 |
| `include/rule/RuleManager.h` **已清零（阶段 6）** | （已删除） | — | 规则层迁移完成：`RuleManager` 是 `Dglab.Rule:RuleManager` 分区，模板成员实现已并入接口单元，`RuleManager_impl.hpp` 一并删除 | 该文件不存在（已满足） |
| `include/device/DeviceValueBridge.h` | 无（只被 5 个 `.cpp` 包含） | — | Device 层迁移（阶段 9）：设备桥进模块并 `import Dglab.Event;`；它现在带 import 只是为了安置 `EventRuntime` 的前置声明 | 该文件不存在 |
| `include/ui/EventBridge.h` | 无（只被 2 个 `.cpp` 包含） | — | Ui 层迁移（阶段 10），同上 | 该文件不存在 |
| `include/event/EventMath.h` | `include/ui/DeviceController.h` | 3 个测试 `.cpp` | Ui 层（`DeviceController`）迁移（阶段 10）后删除；测试改成 `import Dglab.Event;` | 该文件不存在，`modules/event/` 仍导出 `:EventMath` |
| `include/rule/RuleGraph.h` | `include/ui/RuleGraphBridge.h` | 3 个测试 `.cpp` | Ui 层迁移（阶段 10） | 该文件不存在 |
| `include/wave/Wave.h` | `include/ui/WaveBridge.h` | 4 个测试 `.cpp` | Ui 层迁移（阶段 10） | 该文件不存在 |
| `include/wave/WaveLibrary.h` | `include/ui/WaveBridge.h` | `src/ui/{DeviceController,HomeBridge,WaveBridge}.cpp`、`main.cpp`、4 个测试 | Ui 层迁移（阶段 10） | 该文件不存在 |
| `include/ble/IOutputDevice.h` | `tests/StubOutputDevice.h`（测试用合成设备） | `src/ui/DeviceController.cpp` | Ui 层迁移（阶段 10）后删除；测试改成 `import Dglab.Ble;` | 该文件不存在 |

不变式（与第 1 条同生共死）：**门面头永远不能被任何模块单元的 GMF include**——GMF 里出现 import 就不是可移植的 C++20（实测 GCC 也不报语言错误，编译器不会替你兜底，只能靠规则和 CI）。

## 数据流

数值到设备的走向是一条单向链，层与层之间只经由接口相连:

1. **入口**: 插件（`IPlugin`）经宿主注入的 `DataListener` 接收外部推送；蓝牙输入设备（爪印 / 灵猫）由驱动把通知帧解析成数值。
2. **数值**: `ModuleManager` 按查询周期调度，变化时发 `value_changed`，写入自动钳制到数值声明的范围。
3. **计算**: 规则引擎（`RuleManager` / `RuleGraph`）与事件引擎（`EventEngine` + `EventRuntime`）订阅数值变化，分别产出通道命令与每帧强度，两者都不反向依赖 UI。
4. **合并**: `DeviceController` 用 `ChannelOutputState` 取规则最近值与事件输出的较大值，按 `min(limit, safety)` 钳制，相同值不重复下发。
5. **输出**: 已连接设备同时收到命令——蓝牙 `IOutputDevice` 实现（郊狼 / 负鼠），或内置中转服务 `DglabRelayServer` 转给 DG-LAB APP。
6. **呈现**: `UiConnector` 按 `objectName` 把 QML 控件连到桥接对象，QML 自身不写信号处理器（画布类手势是登记在案的例外）。

`main.cpp` 是组合根：它装配配置、日志、模块管理器、事件运行时、设备控制器与桥接对象，事件层因此不需要认识界面层。

**版本注意事项（NoticeBridge）**：升级后需要告知用户的变化（例如插件运行期目录从 `module/` 改到 `plugins/`）走一套「只提示一次」的机制——载体是随 Qt 资源打包的 `assets/notices.json`（运行期 `:/notices/assets/notices.json`，结构 `{ schemaVersion, notices: [{ id, level, title, body[] }] }`），`NoticeBridge` 读取后与 `user.json` 的 `app.notice_acknowledged`（已确认的 notice id）比对，主窗口显示后延迟弹出 `NoticeDialog`，用户点「我知道了」才写回已读并关闭。健壮性口径：资源缺失、JSON 解析失败、字段类型不对都只记一条 WARN 并当作「没有注意事项」，绝不阻塞启动；「无内容」按关键字段判定（`notices` 为空数组，或条目缺 `level` / `title` / `body` 之一或为空），不是按文件大小。结构只增不改——**未知字段一律忽略**，将来加新的 `level`（info / error）或新字段不需要改解析代码。

**规则系统的引导也在组合根**：`config.initialize()` 成功之后，由 `main.cpp` 紧跟着调用 `RuleManager::instance().init()` 与 `load_rule_file("rules.json")`。此前这段引导在 `AppConfig::initialize()` 里，等于让 Core 层认识 Rule 层；搬出来之后 `Dglab.Core` 没有任何指向 `Dglab.Rule` 的依赖（模块化迁移也要求这一点：Core 的分区单元不能 include 规则层的头）。

## 配置系统

系统包含三个配置文件，按优先级从低到高依次为:

- `main.json`: 主配置，优先级 0
- `system.json`: 系统配置，优先级 1
- `user.json`: 用户配置，优先级 2

高优先级的配置项会覆盖低优先级的同路径配置。 **注意: 即使有覆盖逻辑，仍不建议在不同配置文件中定义相同属性**。配置文件中 `__priority` 字段用于定义优先级，**不可删除**。

> 若配置文件丢失将从默认配置（`DefaultConfigs.cpp`）加载，并在程序运行时自动生成缺失的配置文件。👉 配置文件相关问题请查看 [常见问题 - 配置问题](faq.md#配置问题)

<details>
<summary> 示例 `main.json` </summary>

```json
{
    "__priority": 0,
    "app": {
        "name": "DG-LAB-Client",
        "version": "1.0.0",
        "debug": false,
        "log": {
            "console_level": 0,
            "only_type_info": false,
            "ui_log_level": 0
        },
        "ui": {
            "theme": "classic"
        }
    },
    "python": {
        "path": "python"
    },
    "rule": {
        "path": "./config/rules",
        "key": "rule"
    },
    "version": "1.0",
    "DGLABClient": "DG-LAB-Client"
}
```

</details>

**注意**: 其中 `"version"` 与 `"DGLABClient"` 为检查字段，内容随意，但 **请勿删除或修改** 此字段。`app.ui.theme` 存储当前选中的主题模式。

配置热更是「重读 + 通知」：三个配置文件各自用 `QFileSystemWatcher` 监听文件与其所在目录，外部写入后去抖 300 ms，由同一个 `ConfigManager` 实例调用 `reload()` 整体替换内存数据，再沿既有 listener 链下发（`ConfigManager::notify_listeners` → `AppConfig` 的 `invalidate_caches` + `notify_config_changed("main"/"system"/"user"/"all")`）。`app.devices.<MAC>.*` 与 `app.channels.<A|B>.*` 都是普通配置键，外部手改后约 0.4 s 生效，界面与下发随之跟随；`DeviceController` 不再自带 mtime 快照与轮询定时器，`limits_for()` 直接读配置，订阅「all」变更后再比对并广播通道上限。`load()` 仍是幂等的首次加载，`AppConfig::reload_all()` 走 `reload()` 这条真重读链路。

三条边界必须一起看：**失败保留**——JSON 损坏、缺 `version` / `DGLABClient` 或端口越界时不动内存数据，记 WARN 并保留上一份有效配置，绝不把配置退化成空对象，也不改写磁盘上的坏文件；**自写抑制**——`save()` 记下写出的内容与时刻，紧随其后的监听事件读到相同内容就丢弃，避免「保存 → 重读 → 再通知」的循环；**删除后重建**——文件级 watch 在删除时会被 Qt 丢掉，目录级事件负责把文件与目录重新 `addPath` 回来。保存路径另做一次三方合并，基准是**最后一次从磁盘读到的内容**（自身写盘不更新基准）：外部新增的键并入内存，**内存新增的键必定保留**（基准与磁盘都没有它，磁盘这一侧缺失不构成删除，`app.devices.<MAC>` 这类运行期才创建的子树的键就靠这条活下来），双方都改过的叶子保留应用值（应用内动作优先），只有「基准里存在且内存未改」的键才跟随磁盘删除；磁盘删除了内存也改过的键时保留内存值并记一条 WARN 说明冲突。基准不取「上次写出的内容」是要害：否则应用刚写出的新键会被当成磁盘上早已存在的键，外部（另一个实例、编辑器里的旧缓冲、同步盘回滚）一次整份覆盖就会把它们判成「磁盘删除」而静默清掉。外部真的想删掉这类键时，改文件后的 0.3 s 去抖会走 `reload()` 整体替换，删除照样生效；保存路径只是拒绝仅凭一份含混的磁盘快照就销毁应用自己写下的数据。写盘后还会回读校验，只有磁盘确实拿到这份内容才记成「已同步」，写失败或内容不一致时 `save()` 返回 false 且不更新同步基准。

## 关键架构决策

**主题与令牌**: 17 套预设，默认 `classic`（DefaultConfigs、出厂 `config/user.json` 与 ThemeManager 回退值三处统一）。颜色只走 `Theme` 令牌，QML 不出现颜色字面量；令牌清单见 [theme.md](theme.md)。

**插件侧车元数据**: 展示元数据放在 `<exe>/plugins/<dll主干名>/plugin.json`（源码侧 `plugins/<name>/meta/`，经 `dgl_add_plugin(META_DIR ...)` 部署）。展示名与模块标识分离，`IPlugin::name()` 仍是模块标识（规则引用依赖它，不得改）。

**事件模型**: 声明在侧车 `events`；触发由宿主按「已注册数值 + compare」判定；映射存 `user.json`；事件只产出数值，走向与强度由规则决定；事件不落 `enabled`（只由级联决定）；`dataType` 取 strength / percent / wave；无子选项事件用隐式子选项 id `default`。语义见 [event-mapping.md](event-mapping.md)。

**通道上限**: 通道上限与安全上限是通道级全局配置 `app.channels.<A|B>.{limit,safety}`，首次读取从旧 per-plugin 值迁移一次；界面显示与下发都取 `min(limit, safety)`。

**规则图**: 插件级规则图存 `config/rules/plugin_<插件>.json`，总图存 `config/rules/rules.json` 的 `graph` 字段；节点类型 `pluginOutput`（仅总图）与 `defaultOutput`（每插件图唯一、不可增删）；求值先插件图后总图；启用级联按 `channel:A/B` 与 `graph:top|plugin:<id>` 生效。见 [rule-graph.md](rule-graph.md)。

**设备分发**: 应用只做收集、处理与分发，向所有已连接设备同时下发，插件配置不选设备。蓝牙输出设备按「扫描入口 + 链路管理」两段组织：扫描入口 `CoyoteBleController` 只做发现与型号识别（结果按 MAC 去重），`BleDeviceManager` 按型号为每台设备创建驱动实例（郊狼 `CoyoteBleDevice` / 负鼠 `OpossumBleController`）并以 MAC 为键登记；任意数量可同时在线，断开只销毁该 MAC 的实例。每台设备的连接状态、电量、强度回执与波形进度都是实例自己的状态，界面读的是默认设备的一份只读快照。

**连接状态口径**: 蓝牙 0/1 + App WebSocket 在线客户端数（`DglabRelayServer::client_count()` → `DeviceController::appClientCount`），任一连接即「已连接设备 ×N」。多台蓝牙设备同时在线时界面仍按 1 计，按台计数留到设备管理页（`ble.connectedLinks` 已给出全部已连接设备）。

**图标**: Font Awesome Free 7.3.1 两个字重入库 + `AppIcon` 组件；FA7 两字重共用族名，必须显式指定 `font.weight`（solid = Black），否则 solid-only 图标渲染成方框。

**波形库**: 官方 16 个波形是只读资源（`assets/waves/official_waves.json`），`Wave` 同时持有 `raw` 与两种协议的帧（`frames_v2` / `frames_v3`），`app.wave.protocol` 决定发送用哪套、缺帧拒发。见 [wave-data.md](wave-data.md)。

**波形导入导出**: JSON / `.pulse` / `.zip`（vendor miniz，读支持 store 与 deflate，含路径穿越与大小上限防护）。

**波形标签**: 标签库分两层（内置为代码常量、自定义存 `config/waves/tags.json`），官方波形的标签是用户侧叠加数据（`official_wave_tags` 段）。

**输出设备接口**: `IOutputDevice` 抽象 + 47L1 型号识别（未支持型号拒绝连接）+ 每通道输出目标 `app.output.<A|B>.target`；事件波形（`dataType=wave`）按设备实际写入帧数推进。设备实例由链路管理器动态注入 `DeviceController::attach_output()`，销毁时经 `detach_output()` 移出（另有 `QObject::destroyed` 兜底），登记表因此可动态增删。

**默认设备与上下限**: 评选实现在 `include/ble/BleDeviceManager.h` 的 `pick_default_device()`（用户覆盖 → 郊狼 > 负鼠 > 同类型先连接者），`DeviceController` 与 `ble` 快照共用同一份实现；上下限仍集中在 `limits_for(mac, channel)`。规则与读取链见 [devices.md](devices.md)。

## 开发常见陷阱

1. 位置器/布局（Column/Row/Grid/ColumnLayout…）的 `implicitWidth/implicitHeight` 是**只读**的；只有 Item/Rectangle 可写。写错会让整个页面类型不可用、主界面加载失败，而 qmllint 不报。
2. 用位置器作 `Flickable.contentHeight` 的来源时才可靠；读布局的 implicit 尺寸会得到 0 或时序不确定值。
3. 布局内子项用 `Layout.*` 附加属性，位置器内子项必须用 `width: parent.width` —— 换容器时要逐个核对。
4. 导航是 C++ 驱动的：`AppBridge::Page` + `UiConnector::nav_bindings()` 的 objectName 映射；QML 导航按钮不写 onClicked。页内按钮可以写。
5. 侧车 `banner` 有两种写法，判定只在 `ModuleBridge::bannerSource()` 里做一次（QML 不要自己拼路径、也不要自己判 scheme）：绝对 http(s) URL 原样返回，由 `Image` 直接联网加载，不拼插件目录也不进提供器的 id 校验；纯文件名拼成 `image://modulebanner/<插件文件名>/<banner>`，由 `ModuleBannerImageProvider` 按 `<插件扫描目录>/<dll 主干名>/<banner>` 解析。空串、带路径分隔符的文件名、非 http(s) 的 URL 与读不到的文件都按无图处理，卡片与详情页保持空态。
6. 启用 CS2 插件会往本机 Steam 的 CS2 cfg 目录写 `gamestate_integration_dglab.cfg`（插件既有副作用，需提示用户）。
7. 使用 **agent** 时，两个子代理同时构建同一 `build` 会互相抢 exe（LNK1104）。同一产物只允许一个代理构建。
8. 截图脚本坐标要用**屏幕绝对坐标**（`SetCursorPos` 不收窗口相对偏移），且必须 DPI 感知。

## 相关文档

- [features.md](features.md)：功能与使用说明
- [devices.md](devices.md)：设备支持矩阵、默认设备与上下限
- [rules.md](rules.md)：规则文件格式与编辑器操作
- [rule-graph.md](rule-graph.md)：规则图节点与求值
- [event-mapping.md](event-mapping.md)：事件声明、映射与每帧合成
- [wave-data.md](wave-data.md)：波形数据结构、标签与导入导出
- [theme.md](theme.md)：主题令牌与预设
- [plugin-development.md](plugin-development.md)：插件接口与构建
- [build.md](build.md)：构建、测试、环境事实与验收清单
- [faq.md](faq.md)：常见问题
- [screenshots.md](screenshots.md)：截图清单
- [module-graph.json](module-graph.json)：模块与分区清单、模块间依赖边（速查）
- [../include/README.md](../include/README.md)、[../src/README.md](../src/README.md)、[../src/ui/README.md](../src/ui/README.md)：分层与界面控件契约
