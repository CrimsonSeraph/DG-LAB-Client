# 插件开发

插件把外部数据源接进宿主：宿主负责扫描、加载、调度与日志，插件只实现 `IPlugin` 接口。可编译的模板见 [community_plugin_template/README.md](community_plugin_template/README.md)。

## 目录与构建

- 源码目录 `plugins/<插件>/`，每个插件目录自带 `CMakeLists.txt`。
- 运行时扫描目录为 `<程序目录>/plugins/`，路径由 `config/main.json` 的 `app.module.path` 配置，`app.module.scan_load` 控制「扫描即加载」。
- 插件不参与 app 构建（`DGLAB_BUILD_PLUGINS=OFF`）；本地调试传 `-DDGLAB_BUILD_PLUGINS=ON`，发布走 `.github/workflows/plugin-release.yml`（见 [distribution.md](distribution.md)）。

插件在自己的目录里用 `cmake/Plugins.cmake` 的 `dgl_add_plugin(<目标名> ...)` 注册，参数四项：`SOURCES`（必填）、`QT_LIBS`（按需链接的 Qt 模块）、`META_DIR`（侧车目录）。`SOURCES` 与 `META_DIR` 相对插件自身目录：

```cmake
dgl_add_plugin(dgl_my_plugin
	SOURCES
		MyPlugin.h
		MyPlugin.cpp
	QT_LIBS
		Qt::Core
		Qt::Network        # 按需
		Qt::WebSockets     # 按需，WebSocket 类插件追加
	META_DIR meta
)

# 插件与宿主共用同一个 SDK 动态库；SDK 随应用分发，不打进插件 zip
target_link_libraries(dgl_my_plugin PRIVATE dglab_plugin_sdk)
```

include 路径（`include/plugin`、`include/module`）、`PLUGIN_BUILD` 编译定义、`ModuleValue` 编译、`PREFIX ""`（动态库主干名恒等于目标名），以及构建后复制到 `plugins/` 目录，全部由 `dgl_add_plugin` 处理；这些宿主侧路径以 `${PROJECT_SOURCE_DIR}` 为基准。根 `CMakeLists.txt` 在 `DGLAB_BUILD_PLUGINS=ON` 时用 `file(GLOB ... CONFIGURE_DEPENDS)` 扫描 `plugins/*/CMakeLists.txt`，新增插件目录不改根脚本。

`META_DIR` 指向存放 `plugin.json` 的侧车目录：配置期解析为绝对路径，构建后连同动态库复制到 `<程序目录>/plugins/<目标名>/`，安装时同样随动态库落位。宿主按 `<插件目录>/<动态库主干名>/plugin.json` 读取。

`EXTENSIONS` 声明插件使用的 SDK 扩展（目前支持 `unity_bepinex5`）：构建期自动链接接口目标 `dglab_sdk_unity_bepinex5`（自带核心 SDK 与 PathFinder），并把扩展要求注入复制后的 `plugin.json`（作者不用手写）：写入 `extensions`；`platforms` 取扩展支持平台与插件原有 `platforms` 的交集（无交集时构建失败、不生成该插件）；给带程序名（`find.exe` 非空）的路径要求挂上 `requires.paths[].files` 的 BepInEx 5 文件要求，同程序名（`find.exe` 首项，忽略大小写）的路径要求去重只留一条；没有这类路径要求时追加一条空的 `game_dir`（用户手动选目录）。`unity_bepinex5` 支持平台：`windows-x64`、`linux-x64`、`macos-x64`（不含 macos-arm64）。

```cmake
dgl_add_plugin(dgl_my_plugin ... EXTENSIONS unity_bepinex5)
```

## 接口（IPlugin，`include/plugin/IPlugin.h`）

插件继承 `IPlugin` 并实现：

| 分组 | 方法 | 说明 |
| --- | --- | --- |
| 自描述 | `name()` / `version()` / `api_version()` | 插件名称（同时是模块名与日志类名）、版本号、API 版本 |
| 自描述 | `capabilities()` / `dependencies()` | 能力标志（`ProvidesValues` / `ConsumesData` / `HasSettingsUi`）与依赖插件名列表（宿主加载前校验） |
| 线程安全 | `thread_safety()` | 声明的调用线程要求（默认仅主线程） |
| 生命周期 | `initialize()` | 注册数值、注册数据处理器、启动服务（返回 `PluginError`） |
| 生命周期 | `uninitialize()` | 注销数值与处理器、停止服务 |
| 生命周期 | `cleanup()` / `can_unload()` | 资源清理 / 卸载前检查（拒绝时保持已加载） |
| 周期通知 | `on_host_period_changed()` | 宿主查询周期变化时调用（可选实现） |
| 配置通知 | `on_config_changed(key)` | 宿主修改插件配置（含面板路径输入）后调用（可选实现） |
| 日志 | `set_log_callback()` / `log()` | 日志回调注入，插件用 `PLUGIN_LOG(this, level, ...)` 上报 |

