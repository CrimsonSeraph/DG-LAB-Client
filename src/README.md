# 源代码目录（src）

本目录的 `.cpp` 分两类，写新文件前先确认属于哪一类：

- **模块实现单元**（37 个）：以 `module Dglab.<层>;` 开头，配 `import :<分区>;` 取本分区声明，末尾 `#include "moc_<Name>.inc"` 接 `Q_OBJECT` 的元对象。声明在同名 `.cppm`，见 [modules/README.md](../modules/README.md)。
- **常规 TU**（21 个）：`ui/` 的 16 个桥接、`plugin/` 的 3 个 C ABI 实现，以及 `module/ModuleValue.cpp`、`rule/RuleExpression.cpp` 两个常驻声明头的实现。

程序入口 `main.cpp` 位于仓库根目录。头文件形态见 [include/README.md](../include/README.md)。

## 层间依赖

| 层                            | 依赖                                             |
| ----------------------------- | ------------------------------------------------ |
| `core`                        | 无                                               |
| `eventmodel`                  | 无（纯 schema）                                  |
| `event`                       | `eventmodel`                                     |
| `module`                      | `eventmodel`、`core`、`plugin/` 契约头           |
| `rule`                        | `core`、`module`                                 |
| `wave`                        | 接口级无；实现单元 `WaveLibrary.cpp` 依赖 `core` |
| `ble`                         | `core`                                           |
| `device`                      | `ble`、`event`、`module`                         |
| `net`                         | `core`                                           |
| `ui`                          | 以上全部                                         |
| `plugin`（宿主内 C ABI 实现） | 无                                               |

规则引擎产生命令时只依赖 `ui/DeviceController` 暴露的下发接口（由 `main.cpp` 注入），传输实现（`net` 的 V3/V4 或 `ble`）可替换而不影响规则层。

## 一、core/ —— 12 个实现单元

| 文件 | 职责 |
| --- | --- |
| `AppConfig.cpp` | 应用配置单例：初始化、点分路径读写、监听器、批量操作、导入导出 |
| `AppPaths.cpp` | 可执行文件目录、资源与数据目录解析 |
| `ConfigManager.cpp` | 单个 JSON 配置文件的加载/保存/键值访问/合并补丁与变更通知（递归互斥锁） |
| `ConfigStructs.cpp` | `MainConfig` / `SystemConfig` / `UserConfig` 与 JSON 互转、字段校验 |
| `Console.cpp` | Windows 调试控制台（UTF-8、字体、标准流重定向） |
| `DebugLog.cpp` | 日志核心单例：模块级等级过滤、多输出通道、线程安全写入 |
| `DebugLogUtils.cpp` | 日志去重与格式化工具（`should_log_once` 等） |
| `DefaultConfigs.cpp` | `main` / `system` / `user` 三份默认配置 |
| `LogExporter.cpp` | 自动日志分片轮转与手动导出，设置持久化到 `user.json` |
| `MultiConfigManager.cpp` | 多配置文件按 `__priority` 合并、优先级冲突检测、热重载 |
| `ProcessChecker.cpp` | 跨平台进程存在性检查 |
| `UpdateManager.cpp` | 更新清单拉取、点分段版本比较、按平台选包下载、SHA256 校验、生成并执行更新脚本 |

## 二、event/ —— 5 个实现单元

| 文件 | 职责 |
| --- | --- |
| `EventDefinition.cpp` | 事件 schema 的实现单元，属于模块 `Dglab.EventModel`（本目录唯一不属 `Dglab.Event` 的单元） |
| `EventEngine.cpp` | 触发流水、按模块注册/注销事件、数值变化分发 |
| `EventMapping.cpp` | 通道与输出配置读写、通道上限与安全值、互斥 |
| `EventMath.cpp` | 强度钳制、波形包络换算、`ChannelOutputState` 取输出 |
| `EventRuntime.cpp` | 运行期宿主：帧定时器、内置事件注册、重载与事件波形下发 |

