# Changelog

本文档记录 aliceincradle 插件的 notable 版本变更。

## [Unreleased]

### Added

- 宿主插件：注册 `hp` / `maxhp` / `mp` / `maxmp` / `ep` / `orgasm` 六项数值，监听回环端口接收 status 信封
- 游戏内读取端 `aliceincradle_reader.dll`：用 UnitySDK 读取 `M2Attackable` 的 hp/maxhp/mp/maxmp、`M2MoverPr` 的 ep 与 `EpManager.getOrgasmedTotal()`
- BepInEx 5 shim：首个场景加载后自建常驻对象，`Update` 中调用读取端 tick
- 侧车四个事件：`hp_down`、`mp_down`、`ep_up`、`orgasm`
- 侧车声明 `sdk: "2.0.x"` 与 `requires.paths`（`game_dir`），插件面板显示游戏目录路径输入框
- 配置键 `paths.game_dir`、`port`（存 `<配置目录>/plugins/aliceincradle.json`），`on_config_changed` 重新解析并部署
