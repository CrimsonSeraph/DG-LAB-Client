# 插件可用 SDK

## SDK：查找程序目录与路径校验

```c
typedef struct DglabSearchProfile {
    const char* steam_name;          // Steam steamapps/common 下的目录名，NULL 或空串不查 Steam
    const char* const* dir_names;    // 非 Steam 安装根下的常见目录名
    int dir_count;
    const char* const* exe_names;    // 可执行文件名（含扩展名），不区分大小写
    int exe_count;
    int prefer_steam;                // 1 先 Steam 后本地目录，0 反之
    const DglabFileRequirements* requirements; // 附加文件要求，命中后在同目录校验；NULL 不校验
} DglabSearchProfile;

int dglab_find_program(const DglabSearchProfile* profile, DglabFindResult* out);
int dglab_find_program_in(const char* root, const DglabSearchProfile* profile, DglabFindResult* out);
int dglab_probe_program(const char* path, const DglabSearchProfile* profile, DglabFindResult* out);

// 附加文件要求：一个文件给通用名 name，或按平台给 windows / macos / linux 覆盖 name；
// 平台名与通用名都为空表示该平台不要求（未写适用条件 = 三平台同一文件）
typedef struct DglabRequiredFile {
    const char* name;
    const char* windows;
    const char* macos;
    const char* linux;
} DglabRequiredFile;
typedef struct DglabFileRequirement {
    const char* id;                  // 要求标识，如 bepinex5
    const char* label;               // 展示名，如 BepInEx 5
    const DglabRequiredFile* files;
    int file_count;
} DglabFileRequirement;
typedef struct DglabFileRequirements {
    const DglabFileRequirement* items;
    int item_count;
} DglabFileRequirements;

int dglab_check_requirements(const char* dir, const DglabFileRequirements* requirements, DglabRequirementResult* out);
const DglabFileRequirements* dglab_bepinex5_requirements(void);
```

`dglab_bepinex5_requirements()` 给出内建的 BepInEx 5 文件要求：Windows `winhttp.dll`、macOS `libdoorstop.dylib`、Linux `libdoorstop.so`（不检查 `.doorstop_version` 与 `BepInEx.Patcher.exe`）。`dglab_check_requirements()` 按当前平台校验目录，结果写入 `DglabRequirementResult{ok, missing_id[64], detail[256], path[1024]}`；`profile.requirements` 非空时，命中程序后会自动在同目录校验，缺失返回 `DGLAB_SDK_ERROR_REQUIREMENT` 并在 `DglabFindResult.detail` 写明原因。

查找线索由插件侧车 `requires.paths[].find` 声明，插件读侧车后组装 `DglabSearchProfile` 调用；SDK 不再内建游戏表。

| 函数 | 用途 |
| --- | --- |
| `dglab_find_program` | 按 `prefer_steam` 顺序：Steam（注册表 → 常见路径 → `libraryfolders.vdf` 附加库）按 `steam_name` 找 `steamapps/common/<名>`；本地按 `dir_names` 在安装根下找同名目录 |
| `dglab_find_program_in` | 在指定目录内查找：目录本身、`<根>/<steam_name>`、`<根>/<dir_names>` 与一级子目录；给了 `exe_names` 时须在其中找到其一（向下最多 3 层，扫描上限 4096 个目录） |
| `dglab_probe_program` | 校验用户选定路径：文件按 `exe_names` 不区分大小写比对（命中写文件路径），目录走 `dglab_find_program_in` 的查找（命中写找到的目录） |

`DglabFindResult` 由调用方分配：`int found`、`path[1024]`、`source[64]`、`detail[256]`（UTF-8 且 NUL 结尾）。

