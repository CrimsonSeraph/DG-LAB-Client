# 插件可用 SDK

## SDK：查找游戏目录

```cpp
int dglab_find_game_dir(const char* game_id, DglabFindResult* out);
```

结果结构由调用方分配，SDK 只写定长成员：`int found` 是命中标志，`path[1024]` 与 `source[64]` 是 UTF-8 且 NUL 结尾的定长缓冲。支持的标识见 `src/plugin/PathFinder.cpp` 的 `kGameProfiles`：`cs2`、`csgo`（按 Steam 目录名 `Counter-Strike Global Offensive` 查找）、`warthunder`、`war-thunder`（`War Thunder`）。

| 返回码 | 值 | 含义 |
| --- | --- | --- |
| `DGLAB_FIND_FOUND` | 1 | 命中，`path` 与 `source` 已填写 |
| `DGLAB_FIND_NOT_FOUND` | 0 | 未命中，`found` 为 0 |
| `DGLAB_SDK_ERROR_ARGUMENT` | -1 | 参数无效（`out` 为空指针、`game_id` 为空） |
| `DGLAB_SDK_ERROR_TRUNCATED` | -2 | 路径超出 `path[1024]`，已按容量截断写入，此时 `found` 仍为 1 |
| `DGLAB_SDK_ERROR_UNKNOWN_GAME` | -3 | `game_id` 不在支持表内 |
| `DGLAB_SDK_ERROR_INTERNAL` | -4 | SDK 内部错误（异常已捕获，不穿过 ABI） |

`source` 说明路径的命中档位，SDK 按下列优先级逐档尝试：

| source | 命中档位 |
| --- | --- |
| `manual` | 显式覆盖：环境变量 `DGLAB_GAME_DIR_<大写下划线标识>`（如 `DGLAB_GAME_DIR_CS2`、`DGLAB_GAME_DIR_WAR_THUNDER`）指向存在的目录 |
| `registry` | Steam 安装根的注册表/常见位置 |
| `steam-vdf` | Steam 的 `libraryfolders.vdf` 登记的附加库 |
| `known-path` | 非 Steam 安装的常见安装根 |

最小用法（截断码下 `path` 是裁过的，命中后确认目录仍存在）：

```cpp
#include "PathFinder.h"

DglabFindResult found{};
const int code = dglab_find_game_dir("cs2", &found);
if (code < 0 || found.found == 0) {
    PLUGIN_LOG(this, PluginLogLevel::Warn, "查找游戏目录失败，错误码 " << code);
    return QString();
}
const QString path = QDir::cleanPath(QString::fromUtf8(found.path));
if (!QDir(path).exists()) {
    PLUGIN_LOG(this, PluginLogLevel::Warn, "SDK 返回的目录已不存在");
    return QString();
}
return path;
```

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