## 三、module/ —— 4 个实现单元 + 1 个常规 TU

本层是**数值模块**（规则与事件引擎订阅的命名数值通道），不是插件：插件契约头在 `include/plugin/`，插件源码在 `plugins/`。

| 文件 | 职责 |
| --- | --- |
| `Module.cpp` | 一个模块（一组数值）与通道挂载关系 |
| `DataListener.cpp` | 通用数据接收器（TCP HTTP POST / UDP），按 `source+type` 分发，含解析器抽象 |
| `ModuleManager.cpp` | 模块注册、以最短周期为基准的调度轮询、变化推送；插件宿主（扫描/加载/卸载、版本与依赖校验、`IPluginHost` 能力） |
| `PluginMeta.cpp` | 插件展示元数据侧车（`plugin.json`）解析，接口只经由分区 `:PluginMeta`，没有独立头文件 |
| `ModuleValue.cpp`（常规 TU） | `include/module/ModuleValue.h` 的实现：数值的周期、最值、钳制与 JSON 互转 |

## 四、rule/ —— 2 个实现单元 + 1 个常规 TU

| 文件 | 职责 |
| --- | --- |
| `Rule.cpp` | 单条规则：占位符解析、`valuePattern` 求值、模式钳位与命令生成 |
| `RuleManager.cpp` | 规则文件扫描/加载/保存、增删改查、引用索引、级联触发（含深度保护）、通道启用；同分区还含 `RuleGraph` 图模型与规则 JSON 双向转换 |
| `RuleExpression.cpp`（常规 TU） | `include/rule/RuleExpression.hpp` 的实现：线程内复用的 QJSEngine 求值桥 |

## 五、wave/ —— 5 个实现单元

| 文件 | 职责 |
| --- | --- |
| `Wave.cpp` | 波形模型：`name` / `source` / `raw` / `sections` 与 V2、V3 两套帧；HEX 规范化与校验 |
| `TagCatalog.cpp` | 内置标签分类与自定义分类的目录管理 |
| `TagRule.cpp` | 按波形内容推导自动标签 |
| `WaveImportExport.cpp` | JSON / `.pulse` / zip 导入导出（`miniz` 解压），逐条跳过与错误回传 |
| `WaveLibrary.cpp` | 波形库（`config/waves/waves.json`）列表/保存/删除、A/B 当前波形、官方只读波形加载、导入冲突策略、按模式通过标签筛选波形 |

## 六、ble/ —— 5 个实现单元