| 返回码 | 值 | 含义 |
| --- | --- | --- |
| `DGLAB_FIND_FOUND` | 1 | 命中，`path` 与 `source` 已填写 |
| `DGLAB_FIND_NOT_FOUND` | 0 | 未命中，`found` 为 0 |
| `DGLAB_SDK_ERROR_ARGUMENT` | -1 | 参数无效（`out` 为空、线索为空、或 `root`/`path` 为空） |
| `DGLAB_SDK_ERROR_TRUNCATED` | -2 | 路径超出 `path[1024]`，已按容量截断写入，此时 `found` 仍为 1 |
| `DGLAB_SDK_ERROR_REQUIREMENT` | -3 | 命中了程序但缺少附加文件要求，原因见 `detail` |
| `DGLAB_SDK_ERROR_INTERNAL` | -4 | SDK 内部错误（异常已捕获，不穿过 ABI） |

`source` 取值：`steam-registry`、`steam-known`、`steam-vdf`、`known-path`、`given-dir`、`given-file`。

最小用法：

```cpp
#include "PathFinder.h"

const char* const exes[] = {"cs2.exe"};
DglabSearchProfile profile{};
profile.steam_name = "Counter-Strike Global Offensive";
profile.exe_names = exes;
profile.exe_count = 1;
profile.prefer_steam = 1;

DglabFindResult found{};
const int code = dglab_find_program(&profile, &found);
if (found.found == 0) {
    PLUGIN_LOG(this, PluginLogLevel::Warn, "未找到游戏目录，错误码 " << code);
    return QString();
}
const QString path = QDir::cleanPath(QString::fromUtf8(found.path));
```

## SDK：版本与兼容判定

```c
const char* dglab_sdk_version(void);              // SDK 版本，当前 "2.0.0"
int dglab_version_compatible(const char* host, const char* required);
int dglab_sdk_satisfies(const char* required);
```

- 三段语义版本：major 相等且 minor 不小于要求，patch 忽略；`required` 可写 `2.0.x`、`2.0`、`2.0.5`。
- `dglab_version_compatible(host, required)`：`host` 是否满足 `required`，满足返回 1，格式非法返回 0。
- `dglab_sdk_satisfies(required)`：本 SDK 是否满足 `required`。

## SDK：运行 Python 脚本

```cpp
int dglab_run_python(const char* interpreter, const char* script_path, const char* args,
                     int timeout_ms, char* out_stdout, std::size_t out_stdout_cap,
                     char* out_stderr, std::size_t out_stderr_cap);
```

- `interpreter` 为解释器路径，空串时回退到 `python`（走 `PATH`）；插件从宿主配置 `python.path` 取值：`host_->get_config_value("python.path", "python")`。
- `args` 是 UTF-8 参数字符串，按空白切分，双引号包住的部分保持整体，`script_path` 恒为第一个参数；可传空指针。
- `timeout_ms` 传 0 或负值取默认 30000 ms；解释器启动本身另有 5000 ms 上限，超时后 kill 并再等 2000 ms 回收。
- stdout / stderr 各是一块调用方分配的缓冲，容量为含结尾 NUL 的容量；容量传 0 时对应指针可传空指针。两个缓冲互相独立。

| 返回码 | 值 | 含义与处置 |
| --- | --- | --- |
| `DGLAB_PYTHON_OK` | 0 | 成功，stdout 已写入 |
| — | 正数 | 子进程退出码，脚本自身失败；stderr 通常是 traceback，记警告并跳过本次数据更新 |
| `DGLAB_PYTHON_ERROR_ARGUMENT` | -1 | 参数无效（`script_path` 为空，或容量大于 0 但缓冲为空） |
| `DGLAB_PYTHON_ERROR_TRUNCATED` | -2 | 输出超出缓冲，已按 `容量 - 1` 截断并补 NUL；脚本已跑完 |
| `DGLAB_PYTHON_ERROR_TIMEOUT` | -3 | 超时，进程已 kill 并回收；本周期不重试，等下一次调度 |
| `DGLAB_PYTHON_ERROR_START` | -4 | 解释器启动失败 |
| `DGLAB_PYTHON_ERROR_CRASH` | -5 | 子进程异常退出 |
| `DGLAB_PYTHON_ERROR_INTERNAL` | -6 | SDK 内部错误（异常已捕获，不穿过 ABI） |

最小用法（脚本来自插件目录下的 `python/`）：

