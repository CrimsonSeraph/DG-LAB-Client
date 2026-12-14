# 配置文件目录（config）

本目录存放 DG-LAB-Client 的全部系统配置内容。客户端启动时会自动加载本目录下的 JSON 配置文件，并通过优先级规则合并为最终配置。

## 一、通用规则

| 项目           | 说明                                                                  |
| -------------- | --------------------------------------------------------------------- |
| 配置文件优先级 | `main.json` = 0，`system.json` = 1，`user.json` = 2                   |
| 覆盖规则       | 同一路径配置项，高优先级文件覆盖低优先级文件                          |
| 固定字段       | 每个文件必须保留 `__priority`、`version`、`DGLABClient`               |
| `__priority`   | 与文件名对应，不可删除                                                |
| `version`      | 配置版本号，当前为 `"1.0"`                                            |
| `DGLABClient`  | 固定为 `"DG-LAB-Client"`，用于识别配置归属                            |
| 热重载         | 三个文件均监听，外部保存后约 300~500ms 重读；损坏时保留上一份有效配置 |
| 写盘合并       | 客户端保存时与磁盘三方合并，外部新增键会保留；同一键冲突以应用值为准  |

---

## 二、`main.json` —— 核心应用配置

优先级：`0`。控制应用基础行为、日志、插件目录、Python 路径、规则与波形目录等。

| 字段路径 | 类型 | 当前值 | 说明 |
| --- | --: | --- | --- |
| `__priority` | int | `0` | 配置文件优先级，固定对应 `main.json` |
| `app.name` | string | `DG-LAB-Client` | 应用名称，用于窗口标题等 |
| `app.version` | string | `2.6.0` | 应用版本号 |
| `app.debug` | bool | `false` | 调试模式；Windows 下可能创建调试控制台 |
| `app.log.console_level` | int | `0` | 控制台日志等级：0-DEBUG / 1-INFO / 2-WARN / 3-ERROR / 4-NONE |
| `app.log.only_type_info` | bool | `false` | 是否仅输出单个类型日志，用于精简输出 |
| `app.log.ui_log_level` | int | `1` | UI 界面日志输出等级，枚举同 `console_level` |
| `app.log.file_enabled` | bool | `false` | 是否启用文件日志；启用后写可执行文件目录下 `log/dglab-YYYYMMDD.log`，按天切分 |
| `app.log.file_level` | int | `0` | 文件日志写入等级，低于该等级的日志不落盘 |
| `app.log.file_max_mb` | int | `5` | 单个日志文件大小上限，单位 MB；写满滚动为 `*.1`，只保留一份备份 |
| `app.module.path` | string | `./plugins` | 插件扫描目录；相对路径按可执行文件所在目录解析 |
| `app.module.scan_load` | bool | `false` | 是否扫描即加载；`false` 时仅扫描并在插件中心显示“未启用” |
| `app.update.manifest_url` | string | GitHub manifest URL | 更新清单 `manifest.json` 下载地址 |
| `python.path` | string | `python` | Python 解释器路径或可执行文件名 |
| `rule.path` | string | `./config/rules` | 规则文件扫描路径 |
| `rule.key` | string | `rule` | 规则文件识别关键字 |
| `wave.path` | string | `./config/waves` | 波形文件扫描路径 |
| `version` | string | `1.0` | 配置版本号，固定字段 |
| `DGLABClient` | string | `DG-LAB-Client` | 配置归属标识，固定字段 |

---

## 三、`system.json` —— 系统级配置

优先级：`1`。主要用于 WebSocket 通信参数。

| 字段路径             |   类型 | 当前值          | 说明                                          |
| -------------------- | -----: | --------------- | --------------------------------------------- |
| `__priority`         |    int | `1`             | 配置文件优先级，固定对应 `system.json`        |
| `app.websocket.ip`   | string | `127.0.0.1`     | 与 DG-LAB 服务交互的 WebSocket / 中转服务地址 |
| `app.websocket.port` |    int | `9999`          | WebSocket / 中转服务端口                      |
| `version`            | string | `1.0`           | 配置版本号，固定字段                          |
| `DGLABClient`        | string | `DG-LAB-Client` | 配置归属标识，固定字段                        |

补充：README 说明运行时点击“连接”或“选择网卡 IP”确定时，`app.websocket.ip` / `app.websocket.port` 会写入 `user.json`。因此实际运行中，`user.json` 中的同名项可能覆盖本文件。

---

## 四、`user.json` —— 用户自定义配置

优先级：`2`。用于界面外观、日志导出、输出设备、网络选择、设备上下限等用户级配置。高优先级会覆盖 `main.json`、`system.json` 同名项。

### 4.1 当前 `user.json` 已存在字段

