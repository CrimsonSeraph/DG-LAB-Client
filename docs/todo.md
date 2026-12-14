# 待办

## 实机验证

- **负鼠 V1 · B2 长度与三级回退**：一台 `47L127` 真机，开启屏幕强度同步后逐级观察 B2 回执与日志里的回退记录。完成判据：确定「24 字节 / 20 字节 / 关闭屏幕同步」三级中实际停留的一级，以及失败时是否二分回退；据此改驱动与界面说明。
- **爪印 V1.1 · `50` 指令与按键时序**：一台 `47L120` 真机，连上后按固定节奏单击 / 长按 / 连按各若干次，对照 `paw_<后四位>` 模块数值与触发流水。完成判据：确认设备是否开始上报、以哪一帧作为接受回执，以及按下 / 抬起的间隔是否会被判成双击；据此定去抖参数。
- **灵猫 V1 · `D0` 长度与速率**：一台 `47L124` 真机（需连按 5 次开机键才可被扫到），抓 `0x150B` 通知帧。完成判据：补齐文档标称的 17 字节与实测长度差异、实际上报速率，确认 ≥10 字节宽容解析是否覆盖真实帧。
- **灵猫 V1 · `66` 指令形态**：同一台灵猫，气压上报正常后调用重置接口，观察写特征是否报错、屏幕方向是否复位。完成判据：确定设备接受 13 字节还是 14 字节形态，据此删掉另一条回退分支。
- **负鼠 V1 · B3 的 `0xFF` 语义**：一台负鼠真机，交替发送「只改 A（B 填 `0xFF`）」与「只改 B」两组 B3。完成判据：确认未指定通道的强度保持不变，据此确认 `kNoChange = 0xFF`。
- **多台同类输入设备并存**：两台同型号输入设备（两台爪印或两台灵猫）同时连接，逐台断连。完成判据：实例模块名的后四位消歧生效，断开一台后只有该台的数值与事件从 `ble.connectedLinks`、事件列表与触发流水里消失。
- **规则图指定 MAC 的直发分支**：两台输出设备同时在线，默认设备设为其一，通道节点的目标设备设为另一台。完成判据：强度与波形落到指定设备而非默认设备；设备离线时不下发且只出现一条限流 WARN。
- **扫描行按钮的 UIA 可达性**：任意一台可被扫到的 DG-LAB 设备，开 UIA 客户端跑一次扫描。完成判据：行尾 `deviceScanActionButton` 出现在 UIA 树里且 `Invoke` 能触发连接。
- **规则编辑器的拖拽行为**：任意桌面环境实际拖边缘、双击标题栏、尝试系统吸附。完成判据：确认弹层不响应系统窗口管理器，并据此决定是否加一句界面提示。
- **UnitySDK · Mono `mono_thread_detach` 无参调用**：Mono 后端游戏内初始化后反复 attach / detach。完成判据：无参 `mono_thread_detach()` 不崩溃且不摘掉 `update()` 保留的那次附加；否则改为传当前线程句柄。
- **UnitySDK · `field_static_get` 的 Mono 静态字段语义**：读已知值的 int / float / bool / 引用静态字段各一次。完成判据：`mono_field_get_value(nullptr, field, out)` 得到的值与游戏内一致；否则改用 `mono_field_static_get_value`。
- **UnitySDK · IL2CPP `method_address` 为 0**：在 IL2CPP 游戏上列出某类全部方法，对照被跳过的那些。完成判据：被跳过的方法确属不可调用，且没有丢掉可用方法；否则调整跳过条件。
- **Alice in Cradle 插件 · 真机读取**：游戏目录装 BepInEx 5，宿主启用 `dgl_aliceincradle_plugin` 后启动游戏。完成判据：`hp/maxhp/mp/maxmp/ep/orgasm` 与游戏画面一致，高潮后 `orgasm` +1，掉血触发 `hp_down`；若 `find_class` 失败，按 `unity_sdk_find_class` 日志与短类名排查。
- **Alice in Cradle 插件 · 部署与回环**：同机观察 `<游戏目录>/BepInEx/plugins/AliceInCradleDglab/` 三份产物与 BepInEx 日志。完成判据：shim 日志出现 `aliceincradle reader started`，宿主 `PluginSDK` 日志无 `unity_sdk_find_objects` 失败，数值随游戏变化。

## 功能完善

- **自动日志的保留份数清理**：把 `app.log.auto.export_retain_count` 接到清理调用。完成判据：自动日志超过保留份数后旧文件被删除，界面与日志各留一条计数记录。
- **`dataType` 折算接线**：事件强度合成按 `strength` / `percent` / `wave` 折算，而不只落盘与只读暴露。完成判据：三种取值的折算结果可从 `EventBridge` 读到并与合成结果一致，`event_merge` 测试覆盖三种取值。
- **插件设置界面 · 游戏目录输入框**：给 `app.aliceincradle.game_dir`（以及 `app.gsi.cs_dir` 同类键）在插件详情页加输入框，宿主 `HasSettingsUi` 目前无消费者。完成判据：界面上能查看并改写该键，保存后插件重新解析目录。
- **官方标签清单**：把 `TagCatalog::builtin_categories()` 各分类下的内置标签与 `builtin_tags_of_official_wave()` 的挂载表按官方 App 清单补齐。完成判据：两张表非空且与官方 App 一致，`wave_tag` 测试覆盖新增条目。
- **官方 App 的 zip 互操作**：用官方 App 实际导出的 zip 导入一次。完成判据：store 与 deflate 两种压缩方式的归档都能导入，`index.json` 存在或缺失都还原出正确名称。
- **爪印参数映射**：确认 `0x0F`（外部电压）的参数映射公式与 `F1` 的 `/2` 取整规则。完成判据：公式与取整规则有上游依据，据此替换当前的原始值上报。

## 构建与配置

- **`app.devices.<MAC>` 段连续写入后丢键**：定位 `core/AppConfig` 动态键子树重建导致 `model` 记忆键消失的路径并修掉。完成判据：连续写入 `limit_a` / `safety_a` / `limit_b` / `safety_b` 后 `model` 与其它键同时存在，可用一条回归用例复现并覆盖。
