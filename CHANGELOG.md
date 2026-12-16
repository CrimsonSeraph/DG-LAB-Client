# Changelog

本文档记录 DG-LAB-Client 所有 notable 的版本变更。

版本号格式遵循 [语义化版本 2.0.0](https://semver.org/lang/zh-CN/)

> **注意**: 当前版本为 v2.6.0（版本号唯一来源为 `config/main.json` 的 `app.version`），正在逐步修复、完善功能。

## [Unreleased]

> **变动**: [v3.0.0...HEAD](https://github.com/CrimsonSeraph/DG-LAB-Client/compare/v3.0.0...HEAD)

## [v3.0.0] - 2026-12-17

> **变动**: [v2.6.0...v3.0.0](https://github.com/CrimsonSeraph/DG-LAB-Client/compare/v2.6.0...v3.0.0)

### Added

- **版本注意事项提示**: 新增应用启动时提示窗口，**升级后需要告知的变化**在启动时提示一次，已读记录写入 `user.json` 的 `app.notice_acknowledged`
- **模块化迁移**: 核心层（Core / Event / EventModel / Module / Rule / Wave / Ble / Device / Net）以 C++20 模块提供，Ui 层保持常规头文件
- **新增 shields.io 风格徽标组件**: 添加 shields.io 风格徽标组件 `ShieldsBadge.qml` 并与关于页中应用，渲染所需的仓库信息仅在应用启动时获取一次
- **统一路径解析**: 新增 `Dglab.Core:AppPaths`，全项目统一按程序目录、资源根与可写配置目录解析运行时路径
- **安装收尾剪除**: 新增 `cmake/prune_test_artifacts.cmake`，从安装前缀剪除 Qt Test 运行时与 `qml/QtTest`，并断言测试可执行文件未随包、插件 SDK 已安装
- **AppStream 元数据**: 新增 `packaging/top.crimsonseraph.dglab-client.metainfo.xml`，Linux 构建安装 `appstreamcli` 并校验元数据
- **QML BOM 清理**: 新增 `.github/actions/strip-qml-bom` composite action，三平台统一清理 QML 文件 BOM
- **依据标签筛选波形**: 于 `WavePage.qml` 与 `WaveSelectDialog.qml` 中新增波形筛选功能，选择筛选模式（OR / AND）并选择标签将自动刷新波形列表，同时在 `WaveLibrary.cppm/.cpp` 中实现筛选相关功能
- **输出安全策略**: 新增输出安全策略类 `OutputSafetyPolicy` 并在 `DeviceController` 接管输出：重连后从 0 斜坡爬升；正常变化受 max_instant_delta 约束，超阈值先阶跃再按步长收敛
- **SDK-LOG**: 新增为 SDK 与插件使用的日志函数，允许 SDK 与插件输出日志并保存
- **SDK 版本兼容判定**: 新增 `PluginVersion.h` 的 `dglab_version_compatible()` 与 `dglab_sdk_satisfies()`，判定规则为 major 相等且 minor 不小于要求、patch 忽略
- **SDK 路径查找与校验**: 新增 `DglabSearchProfile` 与 `dglab_find_program()` / `dglab_find_program_in()` / `dglab_probe_program()`，查找线索由侧车 `requires.paths` 声明，替换内建游戏表
- **PathFinder 附加文件要求**: 新增 `DglabRequiredFile` / `DglabFileRequirement(s)`、`dglab_check_requirements()` 与内建 `dglab_bepinex5_requirements()`（Windows `winhttp.dll` / macOS `libdoorstop.dylib` / Linux `libdoorstop.so`，平台未写的文件三平台通用）；`DglabSearchProfile.requirements` 命中程序后自动在同目录校验，缺失返回 `DGLAB_SDK_ERROR_REQUIREMENT` 并在 `DglabFindResult.detail` 给出原因
- **UnitySDK.BepInEx5 扩展**: 新增 `UnitySDKBepInEx5.h` 与 `dglab_sdk_unity_bepinex5` 接口目标；SDK 自带通用 BepInEx 5 插件 shim 与通用读取端 `dglab_unity_reader`，部署接口 `dglab_unity_bepinex_check/installed/deploy/remove` 按读取项声明生成 `bridge.json` 并复制到 `<游戏>/BepInEx/plugins/DglabUnityBridge/`；平台门禁按 BepInEx 5 支持矩阵（ARM 与 macOS IL2CPP 不支持）
- **插件扩展与平台门禁**: `dgl_add_plugin` 新增 `EXTENSIONS unity_bepinex5`，构建期自动链接 `dglab_sdk_unity_bepinex5` 并向侧车注入 `extensions`、`platforms`（扩展支持平台与插件声明取交集，无交集时构建失败）与 `requires.paths[].files`（BepInEx 5 文件要求，按程序名去重合并）；侧车支持可选 `platforms`，宿主扫描/加载时平台不在列表内即标记「已禁用」并显示原因；路径校验接入 PathFinder 附加文件要求
- **插件发布按适用平台裁剪**: `plugin-release.yml` 的 resolve 阶段按「扩展支持矩阵 ∩ 插件 `platforms`」算出适用平台，构建矩阵改为动态 JSON，产物校验与资产等待使用同一平台列表，不适用平台不再生成（如使用 `unity_bepinex5` 的插件不出 macos-arm64）
- **插件独立配置**: 每个插件一份 `<配置目录>/plugins/<插件id>.json`，宿主为每个插件建立独立 `IPluginHost` 代理，短键读写该文件；`IPlugin` 新增 `on_config_changed()` 通知
- **插件元数据扩展**: 侧车 `plugin.json` 新增 `sdk`（所需 SDK 版本）、`requires.paths`（所需外部程序与查找线索）与 `config`（配置默认值）字段
- **插件路径输入框**: 插件中心卡片与详情页按 `requires.paths` 显示路径输入框（占位显示当前路径或「请输入插件所需程序路径」），「选择…」菜单可选目录或程序并校验后写入；多条路径收进「编辑插件所需文件路径」对话框
- **SDK 版本门禁与市场提示**: 侧车 `sdk` 不满足宿主时插件标记「已禁用」并显示原因、启用被拒；市场卡片提示不兼容并在安装前弹确认
- **通道波形实时相位**: 通道启用后波形卡按理论播放相位滚动（每帧 100 ms、32 帧窗口，右端为当前播放位置），曲线按「波形高度 × 当前强度」绘制、强度 0 时为横线；未启用时保持整条静态预览；主页与迷你窗共用同一数据源（`home.waveDisplayA/B`，量程 `home.waveDisplayMaxA/B`）
- **事件输出数据类型折算**: 事件引擎按 `events.<事件>.dataType` 解释数值：`strength` / `wave` 的 `value` 直接作强度（按通道上限夹取），`percent` 按触发数值 `min` / `max` 归一到 0~100 再乘通道上限；子选项 `mode=percent` 时直接用 `percent` 字段
- **自动日志清理**: 自动日志启动时按 `app.log.auto.export_retain_count` 清理旧日志（分片日志整组保留或删除），并留下一条删除 / 保留份数的计数日志
- **UnitySDK.BepInEx5 · 同游戏多插件**: `bridge.json` 改为 `plugins[]` 条目（按 `plugin_id` 合并替换或追加），通用读取端按条目各自采样并回传各自端口，同游戏多个插件互不覆盖；读取端兼容旧单插件顶层格式

### Changed

- **插件目录变更**: 插件运行期目录由 `<程序目录>/module/` 改为 `<程序目录>/plugins/`，`app.module.path` 默认值为 `./plugins`
- **插件独立构建与发布**: 每个插件自带 `CMakeLists.txt`，由 `DGLAB_BUILD_PLUGINS`（默认 OFF）扫描加入；应用安装包不含插件
- **模块接口单元目录变更**: 模块接口单元统一放在 `modules/<层>/`，插件源码目录由 `module/` 改为 `plugins/`
- **注释及文档变更**: 注释与文档改为描述式表述，大幅简化内容
- **Qt 版本升级**: 构建与发布改用 Qt 6.12.1（CI 工作流、文档与许可证声明同步更新）
- **Linux 编译器要求**: 构建改用 LLVM Clang 20，C++20 模块的编译器门槛同步提到 Clang 20
- **macOS 系统要求与包内布局**: 最低系统版本提到 macOS 14.4；`config/`、`python/`、`assets/` 改落 `Contents/Resources/`，`libpython` 移入 `Contents/Frameworks/`，首次启动把包内默认配置播种到用户配置目录，已有配置不覆盖
- **构建缓存**: macOS 构建启用 ccache、Windows 构建启用 sccache，并接入 CMake 编译启动器
- **安装包命名与签名**: CPack 产物名带 `setup`，Windows 签名过滤按新文件名匹配
- **插件安装开关**: 新增 `DGLAB_INSTALL_PLUGINS`（默认 ON），只控制安装阶段是否分发 `plugins/`
- **CI 部署后断言**: 三平台工作流补 Qt Test 剪除与插件 SDK 的存在性断言，install 与部署日志落盘
- **新增 UnitySDK - Unity 运行时 SDK**: 允许从 Unity 游戏中进行字段读取、对象查找操作，同时支持 `IL2CPP` 与 `Mono`
- **UnityResolve-V3 第三方库引入**: 新增 [UnityResolve-V3](/third_party/UnityResolve/UnityResolve.hpp) 作为 `UnitySDK` 核心
- **GLM 子模块引入**: 以 git 子模块方式引入 [GLM](https://github.com/g-truc/glm) 1.0.1（commit `0af55ccecd98d4e5a8d1fad7de25ba429d60e863`）到 `third_party/glm`，作为 UnityResolve-V3 的数学类型依赖
- **构建标准与编码选项**: C++ 标准由 20 升到 23；MSVC 同时全局启用 `/utf-8`
- **日志优化**: 针对重复、频繁日志进行优化，同时补全各个类中日志信息
- **SDK 版本号改为三段语义版本**: `DGLAB_SDK_VERSION` 与 `PLUGIN_API_VERSION` 改为 `"2.0.0"`；`dglab_sdk_version()`、`get_plugin_api_version()` 返回 `const char*`，`IPlugin::api_version()` 返回 `std::string`
- **PathFinder 移除内建游戏表**: 删除 `dglab_find_game_dir()`、`kGameProfiles` 与环境变量目录覆盖，查找改由插件侧车线索驱动
- **通道强度示数**: 无蓝牙 / 中转回执时显示通道规则驱动值（规则与事件取大值、按通道上限钳制），不再恒为 0；通道未运行时显示 0
- **关闭通道立即生效**: 去掉关闭通道确认弹窗，点击即切换；关闭时向该通道当前端点立即下发强度 0（跳过下降斜坡）并清空通道合并状态
- **迷你窗尺寸与控件**: 迷你窗改为拖四边 / 四角调整大小（限 260×320 ~ 640×960 逻辑像素，锁定后同时禁缩放），位置与尺寸按 `app.ui.mini_window.{x,y,width,height}` 恢复与保存；移除大小三档（`app.ui.mini_window.size`）与 A±/B± 强度按钮
- **设备页强度提示**: 默认设备强度区新增「该强度数值仅当无规则图数据连入通道时生效」，旧提示移除迷你窗入口表述

### Fixed

- **蓝牙扫描列表行尾按钮失效**: 修复再次扫描后扫描结果行尾「连接 / 断开」等动态按钮偶发无响应：`UiConnector` 的 `connected_items_` 缓存用裸指针且不随控件销毁移除，列表清空重填时重建的委托复用旧地址，会被误判为已接线而跳过信号连接
- **修复图标不可见导致无窗口进程**: 某些特殊情况导致托盘图标不可见而应用无法正常关闭，改为托盘图标不可达时关窗即退出，不再留下无窗口进程
- **修复、完善更新脚本**: 修复各平台更新脚本的安装路径、回滚清理与启动问题并针对可能的受控目录权限问题添加提权
- **修复更新潜在问题**: 修复更新失败后的残留清理（`.bak`、临时挂载点）
- **miniz 链接**: miniz 改为 `dglab_modules` 的 PUBLIC 依赖，测试目标去掉重复显式链接
- **Clang 模块告警**: 对 `dglab_modules` 抑制 `-Wno-include-angled-in-module-purview`
- **CMP0177 策略**: 显式设置 CMP0177 策略，消除 CMake 兼容性告警
- **桌面入口描述**: `.desktop` 的 `Comment` 不再与 `Name` 重复
- **配置缓存失效判定**: 修正为分文件判定而非单文件变动全部失效
- **补齐默认配置文件**: 依据 `DefaultConfigs` 默认配置补齐 `config/` 下配置文件各个字段

## [v2.6.0] - 2026-11-23

> **变动**: [v2.5.0...v2.6.0](https://github.com/CrimsonSeraph/DG-LAB-Client/compare/v2.5.0...v2.6.0)

### Added

- **跨平台安装包视觉定制**: 统一规划 `assets/` 与 `packaging/` 目录，为三平台提供规范的安装向导背景、应用图标与桌面入口资源。
    - **Windows (NSIS)**: 安装程序支持自定义左侧边栏背景图（`welcome.bmp`）、安装/卸载图标（`dglab-client.ico`），并在安装时默认创建桌面快捷方式。
    - **macOS (DMG)**: 新增 DMG 背景图（含 1x / 2x Retina 适配及 SVG 源文件）与 AppleScript 布局脚本（`dmg_setup.applescript`），优化打开磁盘映像后的窗口尺寸、图标坐标与视觉体验。
    - **Linux**: 新增标准 `.desktop` 桌面入口文件，并在安装时自动将 16px 至 1024px 的多尺寸图标部署至 `hicolor` 主题目录。
- **AppImage 构建复用统一资源**: 更新 Linux CI 工作流，在打包 AppImage 时直接复用 `packaging/dg-lab-client.desktop` 与 `assets/icon/` 下的图标，避免在脚本中硬编码生成临时文件。
- **插件市场**: 左侧导航新增「插件市场」，从在线 `registry.json` 拉取插件清单，按本地已装版本显示「安装 / 更新 / 已安装」；安装链路依次做地址与 SHA256 校验、受限解压（拒绝绝对路径与 `..`、限制单文件与总量）与目录原子替换，失败保留原目录，缺少依赖时返回错误而不是崩溃。
- **跨仓库插件分发**: 手动触发发布工作流并指定插件与版本即可只构建该插件、产出四平台压缩包并发布到独立插件仓库；同一次发布把 `registry.json` 与既有更新清单一起直传 Cloudflare Workers 静态资源（直传不消耗 Cloudflare 构建次数），清单里记录产出这次构建的提交号。
- **插件 SDK**: 新增只导出 C ABI 的共享库，宿主与插件链接同一份；提供游戏目录查找与运行自带 Python 脚本两项能力，插件无需再依赖本机 Python 找目录。
- **插件市场资源常驻**: 插件清单拉取成功后写入 `config/market/registry.json`，启动只读缓存不再联网；插件头图异步落盘到插件目录，此后命中本地缓存，不再每次重新下载。
- **启动静默检查更新**: 启动后延迟检查一次，一天最多一次，仅发现新版本时给出提示，清单地址可在配置中更换。

### Changed

- **用户更新摘要**: 添加 [docs/release-notes.md](docs/release-notes.md) 作为提供用户查看的更新摘要，同时工作流中发布时截取的 **Release 正文**与 **`manifest.json` 中 `release_notes`** 来源更换为此文件。
- **更新日志显示优化**: 更新日志启用 Markdown 语法显示，同时调整更新日志窗口尺寸。
- **关于页改为项目介绍**: 软件信息一栏改为随包分发的图标、版本与许可徽标加一段 Markdown 正文，不再照搬 README。
- **卡片布局修复**: 卡片在头图尚未就绪时改用与已就绪一致的排布，内容不再越出卡片边界，标题与操作区也不再跳动。
- **游戏目录查找改为 C++**: 原 Python 脚本的查找逻辑改为插件 SDK 实现，GSI 插件不再需要本机 Python 解释器；`python/` 目录保留为插件自带脚本的存放位置。
- **第三方封面移出主仓库**: 插件头图不再随仓库分发，改由插件仓库 `banners/` 提供、`plugin.json` 写绝对链接，`assets/banners/NOTICE.md` 声明图片版权归原权利人且不适用 GPL-3.0-only。
- **注释与代码规范统一**: 文件头协议声明统一为 `//`，注释去掉句号与列表序号，`.cpp` 内误用的 Doxygen 标记收敛为普通注释，18 个源文件的函数定义顺序与头文件声明对齐。

## [v2.5.0] - 2026-10-31

> **变动**: [v2.4.0...v2.5.0](https://github.com/CrimsonSeraph/DG-LAB-Client/compare/v2.4.0...v2.5.0)

### Added

- **规则图通道节点改成按设备输出**: 通道 A / B 节点现在是出口——上游任意节点连进来就由它下发；每个通道节点可选一台目标设备（默认跟随默认设备），同一台设备的同一通道只保留一条连线，连入新的会自动换掉旧的，目标设备不在线时不下发、只在日志里记一条。
- **输入设备按台注册**: 负鼠振动控制器（输出）与爪印无线按钮、灵猫气压传感器（输入）接入为实验性设备，爪印与灵猫每连一台就是一个独立实例，数值按台区分（如 `paw_430C`），可以同时使用多台，旧配置里单实例的数值设置在同类第一台设备连上时自动沿用。
- **设备管理页**: 左侧导航新增「设备管理」，把扫描与连接、已连接链路、默认设备、每台设备的通道上限与安全上限、通道级回退值集中到一页；多台设备可以同时连接并逐台断开，上下限的下拉也列出曾经连过的离线设备。
- **基础组件库与取色对话框**: 新增一套基础组件（开关、滑杆、页签、卡片、徽标等），自定义主题选色改为应用内对话框——HEX 输入加色相 / 饱和度 / 明度三条滑杆，非法 HEX 不能确定，不再弹出系统取色框。
- **迷你窗与托盘常驻**: 新增无边框置顶迷你窗（A/B 强度与占比、通道启停、透明度与三档大小、最近 5 条触发流水与 A/B 滚动波形，拖动按屏幕坐标计算位移，入口在首页页头操作区）与托盘菜单（显示主窗口、显示迷你窗、退出），关闭主窗口改为隐藏到托盘。
- **插件中心与插件展示元数据**: 插件中心支持搜索、分类过滤、网格 / 列表切换与已启用栏；插件可随 `plugin.json` 提供中文展示名、作者、描述、标签、头图与事件声明，界面显示名与模块标识解耦；卡片与详情按侧车头图渲染（读取失败退化为无图空态），描述支持多行，详情页补「数值」页签逐项列出名称、底层字段名、当前值、范围与查询周期。
- **插件内容扩充**: CS2 插件数值 23 → 25、事件 3 → 31 并补数值表与事件表，新增战争雷霆遥测插件（12 个数值、8 个事件），两个插件的侧车描述与头图一并更正。
- **事件引擎**: 由侧车事件声明驱动五类比较、通道合并与波形包络，事件可按强度 / 百分比 / 波形三种数据类型输出，支持同通道互斥与容量 200 的触发流水，波形类事件播完恢复接管前的波形，插件卸载后不再残留其事件状态；触发事件表单的强度预览按所选波形解析真实帧包络，未绑定波形时给出说明而不是固定示例曲线。
- **规则编辑器**: 新增插件级规则图与输出节点，总图左栏改为插件选择器，插件输出节点可点入其插件图并跳回总图，连线可增删而默认输出节点不可删除。
- **波形库与导入导出**: 官方 16 个波形作为只读内置资源并同时保存 V2 / V3 两套帧，发送按 `app.wave.protocol` 取帧、缺帧时明确报错并拒发；波形支持单条与 zip 批量导入导出（含路径穿越与体积上限防护）；波形设置页可按当前目标通道清除波形、无波形可清时置灰，波形行点开即在名称下方展开静态波形图。
- **波形标签库**: 标签按分类组织，七个内置分类的名称与顺序固定，可另建分类并改名调序，标签名全库唯一；内置标签与官方波形的官方标签都集中在 `TagCatalog` 一处且不可删，自建分类与自定义标签存 `tags.json`（version 2，扁平旧库无损迁移），导入时自动登记非内置标签。
- **设备型号识别与默认设备**: 扫描结果按型号表区分已支持 / 实验性 / 驱动未实现，名称未知的设备按地址记忆与连接后首帧回推型号，默认设备在可输出设备间按郊狼优先评选且可在首页下拉覆盖。
- **图标与双连接状态**: 左侧导航改用图标，连接状态统一为「已连接设备 ×N + 蓝牙 + App」口径。
- **可配置文件日志**: 日志按天写入 `<exe>/log/dglab-YYYYMMDD.log` 并按大小滚动，新增 `app.log.file_enabled` / `file_level` / `file_max_mb` 三个配置键；日志独立成页，支持按级别过滤、手动刷新，以及按级别 / 范围 / 目录导出。
- **网卡 IP 选择**: 中转连接下方新增「选择网卡 IP」，可手动指定有效 IPv4 并按黑白名单过滤，选择结果随配置持久化。

### Changed

- **规则编辑器跨图暂存与一次保存全部**: 编辑器打开期间总规则图与各插件规则图的改动都留在内存里，切图只换视图——插件图里改完切到总图再切回来不再丢，也不再在切图时重读磁盘；保存按钮一次写盘所有有改动的图，某张失败不中断其余并汇总提示。编辑器也从固定尺寸弹窗改成独立窗口（默认 1100×700、最小 900×600，原生标题栏可拖四边缩放与最大化），关闭时有改动会问「保存并关闭 / 放弃改动 / 取消」。画布背景改为无限网格，节点拖动改为只平移既有代理、松手才写回模型，二十七个节点的插件图拖动不再逐帧重建。
- **蓝牙多链路、蓝牙操作集中到设备管理页**: 蓝牙输出设备不再互相排斥，任意多台郊狼与负鼠可以同时在线，断开一台不影响其它；扫描、连接、断开、强度与电量操作从设置页整体搬到设备管理页，设置页只保留中转连接与主题，界面的连接状态 / 电量 / 强度读默认设备，另有「已连接设备」列表逐台列出。
- **单元测试改为可选构建**: 新增 CMake 开关 `DGLAB_BUILD_TESTS`（默认关闭），普通构建与发布构建不再编译 16 个测试目标，测试产物改落构建目录的 `tests/` 下、不再与主程序混在同一输出目录；三个平台的 CI 改为开启测试并真正执行 `ctest`（此前测试只编译、从不运行）。
- **看板三行布局**: 首页改为三行——设备状态卡与「已启用插件 + 近期触发」同行（内容超出时区域内滚动）、通道 A 与通道 B 各与自己的波形卡同行（原 A/B 并排的卡拆成两张单通道卡）；插件卡头图常态即按卡片圆角裁切。
- **配置文件外部修改即时生效**: 手动编辑 `main.json` / `system.json` / `user.json` 后约 0.4 s 自动重读并通知各模块，JSON 损坏或校验失败时保留上一份有效配置并记 WARN；保存时与磁盘做三方合并，外部新增的键不再被内存旧值覆盖，设备上下限也不再靠轮询刷新。
- **页面与入口精简**: 主窗口改为窄列表导航（主页、设备管理、插件中心、波形设置、小游戏、日志）加左下角常驻面板，首页收敛为设备状态、A/B 通道卡、已启用插件、近期触发与波形卡，强度调节改到迷你窗；配置页只保留连接与主题，模块页并入插件中心，关于页改为面向普通用户的中文介绍，软件更新收进左下角「检查更新」打开的独立对话框。
- **默认主题改为 classic**: 默认配置、出厂 `user.json` 与主题回退值统一为 `classic`，未知主题也落到该预设。
- **自动更新链路补全**: 检查、下载、SHA256 校验与脚本安装重启链路补全，客户端拉取按平台生成并内嵌下载地址的 manifest，可跳转发布页查看完整说明。
- **「已连接设备 ×N」改为真实链路数**: 看板设备卡、左下角面板与状态栏三处按真实蓝牙链路数加中转客户端数计数，蓝牙分项统一为「蓝牙链路 N 条」；设备管理页的已连接列表也把输入设备实例算进去（行内带实例模块名）。
- **界面等高与待实机验证清单**: 插件中心卡片统一为同一高度、首页看板改成逐行左右等高，插件详情页头补上规则入口（位置在启停按钮左侧）；文档侧新增[待实机验证清单](docs/todo.md#实机验证)，逐条写明缺什么证据、拿到什么硬件或条件才能验证，未验证项不再与已验证行为混在一处。
- **插件详情精简与规则入口**: 每个已启用插件卡在启停按钮旁多一个规则入口——没有 `config/rules/plugin_<插件标识>.json` 时显示「创建规则」、有则「编辑规则」，点开编辑器直接停在该插件图，首次保存才落盘，未启用插件不显示该按钮；通道上限与安全上限从插件详情迁到设备管理页的「通道级回退值」卡（设备未单独设置时使用），插件详情只剩「触发事件」「数值」两个页签。

### Fixed

- **退出崩溃**: 输出设备与日志对象销毁后，收尾路径不再回调已销毁的对象，空闲 / 设备在线 / 连接后断开三种状态都能正常退出。
- **蓝牙强度回显与电量**: 连接后强度回执显示到界面，电量读取与周期刷新补齐、不再恒为 -1，断开信号晚到导致的重连失败与重连后未重发上次强度一并修复。
- **规则命令通道解析**: 规则写字符串 `A` / `B` 而设备侧按整数解析，导致 B 通道强度落到 A，已改为按字符串解析。
- **配对二维码载荷**: 配对二维码改为官网下载地址 + `DGLAB-SOCKET` 标签 + V3 服务地址的官方格式，第三方 App 可正常识别，界面不再显示整串地址。
- **日志级别过滤**: 切换 INFO / WARN 后历史日志不再残留、切回 DEBUG 也能重新看到此前被过滤的日志。
- **界面回显与细节**: 查询周期下拉回显实际周期、各值不一致时给出提示，下拉展开时不再有委托类型告警，蓝牙状态行不再显示两行重复文字，近黑主题色块在 125% 缩放下也能看清边界，波形选择对话框在经典主题下不再沿用浅色底。
- **规则编辑器右键菜单**: 只有命中连线时才出现「删除连线」项，未命中不再占菜单空槽位。

### Removed

- **模块页与首页入口**: 删除模块页与遗留的通道面板，首页页头不再有「模块管理」按钮；模块数值改在插件中心与插件详情里查看，插件中心只经左侧导航进入。
- **示例插件**: 打包不再附带 `dgl_example_plugin` 示例插件，示例改成仓库内的社区插件模板（`docs/community_plugin_template/`），需要时自行构建。
- **内置默认规则与占位波形**: 移除内置默认规则，改为总图加每插件默认输出节点；两个占位波形由官方 16 个波形取代。

## [v2.4.0] - 2026-10-24

> **变动**: [v2.3.0...v2.4.0](https://github.com/CrimsonSeraph/DG-LAB-Client/compare/v2.3.0...v2.4.0)

### Added

- **自动更新**: 新增 `UpdateManager` / `UpdateBridge` 与关于页「软件更新」卡片，支持检查 GitHub Releases 清单、按平台下载并校验 SHA256、生成脚本替换文件并自动重启（安装经确认弹层二次确认）。脚本按主程序 PID 精确等待旧进程退出，并通过 `--updated` 启动后的健康标记判定成功；macOS / Linux 失败自动回滚，Windows 仅记录失败标记。

### Changed

- **打包内容添加默认提供的插件**: 防止无插件可用，含：
    - `dgl_example_plugin` 演示用插件。
    - `dgl_gsi_plugin` CSGO2 相关插件。
- **关闭强制开启的控制台**: 关闭在测试配置系统时强制启用的控制台，改为通过配置文件决定启用与否。
- **发布包精简**: Linux 与 macOS 发布包不再包含 `qmltooling` 调试插件与 Qt 自带翻译，减小体积并避免暴露调试能力；Linux 工作流缓存 AppImage runtime，降低 CI 网络依赖。

### Fixed

- **修复下拉菜单无法显示文本**: 使用 `ComboBox` 内置的 `textAt(int index)` 直接根据索引获取显示文本，完全绕开委托内部的数据访问问题。
- **规则图保存日志输出错误**: `RuleGraph::save` 的日志三元表达式未加括号，`<<` 优先级高于 `?:`，实际输出布尔值而非中文结果消息。
- **编译警告清理**: `ModuleManager::set_value` 补 `override`；`RuleGraph` / `UiConnector` / `DataListener` 中 `indexOf()` 返回值改用 `qsizetype`，消除 64→32 位截断警告；CMake 显式设置 macOS 最低系统版本，消除 `LSMinimumSystemVersion` 为空警告。

## [v2.3.0] - 2026-10-23

> **变动**: [v2.2.0...v2.3.0](https://github.com/CrimsonSeraph/DG-LAB-Client/compare/v2.2.0...v2.3.0)

### Added

- **设计令牌体系扩充**: 在 `Theme` 中新增焦点、禁用、选中文字等 13 个颜色令牌，并按 WCAG 对比度逐主题校正；`Metrics` 补充组件度量（控件高度、圆角、描边宽度等），界面不再散落魔法数。
- **页面骨架与一次性反馈**: 新增 `PageHeader`（页面标题 + 说明 + 右侧操作区）与 `Toast`（3 秒自动消失，按级别着色），页面标题与反馈文案不再各写各的。
- **通用确认弹层 `ConfirmDialog`**: 危险操作统一走同一套确认弹层，按钮文案、层级与遮罩一致。
- **应用图标与多尺寸资源**: 新增源矢量与 16 至 1024px 全套 PNG、Windows 多尺寸 ICO，窗口图标与可执行文件图标同源导出。
- **状态徽标 `StatusBadge`**: 连接、加载、通道等状态统一为徽标样式，替代纯文字提示。
- **`AppButton` 描边态**: 次级操作改为描边按钮，主次操作层级在视觉上可区分。
- **`AppSpinBox` 可收起指示器**: 数值输入框的上下步进按钮可按需隐藏，窄宽度下不再挤占文本区。

### Changed

- **首页与配置页重排**: 卡片内层去掉多余描边，启停开关移入卡片头部，连接卡改为两列布局，信息阅读顺序自上而下。
- **导航栏取消折叠**: 侧边导航常驻完整标签，不再有折叠/展开态与其带来的状态残留。
- **状态栏改常驻摘要**: 状态栏只显示连接与通道的常驻摘要，一次性消息统一交给 `Toast`。
- **A/B 通道等宽对齐**: 两通道卡片宽度、内边距与控件基线严格对齐。
- **对话框统一**: 对话框统一 footer 结构与遮罩令牌，高度自适应，不再各写一套按钮排布。
- **Esc / Enter 键位语义**: Esc 关闭当前层、Enter 确认当前操作，弹层与对话框行为一致。
- **版本号改为单一来源**: 版本号统一由 `config/main.json` 的 `app.version` 提供，CMake 读取后生成 `AppVersion.h` 注入 C++，QML 与文档不再写死版本号。

### Fixed

- **规则编辑器画布死锁**: 连线完成后画布不再卡死，节点拖动与连线可继续操作。
- **日志面板滚动**: 修复日志面板无法向上滚动、且新日志实际未贴底的问题。
- **强度输入回灌**: 修复外部同步值回灌覆盖用户正在输入的强度值。
- **波形发送误报**: 未连接设备时发送波形不再谎报"已发送"，改为明确提示未连接。
- **禁用态无视觉**: 按钮、输入框、下拉框补齐禁用态外观，禁用控件不再与可用控件难以区分。
- **通道卡与模块页溢出**: 修复长名称、多设备与窄窗口下卡片内容溢出边界。
- **对话框最小窗口溢出**: 窗口缩到最小尺寸时对话框内容不再被截断。
- **未保存改动静默丢弃**: 存在未保存改动时切换规则文件/关闭编辑会先确认。
- **配置页 B 预览塌陷**: 修复配置页 B 通道预览区域高度塌陷。

### Removed

- **`Typography` 过渡字号别名**: 移除过渡期的字号别名，字号统一走语义令牌。
- **`ComponentStyle` 死令牌**: 移除无消费者的组件样式令牌。
- **旧 Widgets 界面遗留截图**: 删除 `screenshot/others/` 与 `screenshot/themes/`（均为已废弃的 Widgets 界面截图）。
- **第三方壁纸素材**: 移除 `assets/normal_image/`，导航栏左上角改复用应用图标的 128px 版本。

## [v2.2.0] - 2026-09-30

> **变动**: [v2.1.0...v2.2.0](https://github.com/CrimsonSeraph/DG-LAB-Client/compare/v2.1.0...v2.2.0)

### Added

- **蓝牙直连输出与波形单次静音**: 蓝牙已连接时，规则输出与波形发送优先经 `CoyoteBleController` 直连下发，否则回落内置中转服务；新增按通道的单次定时器，在持续时长到达后静音。相关文档已更新。

### Changed

- **规则命令输出链路**: 恢复 `RuleManager::rule_command_ready` 到 `DeviceController::send_command` 的连接，确保规则计算出的通道指令能够正常下发。
- **代码整理**: 统一源文件函数定义顺序与头文件声明顺序；优化代码注释与日志输出；清理过期文档与注释。

### Fixed

- **规则命令无接收方**: 修复自 `58528b3` 起规则计算出的通道指令被丢弃的问题。
- 修复 CMake 中关于 `Qt QML` 打包相关问题。

### Removed

- **无用配置字段**: 移除 `python.bridge_path` 字段，该键已无任何消费者；同步更新配置示例与文档。

## [v2.1.0] - 2026-09-29

> **变动**: [v2.0.0...v2.1.0](https://github.com/CrimsonSeraph/DG-LAB-Client/compare/v2.0.0...v2.1.0)

### Added

- **配置页滚动支持**: 配置页长度超出窗口时，自动启用向下滚动，避免内容被截断。
- **蓝牙扫描列表优化**: 蓝牙扫描结果列表改为动态高度——无设备时收起，有设备时自动增加高度，设备较多时在最大高度（约 10 个设备）内内部滚动，避免撑爆页面。

### Changed

- **蓝牙连接稳定性**: 缓存完整的 `QBluetoothDeviceInfo`，防止 Android 平台丢失 LE 标志导致无法连接。
- **蓝牙设备发现**: 移除硬编码的 `47L` 名称过滤，改为按服务 UUID（`0x180C`）扫描或让用户手动选择设备，解决 Android 13+ 设备名称为空导致搜索不到的问题。
- **蓝牙调试日志**: 增加扫描、连接、服务发现过程中的详细日志与错误提示，便于排查连接问题。
- **规则编辑器布局**: 改用 `SplitView` 布局，优化界面空间分配。

### Fixed

- **蓝牙权限问题**: 修复 Qt 6.9 中 `requestPermission` 非静态调用及权限状态枚举（`Qt::PermissionStatus`）的编译错误。
- **蓝牙扫描崩溃**: 修复权限授予后递归调用 `startScan` 导致栈溢出的问题。
- **规则编辑器交互**: 修复无法拖动节点画布及节点无法拖拽的问题。

## [v2.0.0] - 2026-09-22

> **变动**: [v1.0.0...v2.0.0](https://github.com/CrimsonSeraph/DG-LAB-Client/compare/v1.0.0...v2.0.0)

### Added

- **QML 界面层**: 新增 `Dglab` QML 模块（`MainWindow` / 页面 / 组件 / `style` 单例），以 `qt_add_qml_module` 接入构建；界面采用左侧导航 + 页面栈 + 状态栏结构（原生标题栏）。
- **主题令牌系统**: 新增 `ThemeManager`（注册为 QML 单例 `Theme`），提供 16 套预设主题与自定义主/副色的语义化颜色令牌，自定义色持久化到 `user.json`（`app.ui.custom.primary` / `app.ui.custom.secondary`）。
- **界面桥接对象**: 新增 `AppBridge`（应用信息与页面导航）、`DeviceController`（连接状态、地址读写、二维码、强度/波形/清除指令与设备回传解析）、`HomeBridge`（A/B 通道强度、上限、启用状态、模块摘要与规则摘要）。
- **首页 QML 通道面板**: A/B 通道面板包含强度（可编辑目标值、± 快捷、上限显示）、模块摘要、规则摘要（最近计算值）、波形入口与启停按钮。
- **配置页连接与主题卡片**: 连接卡片（IP / 端口 / 连接断开 / 二维码）；主题卡片合并为单卡，展示当前主题名称、主色与副色，支持预设主题网格与 `ColorDialog` 自定义取色。
- **配置页日志卡片**: 新增日志视图（`LogBridge` 级别过滤、自动滚动到底部）与导出 / 清空按钮，导出目录由 `LogExporter` 提供。
- **集中式 QML↔C++ 连接**: `UiConnector` 按 `objectName` 统一建立交互连接；列表/中继器动态委托通过可视子树扫描连接。
- **波形库与波形编辑器**: 新增 `Wave`/`WaveLibrary`（`config/waves/waves.json`，内置三种波形）与 `WaveBridge`；QML 提供 `WavePreview`（Shape 强度/频率双曲线）、`WaveSelectDialog`（"确定波形"改为"选择波形"）与 `WaveEditorDialog`（段落+关键帧、原始 V3 帧、实时预览、保存/发送）。
- **应用内 WebSocket 中转服务**: 新增 `DglabRelayServer`，由应用直接托管 V3（9999）与 V4（9998）中转服务（配对、心跳、强度/波形/清除、V4 设备与 `device.op`），不再依赖 Node 官方后端与 Python `Bridge.py`/`WebSocketCore.py`。
- **内置二维码**: 内嵌 Nayuki `qrcodegen`（MIT，`third_party/qrcodegen`）与 `QrImageProvider`，配对二维码由应用自身生成。
- **规则可视化编辑器**: 新增 `RuleGraph`（规则/模块源/运算符/高级/通道输出节点与连线模型、规则 JSON 双向转换、侧车文件保存位置）与 `RuleGraphBridge`；QML 提供节点画布（平移/缩放、拖拽移动、拖拽连线、右键建节点、Ctrl+C/V、Delete）、模块数值面板与节点检查器；首页与配置页入口打开编辑器。
- **蓝牙直连（郊狼 V3）**: 新增 `CoyoteBleController`，按官方 V3 蓝牙协议扫描设备（47L121000 / 47L120100）、连接、每 100ms 写 B0（强度 + 双通道波形）、写 BF 软上限与平衡参数、解析 B1 强度回传与电量；配置页新增蓝牙卡片（扫描/连接/设备列表/电量/强度增减）。
- **主题化输入控件**: 新增 `AppSpinBox` / `AppTextField` / `AppTextArea` / `AppComboBox` / `AppCheckBox`（`src/ui/qml/components/`），输入控件的文字、占位符、选区、弹层与选中态全部改用 `Theme` 令牌；通道面板、配置页、模块页、规则编辑器与波形编辑器均已替换。
- **多主题配色与对比度保障**: `ThemeManager` 预设扩展至 16 套（新增「午夜蓝」「森野绿」），并按 WCAG 逐主题校正文字、边框与语义色——`textPrimary` 对 `surface` ≥ 7:1，`textSecondary` / `textMuted` 对 `surface` / `surfaceAlt` ≥ 4.5:1；令牌清单、预设色值与扩展方式见 [docs/theme.md](docs/theme.md)。

### Changed

- 程序入口由 `QApplication` + `DGLABClient` 改为 `QGuiApplication` + `QQmlApplicationEngine`；界面统一使用 `Basic` 控件样式，外观由样式令牌控制。
- 数值模块与规则引擎改为在启动时初始化并加载默认规则文件。
- 依赖调整：新增 Qt WebSockets / Bluetooth，移除 Qt Widgets；新增内嵌 `qrcodegen`；不再需要 Python `websockets` / `qrcode`。
- CMake 在 Windows 构建后自动调用 `windeployqt` 把 Qt 运行时部署到输出目录（原先仅在打包阶段执行）。
- QML 输入控件统一使用 `App*` 封装（`src/ui/qml/components/`），不再直接使用 Qt 原生控件；尺寸常量集中到 `ComponentStyle`。

### Removed

- **Qt Widgets 旧界面**: 移除 `DGLABClient`（含 `.ui`、`_impl`、`_utils`）与配套控件 `ThemeSelectorDialog`、`EditableLabel`、`StyledComboBox`、`SampledWaveformWidget`、`IpSelector`。
- **旧规则编辑 UI**: 移除 `FormulaBuilderDialog`、`ParentEditDialog`、`ComboBoxDelegate`、`ValueModeDelegate`（由可视化规则图取代）。
- **旧对话框**: 移除 `ModuleValuesDialog`、`LogExportSettingsDialog`（日志导出位置/保留数量/大小上限改为直接编辑 `user.json`）。
- **Python WebSocket 通信层**: 移除 `PythonSubprocessManager`、`python/Bridge.py`、`python/WebSocketCore.py`（保留 `python/PathFinder.py` 供 GSI 插件使用）。
- **qcss 主题样式表**: 移除 `qcss/` 目录及其资源、拷贝与安装规则（主题改由 `ThemeManager` 提供）。

### Fixed

- 修复 QML 主界面加载失败与 `style/` 设计令牌单例失效的问题。
- 修复浅色主题下 `textSecondary` / `textMuted` 因向白色混合导致文字几乎不可见的问题；背景与文字统一按 WCAG 对比度下限校正，`border` / `divider` 在 `surface` 与 `surfaceAlt` 上均可辨。
- 修复原生 `SpinBox` / `TextField` / `TextArea` / `ComboBox` / `CheckBox` 未跟随主题（白底黑字或黑底白字）的问题。
- 规则编辑器画布、节点卡片、端口、连线与检查器全面改用 `Theme` 令牌，对话框背景显式使用 `Theme.surface`。

## [v1.0.0] - 2026-08-26

> **变动**: [v0.6.0...v1.0.0](https://github.com/CrimsonSeraph/DG-LAB-Client/compare/v0.6.0...v1.0.0)

### Added

- **数值模块系统**: 新增 `ModuleValue`/`Module`/`ModuleManager` 数据模型与模块页面，支持周期查询调度（最小 250ms 基准轮询）与数值变化检测推送；数值支持可选最小/最大值（写入自动钳制到范围，弹窗显示当前值/最值）。
- **插件系统**: 新增 `IPlugin` 插件接口、`PLUGIN_EXPORT` 导出宏与 API 版本校验；`ModuleManager` 重构为插件宿主（扫描/加载/卸载/状态管理）；新增示例插件 `module/example` 与插件开发指南。
- **CS2 GSI 数据接入**: 新增 CS2 GSI 模块与 `CS2GsiPlugin` 插件——监听 GSI 端口接收 CS2 游戏数据，注册 23 项数值（个人状态 17 项 + 团队/地图 6 项）并实现自身/队友归属区分；配套新增 `ProcessChecker` 进程检查工具与 `PathFinder.py` 路径查找工具。
- **通用数据接收器 (DataListener)**: 将 `GsiServer` 重构为通用数据接收器，支持 TCP/UDP、来源信封分发与解析器抽象（`IDataParser`）。
- **规则引擎增强**: 规则新增启用状态、多父级（通道 A/B 与规则引用）与唯一序号；值模式支持 `{id:xxx(名称)}`/`{rule:xx}` 占位符与空值语义；实现规则间引用、级联触发与深度保护；规则页面新增启用列、父级编辑对话框与模式列灰显。
- **首页通道面板**: 首页 A/B 通道卡片新增模块信息与规则最近计算结果显示（实时刷新）。
- **日志导出**: 自动日志（分片轮转、数量/大小限制）与手动日志（导出按钮、不受限制）分离，设置持久化到 `user.json`。
- **UI 改进**: 统一下拉框控件 `StyledComboBox`、勾选框样式、表格编辑显示与首页卡片布局修复。

### Changed

- **插件宿主接口**: `IPluginHost` 新增数据接收、配置读写、基础周期与用户通知能力；`IPlugin` 增加周期变化通知。
- **CS2 GSI 插件化**: 原静态 CS2 GSI 模块改造为符合 `IPlugin` 接口的动态库插件（`module/gsi/`）。
- **规则文件格式**: 新增 `enabled` 与 `parents` 字段，兼容旧 `channel` 字段；规则按序号排序保存。
- 源码按功能分类整理（`include/`、`src/` 子目录），统一 Doxygen 中文注释与 Prettier/clang-format 格式规范。
- Windows 构建优化 Python 标准库 zip 打包（configure 耗时由数十分钟降至数秒）。

### Fixed

- 修复新版 macOS SDK 缺失 AGL.framework 导致的链接失败。
- 修复托盘图标野指针、下拉框黑色边缘/菜单重叠、表格编辑显示不全等 UI 问题。
- 修复日志清理分组、规则值模式编辑未应用、Python 日志换行与 `WebSocketCore.py` 导入缺失等问题。
- 修复数据源为空时查询返回 0 导致的显示失真、首次写入不推送 `value_changed` 等问题。

## [v0.6.0] - 2026-05-03

> **变动**: [v0.5.1...v0.6.0](https://github.com/CrimsonSeraph/DG-LAB-Client/compare/v0.5.1...v0.6.0)

### Added

- **IP 选择器** (`IpSelector`): 单例类，支持基于黑白名单关键词自动匹配可用 IPv4 地址（自动过滤虚拟网卡），并提供图形化对话框让用户编辑黑白名单并手动选择 IP。
- **可编辑标签控件** (`EditableLabel`): 继承自 `QLabel`，支持双击进入编辑模式，内嵌 `QLineEdit` 并支持任意 `QValidator` 验证器，编辑完成发出 `text_edited` 信号。
- **主题更新**: 更新全新 UI 布局与主题，所有主题样式表统一使用 `rgba` 颜色格式，遵循 6:3:1 主副点缀色比例原则。
- 为 `ThemeSelectorDialog` 添加网格卡片式主题预览（显示中文名、英文模式名及主色块），提升用户选择体验。

### Changed

- **样式系统全面翻新**: 所有 QSS 文件转换为纯 `rgba` 颜色值，并按照主色 60%、副色 30%、点缀色 10% 的比例重新调配，使界面色彩更加和谐统一。

### Deprecated

- 计划移除使用 Python 模块 `WebSocketCore.py` 实现 WebSocket 相关功能，转向使用 Qt 提供的 Qt WebSocket 库（该计划尚未完成，仍处于过渡阶段）。

### Fixed

- 修复 `IpSelector` 无法自定义选择 IP 问题。

## [v0.5.1] - 2026-04-19

> **变动**: [v0.5.0...v0.5.1](https://github.com/CrimsonSeraph/DG-LAB-Client/compare/v0.5.0...v0.5.1)

### Added

- 波形控件 `SampledWaveformWidget` 支持多监听器（多通道）实时显示。
    - 新增 `add_listener(name, color)`、`remove_listener(name)`、`set_listener_color(name, color)` 等接口。
    - 每个监听器独立采样缓冲区（环形，默认200点）和独立颜色。
    - 提供默认监听器 `"default"`（绿色），兼容旧版单曲线接口。
    - 提供为每个监听器设置输入范围 `set_input_range()` 的两个重载，经过统一化为 0~1 归一化数据输入。
- 增加最大监听器数量限制（默认16，可通过 `set_max_listeners()` 调整）。
- 所有监听器操作及数据输入均添加日志记录，便于调试。
- 为按键添加 `btn_size` 属性 `small` 用于显示小号按键。

### Changed

- 优化 `paintEvent` 绘制性能: 先拷贝监听器快照再绘制，避免长时间持有锁。
- 完善 Doxygen 注释，头文件与源文件分类注释格式规范化。
- 优化 UI 布局。

### Deprecated

- 计划移除使用 Python 模块 `WebSocketCore.py` 实现 websocket 相关功能，转向使用 Qt 提供的 Qt WebSocket 库。

## [v0.5.0] - 2026-04-19

> **变动**: [v0.4.0...v0.5.0](https://github.com/CrimsonSeraph/DG-LAB-Client/compare/v0.4.0...v0.5.0)

### Added

- 新增实时显示强度，提供手动调节、锁定调节按键。

### Deprecated

- 计划移除使用 Python 模块 `WebSocketCore.py` 实现 websocket 相关功能，转向使用 Qt 提供的 Qt WebSocket 库。

### Fixed

- 修复 Python 模块日志格式错误。

## [v0.4.0] - 2026-04-17

> **变动**: [v0.3.0...v0.4.0](https://github.com/CrimsonSeraph/DG-LAB-Client/compare/v0.3.0...v0.4.0)

### Added

- 新增 12 种主题，详细见 [qcss/README.md](qcss/README.md)。
- 样式系统再次重构: 使用 `type` 和 `theme` 属性选择器实现主题切换。
- 添加主题选择器 `ThemeSelectorDialog.h/cpp`，支持主题预览与选择。

### Changed

- 为 CMake 构建流程中 `Python 运行时和第三方包安装` 添加检查条件，防止重复打包。
- `user.json` 中关于主题的参数 `app.ui.is_light_mode` 改成 `app.ui.theme`，参数为主题英文名，采用 **全小写+下划线** 形式。

### Deprecated

- 计划移除使用 Python 模块 `WebSocketCore.py` 实现 websocket 相关功能，转向使用 Qt 提供的 Qt WebSocket 库。

### Removed

- 移除原本的主题切换按键。

## [v0.3.0] - 2026-04-16

> **变动**: [v0.2.1...v0.3.0](https://github.com/CrimsonSeraph/DG-LAB-Client/compare/v0.2.1...v0.3.0)

### Added

- 新增实时波形采样控件（`SampledWaveformWidget`），支持连续输入 0~1 归一化数据并以滚动折线图显示，可调节采样间隔和最大振幅比例。
- 样式系统全面重构: 使用 `type` 和 `mode` 属性选择器实现精细控件分类（导航按钮、操作按钮、标题、标签、输入框等），支持亮色/暗色主题一键切换。
- 新增 `apply_widget_properties()` 和 `apply_inline_styles()` 方法，统一为控件设置样式属性和内联样式，提高代码可维护性。
- 添加贡献指南 `CONTRIBUTING.md`。

### Changed

- 完善 `DGLABClient` 的样式管理逻辑，`setup_widget_properties()` 和 `change_theme()` 方法大幅优化，主题切换更流畅。
- 整理所有源文件和头文件的 `#include` 顺序，按自定义 > 第三方 > 标准库分组，提升代码规范性。
- 为多个模块添加更详细的注释，特别是配置系统、规则引擎和 Python 子进程管理部分。
- 减少冗余调试信息输出，仅保留关键状态日志，降低日志噪音。
- 样式表文件 `style_light.qcss` 和 `style_night.qcss` 完全重写，视觉效果现代化。
- 项目协议从 `MIT` 更换为 `GPL-v3.0`，完善第三方的开源信息。

### Fixed

- 修复 Linux 系统下 Python 子进程启动时路径解析错误的问题（改用 `QCoreApplication::applicationDirPath()` 拼接绝对路径）。

## [v0.2.1] - 2026-04-12

> **变动**: [v0.2.0...v0.2.1](https://github.com/CrimsonSeraph/DG-LAB-Client/compare/v0.2.0...v0.2.1)

### Changed

- 创建规则添加反馈信息。
- 减少值模式编辑下过多的调试信息输出。

### Fixed

- 统一规则编辑窗口（`添加规则` 和 `编辑规则` 触发的值模式编辑统一使用新编辑窗口）。
- 创建规则文件时检查是否包含关键字，未包含则强制包含关键字。

## [v0.2.0] - 2026-04-08

> **变动**: [v0.1.0...v0.2.0](https://github.com/CrimsonSeraph/DG-LAB-Client/compare/v0.1.0...v0.2.0)

### Added

- 规则引擎: 支持从 JSON 文件加载带 `{}` 占位符的运算规则。
- 规则表格高级编辑: 通道/模式列使用下拉框，值模式列提供可视化公式构建器（括号检查、符号插入）。
- 通过启用 Python 子进程通过 TCP 通信支持异步调用（线程池 + 信号槽）。
- GitHub Actions 自动化构建新增不包含 Python 标准运行库与第三方包的精简版本（`-without-Python`），适用于本地已有 Python 环境的用户。
- GitHub Actions 自动将更新日志发布到 GitHub Releases 页面。

### Changed

- 完善配置页面内容，添加配置文件的显示、编辑、保存等功能。
- 日志模块添加支持多个输出接收器（控制台、Qt UI）。
- 添加 Python 模块日志输出支持，日志等级与主程序同步。
- 控制台显示格式优化。
- 从 `build.yml` 移除上传构建产物到 GitHub Releases 的步骤，改为单独的 `release.yml` 处理发布流程。

### Removed

- 移除旧版内嵌 Python 解释器。

### Fixed

- 修复配置系统的加载、覆盖等问题。

## [v0.1.0] - 2026-01-10

### Added

- 初始版本（未发布版本）。
- 基础 Qt 界面（主页、配置页等）。
- 完善的配置系统，支持 JSON 文件读写、监听器通知、默认配置生成等功能。
- 完善的日志系统，支持模块化日志等级控制线程安全写入。
- 清晰的控制台输出格式以及可以限制的日志等级输出。
- 内嵌 Python 解释器执行 Python 模块。
- 用于与 DG-LAB 官方提供的 websocket 服务通讯的 Python 模块: `WebSocketCore.py`。
- GitHub Actions 自动化构建（Windows / Linux / macOS）。

### Deprecated

- 将不再使用内嵌 Python 解释器，转用 Qt 提供的方式调用 Python 子进程并通过 TCP 本地通讯。

## 其他

**变更分类**:

- `Added` – 新增功能
- `Changed` – 现有功能变更
- `Deprecated` – 标记即将移除的功能
- `Removed` – 移除功能
- `Fixed` – Bug 修复
- `Security` – 安全相关修复
