<div align="center">
  <img src="assets/icon/dglab-client-256.png" width="128" alt="DG-LAB-Client icon"/>
  <h1>DG-LAB-Client</h1>
  <img alt="version" src="https://img.shields.io/badge/dynamic/json?url=https%3A%2F%2Fraw.githubusercontent.com%2FCrimsonSeraph%2FDG-LAB-Client%2Fmain%2Fconfig%2Fmain.json&query=%24.app.version&label=version&color=ff4d8d">
  <img alt="GitHub License" src="https://img.shields.io/github/license/CrimsonSeraph/DG-LAB-Client?color=ff4d8d&style=flat">
  <img alt="GitHub Repo stars" src="https://img.shields.io/github/stars/CrimsonSeraph/DG-LAB-Client?color=ff4d8d&style=flat">
  <p>一个基于 Qt/QML 的 DG-LAB 桌面客户端 · 自托管 WebSocket 中转 · 郊狼 V3 蓝牙直连</p>
</div>

C++23 + Qt6/QML 的 DG-LAB 桌面客户端。插件把外部数据（游戏遥测、传感器、无线按钮）接入宿主，规则图与事件映射把数据换算成强度与波形，再经应用自托管的中转服务或蓝牙直连下发到设备。

当前版本 `v3.0.0`，版本号唯一来源为 `config/main.json` 的 `app.version`；变更见 [CHANGELOG.md](CHANGELOG.md)。

## 核心能力

- 中转与配对：应用内托管 V3 / V4 中转服务，按官方终端协议生成配对二维码。
- 设备连接：郊狼 V3 蓝牙直连与多设备管理；负鼠、爪印、灵猫为实验性接入。
- 数据接入：`IPlugin` 动态库插件，宿主负责扫描、加载、调度与日志。
- 规则与事件：插件级规则图与总图、事件映射、按设备每帧合成下发。
- 波形库：官方只读波形，V2 / V3 双协议帧，JSON / `.pulse` / `.zip` 导入导出。
- 界面：首页看板、迷你窗与托盘常驻；主题预设默认 `classic`，颜色统一取 `Theme` 令牌。

## 可用插件

应用可在「插件市场」下载以下插件，在「插件中心」启用并配置路径后使用；`要求平台` 为空表示不限平台：

| 插件展示名称 | 要求平台 | 当前版本 | 适用游戏 |
| --- | --- | --- | --- |
| Alice in Cradle \| 爱丽丝的摇篮 | windows-x64 / linux-x64 / macos-x64 | 0.1.0 | Alice in Cradle |
| CS2 \| 反恐精英 2 | 不限 | 0.9.0 | Counter-Strike 2（CS2） |
| WarThunder \| 战争雷霆 | 不限 | 0.4.0 | War Thunder |

> 插件版本以各侧车 `plugins/<id>/meta/plugin.json` 的 `version` 为准；平台限制来自 `platforms`（使用扩展时为扩展支持平台与插件声明的交集）。

## 快速开始

两种方式任选其一：普通用户推荐直接下载 Release 安装包，解压或安装即用；需要自行构建、修改代码或参与开发时再从源码编译。

### 方式一：下载 Release 安装包（推荐）