数值由 `ModuleValue` 构造，可带可选的最小/最大值：`ModuleValue("health", "当前血量", QueryPeriod::QUARTER_SECOND, "m_iHealth", 0, 100)`（空表示无上下限）。插件详情的「数值」页签按 `最小值 ~ 最大值` 显示，两端都没配置显示「范围未知」，单端缺失显示 —；写入时自动钳制到范围。

### 动态库导出

通过 `extern "C"` 导出三个符号（`include/plugin/PluginExport.h` 提供 `PLUGIN_EXPORT` 宏）：

```cpp
extern "C" {
PLUGIN_EXPORT const char* get_plugin_api_version();  // 返回 PLUGIN_API_VERSION，宿主按 major 相等且 minor 达标校验
PLUGIN_EXPORT IPlugin* create_plugin();      // 创建实例（插件内部 new）
PLUGIN_EXPORT void destroy_plugin(IPlugin*); // 销毁实例（插件内部 delete）
}
```

## 宿主能力（IPluginHost，`include/plugin/PluginHost.h`）

宿主在加载插件后通过 `attach_host()` 注入上下文，插件在生命周期方法中调用：

| 能力 | 方法 | 说明 |
| --- | --- | --- |
| 数值 | `register_module_values()` / `unregister_module()` / `set_value()` | 注册/注销模块、写入数值（变化触发规则计算） |
| 数据接收 | `listen_data()` / `register_data_handler()` / `unregister_data_handler()` / `stop_listening_data()` | 共享 `DataListener`：监听端口、按 (source, type) 注册处理器 |
| 配置 | `get_config_value()` / `set_config_value()` | 短键读写插件配置文件 `<配置目录>/plugins/<插件id>.json`（如 `paths.game_dir`、`port`）；`app.` 前缀键仍读写宿主 user 配置 |
| 基础信息 | `base_period_ms()` | 当前调度基准周期（用于 throttle 等计算） |
| 通知 | `notify()` | 用户可见通知（宿主弹窗，如「需重启游戏」） |

数据包信封格式：`{"source": "<模块名>", "type": "<信息类型>", "data": {...}}`；无信封数据（如 CS2 GSI）回退到监听器默认来源。

## 约定

- 日志：插件用 `PLUGIN_LOG(this, level, ...)` 上报（类名与方法名自动取插件名与函数名），由宿主统一记录。
- 内存：插件实例在插件内 `new`，宿主只调用 `destroy_plugin` 销毁；数据结构的分配与释放都在同一侧完成，插件内不使用静态全局变量。
- 错误处理：可能失败的操作返回 `PluginError` 错误码，不抛异常穿过接口。
- 命名：插件类名以 `Plugin` 结尾（如 `CS2GsiPlugin`），导出函数使用上面三个固定名。
- ABI：插件与主程序使用同一工具链与同一 Qt 版本构建。
- API 版本：`PLUGIN_API_VERSION` 为三段语义版本，破坏性变更递增 major，新增接口递增 minor，修复递增 patch；宿主按 major 相等且 minor 不小于要求判定。

## 侧车 plugin.json

侧车随动态库放在 `plugins/<目标名>/plugin.json`，展示字段均可选，缺失时回退到插件自描述的名称：

```json
{
    "id": "my_plugin",
    "name": "我的插件",
    "version": "0.1.0",
    "author": "你的 GitHub 名字",
    "description": "一句话说明插件输出的数值",
    "banner": "",
    "tags": ["示例"],
    "sdk": "2.0.x",
    "requires": {
        "paths": [
            {
                "id": "game_dir",
                "label": "游戏目录",
                "kind": "dir",
                "find": {
                    "steam": "Alice in Cradle",
                    "dirs": ["AliceInCradle"],
                    "exe": ["AliceInCradle.exe"],
                    "prefer_steam": true
                }
            }
        ]
    },
    "config": [{ "id": "port", "label": "监听端口", "type": "int", "default": 0 }]
}
```

