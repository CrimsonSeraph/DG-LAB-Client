# C++20 模块接口单元（modules）

本目录只放**模块接口单元**（`.cppm`）：分区声明与聚合单元，不含任何实现。构建接线（`FILE_SET CXX_MODULES`、GMF、`moc -i`）与依赖环规则见 [docs/architecture.md「C++20 模块」](../docs/architecture.md#c20-模块)。

## 一个分区的三件套

| 单元 | 位置 | 形态 |
| --- | --- | --- |
| 接口单元 | `modules/<层>/<Name>.cppm` | `export module Dglab.<层>:<Name>;` + 声明 |
| 实现单元 | `src/<层>/<Name>.cpp` | `module Dglab.<层>;` + `import :<Name>;` + moc `.inc`，职责见 [src/README.md](../src/README.md) |
| 门面头（可选） | `include/<层>/<Name>.h` | 仅 `#include` GMF 头集合 + `import Dglab.<层>;`，清单见 [include/README.md](../include/README.md) |

只有需要被 `main.cpp`、`include/ui/` 桥接、`tests/`、`plugins/` 这类常规 TU 使用的类型才配门面头；模块内部互相引用直接 `import :<分区>`。

## 目录结构

```text
modules/
├── core/       # Dglab.Core，13 个分区
├── event/      # Dglab.Event，4 个分区，转发导出 Dglab.EventModel
├── eventmodel/ # Dglab.EventModel，1 个分区
├── module/     # Dglab.Module，4 个分区
├── rule/       # Dglab.Rule，2 个分区
├── wave/       # Dglab.Wave，5 个分区
├── ble/        # Dglab.Ble，8 个分区
├── device/     # Dglab.Device，2 个分区
├── net/        # Dglab.Net，2 个分区
└── README.md   # 本说明文件
```

## 聚合单元一览

聚合单元只用 `export import :<分区>;` 汇总本层，自身不写声明；`import Dglab.<层>;` 即拿到本层全部分区。

| 聚合单元 | 转出分区数 | 备注 |
| --- | --- | --- |
| `core/Dglab.Core.cppm` | 13 | 汇总本层全部分区 |
| `eventmodel/Dglab.EventModel.cppm` | 1 | 单分区 |
| `event/Dglab.Event.cppm` | 4 | 另 `export import Dglab.EventModel;` 转发事件 schema |
| `module/Dglab.Module.cppm` | 4 | 汇总本层全部分区 |
| `rule/Dglab.Rule.cppm` | 2 | 规则图声明在 `:RuleManager` 里 |
| `wave/Dglab.Wave.cppm` | 5 | 汇总本层全部分区 |
| `ble/Dglab.Ble.cppm` | 8 | 汇总本层全部分区 |
| `device/Dglab.Device.cppm` | 2 | 汇总本层全部分区 |
| `net/Dglab.Net.cppm` | 2 | 两个分区都是 Q_OBJECT |

## 一、core/ —— Dglab.Core

13 个分区，聚合单元 `Dglab.Core.cppm`。

| 分区单元                  | 导出                                                            |
| ------------------------- | --------------------------------------------------------------- |
| `AppConfig.cppm`          | `AppConfig`（单例，点分路径读写、监听、导入导出）               |
| `AppConfigUtils.cppm`     | 配置模板工具（`FieldMap`、类型转换与校验的自由函数模板）        |
| `AppPaths.cppm`           | `AppPaths`（可执行文件目录、资源与数据目录解析）                |
| `ConfigManager.cppm`      | `ConfigManager`（单文件加载/保存/变更通知）                     |
| `ConfigStructs.cppm`      | `MainConfig` / `SystemConfig` / `UserConfig` 与 JSON 互转       |
| `Console.cppm`            | `Console`（Windows 调试控制台）                                 |
| `DebugLog.cppm`           | `LogLevel`、`LogSink`、`DebugLog`（模块级过滤、多输出通道）     |
| `DebugLogUtils.cppm`      | 命名空间 `DebugLogUtil`（`should_log_once` 等去重与格式化工具） |
| `DefaultConfigs.cppm`     | 命名空间 `DefaultConfigs`（main/system/user 默认配置）          |
| `LogExporter.cppm`        | `LogExporter`（自动日志轮转与手动导出）                         |
| `MultiConfigManager.cppm` | `MultiConfigManager`（按 `__priority` 合并、冲突检测、热重载）  |
| `ProcessChecker.cppm`     | `ProcessChecker`（跨平台进程存在性检查）                        |
| `UpdateManager.cppm`      | `UpdateManager`（Q_OBJECT，清单拉取、版本比较、下载与校验）     |

## 二、eventmodel/ 与 event/ —— Dglab.EventModel、Dglab.Event

事件 schema 单独成模块，`Dglab.Event` 只转发导出，因此 `import Dglab.Event;` 依然能拿到 schema 类型。

| 模块 | 分区单元 | 导出 |
| --- | --- | --- |
| Dglab.EventModel | `EventDefinition.cppm` | 事件声明与映射结构（`EventDefinition` 等，纯 schema） |
| Dglab.Event | `EventMapping.cppm` | 通道/输出配置读写、互斥与触发判定 |
| Dglab.Event | `EventMath.cppm` | 强度钳制、波形包络、`ChannelOutputState`（纯函数） |
| Dglab.Event | `EventEngine.cppm` | `EventEngine`（触发流水与按模块分发） |
| Dglab.Event | `EventRuntime.cppm` | `EventRuntime`（Q_OBJECT，帧定时器、内置事件注册、重载） |

## 三、module/ —— Dglab.Module

4 个分区；本层是**数值模块**（规则与事件引擎订阅的命名数值通道），不是插件，插件契约头在 `include/plugin/`。

| 分区单元 | 导出 |
| --- | --- |
| `Module.cppm` | `Module`（一组数值与通道挂载关系） |
| `PluginMeta.cppm` | 插件展示元数据侧车（`plugin.json`）的解析结果与读取函数；**没有对应头文件**，接口只经由本分区 |
| `DataListener.cppm` | `IDataParser`、`HttpJsonParser`、`JsonBodyParser`、`DataListener`（Q_OBJECT，`QTcpServer` 派生） |
| `ModuleManager.cppm` | `ModuleManager`（Q_OBJECT + `IPluginHost`：数值调度、变化推送、插件扫描加载） |

## 四、rule/ —— Dglab.Rule

2 个分区。规则图模型（`RuleGraph` / `GraphNode` / `GraphDependency`）与 `RuleManager` 同属一个分区，没有独立的 `:RuleGraph` 单元。

| 分区单元           | 导出                                                                    |
| ------------------ | ----------------------------------------------------------------------- |
| `Rule.cppm`        | `Rule`（占位符、`valuePattern`、父级与模式）                            |
| `RuleManager.cppm` | `RuleManager`（Q_OBJECT）、`RuleGraph` 与图节点声明、规则加载与级联触发 |

## 五、wave/ —— Dglab.Wave

5 个分区，接口级不依赖其它模块。

| 分区单元 | 导出 |
| --- | --- |
| `Wave.cppm` | `Wave`（`name` / `source` / `raw` / 段落，V2 与 V3 帧） |
| `TagCatalog.cppm` | `TagCatalog`（内置分类与标签，列表顺序即展示顺序） |
| `TagRule.cppm` | `TagRule`（按波形内容推导自动标签） |
| `WaveImportExport.cppm` | `wave_io` 与 `ZipEntry`（JSON / `.pulse` / zip 导入导出，`miniz` 解压） |
| `WaveLibrary.cppm` | `WaveLibrary`（Q_OBJECT）、`WaveConflictPolicy`、`WaveImportPlan` / `WaveImportResult` / `WaveTagCategory` |

## 六、ble/ —— Dglab.Ble

8 个分区，其中 5 个是 Q_OBJECT。协议口径见 [docs/reference.md「设备协议」](../docs/reference.md#设备协议)。

| 分区单元 | 导出 |
| --- | --- |
| `BleDeviceManager.cppm` | `BleDeviceManager`（Q_OBJECT，扫描与连接入口）、`CoyoteBleController`（Q_OBJECT，型号识别）、`CoyoteBleDevice`（郊狼 V3 输出）、`LinkRegistry`、`DefaultDeviceCandidate`、`BleLinkRequest`、`InputLink`、`InputModuleNames` |
| `IOutputDevice.cppm` | `IOutputDevice`（Q_OBJECT 抽象接口）与驱动支持程度枚举 |
| `OpossumBleController.cppm` | `OpossumBleController`（Q_OBJECT，负鼠 V1 输出） |
| `PawPrintsBleController.cppm` | `PawPrintsBleController`（Q_OBJECT，爪印 V1.1，纯输入） |
| `CivetBleController.cppm` | `CivetBleController`（Q_OBJECT，灵猫 V1，纯输入） |
| `OpossumFrames.cppm` | 负鼠指令构造与帧转换纯函数 |
| `PawFrames.cppm` | 爪印 50 指令构造与通知解析纯函数 |
| `CivetFrames.cppm` | 灵猫 50 / 66 指令构造与 D0 解析纯函数 |

## 七、device/ 与 net/ —— Dglab.Device、Dglab.Net

| 模块 | 分区单元 | 导出 |
| --- | --- | --- |
| Dglab.Device | `DeviceValueBridge.cppm` | `DeviceValueBridge`（Q_OBJECT）、命名空间 `paw_values` / `civet_values`（数值与内置事件声明） |
| Dglab.Device | `OutputSafetyPolicy.cppm` | `OutputSafetyPolicy`：下发安全策略的纯计算类（`Config` / `Channel` / `Result`，重连归零斜坡与瞬时变化阈值），不 import 其它模块 |
| Dglab.Net | `DglabRelayServer.cppm` | `DglabRelayServer`（Q_OBJECT，应用内 V3 / V4 中转服务） |
| Dglab.Net | `IpSelector.cppm` | `IpSelector`（Q_OBJECT，网卡候选与黑白名单） |

## 层间依赖

| 模块 | 接口级依赖 |
| --- | --- |
| `Dglab.Core` | 无 |
| `Dglab.EventModel` | 无（纯 schema） |
| `Dglab.Event` | `Dglab.EventModel` |
| `Dglab.Module` | `Dglab.EventModel` |
| `Dglab.Rule` | 无接口级依赖（实现单元 include `core` / `module` 的 GMF） |
| `Dglab.Wave` | 无接口级依赖（唯一例外是 `WaveLibrary.cpp` 的实现单元） |
| `Dglab.Device` / `Dglab.Net` / `Dglab.Ble` | 无接口级依赖 |

模块之间出现互相 `import` 会被 `python scripts/check_module_cycles.py` 判为依赖环（已接进 `dglab_check_module_gmf` 与三平台 CI）。处理方式见 [docs/architecture.md「C++20 模块」](../docs/architecture.md#c20-模块)。

## 新增一个分区

1. `modules/<层>/<Name>.cppm`：写 `export module Dglab.<层>:<Name>;` 与声明；`module;` 段只 `#include` 对应的 GMF 头集合。
2. `src/<层>/<Name>.cpp`：写 `module Dglab.<层>;` + `import :<Name>;` 与成员定义；Q_OBJECT 分区末尾 `#include "moc_<Name>.inc"`，并用 `dglab_add_module_moc()` 接线（见 `cmake/Modules.cmake`）。
3. 在聚合单元 `Dglab.<层>.cppm` 里加 `export import :<Name>;`。
4. 需要给常规 TU 用时才加 `include/<层>/<Name>.h` 门面头，并同步 [include/README.md](../include/README.md)、[src/README.md](../src/README.md) 的表格。
