# DG-LAB-Client 构建告警：已知但选择忽略的问题

---

## 0. 判定标准

一条告警进入本文件，需同时满足：

1. **不影响产物可用性**：不导致编译失败、运行失败、签名/公证失败、包内容错误。
2. **修复收益低**：修复它需要引入新依赖、改第三方库、改变 ABI，或改动面远大于收益。
3. **有明确的重审触发条件**：未来某个版本/特性变化会让它从"可忽略"变成"必须处理"。

---

## 1. 跨平台

### 1.1 `Qt6TaskTree` / `Qt6QmlAssetDownloaderPrivate` NOT FOUND

**现象（三平台配置阶段均出现）**

```
-- Could NOT find Qt6TaskTree (missing: Qt6TaskTree_DIR) Qt6QmlAssetDownloaderPrivate could not be found because dependency Qt6TaskTree could not be found. ... CMakeLists.txt:197 (find_package)
```

**涉及文件**

- `CMakeLists.txt:197` 的 `find_package(Qt6 ...)`
- Qt 安装目录 `Qt6Qml/QmlPlugins/Qt6QmlAssetDownloaderPrivatepluginConfig.cmake`
- 三个 workflow 的 Qt 安装步骤

**为什么忽略**

- `Qt6QmlAssetDownloaderPrivate` 是 Qt Quick 3D 的 QML 插件（Asset Downloader），随 Qt 的 QML 插件清单被 `Qt6QmlConfig.cmake` 自动 include，不是项目主动依赖。
- 它依赖的 `Qt6TaskTree` 标准 Qt 6.12.1 二进制包不附带。
- 项目**不使用 Qt Quick 3D / Asset Downloader**，插件被标记 NOT FOUND 后配置仍然成功，产物无影响。
- 为消警告而安装 `qtquick3d` 及 TaskTree 相关模块，只会增大安装包体积、增加依赖面。

**重审触发条件**

- 项目开始使用 Qt Quick 3D，或 QML 代码中出现 `import QtQuick3D` / `AssetDownloader` 相关引用。
- Qt 后续版本把 `QmlAssetDownloader` 改为必需依赖，配置从 warning 变成 error。
- 上游 Qt 二进制包开始自带 `Qt6TaskTree`，可零成本消除警告。

---

### 1.2 `WrapVulkanHeaders` 未找到

**现象（Linux / Windows）**

```
-- Could NOT find WrapVulkanHeaders (missing: Vulkan_INCLUDE_DIR)
```

**涉及文件**

- 无项目文件；由 Qt 的 CMake 配置探测 Vulkan 头文件产生。

**为什么忽略**

- 系统未安装 Vulkan SDK / `libvulkan-dev`，Qt 的可选 Vulkan 后端头文件不可用。
- 项目**不使用 Vulkan RHI**，Qt 6 在 Windows 默认 D3D11、Linux 默认 OpenGL/Vulkan 自动选择，没有 Vulkan 头不影响默认后端。

**重审触发条件**

- 项目显式启用 Vulkan RHI（`QSG_RHI_BACKEND=vulkan`），或使用 `QRhiVulkan` 相关 API。
- 需要在 Linux 上提供 Vulkan 后端作为默认渲染路径。

---

## 2. Linux 专项

### 2.1 `miniz.c` 大文件 I/O 警告

**现象**

```
third_party/miniz/miniz.c:3185:9: warning: Using fopen, ftello, fseeko, stat() etc. path for file I/O - this path may not support large files.
```

**涉及文件**

- `third_party/miniz/miniz.c`（第三方库，未修改）

**为什么忽略**

- miniz 使用标准文件 I/O 路径，在 32 位偏移下可能不支持 >2GB 文件。
- 客户端压缩包（配置、波形、资源）远达不到 2GB 量级，无实际影响。
- 修复需升级 miniz 到启用 large file 支持的版本，属于第三方库变更，收益不抵风险。

**重审触发条件**

- 项目开始打包/解压超过 2GB 的单个文件（例如大规模波形库、资源包）。
- 升级 miniz 到新版本时，顺手确认 large file 支持是否已默认开启。

---

### 2.2 `std::get_temporary_buffer` 弃用警告

**现象**