| 字段 | 说明 |
| --- | --- |
| `id` | 插件标识，缺省为动态库主干名；插件配置文件名 `<配置目录>/plugins/<id>.json` 与路径键 `paths.<路径id>` 都按它定位 |
| `sdk` | 所需 SDK 版本，形如 `2.0.x`；缺失按不兼容处理：扫描即标记「已禁用」并显示原因，启用被拒 |
| `requires.paths[]` | 插件需要的外部程序：`id`、`label`、`kind`（`dir` 或 `exe`）、`find{steam, dirs, exe, prefer_steam}` |
| `config[]` | 配置键默认值：`id`（短键）、`label`、`type`、`default` |
| `events` | 事件声明，语义见 [reference.md](reference.md#事件声明与映射) |
| `platforms` | 可选：允许的平台列表（`windows-x64` / `linux-x64` / `macos-x64` / `macos-arm64`），空或缺失 = 不限；构建期会与扩展支持平台取交集，宿主扫描时不在列表内即「已禁用」并给出原因 |
| `extensions` / `requires.paths[].files` | 构建期由 `dgl_add_plugin(... EXTENSIONS ...)` 注入，作者不用写：`extensions` 为扩展标识列表；`files` 为必须与程序同目录的附加文件要求（`[{id, label, files:[{name, windows, macos, linux}]}]`，未写平台名时用 `name`，都空则该平台不要求） |

- 插件中心卡片与详情页按 `requires.paths` 显示路径输入框：一条直接内嵌，多条收进「编辑插件所需文件路径」对话框；没有 `requires` 的插件不显示输入框。
- 路径输入框占位文本为当前已保存路径，空时显示「请输入插件所需程序路径」；「选择…」菜单可选目录或程序，选中后经 SDK 校验（目录内自动查找所需程序、文件按 `exe` 名单校验），通过即写入 `paths.<id>` 并通知插件 `on_config_changed`。

`banner` 有两种写法：

- 纯文件名：图片与侧车同目录，宿主按插件安装目录读取，源形如 `image://modulebanner/<插件文件名>/<文件名>`。
- 绝对 `http(s)` URL：宿主直接把 URL 当 `Image.source` 联网加载，适合不随插件分发的大图。

相对路径、`file://`、带路径分隔符或盘符的写法按无图处理。发布打包会过滤侧车目录下的图片与 `banner*` 文件，所以纯文件名只在本地构建目录生效；分发出去的插件在市场卡片上显示封面需填绝对 https URL（市场条目的 `banner` 取自这个字段）。

`events` 字段的语义见 [reference.md](reference.md#事件声明与映射)。

## 加载与卸载

1. 扫描：主程序启动时扫描插件目录（`*.dll` / `*.so` / `*.dylib`），默认只扫描不加载，插件中心卡片显示「未启用」；`app.module.scan_load=true` 时扫描即加载。侧车 `sdk` 与宿主 `DGLAB_SDK_VERSION` 不兼容的插件在扫描阶段即标记「已禁用」并记录原因。
2. 加载：侧车 `sdk` 门禁 → `QLibrary` 动态加载 → `get_plugin_api_version` 兼容校验 → 依赖校验 → `create_plugin` → `attach_host`（每插件一份宿主上下文，配置读写落在插件配置文件）+ `set_log_callback` → `initialize()`（插件在此注册数值与数据处理器）。
3. 卸载：`can_unload()` → `uninitialize()` → `cleanup()` → `destroy_plugin()` → `QLibrary::unload`。
4. 未启用、已禁用、加载失败三种状态分别显示在卡片与详情页；已禁用时显示 `sdk` 不满足的原因，点击启用被拒。

## 插件可用的 C++ 面

插件可用的头文件只有 `include/plugin/`：`IPlugin`、`IPluginHost`、`PluginExport.h`，以及共享库 `dglab_plugin_sdk` 的 C ABI 入口。这一层是稳定 ABI；其余头文件与 `src/**` 是宿主内部实现。

| 目录 | 归属 | 插件可否使用 |
| --- | --- | --- |
| `include/plugin/` | 插件接口与 SDK 头文件，稳定 ABI | 可 include |
| `include/module/ModuleValue.h` | 由 `PluginHost.h` 间接带入（`ModuleValue` 出现在接口签名里） | 不直接 include，随 `PluginHost.h` 带入 |
| `include/{core,rule,wave,ble,net,device,event}` 等其它子目录 | 宿主内部实现 | 不可使用 |
| `src/**` | 宿主内部实现 | 不可使用 |

`dglab_plugin_sdk` 与宿主同构，随应用分发、与可执行文件同级；插件动态库对它只留一条链接依赖，运行时绑定宿主进程里那一份。`dgl_add_plugin` 已把 `include/plugin` 加入包含路径，源码里 `#include "PathFinder.h"` 即可。

> 可用 SDK 相关文档：[plugin-sdk.md](plugin-sdk.md)

### SDK 诊断日志

`dglab_plugin_sdk` 不依赖宿主日志系统，它通过 `include/plugin/SdkLog.h` 的 `dglab_sdk_set_log_callback` 把内部诊断交给宿主；宿主在启动时注册一次，转发成 `PluginSDK` 模块的日志。下面这些事件因此会自动出现在宿主日志页与日志文件里，插件不需要再转发一遍：

- `dglab_find_program()` / `dglab_find_program_in()` / `dglab_probe_program()` 未命中、参数无效、注册表未登记 Steam 安装路径；
- `dglab_run_python()` 解释器启动失败、超时、SDK 内部异常；
- Unity 的 `init` / `attach` / `detach` / `find_class` / `find_objects` 失败（逐帧的 `read` / `invoke` 不在其中）。

两条约定：

- **插件不要调用 `dglab_sdk_set_log_callback`**。那个槽位全局唯一、宿主已占用，插件注册会把它顶掉，之后所有 SDK 诊断静默消失，排查时反而更难定位。
- 插件自己的日志仍走 `PLUGIN_LOG`（`IPlugin.h`），与 SDK 诊断是两条独立通道：前者记录插件逻辑，后者记录 SDK 内部发生了什么，出问题时两边都要看。

### 脚本目录约定

| 位置 | 内容 |
| --- | --- |
| 源码 `plugins/<插件>/meta/python/<脚本>.py` | 随 `META_DIR` 复制到 `<构建目录>/plugins/<目标名>/python/` |
| 安装后 `<程序目录>/plugins/<目标名>/python/<脚本>.py` | 插件运行时的脚本目录，`<目标名>` 即动态库主干名（如 `dgl_gsi_plugin`） |
| 插件 zip 内 `<目标名>/python/<脚本>.py` | 打包脚本把侧车目录下的非图片文件递归打进 zip |

解释器与 `dglab_plugin_sdk` 由应用提供，不随 zip 分发。脚本把结果打成一行 JSON 交给 `print`，插件侧解析失败按「本次无数据」处理。

## 版本与 ABI

两个版本号都是三段语义版本（主.次.修订）：

| 版本号 | 定义位置 | 管什么 |
| --- | --- | --- |
| `PLUGIN_API_VERSION` | `include/plugin/PluginExport.h` | 插件接口集合（`IPlugin` / `IPluginHost` 的方法集），`get_plugin_api_version()` 返回值，宿主加载时校验 |
| `DGLAB_SDK_VERSION` | `include/plugin/PathFinder.h` | SDK 的 C ABI（函数签名与结果结构），`dglab_sdk_version()` 返回值 |

- **兼容判定**：major 必须相等，minor 不小于插件要求，patch 忽略。例：插件要求 `2.0.x`，宿主 `2.0.0`、`2.1.3` 可加载，`1.9.0` 不可。判定函数为 `dglab_version_compatible(host, required)` 与 `dglab_sdk_satisfies(required)`。
- **递增规则**：破坏性变更递增 major（`1.x` 与 `2.x` 互不兼容）；新增函数、头文件或枚举值递增 minor；修复递增 patch，兼容判定不看 patch。
- **插件声明**：侧车 `sdk` 写所需 SDK 版本（如 `2.0.x`），缺失按不兼容处理；宿主扫描时判定，不满足即标记「已禁用」并显示原因，启用被拒且不加载动态库。
- **市场**：清单条目的 `sdk` 取自侧车同名字段；不兼容时卡片提示「需要 SDK x，当前 y」，安装前弹确认（可取消）；安装后仍按本地门禁禁用。
- **版本号无法用来探测增量符号**：调用方要么在运行时解析符号，要么把该符号限制在宿主侧使用（如 `dglab_sdk_set_log_callback`）。
- ABI 的判定范围只到 `include/plugin/`；`src/**` 与其它 include 子目录的改动不构成插件 ABI 变更。
- 结果结构由调用方分配、SDK 只写定长缓冲，跨 ABI 不传 STL 容器，也不要求两边分配器一致。
- SDK 不静态链接进插件：静态链会得到第二份副本。

相关文档：[community_plugin_template/README.md](community_plugin_template/README.md)（最小可编译模板）、[../plugins/README.md](../plugins/README.md)（现有插件清单与命名约定）、[../include/plugin/IPlugin.h](../include/plugin/IPlugin.h)（接口定义）。