```cpp
#include "PluginHost.h"
#include "PythonRunner.h"

const std::string interpreter = host_->get_config_value("python.path", "python");
const QString script_path = QCoreApplication::applicationDirPath() +
    QStringLiteral("/plugins/dgl_my_plugin/python/read_stats.py");
const QByteArray script = script_path.toUtf8();

char out[4096] = {};
char err[1024] = {};
const int code = dglab_run_python(interpreter.c_str(), script.constData(), args.c_str(), 5000,
    out, sizeof(out), err, sizeof(err));
if (code == DGLAB_PYTHON_OK) return std::string(out);
PLUGIN_LOG(this, PluginLogLevel::Warn, "运行脚本失败，错误码 " << code << "：" << err);
return std::string();
```

`QCoreApplication::applicationDirPath()` 拼的是默认扫描目录 `<程序目录>/plugins/`；改过 `app.module.path` 时按同一配置值定位。这个基准是宿主可执行文件目录，macOS 上即 `DG-LAB-Client.app/Contents/MacOS`，插件目录也就是 `Contents/MacOS/plugins`。它只用来定位插件自己的文件，`config/`、`assets/` 这类资源由宿主按资源根解析，插件不要拿它去拼。

## SDK：Unity 运行时访问

```cpp
int  unity_sdk_version(void);
int  unity_sdk_init(void* engine_module, USdkBackend backend, int auto_attach);
void unity_sdk_shutdown(void);
int  unity_sdk_attach(void);
void unity_sdk_detach(void);
int  unity_sdk_find_class(const char* assembly, const char* cls, USdkClass* out);
int  unity_sdk_read(USdkClass cls, void* obj, const char* field,
                    USdkType type, USdkValue* out);
int  unity_sdk_invoke(USdkClass cls, void* obj, const char* method,
                      USdkType ret, const USdkValue* args, int argc, USdkValue* out);
int  unity_sdk_find_objects(USdkClass cls, USdkObjects* out);
void unity_sdk_free_objects(USdkObjects* list);
```

这套 SDK 提供与具体游戏无关的原语：**解析类 → 定位实例 → 读写字段 / 调用方法**。具体读哪个类、哪个字段由插件决定，SDK 本身不含任何游戏字符串。适用前提是目标进程使用 Unity 运行时（Mono 或 IL2CPP 均可）。

### 初始化与后端选择

`unity_sdk_init` 必须最先调用，`engine_module` 传目标进程的引擎模块句柄：

| 后端   | `backend`     | `engine_module`                                 |
| ------ | ------------- | ----------------------------------------------- |
| Mono   | `USDK_MONO`   | `mono.dll`（或 `mono-2.0-bdwgc.dll`）的 HMODULE |
| IL2CPP | `USDK_IL2CPP` | `GameAssembly.dll` 的 HMODULE                   |

判断方式：游戏目录下存在 `GameAssembly.dll` 与 `global-metadata.dat` 就是 IL2CPP；存在 `MonoBleedingEdge/` 目录或 `mono*.dll` 就是 Mono。后端选错会导致后续所有 `find_class` 返回 `USDK_EMPTY`。

`auto_attach` 控制线程附加策略：

| 值 | 行为 | 适用场景 |
| --- | --- | --- |
| `1` | `read` / `invoke` 内部按线程自动 `ThreadAttach`：线程首次进入时附加并保持附加，不自动分离；分离走 `unity_sdk_detach` | 调用方不确定当前线程状态，安全优先 |
| `0` | 由调用方显式调用 `unity_sdk_attach` / `unity_sdk_detach` 管理 | 调用方已在游戏主线程钩子中，可省去重复 attach 开销 |

无论 `auto_attach` 取何值，**字段读取与对象查找都必须在游戏主线程调用**。后台线程直接访问托管对象可能崩溃。

`unity_sdk_init` 会一次性加载全部程序集与类型（对应 V3 的 `update()` 语义），首次初始化耗时高于旧版，程序集越多越明显。建议进游戏主线程后尽早调用，并且整个进程只调用一次，把这笔开销留在启动阶段。

### 值容器与类型

`USdkValue` 是定长 POD，`read` / `invoke` 通过 `USdkType` 决定使用哪个成员：

