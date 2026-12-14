# 插件目录（module）

本目录存放 **动态库插件** 的源码。插件是符合 `IPlugin` 接口的动态库模块，由主程序（`ModuleManager`）在启动时扫描并动态加载/卸载，实现数值模块的热插拔扩展，无需重新编译主程序。

> 运行时扫描目录为 **可执行文件旁的 `plugins/` 目录**（不是本源码目录）；构建后插件 DLL 由 CMake `POST_BUILD` 自动复制到该目录。扫描路径可通过 `config/main.json` 的 `app.module.path` 更改。

## 构建与分发

- **每个插件自带 `CMakeLists.txt`**（`plugins/warthunder/CMakeLists.txt`、`plugins/gsi/CMakeLists.txt`）：在自己的目录里调用 `dgl_add_plugin`，宿主侧的公共源码与头文件由 `dgl_add_plugin` 以工程根目录为基准补上。
- **默认不参与 app 构建**：根 `CMakeLists.txt` 的 `option(DGLAB_BUILD_PLUGINS ... OFF)` 为 OFF 时根本不进 `plugins/` 子目录，插件的 `install()` 规则也就不存在，`cmake --install` 出来的安装目录与安装包里没有 `plugins/`。「安装包不含插件」是既定契约，三个 app 构建工作流都对它做反向断言。
- **本地调试插件**：配置时加 `-DDGLAB_BUILD_PLUGINS=ON`，根脚本扫描 `plugins/<插件名>/CMakeLists.txt` 并 `add_subdirectory`，构建后插件动态库与侧车落到 `<输出目录>/plugins/`，宿主启动即可扫描到。
- **发布**：插件版本由 `.github/workflows/plugin-release.yml` 单独构建与发布（该工作流配置时同样打开 `DGLAB_BUILD_PLUGINS=ON`），产物是插件仓库 Release 上的 `<插件>-<版本>-<平台>.zip`，不经过 app 安装包。两条发布线的分工见 [../docs/distribution.md](../docs/distribution.md)。

## 目录结构

```text
plugins/
├── gsi/                # CS2 GSI 插件
│   ├── CMakeLists.txt  # 插件自己的构建脚本
│   └── ...
├── warthunder/         # 战争雷霆遥测插件
│   ├── CMakeLists.txt  # 同上
│   └── ...
├── aliceincradle/      # Alice in Cradle 数据插件
│   ├── CMakeLists.txt  # 同上，Windows 下另定义 aliceincradle_reader 目标
│   ├── ingame/         # 游戏内原生读取端
│   ├── shim/           # BepInEx 5 shim，dotnet build 单独构建
│   └── ...
└── README.md           # 本说明文件
```

社区插件模板（不参与构建）位于 [`docs/community_plugin_template/`](../docs/community_plugin_template/README.md)，复制到本目录下即可改成新插件。

## 插件清单

| 源码目录 | CMake 目标名 | 链接库 | 说明 |
| --- | --- | --- | --- |
| `plugins/gsi/` | `dgl_gsi_plugin` | `Qt::Core Qt::Network` | CS2 GSI 数据接收与数值输出 |
| `plugins/warthunder/` | `dgl_warthunder_plugin` | `Qt::Core Qt::Network` | 轮询本地空战遥测，输出速度/高度/有效性 |
| `plugins/aliceincradle/` | `dgl_aliceincradle_plugin` | `Qt::Core` | Alice in Cradle 的生命/魔力/兴奋度/高潮次数；游戏内读取端 `aliceincradle_reader` 配 BepInEx 5 shim |

## 源码组织与命名约定

每个插件一个子目录，包含：

| 文件 | 说明 |
| --- | --- |
| `XxxPlugin.h` | 插件类声明（类名以 `Plugin` 结尾，继承 `IPlugin`） |
| `XxxPlugin.cpp` | 实现 + `extern "C"` 导出三件套（`get_plugin_api_version`/`create_plugin`/`destroy_plugin`） |
| `meta/plugin.json` | 展示元数据侧车（可选） |
| `README.md` | 插件自身说明（可选） |
| `CHANGELOG.md` | 插件版本变更记录（`## [版本] - 日期` 分节，发布时按侧车 `version` 抽取） |
| `docs/release-notes.md` | 插件面向用户的更新摘要（`## 版本 - 日期` 分节；发布 Release 正文优先取这里，未命中回退 `CHANGELOG.md`） |

- **插件名即模块标识**：`IPlugin::name()` 返回纯 ASCII 模块标识（如 `warthunder`），供规则引用与模块查询；展示名（可为中文）放侧车 `plugin.json` 的 `name` 字段，两者解耦。
- **CMake 目标名**：`dgl_<插件名>_plugin`；`dgl_add_plugin` 会设置 `PREFIX ""`，使动态库主干名等于目标名（Windows/Linux 都不带 `lib` 前缀）。
- **插件类不继承 `QObject`**、不使用 `Q_OBJECT`：插件构建不经过 moc，定时器/网络/WebSocket 用 lambda 连接（`QObject::connect(sender, signal, context, lambda)`，`context` 传对应的 `QObject` 指针）。

