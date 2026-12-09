# 常见问题（FAQ）

构建与环境口径见 [architecture.md](architecture.md)，功能操作见 [features.md](features.md)。

> 最后更新日期 `2026/12/06`。

## 1. 编译与运行

### 1.1 CMake 配置时找不到 Qt

报错：`Could not find a package configuration file provided by "Qt6"`。

- 让 `CMAKE_PREFIX_PATH` 指向 Qt 6.12.1 的安装前缀，例如 `C:/Qt/6.12.1/msvc2022_64`。
- 或设置 `Qt6_DIR` 指向 `<前缀>/lib/cmake/Qt6`。
- 本项目只认 Qt 6（`find_package` 已去掉 Qt5 回退），装 Qt5 不会命中。
- 不要指望发行版包（如 `qt6-base-dev`）：版本普遍低于 6.12，且缺 QuickDialogs2 / Bluetooth / WebSockets 等本项目必需模块，配置期就会失败。

### 1.2 第三方库缺失

`nlohmann/json`、`miniz`、`qrcodegen` 随仓库提供，不需要另行下载；`glm` 以 git 子模块方式引入，拉取发生在克隆或初始化阶段，不在构建期。

- `nlohmann/json`（v3.12.0 单头文件）缺失时，配置期直接 `FATAL_ERROR` 并打印目标路径：把它放回 `third_party/nlohmann/include/nlohmann/json.hpp`。
- `miniz` 由 `third_party/miniz/miniz.c` 现场编译成静态库，`qrcodegen` 在 `third_party/qrcodegen/`，两者都不需要下载。
- `glm`（1.0.1）在 `third_party/glm`，是 UnityResolve-V3 的硬依赖。子模块未初始化时该目录是空的，配置期报缺 glm 并 `FATAL_ERROR`；在仓库根执行 `git submodule update --init third_party/glm` 即可补齐。用 `git clone --recurse-submodules` 克隆的检出无需这一步。

### 1.3 编译报 C++20 模块相关错误

- 编译器门槛（配置期会直接拦下）：GCC 14+ / **Clang 20+** / MSVC 19.4+（cl 19.40，14.4x 工具集）。
- **Clang 18 / 19 编不过**，报 `QtPrivate::AreFunctionsCompatible<...>::value was not satisfied` 或 `no matching function for call to 'checkTypeIsSuitableForMetaType'`：这是 clang 在模块实现单元（`module X;` + import BMI）里处理 Qt 模板约束的缺陷，20 才修，换编译器即可，不是代码问题。
- C++ 标准由 `CMakeLists.txt` 固定为 20，不需要再传 `-DCMAKE_CXX_STANDARD`。

### 1.4 启动时提示找不到 Python 解释器或模块

- 主程序的 WebSocket 通信与二维码生成在应用内实现，只有插件自带的 Python 脚本需要系统 Python。
- 系统 Python 需在 PATH 中（`python`，Linux/macOS 为 `python3`），或用配置项 `python.path` 指定解释器路径。
- 插件脚本只依赖标准库，无需 `pip install`。

### 1.5 模块构建常见错误