| 字段路径 | 类型 | 当前值 | 说明 |
| --- | --: | --- | --- |
| `__priority` | int | `2` | 配置文件优先级，固定对应 `user.json` |
| `app.ui.theme` | string | `classic` | 界面主题 |
| `app.ui.font_size` | int | `16` | 界面字号 |
| `app.ui.tray_hint_shown` | bool | `false` | Windows 11 托盘折叠区提示是否已弹过 |
| `app.log.auto.export_level` | int | `0` | 自动导出日志等级，枚举同 `console_level` |
| `app.log.auto.export_only_level` | bool | `false` | 自动导出是否仅导出指定等级 |
| `app.log.auto.export_level_above` | bool | `true` | 自动导出是否导出指定等级及以上 |
| `app.log.auto.export_dir` | string | `./log` | 自动导出目录 |
| `app.log.auto.export_retain_count` | int | `1` | 自动导出保留份数 |
| `app.log.auto.export_max_size` | int | `5242880` | 自动导出单文件最大大小，约 5 MiB |
| `app.log.manual.export_level` | int | `0` | 手动导出日志等级 |
| `app.log.manual.export_only_level` | bool | `false` | 手动导出是否仅导出指定等级 |
| `app.log.manual.export_level_above` | bool | `true` | 手动导出是否导出指定等级及以上 |
| `app.log.manual.export_dir` | string | `./log/handle` | 手动导出目录 |
| `app.channels.A.ramp.enabled` | bool | `true` | A 通道安全策略开关，`false` 时直通目标值 |
| `app.channels.A.ramp.reconnect_from_zero` | bool | `true` | A 通道重连后从 0 斜坡 |
| `app.channels.A.ramp.limit_decrease` | bool | `true` | A 通道下降是否受阈值限制 |
| `app.channels.A.ramp.max_instant_delta` | int | `20` | A 通道单次瞬时变化上限 |
| `app.channels.A.ramp.ramp_step` | int | `1` | A 通道每个 tick 的斜坡步长 |
| `app.channels.A.ramp.tick_ms` | int | `50` | A 通道斜坡 tick 周期（毫秒） |
| `app.channels.B.ramp.enabled` | bool | `true` | B 通道安全策略开关，`false` 时直通目标值 |
| `app.channels.B.ramp.reconnect_from_zero` | bool | `true` | B 通道重连后从 0 斜坡 |
| `app.channels.B.ramp.limit_decrease` | bool | `true` | B 通道下降是否受阈值限制 |
| `app.channels.B.ramp.max_instant_delta` | int | `20` | B 通道单次瞬时变化上限 |
| `app.channels.B.ramp.ramp_step` | int | `1` | B 通道每个 tick 的斜坡步长 |
| `app.channels.B.ramp.tick_ms` | int | `50` | B 通道斜坡 tick 周期（毫秒） |
| `app.output.default_device` | string | `""` | 默认输出设备 MAC；空字符串表示自动评选 |
| `app.update.last_check` | int | `0` | 上次检查更新的时间戳 |
| `version` | string | `1.0` | 配置版本号，固定字段 |
| `DGLABClient` | string | `DG-LAB-Client` | 配置归属标识，固定字段 |

> `app.log.auto.*` / `app.log.manual.*` 在 README 中没有逐项展开，以上按字段名和当前配置整理；具体枚举与行为建议以代码为准。

### 4.2 运行时由插件/模块写入 `user.json` 的字段

这些键不一定出现在初始 `user.json` 中，但运行时会通过宿主配置接口持久化到 `user.json`。

#### 网络与 WebSocket

| 字段路径 | 类型 | 说明 |
| --- | --: | --- |
| `app.network.ip_blacklist` | string[] | 中转地址选择黑名单关键词；网卡名或描述包含则忽略。缺省用 `IpSelector` 内置默认值，首次修改后整份名单落盘 |
| `app.network.ip_whitelist` | string[] | 白名单关键词；命中的网卡优先用于自动选择。缺省用内置默认值 |
| `app.network.selected_ip` | string | 手动选中的中转地址；空字符串表示按名单自动选择，非空时优先于自动选择 |
| `app.websocket.ip` / `app.websocket.port` | string / int | 中转服务地址与端口；点击“连接”或“选择网卡 IP”确定时写入 |

#### 输出目标与默认设备

| 字段路径 | 类型 | 说明 |
| --- | --: | --- |
| `app.output.<A\|B>.target` | string | 通道输出目标，目前只有 `coyote`（郊狼 V3 蓝牙直连）；缺省和非法值均按 `coyote` 处理。切换目标时停旧目标波形并按当前强度重发 |
| `app.output.default_device` | string | 默认输出设备蓝牙 MAC，如 `D3:3B:5A:FA:43:0C`；空字符串表示自动评选。只在该设备在线时生效；离线或主动断开时回退自动评选 |

默认设备评选顺序：

1. `app.output.default_device` 非空且该 MAC 在线时使用它；
2. 否则自动评选：类型优先级 郊狼 > 负鼠 > 其它；同类型先连接者优先；
3. 没有在线输出设备时无默认设备，通道上下限只按通道级配置计算。

#### 设备通道上下限

| 字段路径 | 类型 | 说明 |
| --- | --: | --- |
| `app.devices.<MAC>.limit_a` / `safety_a` | int | 该设备 A 通道上限 / 安全上限，优先于通道级默认值 |
| `app.devices.<MAC>.limit_b` / `safety_b` | int | 该设备 B 通道上限 / 安全上限，优先于通道级默认值 |
| `app.channels.<A\|B>.limit` / `safety` | int | 通道级上下限，所有插件共用，是所有设备的回退层 |