前往 [Releases](https://github.com/CrimsonSeraph/DG-LAB-Client/releases) 页面，按平台选择对应产物。

**Windows**

| 文件 | 说明 |
| --- | --- |
| `DG-LAB-Client-<version>-win64-setup.exe` | 安装程序，推荐大多数用户使用。 |
| `DG-LAB-Client-<version>-win64.zip` | 便携版，解压即用，适合免安装或多版本共存场景。 |
| `DG-LAB-Client-<version>-windows-x64.zip` | Windows x64 便携版，与 `win64.zip` 内容相近，任选其一即可。 |
| `DG-LAB-Client-<version>-windows-x64-without-Python.zip` | 精简便携版，不含内置 Python 环境，体积更小；适合系统已装 Python 或不需要依赖 Python 功能的用户。 |

**macOS**

| 文件 | 说明 |
| --- | --- |
| `DG-LAB-Client-<version>-macos-universal.dmg` | 推荐。通用二进制，同时支持 Intel 与 Apple Silicon。 |
| `DG-LAB-Client-<version>-macos-universal.zip` | 同上的 ZIP 形式，供偏好免安装或自行分发时使用。 |

**Linux**

| 文件 | 说明 |
| --- | --- |
| `DG-LAB-Client-<version>-linux-x64.AppImage` | 推荐。免安装，`chmod +x` 后直接运行，兼容多数发行版。 |
| `DG-LAB-Client-<version>-Linux.deb` | Debian / Ubuntu 系。 |
| `DG-LAB-Client-<version>-Linux.rpm` | Fedora / RHEL / openSUSE 系。 |
| `DG-LAB-Client-<version>-Linux.tar.gz` | 通用压缩包，含内置 Python 环境。 |
| `DG-LAB-Client-<version>-linux-x64-without-Python.tar.gz` | 精简版，不含内置 Python 环境。 |

> 带 `.asc` 后缀的文件是对应产物的 GPG 签名；`SHA256SUMS*.txt` 用于下载后校验完整性；`manifest.json` 供客户端自动更新使用，普通用户无需手动下载。

### 方式二：从源码编译

适用于自行构建、修改代码或参与开发的场景。

1. 依赖：Qt 6.12.1（Core、Gui、Network、Qml、Quick、QuickControls2、QuickDialogs2、WebSockets、Bluetooth、Widgets、Concurrent）与支持 C++20 模块的编译器（GCC 14+ / Clang 20+ / MSVC 19.4+）；项目以 C++23 编译。
2. 配置：`cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DCMAKE_PREFIX_PATH=/path/to/qt`
3. 编译：`cmake --build build --config Release`
4. 运行：可执行文件在 `build/Release`，同级的 `config/`、`assets/`、`python/` 由构建自动复制。
5. 打包：`cpack`。

默认构建不含单元测试；需要测试时加 `-DDGLAB_BUILD_TESTS=ON` 重新配置后执行 `ctest`（产物在 `build/tests`）。依赖版本、自动化构建与验收口径见 [docs/architecture.md](docs/architecture.md)。

## 文档索引

| 文档 | 内容 |
| --- | --- |
| [docs/architecture.md](docs/architecture.md) | 分层与模块、目录、数据流、配置系统、构建依赖、测试与开发约束 |
| [docs/features.md](docs/features.md) | 连接与配对、蓝牙设备与支持矩阵、插件中心、看板、迷你窗与托盘、波形库、日志、主题、自动更新、界面截图 |
| [docs/distribution.md](docs/distribution.md) | 插件与应用的发布链路、产物落点、registry / manifest 与 Worker 部署 |
| [docs/faq.md](docs/faq.md) | 常见问题：编译、配置、规则、配对、日志、更新 |
| [docs/plugin-development.md](docs/plugin-development.md) | 插件接口、宿主能力、侧车元数据与构建示例 |
| [docs/reference.md](docs/reference.md) | 规则文件与规则编辑器、规则图、事件声明与映射、波形数据与标签 |
| [docs/todo.md](docs/todo.md) | 待办清单：实机验证、功能收尾、构建与配置 |
| [docs/theme.md](docs/theme.md) | 主题令牌、预设配色与对比度约束 |
| [docs/community_plugin_template/README.md](docs/community_plugin_template/README.md) | 社区插件模板 |
| [CHANGELOG.md](CHANGELOG.md)、[docs/release-notes.md](docs/release-notes.md) | 技术变更日志、面向用户的版本摘要 |
| [CONTRIBUTING.md](CONTRIBUTING.md)、[CodingStyle.md](CodingStyle.md)、[CODE_OF_CONDUCT.md](CODE_OF_CONDUCT.md) | 贡献流程、编码规范、行为准则 |
| [screenshot/README.md](screenshot/README.md) | 截图目录、规格与重新生成步骤 |
| [config/README.md](config/README.md)、[include/README.md](include/README.md)、[src/README.md](src/README.md)、[modules/README.md](modules/README.md)、[src/ui/README.md](src/ui/README.md)、[plugins/README.md](plugins/README.md) | 各目录的字段、分层、模块分区与控件契约 |

## 许可与致谢

源代码采用 GPL-3.0-only，详见 [LICENSE](LICENSE)。第三方组件各自适用不同许可证：Qt（LGPLv3）、nlohmann/json（MIT）、Nayuki qrcodegen（MIT）、miniz 3.0.2（MIT）、UnityResolve-V3（MIT）、GLM（MIT）、Font Awesome Free 7.3.1（图标字体，FONT LICENSE / CC BY 4.0 / MIT）。完整声明见 [NOTICE.md](NOTICE.md) 与 `licenses/` 目录。

- 作者：CrimsonSeraph
- X：[@CrimSeraph_QwQ](https://x.com/CrimSeraph_QwQ)
- 项目主页：<https://github.com/CrimsonSeraph/DG-LAB-Client>
- 问题先查 [docs/faq.md](docs/faq.md)，仍未解决再提 [Issue](https://github.com/CrimsonSeraph/DG-LAB-Client/issues)。