| 现象 | 处理 |
| --- | --- |
| `error C7620: some CMake module properties have not been filled` | 接口单元（`.cppm`）都在 `dglab_modules` 的 `FILE_SET CXX_MODULES` 里；实现单元（`.cpp`）不在里面，只作普通源文件。放错一侧时 IFC 收尾报错。 |
| 实现单元里 `error C2653: '<名字>': is not a class or namespace name` | 实现单元显式 `import :<Name>;`——分区单元对同模块其它分区没有隐式可见性。 |
| `error C2953` / `C7756 'X': declaration attached to module … conflicts with … global module`（定位到别的层） | 同一个 `.cpp` 既在 `FILE_SET` 又在普通源分组里，或未迁移头里留着同名前置声明。修 `FILE_SET` 尾部与 `set()` 括号，删掉前置声明。 |
| `error C7684` / `C7621`（同一文件被编两次） | 同 `C2953`：实现单元只出现在 `dglab_modules` 的普通源列表里，不同时进 `add_executable` / 普通源分组或 `FILE_SET`。 |
| `Circular dependency detected in the C++ module import graph`（Ninja 报，VS 生成器不报） | 见「C++20 模块」的依赖环检查：合并强耦合分区，或把具体类型从接口签名挪走。 |
| `multiple rules generate CMakeFiles/…/Dglab.X-Y.ifc`（Ninja 报） | 实现单元写成主模块实现单元 `module Dglab.X;` 并显式 `import :Y;`。 |
| `error C2230: could not find module 'Dglab.X'`（只出现在 `_autogen/mocs_compilation.cpp`，Ninja 报） | Ninja 生成器不扫描 AUTOGEN 产物，而 Q_OBJECT 头（Ui 桥接头、`tests/StubOutputDevice.h`）里有 `import Dglab.X;`。对该目标调 `dglab_fix_automoc_module_import(<目标> dglab_modules)`（`cmake/Modules.cmake`）。 |
| `error C1001: Internal compiler error`（落在 `module/utilities.h`，位置指向 `.cppm` 的 EOF） | 编译器缺陷。已复现边界：`<QJSEngine>` 进模块 GMF、Ui 层 Q_OBJECT 桥接类作为模块接口单元、`Q_DECLARE_METATYPE` 类宏进 purview。这些结构留在模块外（见「分层与模块」）。 |
| `error C1083: Cannot open include file: 'QBluetoothDeviceDiscoveryAgent'` | 声明里暴露了某 Qt 模块的类型，但该模块只作 PRIVATE 链接。按「声明暴露 → PUBLIC / 仅实现用 → PRIVATE」提为 PUBLIC，并加进该层的 GMF 头集合。 |
| 构建通过但链接报 `cannot convert 'X *' to 'X *'`（同名类型两份） | 未迁移头里的前置声明遮蔽了模块实体。删掉前置声明，改成「GMF 头集合 include + import」。 |
| `AreFunctionsCompatible<...>::value was not satisfied` / `checkTypeIsSuitableForMetaType`（Clang 18 / 19） | 编译器在模块实现单元里的模板约束缺陷，见 1.3，换 Clang 20+。 |
| 链接报 `undefined reference to 'mz_zip_*'` 或 `evaluate_rule_expression`（Linux / Ninja） | GNU ld 单遍扫描：静态库排在引用它的库之前。把依赖以 PRIVATE 链接到 `dglab_modules`（`miniz`、`rule_expression`），CMake 才会把它排在后面。 |

### 1.6 各平台工具链与构建开关

| 平台 | 编译器 | 备注 |
| --- | --- | --- |
| Windows | MSVC 19.4+ | 用 Qt 官方安装器装 6.12.1 即可。CI 里不能用 `install-qt-action`（aqtinstall 不认 Qt 6.11 起的 Windows 仓库布局），改由 `scripts/install_qt_windows.ps1` 直连仓库安装 |
| Linux | LLVM Clang 20+ | Qt 6.9.3 在 Linux 上编不过（见 1.3），必须 6.12.x；打 AppImage 需要 glibc ≤ 2.35 的宿主（如 ubuntu-22.04） |
| macOS | Homebrew LLVM Clang 20+ | AppleClang 不支持（CMake 的模块扫描只认 Clang / GCC / MSVC）；只出 arm64，`-fmodule-output` 不能与多个 `-arch` 同用 |

- 单元测试默认不构建：加 `-DDGLAB_BUILD_TESTS=ON` 后重新配置，产物在 `build/tests`，用 `ctest` 运行。
- `plugins/` 下的插件默认不构建：加 `-DDGLAB_BUILD_PLUGINS=ON` 才会扫描加入。

## 2. 配置问题

### 2.1 修改 `user.json` 后不生效

- 运行期读的是**可执行文件旁边**的 `config/`（如 `build/Release/config/`），不是仓库根目录那份；改了根目录的副本不会影响已构建的程序。
- 三个文件都监听改动，外部保存后约 300~500ms 自动重读，不需要重启。
- 配置优先级为 `user.json` > `system.json` > `main.json`；低优先级文件里的同名路径被覆盖。
- JSON 格式需合法；多余的逗号会让整份文件回退到上一份有效配置。

### 2.2 `config/` 下的文件被删

- 内置默认配置定义在 `DefaultConfigs.cpp`，`config/` 可写时运行时自动重建缺失文件。
- 也可从源码仓库复制 `config/` 下的示例文件到运行目录。

### 2.3 更改中转端口

- 打开配置页，在端口输入框填入端口并点击右侧「确定」，显示更改成功即生效。
- 对应 `system.json` 的 `app.websocket.port`，默认 `9999`；可用范围 1024–65535。
- 在项目根目录改的配置需同步到构建输出目录的 `config/`。
- 端口仍为旧值时报错信息会指出原因，换个端口重新「确定」即可。

## 3. 规则引擎问题

### 3.1 规则文件在 UI 中不显示

- 文件名需包含 `main.json` 中 `rule.key` 指定的关键字（默认 `rule`）：`my_rules.json` 可被识别，`settings.json` 不会。
- 根对象需包含 `"rules"`、`"version"`、`"DGLABClient"` 三个键。
- 改后重新构建，或复制到构建目录的 `config/rules/` 下。

### 3.2 规则命令的值不符合预期