回退链：

```text
app.devices.<MAC>.limit_a / safety_a（A 通道）
app.devices.<MAC>.limit_b / safety_b（B 通道）
        ↓ 键缺失时
app.channels.<A|B>.limit / safety
        ↓ 键缺失时
内置默认 limit=200 / safety=150
```

界面展示与下发取 `min(limit, safety)`。设备管理页编辑时只写被编辑的单个键，回读走 `DeviceController::limitsFor(mac, channel)`。

#### 下发安全策略

`OutputSafetyPolicy` 按「端点 × 通道」维护下发状态，端点是 `ble:<归一化 MAC>` 或 `ws:app`。端点初次连接、断开重连（蓝牙链路上下线、中转客户端数 0↔N）后一律从 0 斜坡爬到目标值，不论目标值多大都不瞬间到位；连上之后的正常变化在阈值内瞬时生效，超出阈值时先阶跃「一个阈值」再按步长收敛。

| 字段路径 | 类型 | 说明 |
| --- | --: | --- |
| `app.channels.<A\|B>.ramp.enabled` | bool | `false` 时直通目标值，不做任何限幅 |
| `app.channels.<A\|B>.ramp.reconnect_from_zero` | bool | 重连后是否从 0 斜坡；`false` 时按阈值直接判定 |
| `app.channels.<A\|B>.ramp.limit_decrease` | bool | `false` 时下降不受阈值限制（瞬时降低） |
| `app.channels.<A\|B>.ramp.max_instant_delta` | int | 单次瞬时变化上限，缺省 20；`0` 表示任何变化都走斜坡 |
| `app.channels.<A\|B>.ramp.ramp_step` | int | 每个 tick 的斜坡步长，缺省 1 |
| `app.channels.<A\|B>.ramp.tick_ms` | int | 斜坡 tick 周期（毫秒），缺省 50 |

目标 10 → 50、阈值 20 时先阶跃到 30，再按 `ramp_step` 逐 tick 爬到 50。键缺失或非法时取上表缺省值；两通道的 `tick_ms` 取较大值作为定时器周期。热重载后生效，与其它配置键相同。

#### UI 与设备提示

| 字段路径 | 类型 | 说明 |
| --- | --: | --- |
| `app.ui.tray_hint_shown` | bool | Windows 11 托盘折叠区提示是否已弹过；首次运行弹一次 Toast 并写 `true` |
| `app.devices.<MAC>.experimental_notice_shown` | bool | 实验性设备首次连接成功的“功能未经完整验证”提示是否已弹过；首次连接写 `true` |
| `app.devices.<MAC>.model` | string | 该 MAC 记忆的型号标识：`coyote` / `pawprint` / `civet` / `opossum`；识别时优先于蓝牙名 |

#### 输入设备与插件迁移

| 字段路径 | 类型 | 说明 |
| --- | --: | --- |
| `app.devices.paw.d0_values` | bool | 爪印 D0 模式 10Hz 全量物理数据是否写入实例数值模块 `paw_<MAC 后四位>` 的 `accel` / `angle_x` / `angle_y` / `angle_z` / `voltage` / `button`；缺省 `false`。`paw` 是驱动标识，不是设备 MAC |
| `app.devices.civet.pressure_epsilon` | int | 灵猫气压落值阈值，单位 0.01 kPa；缺省 `10` 即 0.1 kPa。只有与上一次落值差达到阈值才写实例模块 `civet_<MAC 后四位>` 的 `pressure` / `raw`；`0` 或负值表示与原值不同即落值。多台灵猫共用该阈值 |
| `app.plugins.<模块>.module_migrated_to` | string | 旧模块名 `paw` / `civet` 的事件映射已迁移到哪个实例模块名，如 `paw_430C`；由 `DeviceValueBridge::migrate_legacy_mapping()` 在第一台实例连上时写一次并保存 |

#### 插件配置（config/plugins）

每个插件一份 `<配置目录>/plugins/<插件id>.json`，扁平键值对象（键到字符串），宿主写入、插件经 `IPluginHost::get_config_value/set_config_value` 用短键读写；`app.` 前缀键仍走 user.json。旧版 user.json 里的插件键在插件首次读取时迁入，原键保留：

| 插件 | 新键 ← 旧键 |
| --- | --- |
| gsi | `paths.cs_dir` ← `app.gsi.cs_dir`，`config_path` ← `app.gsi.config_path`，`port` ← `app.gsi.port` |
| warthunder | `endpoint` ← `app.module.warthunder.endpoint`，`period_ms` ← `app.module.warthunder.period_ms` |
| aliceincradle | `paths.game_dir` ← `app.aliceincradle.game_dir`，`port` ← `app.aliceincradle.port` |

`paths.<路径id>` 与侧车 `requires.paths[].id` 同名，由插件面板的路径输入框写入；插件卸载不删除该文件。
