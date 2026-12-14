# Alice in Cradle 数据插件（aliceincradle）

读取 Alice in Cradle 的生命、魔力、兴奋度与累计高潮次数，写入 `aliceincradle` 模块数值；变化事件由侧车 `events` 声明，强度换算交给宿主规则。

## 组成

| 部分 | 源码 | 运行进程 | 说明 |
| --- | --- | --- | --- |
| 宿主插件 | `AliceInCradlePlugin.h/.cpp` | DG-LAB-Client | 注册数值、监听回环端口、解析并部署读取端 |
| 游戏内读取端 | `ingame/` | 游戏 | 用 UnitySDK 读取字段，POST status 信封到宿主端口 |
| BepInEx shim | `shim/` | 游戏 | 读 `port.txt`，`Update` 调读取端 tick |

产物名：宿主插件 `dgl_aliceincradle_plugin`，读取端 `aliceincradle_reader.dll`，shim `AliceInCradleDglab.dll`。

## 数值

| 数值 ID  | 显示名   | 周期       | 来源                                        |
| -------- | -------- | ---------- | ------------------------------------------- |
| `hp`     | 当前生命 | 四分之一秒 | `M2Attackable.hp`                           |
| `maxhp`  | 最大生命 | 每秒       | `M2Attackable.maxhp`                        |
| `mp`     | 当前魔力 | 四分之一秒 | `M2Attackable.mp`                           |
| `maxmp`  | 最大魔力 | 每秒       | `M2Attackable.maxmp`                        |
| `ep`     | 兴奋度   | 四分之一秒 | `M2MoverPr.ep`                              |
| `orgasm` | 高潮次数 | 四分之一秒 | `PR.EpCon` → `EpManager.getOrgasmedTotal()` |

读取细节（以目标游戏程序集为准）：

- 程序集：`M2Attackable`、`M2MoverPr` 在 `unsafeAssem.dll`；`PR`、`EpManager`、`PRNoel` 在 `Assembly-CSharp.dll`。
- `hp`/`maxhp`/`mp`/`maxmp` 声明在 `M2Attackable`（经 `M2AttackableP`、`M2MoverPr`、`PR` 继承到玩家实例），读取时用 `M2Attackable` 句柄配 `PRNoel` 实例。
- `unity_sdk_find_class` 的类名不含命名空间。
- 实例取自 `unity_sdk_find_objects(PRNoel)`；`hp` 读失败即清空缓存，下一帧重找。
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
| `paths.game_dir` | 空 | 游戏安装目录（面板路径输入框写入）；空时按侧车 `requires.paths` 的线索用 `dglab_find_program` 自动查找，命中后回写 |
| `port` | 随机 | 宿主监听端口；部署时写入游戏目录的 `port.txt` |

侧车另声明 `"sdk": "2.0.x"` 与 `requires.paths[0]`（id `game_dir`，Steam 目录名 `Alice in Cradle`，常见目录 `AliceInCradle`，可执行文件 `AliceInCradle.exe`），供插件面板生成路径输入框与宿主做 SDK 版本门禁。

shim 的 BepInEx 插件组件只在 `Awake` 挂 `SceneManager.sceneLoaded`；首个场景加载后由 `AliceInCradleDriver` 自建常驻 `GameObject`（`DontDestroyOnLoad`）完成读取端启动与逐帧 tick。

## 安装与启用

1. 游戏目录安装 BepInEx 5，并启动一次游戏完成安装。
2. 用 `-DDGLAB_BUILD_PLUGINS=ON` 构建，或把插件 zip 解压到 `<程序目录>/plugins/dgl_aliceincradle_plugin/`。
3. 在宿主启用插件：解析 `game_dir`、抢占端口、把 `ingame/aliceincradle_reader.dll`、`shim/AliceInCradleDglab.dll`、`port.txt` 复制到 `<游戏目录>/BepInEx/plugins/AliceInCradleDglab/`。
4. 重启游戏。

## 构建

- 宿主插件与读取端随 CMake 构建（`DGLAB_BUILD_PLUGINS=ON`）；读取端目标 `aliceincradle_reader` 只在 Windows 下定义：源码用 Winsock 与 Win32 模块 API（`GetModuleHandleW`）。
- shim 独立构建：

```text
dotnet build -c Release -p:GameDir=G:\AliceInCradle -p:DeployDir=<程序目录>\plugins\dgl_aliceincradle_plugin\shim
```

`GameDir` 也可用环境变量 `DGLAB_ALICEINCRADLE_DIR`；不传 `DeployDir` 时产物留在 `shim/bin/Release/`。

## 限制与排查

- 读写与对象查找都在游戏主线程（shim 的 `Update`）执行。
- 未装 BepInEx 时宿主通知并跳过部署。
- 读不到值：先确认 `port.txt` 与插件配置的 `port` 一致，再看宿主 `PluginSDK` 日志里的 `unity_sdk_find_class` 结果。
- 类、字段、方法名参考 [sllying/AliceInCradle_X_DGLAB](https://github.com/sllying/AliceInCradle_X_DGLAB)（MIT，Copyright (c) 2025 SLLYING）。