调用 `RuleManager::evaluate_command("rule_name", args...)` 返回的 `QJsonObject` 中 `value` 或通道、模式与设置不符时，按下表核对：

| 原因 | 处理 |
| --- | --- |
| 参数个数与规则中的 `{}` 占位符数量不一致 | 表达式里剩余的 `{}` 不会被替换，求值失败并在日志输出「参数数量不匹配」。 |
| 值表达式求值失败（语法错误、除零等） | 日志输出 `表达式求值失败: ...`，修正 `value_pattern` 中的表达式。 |
| 值被模式钳位 | 模式 2（设为）钳位到 [0, 200]；模式 3/4（连减 / 连增）钳位到 [1, 100]。 |
| `channel` 字段非 `"A"` / `"B"` | `Rule::normalize_channel` 把无效通道规范化为 A 通道。 |
| 模式值超出 0~4 | 模式只定义 0~4。 |

调试时把 `app.log.console_level` 设为 0 查看 `RuleManager` 与 `Rule` 的详细日志，或用 `RuleManager::get_rule_value_pattern("rule_name")` 取出原始表达式手工验算。

## 4. 中转服务与配对问题

### 4.1 手机 App 连不上中转服务

| 原因 | 处理 |
| --- | --- |
| 手机与电脑不在同一局域网 | 让手机连与电脑相同的 Wi-Fi。 |
| 防火墙拦截端口 | 放行中转服务端口（默认 9999）。 |
| 二维码里的地址不是局域网 IP | 二维码需带电脑的局域网 IP，`127.0.0.1` / `localhost` 无法扫码连接。 |
| APP 提示无法识别二维码 | 载荷需为官方终端二维码协议：`https://www.dungeon-lab.com/app-download.php#DGLAB-SOCKET#ws://<局域网 IP>:<V3 端口>/<终端 ID>`，恰好两个 `#`，SOCKET 地址后不带额外路径；二维码下方那行短地址只供阅读。 |
| 中转服务未启动 | 查看页面状态栏与日志，确认服务已启动。 |
| VPN 拦截非代理流量 | 关闭 VPN。 |

### 4.2 配对返回 400 / 401 / 402 / 404

| 错误码 | 含义                         |
| ------ | ---------------------------- |
| 400    | 此 ID 已被其他客户端绑定。   |
| 401    | 要绑定的目标客户端不存在。   |
| 402    | 收信方和寄信方不是绑定关系。 |
| 404    | 未找到收信人（离线）。       |

对应检查二维码里的 `clientId`、客户端与服务端的连接状态，以及是否重复绑定。

### 4.3 发送消息返回 405

JSON 消息超过 1950 字符时 APP 丢弃该消息；把消息拆成多条，每条控制在 1950 字符以内。

## 5. 通用问题

### 5.1 日志页没有输出或等级不对

- 「日志」页右上角的「级别」下拉直接调用 `DebugLog::set_log_sink_level("qt_ui", level)` 并写回配置，先确认它没被调到较高级别。
- 配置项 `app.log.ui_log_level`：0=DEBUG、1=INFO、2=WARN、3=ERROR、4=NONE。
- 使用 `LOG_MODULE` 的模块名与函数名需正确，日志等级不低于全局设置。

### 5.2 Windows 调试控制台不出现

控制台只在 Windows 平台、Debug 配置且 `app.debug` 为 true 时创建。

### 5.3 IP 自动选择得到 127.0.0.1

- 自动选择取第一个「已启用且非回环」网卡的 IPv4 地址，不区分虚拟网卡与物理网卡。
- 选到的地址手机访问不到时，在配置页「连接」卡片里手动填写局域网 IP。
- 无可用网卡时回退到 `127.0.0.1`，此时无法扫码连接。

## 6. 插件、发版与部署常见失败

### 6.1 插件工作流与产物