```
/usr/lib/gcc/.../c++/12/bits/stl_tempbuf.h:263:8: warning: 'get_temporary_buffer<IOutputDevice *>' is deprecated ... note: in instantiation of ... 'std::stable_sort<QList<IOutputDevice *>::iterator, ...>' requested here src/ui/DeviceController.cpp:390:10
```

**涉及文件**

- `src/ui/DeviceController.cpp:390`（调用 `std::stable_sort`）
- 系统 libstdc++ 12 的 `stl_tempbuf.h` / `stl_algo.h`（未修改）

**为什么忽略**

- 警告由 **libstdc++ 12 内部实现**触发：`std::stable_sort` 内部使用 `std::get_temporary_buffer`，该函数在 C++17 弃用、C++20 移除，libstdc++ 12 标记 `[[deprecated]]`。
- 项目代码只是调用了 `std::stable_sort`，**没有直接使用弃用 API**，无法在项目侧"修"。
- 为消警告重写 `stable_sort` 或换标准库（`-stdlib=libc++`）会改变 ABI/依赖，成本远大于收益。

**重审触发条件**

- Ubuntu runner 升级到自带更新 libstdc++ 的版本（GCC 13+ 已在新实现中移除该内部调用）。
- 项目切换到 Clang 的 libc++，或整体升级 C++ 标准库。
- Clang 把该警告升级为错误（目前是 GCC 的 `[[deprecated]]`，Clang 编译时不会触发）。

---

## 3. macOS 专项

### 3.1 `libmimerapi.dylib` 找不到 / `qsqlodbc`、`qsqlpsql` 被跳过

**现象**

```
WARNING: Plugin "libqsqlodbc.dylib" uses private API and is not Mac App store compliant. WARNING: Skip plugin "libqsqlodbc.dylib" WARNING: Plugin "libqsqlpsql.dylib" uses private API and is not Mac App store compliant. WARNING: Skip plugin "libqsqlpsql.dylib" ERROR: otool-classic: can't open file: /usr/local/lib/libmimerapi.dylib ERROR: no file at "/usr/local/lib/libmimerapi.dylib"
```

**涉及文件**

- Qt 安装目录 `sqldrivers/libqsqlodbc.dylib`、`libqsqlpsql.dylib`
- `build-macos.yml` 的 macdeployqt 步骤（`-appstore-compliant`）

**为什么忽略**

- `-appstore-compliant` 让 macdeployqt **跳过使用私有 API 的 SQL 驱动**（ODBC / PostgreSQL），这是**预期行为**，不是缺陷。
- `libmimerapi.dylib` 是 `libqsqlodbc.dylib` 的可选链接（Mimer SQL 客户端库），macdeployqt 在跳过插件**之前**仍尝试解析依赖，于是报 ERROR；插件最终被跳过，**产物中不含这些 dylib**。
- ERROR 输出不反映到 macdeployqt 退出码，流程正常继续。
- 项目**不使用 SQL 驱动**，跳过这些插件反而减小体积、避免私有 API。

**重审触发条件**

- 项目开始使用 Qt SQL 模块，且需要 ODBC / PostgreSQL 驱动。
- 改为上架 Mac App Store，需要更严格的私有 API 扫描（届时仍应保持跳过）。

---

### 3.2 `-Winclude-angled-in-module-purview`（已抑制，留档说明）

**现象**

编译阶段每个 `Q_OBJECT` 类的 `moc_*.inc` 在模块 purview 内 include Qt 头时，Clang 报：

```
'#include <filename>' attaches the declarations to the named module 'Dglab.Core', which is not usually intended; consider moving that directive before the module declaration [-Winclude-angled-in-module-purview]
```

**当前状态**

- **已处理**：在 `CMakeLists.txt` 中针对 Clang，为 `dglab_modules` 库全局添加 `-Wno-include-angled-in-module-purview`。
- 编译日志不再出现该警告。

**为什么"忽略"**

- 根因是 **Qt moc 与 C++20 模块的已知冲突**：moc 生成的是头文件式 `.inc`，被 `#include` 在模块声明之后，Clang 自然把它们归入模块 purview。
- **不能简单把 moc inc 移到 `module;`（GMF）**：moc 内容引用模块内的类声明，移到 GMF 后看不到这些声明，会编译失败。
- 根治需要 Qt 提供模块化的 moc 输出，或项目彻底改写 moc 使用方式，成本极高。
- 抑制后不阻断构建，产物正常；潜在 ODR/接口污染风险目前未观察到。

