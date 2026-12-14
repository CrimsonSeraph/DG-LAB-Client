# 社区插件模板

本目录是 DG-LAB-Client 动态库插件的起步模板，演示 `IPlugin` 接口实现、数值注册、宿主配置读取与 `extern "C"` 导出约定。模板本身不参与构建，复制出去改写成你自己的插件即可。

## 目录结构

```text
docs/community_plugin_template/
├── README.md            # 本说明
├── ExamplePlugin.h      # 插件类声明
├── ExamplePlugin.cpp    # 实现 + 导出三件套
└── meta/
    └── plugin.json      # 展示元数据与事件声明侧车（字段示例）
```

## 快速开始

1. 复制整个目录到 `plugins/<你的插件名>/`，例如 `plugins/myplugin/`。
2. 重命名 `ExamplePlugin.h` / `ExamplePlugin.cpp` 为 `MyPlugin.h` / `MyPlugin.cpp`，类名改为 `MyPlugin`，`name()` 改成你的模块标识（如 `myplugin`）。
3. 改写 `initialize()` 里的数值列表与数据来源，`uninitialize()` 与 `initialize()` 保持对称。
4. 改写 `meta/plugin.json` 的展示字段。
5. 在本插件目录的 `CMakeLists.txt` 里注册（见下文），配置时加 `-DDGLAB_BUILD_PLUGINS=ON` 重新构建。

## 插件名即模块标识

- `IPlugin::name()` 返回**模块标识**：纯 ASCII、小写，供规则引用（`{id:xxx}` 形式的数值选择）与模块查询使用。
- 侧车 `plugin.json` 的 `name` 字段是**展示名**，可以是中文，只用于模块页展示。
- 两者解耦：改展示名不影响规则引用；改模块标识会让既有规则失效。

## plugin.json 字段

侧车文件放在 `meta/plugin.json`，字段全部可选，缺失或 JSON 损坏时模块页回退到默认展示名。

| 字段          | 类型     | 说明                                       |
| ------------- | -------- | ------------------------------------------ |
| `id`          | string   | 插件标识，约定与 `name()` 一致             |
| `name`        | string   | 展示名（模块页标题）                       |
| `version`     | string   | 插件版本，建议与 `version()` 一致          |
| `author`      | string   | 作者                                       |
| `description` | string   | 一句话简介                                 |
| `banner`      | string   | 头图文件名，相对侧车目录；留空则不显示头图 |
| `tags`        | string[] | 标签，模块页显示为徽标                     |
| `events`      | object[] | 事件声明（触发容器与子选项），示例见下文   |

### 事件声明示例（events）

模板插件注册的数值 id 是 `example_value`，可在侧车里声明该数值的变化事件，`options` 是事件下的输出变体（子选项），留空数组表示该事件没有子选项（映射中按子选项 id `default` 读取）：

```json
{
    "events": [
        {
            "id": "manual_change",
            "label": "数值变化",
            "trigger": { "value": "example_value", "compare": "increase", "amount": 1 },
            "options": [{ "id": "small", "label": "小幅" }]
        }
    ]
}
```

