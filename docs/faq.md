# 常见问题（FAQ）

构建与环境口径见 [architecture.md](architecture.md)，功能操作见 [features.md](features.md)。

## 编译与运行

### CMake 配置时找不到 Qt

报错 `Could not find a package configuration file provided by "Qt6" or "Qt5"`。

- 让 `CMAKE_PREFIX_PATH` 指向 Qt 安装目录，例如 `C:/Qt/6.5.0/msvc2019_64`。
- 或设置环境变量 `Qt6_DIR` / `Qt5_DIR`。
- Linux 上装好发行版 Qt 开发包（如 `qt6-base-dev`）后 CMake 可直接找到。

### nlohmann/json 下载失败

- 构建过程需要访问 `raw.githubusercontent.com`。
- 离线时可手动下载 [json.hpp](https://github.com/nlohmann/json/releases/download/v3.12.0/json.hpp) 放入构建目录的 `include/nlohmann/`（路径以 CMake 输出为准）。
- 或修改 `CMakeLists.txt` 指向本地头文件。

### 编译报 C++20 相关错误

- 编译器需支持 C++20 与模块，版本门槛见 [architecture.md](architecture.md)。
- 配置时显式指定标准：`-DCMAKE_CXX_STANDARD=20`。
- MSVC 使用 VS2022 及以上工具集。

### 启动时提示找不到 Python 解释器或模块

- 主程序的 WebSocket 通信与二维码生成在应用内实现，只有插件自带的 Python 脚本需要系统 Python。
- 系统 Python 需在 PATH 中（`python`，Linux/macOS 为 `python3`），或用配置项 `python.path` 指定解释器路径。
- 插件脚本只依赖标准库，无需 `pip install`。

## 配置问题

### 修改 `user.json` 后不生效

- 配置优先级为 `user.json` > `system.json` > `main.json`；低优先级文件里的同名路径被覆盖。
- 重新构建，或手动把改后的文件复制到构建目录的 `config/` 下。
- JSON 格式需合法（多余的逗号会让整份文件回退到默认值）。

### `config/` 下的文件被删

- 内置默认配置定义在 `DefaultConfigs.cpp`，`config/` 可写时运行时自动重建缺失文件。
- 也可从源码仓库复制 `config/` 下的示例文件到运行目录。

### 更改中转端口

- 打开配置页，在端口输入框填入端口并点击右侧「确定」，显示更改成功即生效。
- 对应 `system.json` 的 `app.websocket.port`，默认 `9999`；可用范围 1024–65535。
- 在项目根目录改的配置需同步到构建输出目录的 `config/`。
- 端口仍为旧值时报错信息会指出原因，换个端口重新「确定」即可。

## 规则引擎问题

### 规则文件在 UI 中不显示

- 文件名需包含 `main.json` 中 `rule.key` 指定的关键字（默认 `rule`）：`my_rules.json` 可被识别，`settings.json` 不会。
- 根对象需包含 `"rules"`、`"version"`、`"DGLABClient"` 三个键。
- 改后重新构建，或复制到构建目录的 `config/rules/` 下。

### 规则命令的值不符合预期

调用 `RuleManager::evaluate_command("rule_name", args...)` 返回的 `QJsonObject` 中 `value` 或通道、模式与设置不符时按下表核对：

| 原因 | 处理 |
| --- | --- |
| 参数个数与规则中的 `{}` 占位符数量不一致 | 表达式里剩余的 `{}` 不会被替换，求值失败并在日志输出「参数数量不匹配」 |
| 值表达式求值失败（语法错误、除零等） | 日志输出 `表达式求值失败: ...`，修正 `value_pattern` 中的表达式 |
| 值被模式钳位 | 模式 2（设为）钳位到 [0, 200]；模式 3/4（连减 / 连增）钳位到 [1, 100] |
| `channel` 字段非 `"A"` / `"B"` | `Rule::normalize_channel` 把无效通道规范化为 A 通道 |
| 模式值超出 0~4 | 模式只定义 0~4 |

调试时把 `app.log.console_level` 设为 0 查看 `RuleManager` 与 `Rule` 的详细日志，或用 `RuleManager::get_rule_value_pattern("rule_name")` 取出原始表达式手工验算。

## 中转服务与配对问题

### 手机 App 连不上中转服务

| 原因 | 处理 |
| --- | --- |
| 手机与电脑不在同一局域网 | 让手机连与电脑相同的 Wi-Fi |
| 防火墙拦截端口 | 放行中转服务端口（默认 9999） |
| 二维码里的地址不是局域网 IP | 二维码需带电脑的局域网 IP，`127.0.0.1` / `localhost` 无法扫码连接 |
| APP 提示无法识别二维码 | 载荷需为官方终端二维码协议：`https://www.dungeon-lab.com/app-download.php#DGLAB-SOCKET#ws://<局域网 IP>:<V3 端口>/<终端 ID>`，恰好两个 `#`，SOCKET 地址后不带额外路径；二维码下方那行短地址只供阅读 |
| 中转服务未启动 | 查看页面状态栏与日志，确认服务已启动 |
| VPN 拦截非代理流量 | 关闭 VPN |

### 配对返回 400 / 401 / 402 / 404

| 错误码 | 含义 |
| --- | --- |
| 400 | 此 ID 已被其他客户端绑定 |
| 401 | 要绑定的目标客户端不存在 |
| 402 | 收信方和寄信方不是绑定关系 |
| 404 | 未找到收信人（离线） |

对应检查二维码里的 `clientId`、客户端与服务端的连接状态，以及是否重复绑定。

### 发送消息返回 405

JSON 消息超过 1950 字符时 APP 丢弃该消息；把消息拆成多条，每条控制在 1950 字符以内。

## 通用问题

### 日志页没有输出或等级不对

- 「日志」页右上角的「级别」下拉直接调用 `DebugLog::set_log_sink_level("qt_ui", level)` 并写回配置，先确认它没被调到较高级别。
- 配置项 `app.log.ui_log_level`：0=DEBUG、1=INFO、2=WARN、3=ERROR、4=NONE。
- 使用 `LOG_MODULE` 的模块名与函数名需正确，日志等级不低于全局设置。

### Windows 调试控制台不出现

控制台只在 Windows 平台、Debug 配置且 `app.debug` 为 true 时创建。

### IP 自动选择得到 127.0.0.1

- 自动选择取第一个「已启用且非回环」网卡的 IPv4 地址，不区分虚拟网卡与物理网卡。
- 选到的地址手机访问不到时，在配置页「连接」卡片里手动填写局域网 IP。
- 无可用网卡时回退到 `127.0.0.1`，此时无法扫码连接。

## 更新问题

### 升级后插件列表为空

插件运行期目录为 `<程序目录>/plugins/`；旧版使用的 `<程序目录>/module/` 不再读取。

| 做法 | 说明 |
| --- | --- |
| 手工移动 | 把旧 `module/` 下的插件目录（含 `plugin.json`）整体移到 `plugins/` 下，重启应用 |
| 重新安装 | 从插件市场重新下载安装，安装目标为 `plugins/` |
| 清理旧目录 | 迁移完成后删除 `module/` |

升级后首次启动会提示一次「插件目录已变更」，点「我知道了」后不再重复（已读记录写入 `user.json` 的 `app.notice_acknowledged`）。插件目录可用 `app.module.path` 改成其它路径，相对路径按程序目录展开。

### 检查更新或下载更新包失败

| 原因 | 处理 |
| --- | --- |
| 无法访问 GitHub | 需要能访问 `github.com` 与 `raw.githubusercontent.com`，需要代理时为系统或 Qt 配置代理 |
| `manifest.json` 不存在 | 该文件只随正式 Release 附带，预发布与开发构建没有它 |
| SHA256 校验失败 | 下载文件损坏，删除临时文件后重试 |
| 当前平台无更新包 | manifest 的 `platforms` 缺少对应平台条目 |

### 更新后未自动重启或回滚

- Windows：NSIS 安装包以 `/S` 静默执行，安装目录需有写权限；无权限时把程序装到用户可写目录。
- macOS / Linux：更新脚本先备份旧版本，新版本启动后 3 秒内写入、脚本 5 秒后按 `--updated` 参数检查；新版本在 5 秒内崩溃时脚本回滚并重新打开旧版。
- 排查时看临时目录下的 `dglab_update.bat` / `dglab_update.sh` 与日志。
- 回滚失败时从 `.bak` 备份手动恢复。