| 现象 | 原因 | 处置 |
| --- | --- | --- |
| 报「插件不存在」 | dispatch 里填的插件标识在 `plugins/` 下没有同名目录 | 核对输入；标识就是目录名（如 `warthunder`）。 |
| 报「插件标识格式错误」/「版本格式错误」 | 标识含非法字符，或版本不是三段数字 | 标识用 `plugins/` 下的目录名，版本写成 `0.2.0` 这种三段形式。 |
| 报「版本不一致」 | 输入的版本与 `plugins/<插件>/meta/plugin.json` 的 `version` 不同 | 改 `plugin.json`，或在 dispatch 时填一致的值。发布标签由工作流按输入自动生成，仓库里不需要手工打标签。 |
| 报「标识不一致」 | 侧车 `id` 与输入的插件标识不同 | 让两者一致，`id` 同时是市场里的插件键。 |
| 报「插件未注册」 | `plugins/<插件>/CMakeLists.txt` 里没有 `dgl_add_plugin(dgl_<插件>_plugin ...)` | 补注册，目标名固定为 `dgl_<插件>_plugin`。 |
| 报「侧车缺失」或 `build` 下没有 `*/plugins/<目标名>/plugin.json` | `META_DIR` 没指向侧车目录，或 `dgl_add_plugin` 参数漏写 | 检查 `META_DIR` 与构建后的复制路径。 |
| 报「产物缺失」 | 动态库没落到 `plugins/` | 看失败日志里的候选路径，确认 CMake 目标构建成功。 |
| 报「zip 结构错误」 | 根目录不是 `<目标名>/` 或缺少 `plugin.json` | 回到 `dgl_add_plugin` 的配置。 |
| 插件启用后提示缺少 `dglab_plugin_sdk` | 手动解压时只放了 `<目标名>/`，或用了被裁过的残包 | 重跑应用安装包，确认 SDK 与可执行文件同级。 |
| 插件已发布但市场里看不到 | 资产命名不符 `<插件>-<版本>-<平台>.zip`，或 Release 标签不是工作流生成的 `<插件>-v<版本>` | 按契约重命名资产；标签交给工作流生成，不要手工打。 |

### 6.2 应用发版与部署

| 现象 | 原因 | 处置 |
| --- | --- | --- |
| 应用发版报「缺少 Windows 安装包 / macOS dmg / Linux AppImage」 | `dist/` 里没有匹配挑包通配的文件 | 补构建产物，或核对产物命名。 |
| `wrangler deploy` 报 `Cannot use assets with a binding in an assets-only Worker` | `[assets]` 里有 `binding` 却没有 `main` | 恢复 `main = "worker.js"`。 |
| 线上请求 HTTP 500 `error code: 1101` | 部署成了无脚本的纯 assets Worker | 同上，恢复「脚本 + ASSETS 绑定」。 |
| 部署后某份清单 404 | 最近一次 deploy 的 `public/` 里没有该文件，整体替换把它删了 | 补齐 `public/` 后重新 `wrangler deploy`，两条线都要确认该带的文件。 |
| 应用发版报「缺少 macOS dmg」 | 挑包通配是 `DG-LAB-Client-*-macos-arm64.dmg` | macOS 只出 arm64 单架构（不做 universal），确认 dmg 名带 `-macos-arm64`。 |
| `linuxdeployqt` 报 `The host system is too new` | 宿主 glibc 高于 2.35（如 ubuntu-24.04 的 2.39） | 换 glibc ≤ 2.35 的宿主打包，例如 ubuntu-22.04。 |

## 7. 更新问题

### 7.1 升级后插件列表为空

插件运行期目录为 `<程序目录>/plugins/`；旧版使用的 `<程序目录>/module/` 不再读取。

| 做法 | 说明 |
| --- | --- |
| 手工移动 | 把旧 `module/` 下的插件目录（含 `plugin.json`）整体移到 `plugins/` 下，重启应用。 |
| 重新安装 | 从插件市场重新下载安装，安装目标为 `plugins/`。 |
| 清理过时旧目录 | `module/` 目录在 v2.6.0 之后被替换成 `plugins/`。 |

升级后首次启动会提示一次「插件目录已变更」，点「我知道了」后不再重复；已读记录写入 `user.json` 的 `app.notice_acknowledged`。插件目录可用 `app.module.path` 改成其它路径，相对路径按程序目录展开。

### 7.2 检查更新或下载更新包失败

| 原因 | 处理 |
| --- | --- |
| 网络不可达 | 应用更新清单与资产在 `github.com/CrimsonSeraph/DG-LAB-Client/releases/latest/download/`，插件市场清单与封面在 `dglab-registry.crimsonseraph.top`；需要代理时为系统或 Qt 配置代理。 |
| `manifest.json` 不存在 | 该文件只随正式 Release 附带，预发布与开发构建没有它。 |
| SHA256 校验失败 | 下载文件损坏，删除临时文件后重试。 |
| 当前平台无更新包 | manifest 的 `platforms` 缺少对应平台条目。 |

### 7.3 更新后未自动重启或回滚

- Windows：NSIS 安装包以 `/S` 静默执行，安装目录需有写权限；无权限时把程序装到用户可写目录。
- macOS / Linux：更新脚本先备份旧版本，新版本启动后 3 秒内写入、脚本 5 秒后按 `--updated` 参数检查；新版本在 5 秒内崩溃时脚本回滚并重新打开旧版。
- 排查时看临时目录下的 `dglab_update.bat` / `dglab_update.sh` 与日志。
- 回滚失败时从 `.bak` 备份手动恢复。