## 展示元数据侧车（plugin.json）

模块页的名称、作者、简介、头图、版本与标签来自侧车 `plugin.json`，源码侧固定放在 `plugins/<插件名>/meta/plugin.json`，部署后位于 `<exe>/plugins/<目标名>/plugin.json`（宿主按动态库主干名定位该目录）。字段全部可选，缺失或 JSON 损坏时回退到既有展示名称。

| 字段 | 类型 | 说明 |
| --- | --- | --- |
| `id` | string | 插件标识，约定与 `name()` 一致 |
| `name` | string | 展示名 |
| `version` | string | 插件版本 |
| `author` | string | 作者 |
| `description` | string | 一句话简介 |
| `banner` | string | 头图：纯文件名（文件与该插件的侧车同目录）或绝对 http(s) URL，留空则不显示；文件名由宿主按 `image://modulebanner/<插件文件名>/<banner>` 读取，URL 直接交给 `Image` 加载 |
| `tags` | string[] | 标签 |
| `sdk` | string | 所需 SDK 版本（如 `2.0.x`）：major 相等且 minor 不小于要求，patch 忽略；缺失按不兼容处理，插件显示「已禁用」且启用被拒 |
| `requires` | object | `{"paths": [{id, label, kind, find{steam, dirs, exe, prefer_steam}}]}`；插件面板按它显示路径输入框，值存插件配置 `paths.<id>`（`kind` 取 `dir` 或 `exe`） |
| `config` | object[] | `[{id, label, type, default}]` 插件配置键默认值（短键，存 `<配置目录>/plugins/<插件id>.json`） |

侧车随插件在插件自己的 `CMakeLists.txt` 中注册，`META_DIR` 必须指向 **侧车子目录**（不是插件源码目录），路径相对插件自身目录解析：

```cmake
dgl_add_plugin(dgl_warthunder_plugin
	SOURCES
		WarThunderPlugin.h
		WarThunderPlugin.cpp
	QT_LIBS Qt::Core Qt::Network
	META_DIR meta
)
```

`dgl_add_plugin` 用 `copy_directory` 把 `META_DIR` 的内容整体复制到 `<exe>/plugins/<目标名>/`；若把插件源码目录当作 `META_DIR`，源码会被一起复制进部署目录。`META_DIR` 可写多个目录，未指定时只复制动态库。

头图有两种来源。侧车同目录的普通图片文件放进 `plugins/<插件名>/meta/` 就会随整目录一起部署到 `<exe>/plugins/<目标名>/`（`copy_directory` 复制的是目录内容，不只 `plugin.json`），侧车只写文件名，宿主用 `image://modulebanner/<插件文件名>/<banner>` 读取；或者侧车写绝对 http(s) URL，宿主直接把 URL 当 `Image.source` 联网加载，不经过该提供器。文件缺失、不是图片、`banner` 里带路径分隔符或 URL 不是 http(s) 时按无图处理（插件卡与详情页都保持空态）。

