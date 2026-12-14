# 公共头文件（include）

本目录只放头文件，不放实现：实现已经在 C++20 模块里（分区声明见 [modules/README.md](../modules/README.md)，实现单元见 [src/README.md](../src/README.md)）。因此这里的头分四种形态，混用会直接编译失败。

## 四种头形态

| 形态 | 特征 | 所在目录 |
| --- | --- | --- |
| GMF 头集合 `Dglab<层>Headers.hpp` | 只有 `#include`，不含声明；供模块单元的 `module;` 段与门面头前置包含 | `core` `event` `module` `rule` `wave` `ble` `net` `device` |
| 宏头 `*_macros.hpp` | 零 include，只定义宏（宏不随模块导出） | `core` |
| 门面头 | `#pragma once` + GMF 头集合 + `import Dglab.<层>;`，供常规 TU 使用 | `core` `event` `rule` `wave` `ble` `device` |
| 常驻声明头 | 直接写声明、本身就是契约，正常 `#include` | `module/ModuleValue.h` `rule/RuleExpression.hpp` `plugin/` `ui/` |

门面头共 9 个：`core/DebugLog.h`、`core/LogExporter.h`、`core/UpdateManager.h`、`event/EventMath.h`、`rule/RuleGraph.h`、`wave/Wave.h`、`wave/WaveLibrary.h`、`ble/IOutputDevice.h`、`device/DglabDevice.h`。

## 目录结构

```text
include/
├── core/       # Dglab.Core 的 GMF 头集合、两个宏头、三个门面头
├── event/      # Dglab.Event 与 Dglab.EventModel 的 GMF 头集合、门面头
├── module/     # Dglab.Module 的 GMF 头集合与常驻声明头 ModuleValue.h
├── rule/       # Dglab.Rule 的 GMF 头集合、门面头与求值桥 RuleExpression.hpp
├── wave/       # Dglab.Wave 的 GMF 头集合与两个门面头
├── ble/        # Dglab.Ble 的 GMF 头集合与输出设备接口门面头
├── device/     # Dglab.Device 的复合 GMF 头集合与门面头
├── net/        # Dglab.Net 的 GMF 头集合
├── plugin/     # 插件契约头（常驻声明头，宿主与插件共用）
├── ui/         # 界面桥接头（常驻声明头，Q_OBJECT）
└── README.md   # 本说明文件
```

## 一、core/

| 文件 | 形态 | 内容 |
| --- | --- | --- |
| `DglabCoreHeaders.hpp` | GMF 头集合 | QObject / QJson* / QNetwork* / QTimer / nlohmann/json 与标准库头 |
| `AppConfig_macros.hpp` | 宏头 | `BEGIN_FIELD_MAP` / `FIELD` / `END_FIELD_MAP` |
| `DebugLog_macros.hpp` | 宏头 | `LOG_MODULE(...)` |
| `DebugLog.h` | 门面头 | GMF 头集合 + `DebugLog_macros.hpp` + `import Dglab.Core;` |
| `LogExporter.h` | 门面头 | `import Dglab.Core;`（被 `include/ui/LogBridge.h` 使用） |
| `UpdateManager.h` | 门面头 | `import Dglab.Core;`（Q_OBJECT 分区 `:UpdateManager`） |

## 二、event/ —— Dglab.Event 与 Dglab.EventModel

| 文件 | 形态 | 内容 |
| --- | --- | --- |
| `event/DglabEventModelHeaders.hpp` | GMF 头集合 | 事件 schema 单元（`Dglab.EventModel`）所需头 |
| `event/DglabEventHeaders.hpp` | 复合 GMF 头集合 | 串上 `DglabEventModelHeaders.hpp`，再补 QObject / QTimer / map / set 等 |
| `event/EventMath.h` | 门面头 | `import Dglab.Event;`（分区 `:EventMath`） |

## 三、module/

| 文件 | 形态 | 内容 |
| --- | --- | --- |
| `DglabModuleHeaders.hpp` | 复合 GMF 头集合 | 串上 `event/DglabEventModelHeaders.hpp`、`module/ModuleValue.h`、`plugin/IPlugin.h`、`plugin/PluginHost.h`，再补 QLibrary / QTcpServer 等 |
| `ModuleValue.h` | 常驻声明头 | `QueryPeriod` 与 `ModuleValue`：插件契约的一部分，随插件与宿主一起编译，不进模块 |

## 四、rule/

| 文件 | 形态 | 内容 |
| --- | --- | --- |
| `DglabRuleHeaders.hpp` | 复合 GMF 头集合 | 串上 `core/DglabCoreHeaders.hpp`，再补 nlohmann/json、functional、mutex、regex 等 |
| `RuleGraph.h` | 门面头 | `import Dglab.Rule;`（规则图声明在分区 `:RuleManager`，没有独立分区） |
| `RuleExpression.hpp` | 常驻声明头 | `evaluate_rule_expression()`：QJSEngine 求值桥，必须作为常规 TU 编译（`src/rule/RuleExpression.cpp`） |

## 五、wave/ 与 ble/

| 文件 | 形态 | 内容 |
| --- | --- | --- |
| `wave/DglabWaveHeaders.hpp` | GMF 头集合 | QByteArray / QString / nlohmann/json 与标准库头 |
| `wave/Wave.h` | 门面头 | `import Dglab.Wave;`（分区 `:Wave`） |
| `wave/WaveLibrary.h` | 门面头 | `import Dglab.Wave;`（分区 `:WaveLibrary`） |
| `ble/DglabBleHeaders.hpp` | GMF 头集合 | Qt Bluetooth（`QLowEnergyController` / `QBluetoothDeviceDiscoveryAgent` 等） |
| `ble/IOutputDevice.h` | 门面头 | `import Dglab.Ble;`（Q_OBJECT 抽象接口，分区 `:IOutputDevice`） |