| `USdkType`   | 使用的成员 | 用途                                     |
| ------------ | ---------- | ---------------------------------------- |
| `USDK_INT`   | `int i`    | int32 字段、返回 int 的方法              |
| `USDK_FLOAT` | `float f`  | float 字段、返回 float 的方法            |
| `USDK_BOOL`  | `int b`    | bool 字段，读回 0 或 1                   |
| `USDK_PTR`   | `void* p`  | 对象引用，原样传给后续 `read` / `invoke` |
| `USDK_VOID`  | 无         | 仅用于 `invoke` 的返回值，表示无返回值   |

`USdkClass` 是**不透明句柄**，由 `unity_sdk_find_class` 产出，调用方保存后重复使用。SDK 不管理其生命周期；若游戏发生 domain reload 或场景重建导致底层类型失效，`read` / `invoke` 会返回 `USDK_EMPTY`，此时需要重新 `find_class`。

### 返回码

| 返回码             | 值  | 含义                                                    |
| ------------------ | --- | ------------------------------------------------------- |
| `USDK_OK`          | 1   | 操作成功                                                |
| `USDK_EMPTY`       | 0   | 未找到（程序集 / 类 / 字段 / 方法 / 对象不存在）        |
| `USDK_ERR_ARG`     | -1  | 参数无效（空指针、类型枚举非法、`argc` 超出现支持范围） |
| `USDK_ERR_INIT`    | -2  | SDK 尚未初始化                                          |
| `USDK_ERR_BACKEND` | -3  | 后端类型非法（非 `USDK_MONO` / `USDK_IL2CPP`）          |

`unity_sdk_find_objects` 的 `items` 由 SDK 分配，必须用配套的 `unity_sdk_free_objects` 释放。

### `unity_sdk_invoke` 的参数支持

当前实现覆盖两种最常见重载：

- `argc = 0`：无参方法（如 `getOrgasmedTotal()`）；
- `argc = 1` 且参数类型为 `int`：单 int 参数方法。

其它签名在后续版本扩展，调用方不要依赖未覆盖的组合。

### 最小用法

以下示例演示“定位场景中的组件实例，逐级下钻读取字段并调用方法”的完整链路。类名与字段名仅为示例，实际取值以目标游戏的程序集为准：

```cpp
#include "UnitySDK.h"

// 初始化：只做一次。后端判断依据见上文
HMODULE engine = GetModuleHandleW(L"GameAssembly.dll");
if (!engine) return;
unity_sdk_init(engine, USDK_IL2CPP, /*auto_attach=*/1);

// 解析类：一次解析，句柄重复使用
USdkClass clsRoot = nullptr, clsSub = nullptr;
if (unity_sdk_find_class("Assembly-CSharp.dll", "GameRoot", &clsRoot) != USDK_OK ||
    unity_sdk_find_class("Assembly-CSharp.dll", "SubComponent", &clsSub) != USDK_OK) {
    PLUGIN_LOG(this, PluginLogLevel::Warn, "解析类失败");
    return;
}

// 定位场景实例：遍历全场景，只应在初始化阶段做一次
USdkObjects roots{};
if (unity_sdk_find_objects(clsRoot, &roots) != USDK_OK || roots.count == 0) {
    PLUGIN_LOG(this, PluginLogLevel::Warn, "场景中未找到 GameRoot 实例");
    return;
}
void* root = roots.items[0];
unity_sdk_free_objects(&roots);

// 逐级下钻：读对象引用字段
USdkValue subRef{};
if (unity_sdk_read(clsRoot, root, "sub", USDK_PTR, &subRef) != USDK_OK || !subRef.p) {
    PLUGIN_LOG(this, PluginLogLevel::Warn, "读取 sub 字段失败");
    return;
}
void* sub = subRef.p;

// 主线程每帧读取基本字段
USdkValue hp{}, maxHp{};
unity_sdk_read(clsSub, sub, "hp",    USDK_INT, &hp);
unity_sdk_read(clsSub, sub, "maxhp", USDK_INT, &maxHp);

// 调用方法：无参、返回 int
USdkValue count{};
if (unity_sdk_invoke(clsSub, sub, "getTotal", USDK_INT, nullptr, 0, &count) != USDK_OK) {
    PLUGIN_LOG(this, PluginLogLevel::Warn, "调用 getTotal 失败");
    return;
}
```