本仓库不自带第三方游戏封面：CS2 与战争雷霆的头图由 [DG-LAB-Client-Plugin](https://github.com/CrimsonSeraph/DG-LAB-Client-Plugin) 仓库的 `banners/` 分发，侧车只写 URL；版权归属见 [NOTICE.md](../NOTICE.md)。

### 事件声明（events）

侧车的 `events` 数组声明「什么数值变化算一次事件」，事件下的 `options` 是输出变体（子选项）；用户在 `user.json` 的 `app.plugins.<模块名>` 里决定每个子选项输出到哪个通道、加多少。字段全部可选，缺省表示该插件不产生事件。

| 字段 | 类型 | 说明 |
| --- | --- | --- |
| `events` | object[] | 事件声明数组 |
| `events[].id` | string | 事件标识，`user.json` 的 `events` 键引用它 |
| `events[].label` | string | 事件展示名 |
| `events[].trigger.value` | string | 引用本插件已注册的数值 id |
| `events[].trigger.compare` | string | `any` / `increase` / `decrease` / `cross_above` / `cross_below` |
| `events[].trigger.amount` | number | 比较阈值或最小变化量，`compare=any` 时忽略 |
| `events[].options` | object[] | 子选项数组，可为空数组（为空时映射按隐式子选项 `default` 读取） |
| `events[].options[].id` | string | 子选项标识，映射配置的 `options` 键引用它 |
| `events[].options[].label` | string | 子选项展示名 |

```json
{
    "events": [
        {
            "id": "hurt",
            "label": "受伤",
            "trigger": { "value": "hp", "compare": "decrease", "amount": 1 },
            "options": [{ "id": "light", "label": "轻伤" }]
        }
    ]
}
```

触发判定（`increase` / `decrease` 比较最小变化量，`cross_above` / `cross_below` 为严格穿越且首次写入不触发）、映射结构与输出合成规则见 [`docs/reference.md`](../docs/reference.md#事件声明与映射)。

## 插件快速上手

### 接口与宿主能力

- **插件接口**: `include/plugin/IPlugin.h` —— 生命周期（`initialize`/`uninitialize`/`cleanup`/`can_unload`）、自描述（`name`/`version`/`api_version`/`capabilities`/`dependencies`）、线程安全声明、`on_host_period_changed` 周期通知。
- **宿主上下文**: `include/plugin/PluginHost.h` —— `IPluginHost` 提供数值注册/写入、数据接收（`listen_data`/`register_data_handler`）、配置读写（`get_config_value`/`set_config_value`）、基础周期与用户通知（`notify`）。
- **导出宏**: `include/plugin/PluginExport.h` —— `PLUGIN_EXPORT`/`PLUGIN_API` 与 `PLUGIN_API_VERSION`。

### 最小示例（骨架）

```cpp
// MyPlugin.h
#include "PluginHost.h"

class MyPlugin : public IPlugin {
public:
    std::string name() const override { return "myplugin"; }
    std::string version() const override { return "0.1.0"; }
    PluginError initialize() override;   // 注册数值、启动数据来源
    void uninitialize() override;        // 注销数值与数据来源
};

// MyPlugin.cpp
PluginError MyPlugin::initialize() {
    if (!host_) {
        return PluginError::NotInitialized;
    }
    std::vector<ModuleValue> values;
    values.emplace_back("my_value", "我的数值", QueryPeriod::SECOND, "field");
    host_->register_module_values(name(), values, {"A", "B"});
    PLUGIN_LOG(this, PluginLogLevel::Info, "插件初始化完成");
    return PluginError::Ok;
}

extern "C" {
PLUGIN_EXPORT const char* get_plugin_api_version() { return PLUGIN_API_VERSION; }
PLUGIN_EXPORT IPlugin* create_plugin() { return new MyPlugin(); }
PLUGIN_EXPORT void destroy_plugin(IPlugin* plugin) { delete plugin; }
}
```

### CMake 注册

新插件在**自己的目录**里注册（`plugins/myplugin/CMakeLists.txt`，Tab 缩进）：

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

`SOURCES` 与 `META_DIR` 相对插件自身目录；根 `CMakeLists.txt` 用 `file(GLOB ... CONFIGURE_DEPENDS)` 扫描 `plugins/<插件名>/CMakeLists.txt` 并 `add_subdirectory`，新增插件目录后重新配置即可被发现，不需要改根脚本。

`dgl_add_plugin`（`cmake/Plugins.cmake`）负责：编译时定义 `PLUGIN_BUILD`、加入 `include/plugin` 与 `include/module` 包含路径、编入 `src/module/ModuleValue.cpp`（这三者以 `${PROJECT_SOURCE_DIR}` 为基准，因为调用点在插件子目录里）、设置无前缀主干名、构建后复制动态库与侧车、登记安装规则。

### 扫描与加载

- 主程序扫描 `*.dll`/`*.so`/`*.dylib` 文件作为插件候选，**默认只扫描不加载**（插件中心卡片显示「未启用」，点「启用」加载）。
- `app.module.scan_load=true` 时扫描即加载（调试用）。
- 加载流程: `QLibrary` → API 版本校验 → 依赖校验 → `create_plugin` → `attach_host` + `set_log_callback` → `initialize()`。
- 卸载流程: `can_unload()` → `uninitialize()` → `cleanup()` → `destroy_plugin()` → `QLibrary::unload`。

## 规范要求

- **日志**: 插件内部使用 `PLUGIN_LOG(this, level, ...)` 宏（不直接使用 `LOG_MODULE`），由宿主统一记录，类名/方法名自动为插件名称与函数名。
- **内存隔离**: 插件实例在插件内 `new`，宿主仅调用 `destroy_plugin`；禁止跨模块 `new`/`delete`、禁止静态全局变量。
- **错误处理**: 失败操作返回 `PluginError` 错误码，不抛异常。
- **ABI 兼容**: 必须与主程序使用同一工具链（MinGW g++ + Qt）构建。
- **API 版本**: `PLUGIN_API_VERSION` 为三段语义版本，破坏性变更递增 major，新增接口递增 minor，修复递增 patch；侧车 `sdk` 声明所需 SDK 版本。
- **插件配置**: 短键读写 `<配置目录>/plugins/<插件id>.json`（经 `host_->get_config_value/set_config_value`）；`app.` 前缀键仍读写宿主 user 配置。

## 详细说明

完整的插件接口说明、导出约定、宿主能力表格、构建示例与加载流程，请参阅根目录 [README.md](../README.md) 的“插件开发指南”小节；起步模板见 [`docs/community_plugin_template/`](../docs/community_plugin_template/README.md)。
