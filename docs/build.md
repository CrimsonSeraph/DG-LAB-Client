# 构建与测试

面向开发者：依赖、构建、测试、自动化构建、本机环境事实与交付前的验收清单。功能见 [features.md](features.md)，架构见 [architecture.md](architecture.md)，常见问题见 [faq.md](faq.md)。

## 系统依赖

- **C++ 编译器**: 支持 C++20 模块（GCC 14+、Clang / AppleClang 16+、MSVC 19.4+）——源码正在迁到 C++20 模块，编译器的门槛由模块扫描与模块单元编译决定，见下方「C++20 模块」
- **CMake**: 3.28 及以上（`CMAKE_CXX_SCAN_FOR_MODULES` 依赖扫描从 3.28 起覆盖各生成器）
- **Qt 6**: Core、Gui、Network、Qml、Quick、QuickControls2、QuickDialogs2、WebSockets、Bluetooth、Widgets（系统托盘菜单）、Concurrent
- **Python**（可选）: 仅用于打包可选的 Python 第三方包（`PYTHON_PACKAGES_DIR`）；插件自带的 Python 脚本运行时由宿主配置 `python.path` 指定的解释器执行，构建阶段不需要

> 推荐使用 VS2022/2026（MSVC）进行 Windows 开发，Linux/macOS 可使用 GCC 或 Clang。👉 遇到依赖问题？请查看 [常见问题 - 编译与运行](faq.md#编译与运行)

## 第三方库

- **[nlohmann/json](https://github.com/nlohmann/json)** (版本 3.12.0) —— JSON 解析。单头文件留存于 `third_party/nlohmann/include/nlohmann/json.hpp`；CMake 配置期会断言其版本为 3.12.0，版本漂移会在配置阶段直接报错。详见 [third_party/nlohmann/README.md](../third_party/nlohmann/README.md)。
- **[miniz](https://github.com/richgel999/miniz)** (版本 3.0.2) —— zip 归档读写（波形库批量导入 / 导出）。单文件 amalgamation 留存于 `third_party/miniz/`，以 `add_library(miniz STATIC ...)` 单独编译。详见 [third_party/miniz/README.md](../third_party/miniz/README.md)。
- **[qrcodegen](https://github.com/nayuki/QR-Code-generator)** (master 分支) —— 应用内生成 DG-LAB APP 配对二维码。C++ 实现留存于 `third_party/qrcodegen/`，许可声明内嵌于源文件头部。

许可证与版权声明：nlohmann/json、miniz、qrcodegen 均为 MIT，许可文本分别随源码存放于各自目录（`third_party/nlohmann/LICENSE.MIT`、`third_party/miniz/LICENSE`；qrcodegen 内嵌在源文件头部）；Qt 的 LGPLv3 许可文本位于 `licenses/LICENSE.LGPLv3`。完整的第三方组件与许可清单见仓库根目录 [NOTICE.md](../NOTICE.md)。

## C++20 模块

### 实现单元的形态（两种生成器都依赖）

模块的**实现单元必须是主模块实现单元**：`src/<层>/*.cpp` 开头写 `module Dglab.<层>;`，而不是分区实现单元 `module Dglab.<层>:<分区>;`；它需要哪个分区的声明就自己 `import :<分区>;`（本分区的声明也要显式 import）。

- 只有接口单元（`.cppm`）能进 `dglab_modules` 的 `FILE_SET CXX_MODULES`，实现单元是同一个目标的普通源文件；
- 写成 `module Dglab.<层>:<分区>;` 时 Ninja 生成器会失败：CMake 判定「既提供该分区又 import 该分区」是自环（`Circular dependency detected…`）；不 import 又会让接口与实现重复产出同名 BMI（`multiple rules generate …<分区>.ifc`）。VS 生成器两种都能过，所以这类错误只有在 Ninja 下才暴露，**改完必须用 Ninja 验证一次**。

Visual Studio 与 Ninja 生成器在本仓库都是受支持的配置，CI 的 Windows 任务用 VS 生成器，Linux/macOS 任务默认用 Ninja。
### 编译器（各平台）

| 平台 | 编译器 | 说明 |
| --- | --- | --- |
| Windows | MSVC 19.4+（14.4x 工具集） | VS 与 Ninja 生成器都可用 |
| Linux | LLVM Clang 18+ | GCC 14 有模块缺陷（gcc bug 118049，`conflicting global module declaration`），暂不可用 |
| macOS | Homebrew LLVM Clang | AppleClang 不支持：CMake 的模块扫描只认 Clang / GCC / MSVC 三个编译器 ID，用 AppleClang 会在 `find_package(Qt6)` 阶段就报「compiler does not provide a way to discover the import graph dependencies」，CMakeLists 已对此显式报错 |

CI 的 Linux 任务装 `clang-18` 并设 `CC/CXX`，macOS 任务 `brew install llvm` 后把 `CC/CXX` 指到 `$(brew --prefix llvm)/bin/clang(++)`。



源码正在从「`.h`/`.hpp` + `.cpp`」迁移到 C++20 模块（`.cppm` + `.cpp`）：模块与分区清单、文件布局、桥接清单与依赖边见 [architecture.md 的「模块与分区」](architecture.md#模块与分区) 与 [module-graph.json](module-graph.json)。当前处于**阶段 12：彻底消除模块依赖环**（9 个模块、39 个分区、14 个 Q_OBJECT 分区；Ui 层与两处工具链边界永久留在模块外）（Core 12 个分区、Event 4 个、EventModel 1 个、Module 4 个、Rule 2 个、Wave 5 个、Ble 8 个、Device 1 个、Net 2 个，合计 39 个，其中 14 个是 Q_OBJECT 分区；Ui 层 16 个类永久留在模块外）——接口单元在 `modules/<layer>/`，实现单元仍在 `src/<layer>/`，九层的模块化已定稿（Ui 层与两处工具链边界永久留在模块外）；moc 接线已封装成 `cmake/Modules.cmake` 的 `dglab_add_module_moc()`，新增 Q_OBJECT 分区见下方「新增一个带 moc 的分区」。

- **模块扫描开关**: `CMakeLists.txt` 里 `set(CMAKE_CXX_SCAN_FOR_MODULES ON)`。打开后构建系统为每个模块单元先编出 **IFC**（Interface File Content，编译器侧的二进制接口单元），引用方再拿 IFC 而不是头文件编译；这正是 CMake 抬到 >= 3.28、编译器抬到 GCC >= 14 / Clang(AppleClang) >= 16 / MSVC >= 19.4 的原因。尚无 `.cppm` 时开关不改变任何产物。
- **Qt / 第三方 / 系统头放在 global module fragment**: 它们都不是模块单元，一律写在 `.cppm` 的 `module;` global module fragment 里 `#include`，本仓库不提供 `import Qt6.Core` 或 `import std`。
- **导出接口暴露外部类型时要自己 include**: 导出声明里出现 Qt 或 nlohmann 类型时，消费方需自行 `#include` 同版本头文件——模块只导出自己声明的实体，不替第三方向外传递声明；头文件版本与宿主不一致是 ODR 事故，不是编译错误。本仓库把这条落成了机制：`include/core/DglabCoreHeaders.hpp` 就是 `Dglab.Core` 的 GMF 头集合（含 `<nlohmann/json.hpp>`），任何 import `Dglab.Core` 的编译单元按硬规则先 include 它再 import，于是 `ConfigManager::update(const nlohmann::json&)`、`DefaultConfigs::get_default_config()` 这类签名里的 nlohmann 类型天然用的是同一份头文件。
- **宏不随模块导出**: `#define` 没有模块语义，`LOG_MODULE()`、`BEGIN_FIELD_MAP()` 这类宏仍要靠 `#include` 桥接头取得，对应头文件在迁移后保留（清单见 `module-graph.json` 的 `bridges`）。
- **Q_OBJECT 类的写法**: moc 不认模块，元对象代码由构建期 `Qt6::moc -i <Name>.cppm` 生成 `.inc`，再并入同名分区的实现单元。三条硬性要求（实测 Qt 6.9.3 + MSVC 19.52）：接口单元与实现单元都要进 `FILE_SET CXX_MODULES`（漏了实现单元会 `error C7620`）；实现单元显式 `import :<Name>;`（漏了会 `error C2653`）；GMF 先 include moc 需要的四个 Qt 头与 `<memory>`（漏了会 `error C2953/C2572` 头文件归属冲突）。另外不要在 `.cppm` 里写 `Q_DECLARE_METATYPE`——MSVC 19.52 会让 `CL.exe` 以 `0xC0000005` 崩溃。完整配方见下方「新增一个带 moc 的分区」与 [architecture.md 的「迁移遗留清单」](architecture.md#迁移遗留清单阶段性债)，落地封装见 `cmake/Modules.cmake` 的 `dglab_add_module_moc()` 与下方「新增一个带 moc 的分区」。

## Python 包依赖

**不再需要**。原先的 WebSocket 通信与二维码生成已改为应用内实现（`DglabRelayServer` + 内嵌 `qrcodegen`），无需安装 `websockets` / `qrcode`。游戏目录查找也改为插件 SDK 的 `dglab_find_game_dir`，宿主自身不运行 Python；只有插件自带 Python 脚本时，才需要宿主配置 `python.path` 指向一个可用的解释器（脚本只依赖标准库即可）。

## 快速开始

### 1. 获取源码

```bash
git clone https://github.com/yourusername/DG-LAB-Client.git
cd DG-LAB-Client
```

### 2. 配置 CMake

```bash
mkdir build && cd build
cmake .. -DCMAKE_BUILD_TYPE=Release -DCMAKE_PREFIX_PATH=/path/to/qt -DPython_ROOT_DIR=/path/to/python
```

- 对于 Qt6，CMake 通常能自动找到；若使用 Qt5，请确保 `Qt5` 包可用。
- 可通过 `-DPYTHON_PACKAGES_DIR=path/to/site-packages` 指定要打包的第三方 Python 包目录（可选，供 CI 使用）。

> 👉 配置或编译失败？请查看 [常见问题 - 编译与运行](faq.md#编译与运行)

### 3. 编译

```bash
cmake --build . --config Release
```

### 4. 运行

编译完成后，可执行文件位于 `build/Release`（Windows）或 `build`（Linux/macOS）目录下。运行时需要确保以下目录与可执行文件同级:

- `config/`: 包含 `main.json`、`system.json`、`user.json`、规则子目录（`config/rules/`）与波形库目录（`config/waves/`，官方内置波形的只读资源在 `assets/waves/`）
- `python/`: 可选，宿主提供的 Python 资源目录；插件自带的脚本随插件落在 `module/<目标名>/python/` 下
- `dglab_plugin_sdk` 共享库与可执行文件同级，插件运行时链接的就是这一份（构建后自动复制）
- `assets/`: 包含资源文件（如图片）
- Qt 运行时（DLL / 平台插件 / QML 模块）由构建后自动 `windeployqt` 部署到可执行文件目录

CMake 的 `POST_BUILD` 命令会自动复制这些目录到输出目录。

### 5. 打包（生成安装包）

```bash
cpack
```

生成的安装包将位于 `build/` 目录下（根据平台不同，可能是 .exe、.dmg、.deb 等）。

## 自动化构建

- **跨平台构建** 基于 CMake，支持 Windows、Linux、macOS 等平台，并通过 GitHub Actions 自动构建和打包。

本项目已配置 GitHub Actions，每次推送到 `main` 分支或创建以 `v` 开头的标签时，会自动在 Ubuntu、Windows 和 macOS 上构建并打包，生成对应平台的安装包:

- **Windows**: NSIS 安装程序 (`.exe`) 和 ZIP 压缩包
- **macOS**: DMG 磁盘映像和 TGZ 压缩包
- **Linux**: DEB、RPM 包以及 AppImage（自包含可执行文件）

你可以在 GitHub 仓库的 **Actions** 页面下载最新构建产物，或从 **Releases** 页面获取正式发布的版本。

## 单元测试（可选构建）

单元测试是裸断言测试，由 CMake 开关 `DGLAB_BUILD_TESTS` 控制，**默认 OFF**：普通构建与发布构建都不编译测试目标。测试程序落在构建目录的 `tests/` 下（多配置生成器再追加一层配置子目录，如 `build/tests/Release`），既不与应用、`module/` 插件混在同一个输出目录，也不在 `install()` 清单里，因此不会进安装包。

### 默认构建（不含测试）

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DCMAKE_PREFIX_PATH=/path/to/qt
cmake --build build --config Release
```

输出目录里只有 `DG-LAB-Client`、`dglab_plugin_sdk` 与 Qt 运行时（插件默认不构建，见下方「插件（可选构建）」）；此时 `ctest` 无测试可跑，报 `No tests were found`。

### 启用测试的构建与运行

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DCMAKE_PREFIX_PATH=/path/to/qt -DDGLAB_BUILD_TESTS=ON
cmake --build build --config Release
ctest -C Release --output-on-failure --test-dir build
```

当前 16 个目标：`event_engine` / `rule_graph_eval` / `event_engine_module` / `event_merge` / `event_wave` / `opossum_frames` / `device_link` / `paw_device` / `civet_device` / `input_link` / `model_recognition` / `wave_library` / `wave_import_export` / `wave_zip` / `wave_tag` / `config_reload`。`input_link` 覆盖输入设备多实例的实例模块名生成与同后四位消歧、连接注册 / 断开注销（数值模块、内置事件声明与引擎运行期状态三者同步）与旧配置迁移。测试程序不与 windeployqt 部署过的输出目录同处一地，Windows 上加载 Qt DLL 所需的环境变量由 CMake 从 `Qt6::Core` 的导入位置推导后写进 `ctest` 环境，不需要手工配 PATH；三个平台的 CI 工作流都带 `-DDGLAB_BUILD_TESTS=ON` 构建并执行 `ctest`，测试失败即工作流失败。

### 新增一个带 moc 的分区（Q_OBJECT 类）

Q_OBJECT 类进模块的接线已经在 `cmake/Modules.cmake` 里封成函数，新增一个分区照下面五步走（`UpdateManager`、`EventRuntime`、`ModuleManager`、`DataListener`、`RuleManager`、`WaveLibrary`、Ble 层 6 个都是已落地的样板）：

1. **接口单元** `modules/<layer>/<Name>.cppm`：`module;` → GMF（只 include 本模块的 `include/<layer>/Dglab<Layer>Headers.hpp`）→ `export module Dglab.<Layer>:<Name>;` → `export class <Name> : public QObject { … };`（信号/槽/`Q_PROPERTY` 原样保留）。**不要**在 `.cppm` 里写 `Q_DECLARE_METATYPE`、`<QJSEngine>` 这类会让 MSVC 崩的头（见下方错误表）。
2. **实现单元** `src/<layer>/<Name>.cpp`：`module;` → GMF（本模块头集合、`core/DglabCoreHeaders.hpp`、用到 `LOG_MODULE` 时加 `core/DebugLog_macros.hpp`、moc 需要的四个 Qt 头 + `<memory>`）→ `module Dglab.<Layer>:<Name>;` → `import :<Name>;`（+ 用到的其它分区/模块）→ 成员定义 → **文件末尾 `#include "moc_<Name>.inc"`**。
3. **CMake**：两个文件写进 `dglab_modules` 的 `FILE_SET CXX_MODULES`，然后 `dglab_add_module_moc(dglab_modules modules/<layer>/<Name>.cppm moc_<Name>.inc)`。函数内部跑 `Qt6::moc -i`、建依赖目标、把构建目录推进包含路径、对接口单元设 `SKIP_AUTOMOC`。
4. **GMF 头集合**：`include/<layer>/Dglab<Layer>Headers.hpp` 是该模块的唯一来源。签名里出现的 Qt 类型要加进这一份，并把对应 Qt 模块提到 `dglab_modules` 的 **PUBLIC** 链接（当类型出现在声明里）或 PRIVATE（只在实现单元用）。检查脚本会核对这条规则。
5. **门面头**：原 `include/<layer>/<Name>.h` 若仍被未迁移的头/源包含，降级为门面头（`#include` 集合 → `import Dglab.<Layer>;`）；只被 `.cpp` 包含则删除并改成 import。**未迁移头里不要保留同名前置声明**（会遮蔽模块实体）。

**GMF 头集合规则**（`scripts/check_module_gmf.py` 会自动核对）：① 每个模块单元都必须 include 自己模块的 `Dglab<Layer>Headers.hpp`（传递包含也算）；② 单元里 `import Dglab.X;` 就必须能到达 `DglabXHeaders.hpp`；③ 门面头（含 import 的头）绝不能出现在任何模块单元的 GMF 里。用法：`python scripts/check_module_gmf.py`（非 0 退出即违规，逐条打印文件与缺失的头）。它已是 `dglab_modules` 的构建依赖，三平台 CI 也各有一步显式执行。

**两条不可迁边界**（详见 architecture.md 的分类台账）：`ModuleValue` 要随插件编译（永久桥接，保持普通头 + 常规 TU）；`RuleExpression`（`<QJSEngine>`）与整个 Ui 层会触发 MSVC `C1001`，因此留在模块外。

## 常见错误（C++20 模块）

| 现象 | 成因与解法 |
| --- | --- |
| `error C7620: some CMake module properties have not been filled` | 接口单元（`.cppm`）**必须都在** `dglab_modules` 的 `FILE_SET CXX_MODULES` 里，实现单元（`.cpp`）**必须不在**里面、而是同一个目标的普通源文件。放错一侧时 CMake 认为分区「只有接口没有实现」或「实现没有接口」，IFC 收尾阶段就报它 |
| `error C2653: '<名字>': is not a class or namespace name`（实现单元里） | 实现单元必须显式 `import :<Name>;` —— 分区单元对同模块的其它分区没有隐式可见性 |
| `error C2953` / `C7756 'X': declaration attached to module … conflicts with … global module`（且定位到别的层） | 「删源后残留分组」：同一个 `.cpp` 既在 `FILE_SET` 又在普通源分组里，或旧的前置声明还在未迁移的头里。修 FILE_SET 尾部与 `set()` 括号，并删掉未迁移头里的同名前置声明 |
| `error C7684` / `C7621`（同一文件被编两次） | 同 `C2953`：实现单元只能出现在 `dglab_modules` 的普通源列表里，别再让它同时进 `add_executable` / 普通源分组或 `FILE_SET` |
| `Circular dependency detected in the C++ module import graph`（Ninja 报，VS 生成器不报） | **成因**：CMake 的模块依赖图按提供者单元建边，`import Dglab.X;` 指向模块 X 的**全部**单元（聚合接口 + 各分区接口 + 各实现单元）。于是 A 的某个单元 `import Dglab.B`、B 的某个单元又 `import Dglab.A` 就成环。**VS 生成器不执行依赖环检查，所以这类问题在 VS 下一直是绿的，只有 `-G Ninja` 才会在 `cmake_ninja_dyndep` 阶段报出来**。两条解法：① **合并强耦合分区**——impl⇄impl 互调只有这条路彻底；② **把具体类型从接口签名挪走**（参数改 `QObject*`，实现单元再 `qobject_cast` 还原，见阶段 11 的 `watch_coyote`）——只对「接口 → 对方」那一类边有效。静态版本用 `python scripts/check_module_cycles.py`（已接进 `dglab_check_module_gmf` 与三平台 CI，见台账阶段 12 条目）。**本仓库已通过合并强耦合分区消除该问题；新增分区时若出现该报错，优先考虑合并或去类型化** |
| `multiple rules generate CMakeFiles/…/Dglab.X-Y.ifc`（Ninja 报） | **成因**：实现单元写成了分区实现单元 `module Dglab.X:Y;` 却没 `import :Y;`，MSVC 的 `/scanDependencies` 于是为分区的接口与实现各报一个同名 BMI，Ninja 认为两条规则生成同一个文件。**解法**：实现单元一律写成主模块实现单元 `module Dglab.X;` 并显式 `import :Y;` 取本分区声明（两文件最小工程即可复现，CMake 4.3.2 与 VS 自带 4.3.1-msvc1 一致） |
| `error C2230: could not find module 'Dglab.X'`（只出现在 `_autogen/mocs_compilation.cpp`，Ninja 报，VS 生成器不报） | Ninja 生成器不扫描 AUTOGEN 产物（VS 生成器给所有文件都开 `ScanSourceForModuleDependencies`），而 Q_OBJECT 头（Ui 桥接头、`tests/StubOutputDevice.h`）里有 `import Dglab.X;`，汇总出来的 TU 就拿不到模块引用。**解法**：对该目标调用 `dglab_fix_automoc_module_import(<目标> dglab_modules)`（cmake/Modules.cmake）——它加 `/ifcSearchDir` 指向模块库的 IFC 目录并让模块库先构建 |

| `error C1001: Internal compiler error`（落在 `module/utilities.h`，位置指向 `.cppm` 的 EOF，具误导性） | 编译器缺陷，与代码正确性无关。已复现的边界：`<QJSEngine>` 进模块 GMF（`RuleExpression`）、Ui 层 16 个 Q_OBJECT 桥接类作为模块接口单元、`Q_DECLARE_METATYPE` 类宏进 purview。这些结构一律留在模块外，详见 `docs/architecture.md` 分类台账 |
| `error C1083: Cannot open include file: 'QBluetoothDeviceDiscoveryAgent'` 之类 | 声明里暴露了某 Qt 模块的类型，但 `dglab_modules` 只把该 Qt 模块作为 PRIVATE 链接。按「声明暴露 → PUBLIC / 仅实现用 → PRIVATE」把对应 Qt 模块提为 PUBLIC，并把它加进该层的 GMF 头集合 |
| 构建能过但链接报 `cannot convert 'X *' to 'X *'`（同名类型两份） | 未迁移头里的**前置声明**遮蔽了模块实体。删掉前置声明，改成「GMF 头集合 include + `import`」 |

## 插件（可选构建）

插件（`plugins/` 下的动态库）与应用是两条独立的构建线：每个插件自带 `plugins/<插件>/CMakeLists.txt`，由 `DGLAB_BUILD_PLUGINS` 控制是否随应用一起构建，**默认 OFF**。OFF 时根本不进 `plugins/` 子目录，插件的 `install()` 规则也就不存在，`cmake --install` 出来的目录与安装包里没有 `module/`——插件版本由 [distribution.md](distribution.md) 的插件线单独发布。

```bash
# 本地调试插件：连宿主一起构建，插件动态库与侧车 POST_BUILD 复制到 <输出目录>/module/
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DCMAKE_PREFIX_PATH=/path/to/qt -DDGLAB_BUILD_PLUGINS=ON
cmake --build build --config Release

# 只编某一个插件（配置同上；宿主不必整体编译，供 plugin-release.yml 这类场景使用）
cmake --build build --target dgl_gsi_plugin --config Release
```

- **新增插件目录不需要改根脚本**：根 `CMakeLists.txt` 用 `file(GLOB ... CONFIGURE_DEPENDS)` 扫描 `plugins/*/CMakeLists.txt` 并 `add_subdirectory`，重新配置即可自动发现。
- **`dgl_add_plugin` 的路径基准**：宿主侧公共源码与头文件（`src/module/ModuleValue.cpp`、`include/plugin`、`include/module`）用 `${PROJECT_SOURCE_DIR}` 解析；`META_DIR` 则相对插件自身目录解析，因为调用点在插件子目录里。
- **`dglab_plugin_sdk` 与插件无关地随应用分发**：插件动态库只有一条链接依赖，运行时绑定宿主进程里的那一份，插件 zip 里不带 SDK。

## 验收清单

每次交付按此核对:

1. 构建 `cmake --build build-agent --config Release` 0 error；带 `-DDGLAB_BUILD_TESTS=ON` 配置时 `ctest -C Release --test-dir build-agent` 16/16 全绿。
2. 启动 `QT_FORCE_STDERR_LOGGING=1 QT_ASSUME_STDERR_HAS_CONSOLE=1`，`err.txt` 与 `out.txt` 均 0 字节。
3. DPI 感知截图与需求 / 参考截图对照；界面无颜色字面量（只用 `Theme` 令牌）。
4. 文档同步项已更新（接口、字段、objectName、节点表）。
5. 数据落盘位置正确（`user.json` 的 `app.channels.*`、`app.plugins.<模块>.events.*`、`config/rules/*.json`）。
6. 按规范提交，并在回复里给出提交哈希与一句话摘要。

## 相关文档

- [architecture.md](architecture.md)：分层、数据流与开发陷阱
- [features.md](features.md)：功能与使用说明
- [faq.md](faq.md)：编译与运行相关常见问题
- [plugin-development.md](plugin-development.md)：插件构建示例
- [../CONTRIBUTING.md](../CONTRIBUTING.md)：代码风格、文档规范与提交格式