## 六、net/ 与 device/

| 文件 | 形态 | 内容 |
| --- | --- | --- |
| `net/DglabNetHeaders.hpp` | GMF 头集合 | QtWebSockets（`QWebSocketServer` / `QWebSocket`）、QNetworkInterface |
| `device/DglabDeviceHeaders.hpp` | 复合 GMF 头集合 | 串上 `ble` + `event` + `module` 三个 GMF 头集合：数值桥用到输入设备信号与数值接口，安全策略用到 `<array>` / `<map>` |
| `device/DglabDevice.h` | 门面头 | `import Dglab.Device;`（`DeviceValueBridge` 与 `OutputSafetyPolicy` 两个分区）；被 `include/ui/DeviceController.h` 使用，模块单元的 GMF 不 include 它 |

## 七、plugin/

插件契约头全部是常驻声明头，宿主与插件两边都直接 `#include`，不经模块。

| 文件 | 内容 |
| --- | --- |
| `IPlugin.h` | `PluginLogLevel` / `PluginError` / `PluginCapability` / `PluginThreadSafety` 枚举与 `IPlugin` 纯虚基类 |
| `PluginHost.h` | `IPluginHost`：数值注册、数据接收、配置读写、通知与调度基准周期 |
| `PluginExport.h` | `PLUGIN_API_VERSION`、`PLUGIN_EXPORT`、`PLUGIN_API` 导出宏 |
| `PluginVersion.h` | 版本兼容判定 C ABI：`dglab_version_compatible()`、`dglab_sdk_satisfies()` |
| `PathFinder.h` | 程序目录查找 SDK 的 C ABI：`DGLAB_SDK_VERSION`、`dglab_sdk_version()`、`DglabSearchProfile`、`dglab_find_program()` / `dglab_find_program_in()` / `dglab_probe_program()` 与返回码 |
| `PythonRunner.h` | Python 脚本调用 SDK 的 C ABI：`dglab_run_python()` |
| `UnitySDK.h` | Unity 引擎侧 SDK 的 C ABI：`USdkBackend`、类/字段/对象句柄与 `unity_sdk_*` 入口 |

## 八、ui/

16 个桥接头，全部是常驻声明头（Q_OBJECT），由 `main.cpp` 实例化后在 QML 上下文里暴露。

| 文件                          | 内容                                             |
| ----------------------------- | ------------------------------------------------ |
| `ThemeManager.h`              | 主题令牌（QML 单例 `Theme`）                     |
| `AppBridge.h`                 | 应用信息、页面导航与反馈消息级别                 |
| `DeviceController.h`          | 中转服务启停、配对载荷、强度/波形/清除下发与回传 |
| `HomeBridge.h`                | 首页通道面板数据                                 |
| `ModuleBridge.h`              | 模块页数据与操作                                 |
| `WaveBridge.h`                | 波形库与波形编辑器草稿                           |
| `EventBridge.h`               | 插件事件页：通道输出、映射与触发流水             |
| `RuleGraphBridge.h`           | 规则图编辑器桥接                                 |
| `LogBridge.h`                 | 界面日志收集与导出                               |
| `MarketBridge.h`              | 插件市场：远端索引拉取与安装状态                 |
| `NoticeBridge.h`              | 注意事项资源（`assets/notices.json`）读取与展示  |
| `QrImageProvider.h`           | 二维码图像提供者（`image://dglabqr`）            |
| `ModuleBannerImageProvider.h` | 插件侧车头图提供者（`image://modulebanner`）     |
| `UpdateBridge.h`              | 更新界面桥接（QML 上下文属性 `updateBridge`）    |
| `TrayController.h`            | 系统托盘：图标与三项菜单、主窗口关闭落点         |
| `UiConnector.h`               | QML↔C++ 连接集中点（按 `objectName` 建立连接）   |

## 头文件约定

- **门面头不进 GMF**：GMF 里只允许 `#include`，门面头带 `import`，一旦被模块的 GMF 包含就编译不过。
- **GMF 头集合只做包含**：往里加声明会让模块单元与常规 TU 看到两份不同的定义。
- **宏头保持零 include**：`AppConfig_macros.hpp` / `DebugLog_macros.hpp` 被 GMF 头集合与门面头共用，带上依赖会连累两者。
- **只有常规 TU 需要的类型才加门面头**：模块内部引用直接 `import :<分区>`，多一个门面头就多一份要维护的对应关系。
- **常驻声明头不迁入模块**：`ModuleValue.h` 与 `RuleExpression.hpp` 之所以留在头里，是因为插件与 QJSEngine 求值都必须按常规 TU 编译。

## 分区、构建与协议细节的出处

| 内容 | 出处 |
| --- | --- |
| 蓝牙 / 中转服务 / 波形帧 / 规则图等协议口径 | [docs/reference.md](../docs/reference.md) 的「设备协议」「波形数据」「规则图」 |
| 分区划分、GMF、moc 接线、依赖环检查 | [modules/README.md](../modules/README.md) 与 [docs/architecture.md](../docs/architecture.md) 的「C++20 模块」 |
| 每个 `.cpp` 的职责 | [src/README.md](../src/README.md) |
| QML `objectName` 契约与控件约定 | [src/ui/README.md](../src/ui/README.md) |
| 插件接口、宿主能力与构建 | [docs/plugin-development.md](../docs/plugin-development.md)、[plugins/README.md](../plugins/README.md) |
| 第三方依赖与编译器门槛 | [docs/architecture.md](../docs/architecture.md) 的「构建依赖」 |