### 使用注意事项

- **类名写法**：`unity_sdk_find_class` 的类名不含命名空间，传 `PRNoel` 而不是 `nel.PRNoel`：类表以 `class_get_name` 的短名建键，重名类会互相覆盖。字段与方法查找只覆盖该类自身声明，继承来的字段要用声明该字段的类的句柄配合派生类实例读取。
- **初始化顺序**：`unity_sdk_init` → `find_class` → `find_objects` → 逐帧 `read` / `invoke`。`find_class` 与 `find_objects` 在初始化阶段各做一次，把句柄和实例指针缓存下来，不要每帧重复调用。
- **线程约束**：`find_objects` 与所有 `read` / `invoke` 都必须在 Unity 主线程执行，建议挂在游戏自身的 `Update` / `LateUpdate` 等价时机上。
- **实例缓存失效**：读档、切场景或对象被销毁后，缓存的 `void*` 会失效。若出现连续读取异常，重新执行 `find_objects` 并刷新实例指针。
- **句柄复用**：`USdkClass` 在同一个后端会话内稳定，无需每次读取前重新 `find_class`。
- **对象查找与 Unity 版本**：`unity_sdk_find_objects` 底层由 V3 的 `find_objects_of_type` 实现，内部使用已废弃（obsolete）的 `FindObjectsOfType`；较新的 Unity 版本会在控制台给出告警，查找行为本身仍然可用。

## 扩展：UnitySDK.BepInEx5

在核心 UnitySDK 之上自动提供 BepInEx 5 游戏内桥接：SDK 自带通用 BepInEx 5 插件 shim（`DglabUnityBridge.dll`）与通用原生读取端（`dglab_unity_reader`），插件只声明读取项，不必自己写 BepInEx mod。扩展导出在 `dglab_plugin_sdk`（头文件 `UnitySDKBepInEx5.h`），CMake 链接目标 `dglab_sdk_unity_bepinex5`（自动带 `dglab_plugin_sdk`）。

```c
typedef struct DglabUnityBepInExRead {
    const char* key;               // 上报键；为空或 type=指针时只作内部中转
    const char* assembly;          // 读取成员所在程序集（带不带 .dll 均可）
    const char* class_name;        // 读取成员所在类（短名）
    const char* member;            // 字段名或方法名
    const char* instance_assembly; // 对象来源程序集（空 = 同 assembly）
    const char* instance_class;    // 对象来源类（空 = 同 class_name），取 FindObjectsOfType 第一个实例
    const char* from_key;          // 非空：用该键读到的对象指针作为实例（如 PR.EpCon → EpManager）
    int kind;                      // 0 读字段 / 1 调用无参方法
    int type;                      // 0 int / 1 float / 2 bool / 3 对象指针（不输出）
} DglabUnityBepInExRead;

typedef struct DglabUnityBepInExDeploy {
    const char* game_dir;
    const char* plugin_id;
    int port;
    int interval_ms;               // 0 = 250
    const DglabUnityBepInExRead* reads;
    int read_count;
} DglabUnityBepInExDeploy;

int dglab_unity_bepinex_check(const char* game_dir, char* reason, int reason_size);
int dglab_unity_bepinex_installed(const char* game_dir);
int dglab_unity_bepinex_deploy(const DglabUnityBepInExDeploy* request, char* reason, int reason_size);
int dglab_unity_bepinex_remove(const char* game_dir);
```