`compare` 取 `any` / `increase` / `decrease` / `cross_above` / `cross_below`，`compare=any` 时 `amount` 忽略；`increase` / `decrease` 的 `amount` 是最小变化量，`cross_above` / `cross_below` 为严格穿越（等于阈值或首次写入都不触发）。事件如何映射到输出通道、输出强度如何合成，见 [事件与映射](../reference.md#事件声明与映射)。

## CMake 注册

插件目录里的 `CMakeLists.txt` 使用 `dgl_add_plugin`（定义在 `cmake/Plugins.cmake`），路径相对插件自身目录：

```cmake
dgl_add_plugin(dgl_my_plugin
	SOURCES
		MyPlugin.h
		MyPlugin.cpp
	QT_LIBS Qt::Core Qt::Network
	META_DIR meta
)

# 插件与宿主共用同一个 SDK 动态库；SDK 随应用分发，不打进插件 zip
target_link_libraries(dgl_my_plugin PRIVATE dglab_plugin_sdk)
```

根 `CMakeLists.txt` 不需要改：`DGLAB_BUILD_PLUGINS=ON` 时它扫描 `plugins/<插件名>/CMakeLists.txt` 并 `add_subdirectory`。

- `SOURCES` 必填，插件源码与头文件一并列出。
- `QT_LIBS` 按需追加（`Qt::Core` 必选，HTTP 用 `Qt::Network`，WebSocket 用 `Qt::Network Qt::WebSockets`）。
- `META_DIR` 指向**放侧车文件的目录**，可写多个；未指定则只复制动态库。
- `dgl_add_plugin` 已把 `include/plugin` 与 `include/module` 加入包含路径，插件源码 `#include "PluginHost.h"` 即可（它带入 `IPlugin.h` 与 `ModuleValue.h`）。

## 构建与部署

1. 配置时加 `-DDGLAB_BUILD_PLUGINS=ON` 并构建（插件默认不参与 app 构建）。
2. 构建后 `dgl_add_plugin` 的 `POST_BUILD` 步骤把动态库复制到 `<构建目录>/plugins/`，并把 `META_DIR` 内容整体复制到 `<构建目录>/plugins/<目标名>/`。
3. 打开该开关时安装规则 `dgl_install_plugins()` 也会把同样的布局装到 `<安装目录>/plugins/` 与 `<安装目录>/plugins/<目标名>/`；关闭时安装包里没有 `plugins/`。
4. 启动主程序，在模块页点击「启用」加载插件。

## META_DIR 必须指向侧车子目录

`dgl_add_plugin` 用 `copy_directory` 把 `META_DIR` 的内容整体搬到 `<目标名>/` 下，因此：

- 正确：`META_DIR meta`（相对插件自身目录）→ 部署为 `<exe>/plugins/dgl_my_plugin/plugin.json`。
- 错误：`META_DIR .` → 插件源码目录被整份复制进部署目录，源码混入安装包。

宿主按「动态库主干名」定位侧车：`<exe>/plugins/<动态库主干名>/plugin.json`。`dgl_add_plugin` 已把主干名固定为等于目标名（`PREFIX ""`，无 `lib` 前缀），所以目录名就是 `dgl_my_plugin`。

## 调用插件 SDK 与运行自带脚本

`dglab_plugin_sdk` 是与宿主共用的共享库，随应用分发、与可执行文件同级（插件 zip 不带它）。模板插件要调用 SDK，先给插件目标补一行链接：

```cmake
target_link_libraries(dgl_my_plugin PRIVATE dglab_plugin_sdk)
```

`dgl_add_plugin` 已经把 `include/plugin` 放进包含路径，源码里直接 `#include "PathFinder.h"` / `#include "PythonRunner.h"`。

### 查找程序目录

查找线索写在侧车 `requires.paths[].find`，插件读侧车后组装 `DglabSearchProfile` 调 SDK：

```cpp
#include "PathFinder.h"

const char* const exes[] = {"example.exe"};
DglabSearchProfile profile{};
profile.steam_name = "Example Game";
profile.exe_names = exes;
profile.exe_count = 1;
profile.prefer_steam = 1;

DglabFindResult found{};
const int code = dglab_find_program(&profile, &found);
if (found.found != 0) {
    // found.path 是找到的目录，found.source 是命中来源
    // 来源取 steam-registry / steam-known / steam-vdf / known-path 之一
}
```

用户选定路径后的校验用 `dglab_probe_program(path, &profile, &found)`，只在给定目录内查找用 `dglab_find_program_in(root, &profile, &found)`；全部返回码与 `source` 含义见 [plugin-sdk.md](../plugin-sdk.md)。

### 运行自带的 Python 脚本

脚本放 `meta/python/` 下，构建后随 `META_DIR` 落到 `<exe>/plugins/<目标名>/python/`，运行时由 SDK 拉起宿主配置里的解释器：

```cpp
#include "PluginHost.h"
#include "PythonRunner.h"

#include <QByteArray>
#include <QCoreApplication>
#include <cstddef>
#include <string>

std::string MyPlugin::run_script() {
    const std::string interpreter = host_->get_config_value("python.path", "python");
    const QString script_path = QCoreApplication::applicationDirPath() +
        QStringLiteral("/plugins/dgl_my_plugin/python/read_stats.py");
    const QByteArray script = script_path.toUtf8();

    char out[4096] = {};
    char err[1024] = {};
    const int code = dglab_run_python(interpreter.c_str(), script.constData(), nullptr, 5000, out,
        sizeof(out), err, sizeof(err));
    if (code == DGLAB_PYTHON_OK) return std::string(out);
    PLUGIN_LOG(this, PluginLogLevel::Warn, "运行脚本失败，错误码 " << code << "：" << err);
    return std::string();
}
```

`dgl_my_plugin` 换成你自己的插件目标名。示例里的 `applicationDirPath()` 是宿主可执行文件目录，macOS 上是 `DG-LAB-Client.app/Contents/MacOS`，插件目录因此在 `Contents/MacOS/plugins`；它只用于插件自己的 `python/`、`plugin.json` 这类文件，宿主的 `config/`、`assets/` 由宿主按资源根解析。超时、输出截断与各错误码的处置见 [插件开发](../plugin-development.md) 的「随插件分发的 Python 脚本」。

## 构建约束

- 插件类**不继承 `QObject`**、不使用 `Q_OBJECT`：插件构建不经过 moc，定时器/网络/WebSocket 一律用 lambda 表达式连接（`QObject::connect(sender, signal, context, lambda)`），`context` 用对应的 `QObject` 指针。
- 只 include `include/plugin` 下的头文件（`ModuleValue` 等由 `PluginHost.h` 带入，不直接 include `include/module` 与其它宿主内部目录）；跨模块 `new`/`delete` 属未定义行为。
- 失败返回 `PluginError` 错误码，不抛异常；日志统一走 `PLUGIN_LOG(this, 级别, 内容)`。

接口与宿主能力的完整说明见 [`plugins/README.md`](../../plugins/README.md)，工程级插件开发指南见根 [`README.md`](../../README.md) 的「插件开发指南」小节。
