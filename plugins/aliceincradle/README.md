# Alice in Cradle 数据插件（aliceincradle）

读取 Alice in Cradle 的生命、魔力、兴奋度与累计高潮次数，写入 `aliceincradle` 模块数值；变化事件由侧车 `events` 声明，强度换算交给宿主规则。

## 组成

| 部分 | 源码 | 运行进程 | 说明 |
| --- | --- | --- | --- |
| 宿主插件 | `AliceInCradlePlugin.h/.cpp` | DG-LAB-Client | 注册数值、监听回环端口、声明读取项并经 UnitySDK.BepInEx5 扩展部署通用桥接 |
| 游戏内桥接 | SDK 扩展 `unity_bepinex5`（`sdk/unity-bepinex5/`） | 游戏 | 通用 BepInEx 5 插件 shim + 通用读取端，按 `bridge.json` 采样并回传 status 信封 |

产物名：宿主插件 `dgl_aliceincradle_plugin`（插件不再自带 shim / 读取端）。

## 数值

| 数值 ID  | 显示名   | 周期       | 来源                                        |
| -------- | -------- | ---------- | ------------------------------------------- |
| `hp`     | 当前生命 | 四分之一秒 | `M2Attackable.hp`                           |
| `maxhp`  | 最大生命 | 每秒       | `M2Attackable.maxhp`                        |
| `mp`     | 当前魔力 | 四分之一秒 | `M2Attackable.mp`                           |
| `maxmp`  | 最大魔力 | 每秒       | `M2Attackable.maxmp`                        |
| `ep`     | 兴奋度   | 四分之一秒 | `M2MoverPr.ep`                              |
| `orgasm` | 高潮次数 | 四分之一秒 | `PR.EpCon` → `EpManager.getOrgasmedTotal()` |

读取项（写入 `bridge.json` 的 `reads`，对应 `DglabUnityBepInExRead`）：

- 程序集：`M2Attackable`、`PR`、`EpManager`、`PRNoel` 在 `Assembly-CSharp.dll`；`M2MoverPr` 在 `unsafeAssem.dll`。
- `hp` / `maxhp` / `mp` / `maxmp`：`M2Attackable` 字段，实例取 `PRNoel`。
- `ep`：`M2MoverPr` 字段，实例取 `PRNoel`。
- `orgasm`：先读 `PR.EpCon`（对象指针，内部键 `epcon`），再以该对象调用 `EpManager.getOrgasmedTotal()`。
- 类名不含命名空间；实例缺失或失效时读取端下一帧重新 find_objects。
- 游戏 Unity 2022.3.62，Mono 后端，运行时模块 `mono-2.0-bdwgc.dll`。

## 事件

| 事件 ID   | 触发              |
| --------- | ----------------- |
| `hp_down` | `hp` 减少 ≥ 1     |
| `mp_down` | `mp` 减少 ≥ 1     |
| `ep_up`   | `ep` 增加 ≥ 1     |
| `orgasm`  | `orgasm` 增加 ≥ 1 |

第三方 MOD 的倍率、冷却、衰减与单次上限不移植。

## 配置项

插件配置在 `<配置目录>/plugins/aliceincradle.json`，经 `host_->get_config_value/set_config_value` 以短键读写；旧 `app.aliceincradle.*` 首次读取时迁入：

| 配置键 | 默认 | 说明 |
| --- | --- | --- |
| `paths.game_dir` | 空 | 游戏安装目录（面板路径输入框写入）；空时按侧车线索用 `dglab_find_program` 自动查找（附带 BepInEx 5 文件要求，命中游戏后校验同目录 loader 文件），命中后回写 |
| `port` | 随机 | 宿主监听端口，写入 `bridge.json` 的 `port` |

侧车声明 `"sdk": "2.0.x"` 与 `requires.paths[0]`（id `game_dir`，Steam 目录名 `Alice in Cradle`，常见目录 `AliceInCradle`，可执行文件 `AliceInCradle.exe`）；`dgl_add_plugin(... EXTENSIONS unity_bepinex5)` 在构建期自动注入 `extensions`、`platforms` 与 `requires.paths[0].files`（BepInEx 5 文件要求：`winhttp.dll` / `libdoorstop.dylib` / `libdoorstop.so`）。

## 安装与启用

1. 游戏目录安装 BepInEx 5，并启动一次游戏完成安装。
2. 用 `-DDGLAB_BUILD_PLUGINS=ON` 构建，或把插件 zip 解压到 `<程序目录>/plugins/dgl_aliceincradle_plugin/`。
3. 在宿主启用插件：解析 `game_dir`、启动端口监听，经扩展把通用桥接（`<程序目录>/sdk/unity-bepinex5/` 载荷 + `bridge.json`）部署到 `<游戏目录>/BepInEx/plugins/DglabUnityBridge/`。
4. 重启游戏。

## 构建

- 插件通过 `dgl_add_plugin(... EXTENSIONS unity_bepinex5)` 链接扩展接口目标 `dglab_sdk_unity_bepinex5`（自动带核心 SDK 与 PathFinder）。
- 游戏内桥接载荷由 SDK 产出：通用读取端 `dglab_unity_reader` 与通用 shim `DglabUnityBridge.dll`，随应用分发到 `<程序目录>/sdk/unity-bepinex5/`。插件仓库不再自带 shim / 读取端。

## 限制与排查

- 扩展适用性按 BepInEx 5 支持矩阵：Unity Mono（Windows / macOS / Linux）、Unity IL2CPP（Windows / Linux）；macOS IL2CPP 与 ARM 不支持，部署会返回原因。
- 游戏内采样在通用 shim 的 `Update`（游戏主线程）执行。
- 未装 BepInEx 5 时扩展部署失败并给出缺失的 loader 文件名；宿主会提示安装 BepInEx 5。
- 读不到值：确认 `<游戏目录>/BepInEx/plugins/DglabUnityBridge/bridge.json` 存在且 `port` 与插件配置一致；查看 BepInEx 日志的 `DglabUnityBridge` 与宿主 `PluginSDK` 日志。
- 类、字段、方法名参考 [sllying/AliceInCradle_X_DGLAB](https://github.com/sllying/AliceInCradle_X_DGLAB)（MIT，Copyright (c) 2025 SLLYING）。