**重审触发条件**

- Qt 后续版本（6.13+）提供模块化 moc 输出，或调整 moc 生成策略。
- Clang 把该警告升级为错误，或项目启用更严格的模块检查。
- 观察到由该问题引发的实际 ODR 错误 / 接口污染。

---

## 4. Windows 专项

### 4.1 `dxcompiler.dll` / `dxil.dll` 缺失

**现象**

```
Warning: Cannot find any version of the dxcompiler.dll and dxil.dll. This is not a problem unless Direct3D 12 and certain features are used by the application.
```

**涉及文件**

- 无项目文件；Qt Quick 的 D3D12 RHI 后端需要这两个 DLL。

**为什么忽略**

- Qt 6 在 Windows **默认使用 D3D11**，只有显式启用 D3D12 RHI（`QSG_RHI_BACKEND=d3d12`）或使用相关特性时才需要 DirectX Shader Compiler 的 DLL。
- 项目未启用 D3D12，产物不依赖这两个 DLL。

**重审触发条件**

- 项目显式启用 D3D12 RHI，或使用 `QRhiD3D12` 相关 API。
- 需要提供 D3D12 后端作为默认渲染路径（例如为了某些高级渲染特性）。

---

### 4.2 windeployqt 的 `To be deployed` 仍列出 `Qt6Test` / `Qt6QuickTest`（包内容已修，日志未清）

**现象**

`install_root.deploy.log` 中：

```
To be deployed : ... Qt6QuickTemplates2 Qt6QuickTest Qt6Svg Qt6Test Qt6WebSockets Qt6Widgets
```

**当前状态**

- **包内容已修**：`cmake/prune_test_artifacts.cmake` 在安装收尾剪除 `Qt*Test*.dll`、`qml/QtTest`；三平台工作流在部署后硬断言 `install_root` 无 `*_test`、无 `Qt6*Test*.dll`，`dumpbin /dependents` 确认主 exe 不依赖 Qt Test。CI run 47665696972 已通过。
- **日志未清**：`To be deployed` 行仍会列出 `Qt6Test` / `Qt6QuickTest`，因为它来自 `qt_deploy_qml_imports` 喂给 windeployqt 的 `qml/QtTest/quicktestplugin.dll` 位置参数，部署脚本本身是 Qt 生成的黑盒。

**为什么本轮忽略**

- 要清掉日志，需**接管 install 阶段部署**：不用 `qt_generate_deploy_qml_app_script` 生成的脚本，改为自己调 `qt_deploy_qml_imports` 拿到 `plugins_found` 后剔除 QtTest 条目，再交给 `qt_deploy_runtime_dependencies(ADDITIONAL_MODULES ...)`。
- 这等于自行复刻 QML 模块部署，回归风险高；评估为"收益仅限日志干净，风险大于收益"。
- 包内容正确性已由剪除脚本 + 工作流断言保证，日志里出现 Qt Test 只是"输入集包含它"，不意味着产物包含它。

**重审触发条件**

- 需要日志完全干净以做自动化审计（例如按日志关键字做发布门禁）。
- Qt 后续版本调整 `qt_deploy_qml_imports` / `qt_deploy_runtime_dependencies` 的接口，使过滤输入集变得低风险。
- 有新的部署需求（例如自定义 QML 模块集合），顺手接管部署脚本。

---

## 6. 维护检查表

升级以下任一组件时，逐条对照本文件：

- **Qt 版本**（当前 6.12.1）：重审 1.1、3.2、4.2
- **CMake 版本**（Linux 4.3.2 / macOS Homebrew / Windows 4.5）：重审 1.1 中 `CMakeLists.txt:197` 的 `find_package` 行为
- **编译器**（Clang 20 / Homebrew LLVM / MSVC）：重审 2.2、3.2
- **Ubuntu runner 镜像**（当前 `ubuntu-22.04`）：重审 2.2（libstdc++ 版本）
- **macOS runner 镜像**（当前 `macos-latest`）：重审 3.1、3.2
- **Windows runner 镜像**（当前 `windows-latest`）：重审 4.1、4.3
- **启用新特性**（Vulkan / D3D12 / Qt Quick 3D / Qt SQL / AppStream 上架）：对应重审 1.2、3.1、4.1、1.1
-