- `dglab_unity_bepinex_check`：平台与游戏后端适用表——Unity Mono Windows / macOS / Linux，Unity IL2CPP Windows / Linux，ARM 不支持；macOS 仅 Mono。返回 `DGLAB_UNITY_BEPINEX_OK` 或 `DGLAB_UNITY_BEPINEX_UNSUPPORTED`（原因写 `reason`）。
- `dglab_unity_bepinex_installed`：复用 PathFinder 的 BepInEx 5 要求（Windows `winhttp.dll` / macOS `libdoorstop.dylib` / Linux `libdoorstop.so`），返回 1 已装 / 0 未装 / 负数错误。
- `dglab_unity_bepinex_deploy`：校验适用性与 BepInEx → 复制 SDK 载荷（`<SDK 目录>/sdk/unity-bepinex5/`）到 `<游戏>/BepInEx/plugins/DglabUnityBridge/` 并合并写入 `bridge.json`：`{"plugins":[{"plugin_id","port","interval_ms","reads"}, ...]}`，按 `plugin_id` 替换或追加条目（同游戏多个插件互不覆盖；读取端仍兼容旧的顶层单插件格式）；返回 `DGLAB_UNITY_BEPINEX_OK` 或 `ERROR_ARG/ERROR_IO/ERROR_REQUIRE/ERROR_PAYLOAD`。
- `dglab_unity_bepinex_remove`：删除 `<游戏>/BepInEx/plugins/DglabUnityBridge/`（整份桥接目录，含所有插件的条目）。

游戏侧：shim 在首个场景加载后自建常驻对象，加载通用读取端；读取端按 `bridge.json` 的每个插件条目各自读字段 / 调无参方法，按各自 `interval_ms` 向 `127.0.0.1:<port>` POST `{"source":"<plugin_id>","type":"status","data":{...}}`。

## SDK：诊断日志回调

SDK 不认识宿主日志系统（`dglab_plugin_sdk` 只依赖 Qt::Core 与 UnityResolve），它把内部诊断通过一个 C 回调交给宿主；宿主在启动时注册一次，转发成 `PluginSDK` 模块的主程序日志。

```cpp
#include "SdkLog.h"

typedef void (*DglabSdkLogCallback)(int level, const char* function, const char* message, void* user);
void dglab_sdk_set_log_callback(DglabSdkLogCallback callback, void* user);
```

| 级别宏                | 值  | 宿主映射                                   |
| --------------------- | --- | ------------------------------------------ |
| `DGLAB_SDK_LOG_DEBUG` | 0   | `LOG_DEBUG`                                |
| `DGLAB_SDK_LOG_INFO`  | 1   | `LOG_INFO`                                 |
| `DGLAB_SDK_LOG_WARN`  | 2   | `LOG_WARN`                                 |
| `DGLAB_SDK_LOG_ERROR` | 3   | `LOG_ERROR`                                |
| `DGLAB_SDK_LOG_NONE`  | 4   | `LOG_NONE`；SDK 不会上报该值，留给宿主过滤 |

取值与 `IPlugin.h` 里 `PluginLogLevel` 的枚举序号一一对应，宿主按同一个整数映射，所以回调里直接传宏即可。

上报时机（都不在逐帧路径上）：

- **查找程序目录**：`dglab_find_program()` / `dglab_find_program_in()` / `dglab_probe_program()` 的参数无效、注册表未登记 Steam 安装路径、命中结果、未命中与内部异常。
- **运行 Python 脚本**：`script_path` 为空、解释器启动失败（ERROR）、超时（WARN）、SDK 内部异常（ERROR）。子进程非 0 退出与 stdout/stderr 内容仍只走返回码与调用方缓冲，不重复上报。
- **Unity 运行时**：`unity_sdk_init` / `shutdown` / `attach` / `detach` / `find_class` / `find_objects` 的成功与失败。逐帧的 `read` / `invoke` 一律不上报。

使用约束：

- 未注册回调时诊断静默丢弃，不产生任何输出，行为与没有这套机制时完全一致。
- 回调可能在任意线程被调用（Unity 游戏线程、插件线程都可能是发起方），实现方自行保证线程安全，不要在回调里做重活。
- `function` 与 `message` 只在回调期间有效，需要留存请自行拷贝；消息进回调前已截断到 1024 字节。
- 全局只有一个回调槽位，后注册覆盖先注册；传空指针即注销。
- 回调抛出的异常在 SDK 内被吞掉，不会穿过 C ABI。
- 这是增量导出：不改变任何既有函数签名与返回码。