协议口径见 [docs/reference.md「设备协议」](../docs/reference.md#设备协议)。

| 文件 | 职责 |
| --- | --- |
| `BleDeviceManager.cpp` | 扫描与连接入口、型号识别（`kModelTable`）、多设备登记与默认设备评选；同分区含 `CoyoteBleController` 与郊狼 V3 输出实现 `CoyoteBleDevice` |
| `IOutputDevice.cpp` | 纯抽象接口，只承载 moc 生成的元对象，没有业务实现 |
| `OpossumBleController.cpp` | 负鼠振动控制器 V1 输出（B0 / B3 / B2 与回执、电量） |
| `PawPrintsBleController.cpp` | 爪印无线按钮传感器 V1.1 输入侧（50 指令与回执，转成触发/参数/物理量信号） |
| `CivetBleController.cpp` | 灵猫边缘控制传感器 V1 输入侧（50 指令开气压上报、D0 解析与气压归零） |

## 七、device/ 与 net/ —— 4 个实现单元

| 文件 | 职责 |
| --- | --- |
| `DeviceValueBridge.cpp` | 设备数值桥：注册 `paw` / `civet` 数值与内置事件，输入设备信号经 `ModuleManager::set_value` 写成数值 |
| `OutputSafetyPolicy.cpp` | 输出下发安全策略：按「端点 × 通道」维护下发状态，重连从 0 斜坡、变化阈值判定与斜坡推进；纯计算，不依赖 Qt 与配置 |
| `DglabRelayServer.cpp` | 应用内托管的 V3 / V4 中转服务：clientId 分配、配对、心跳、指令与回传解析、`device.op` 下发 |
| `IpSelector.cpp` | 局域网地址选择器：候选网卡枚举、黑白名单、手动选中，持久化到 `app.network.*` |

## 八、plugin/ —— 5 个常规 TU（C ABI）

| 文件 | 职责 |
| --- | --- |
| `PathFinder.cpp` | `dglab_sdk_version()` 与 `dglab_find_program()` / `dglab_find_program_in()` / `dglab_probe_program()`：按插件提供的线索查找程序目录与校验路径 |
| `PluginVersion.cpp` | `dglab_version_compatible()` 与 `dglab_sdk_satisfies()`：三段语义版本兼容判定 |
| `PythonRunner.cpp` | `dglab_run_python()`：用调用方提供的解释器运行脚本并回收输出 |
| `SdkLog.cpp` | `dglab_sdk_set_log_callback()`：SDK 诊断回调注册与上报 |
| `UnitySDK.cpp` | `unity_sdk_*`：Unity 引擎侧的类/字段/对象访问入口 |

## 九、ui/ —— 16 个桥接 + QML

C++ 侧提供桥接对象与连接集中点，QML 只做绑定与渲染。

| 文件 | 职责 |
| --- | --- |
| `ThemeManager.cpp` | 主题令牌，注册为 QML 单例 `Theme`（令牌与预设见 [docs/theme.md](../docs/theme.md)） |
| `AppBridge.cpp` | 应用信息、页面导航与状态栏文本 |
| `DeviceController.cpp` | 启停内置中转服务、配对载荷与展示文本、强度/波形/清除下发与回传转发；规则命令按通道合并，并登记目标值交给安全策略在 tick 里推进后下发 |
| `HomeBridge.cpp` | 首页 A/B 通道强度、上限、启用状态、模块与规则摘要 |
| `ModuleBridge.cpp` | 模块页卡片、统一查询周期、选中模块数值 |
| `WaveBridge.cpp` | 波形库、A/B 当前波形与预览点、编辑器草稿；按 `app.wave.protocol` 取 V2 / V3 帧，缺帧时写 `lastError` 并拒发 |
| `EventBridge.cpp` | 插件事件页：通道输出、事件映射与触发流水 |
| `RuleGraphBridge.cpp` | 规则图节点/连线数据、模块数值面板、节点编辑与保存写回 |
| `LogBridge.cpp` | 界面日志收集、级别过滤与导出 |
| `MarketBridge.cpp` | 插件市场：远端索引拉取、安装状态与错误 |
| `NoticeBridge.cpp` | 注意事项资源（`assets/notices.json`）读取与展示 |
| `QrImageProvider.cpp` | 由内嵌 `qrcodegen` 生成配对二维码（`image://dglabqr`） |
| `ModuleBannerImageProvider.cpp` | 插件侧车头图（`image://modulebanner/<插件文件名>/<头图文件名>`） |
| `UpdateBridge.cpp` | 更新界面桥接：检查/下载/安装状态、进度与错误，安装前二次确认 |
| `TrayController.cpp` | 系统托盘：图标与三项菜单（显示主窗口 / 显示迷你窗 / 退出）、主窗口关闭落点 |
| `UiConnector.cpp` | 按 `objectName` 集中建立 QML 与 C++ 连接（含动态委托热区扫描） |

`ui/qml/` 是 QML 界面本体（`MainWindow`、`MiniWindow`、`pages/`、`home/`、`dialogs/`、`components/`、`style/`），控件契约与 `objectName` 清单见 [ui/README.md](ui/README.md)。

## 构建与依赖

编译器门槛（`GCC 14` / `Clang 20` / `MSVC 19.4`）与第三方依赖（Qt 6、nlohmann/json、miniz、qrcodegen）见 [docs/architecture.md](../docs/architecture.md) 的「构建依赖」与「C++20 模块」；Python 仅为插件自带脚本需要，宿主不内置脚本。
