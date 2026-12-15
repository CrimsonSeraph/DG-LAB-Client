# Changelog

本文档记录 aliceincradle 插件的 notable 版本变更。

## [Unreleased]

## [0.1.0] - 2026-12-16

### Added

- 宿主插件：注册 `hp` / `maxhp` / `mp` / `maxmp` / `ep` / `orgasm` 六项数值，监听回环端口接收 status 信封
- 经 UnitySDK.BepInEx5 扩展部署通用游戏内桥接：读取项声明 `M2Attackable` 的 hp/maxhp/mp/maxmp、`M2MoverPr` 的 ep 与 `EpManager.getOrgasmedTotal()`（经 `PR.EpCon` 对象引用），由扩展自带的通用 BepInEx 5 shim 与读取端按 `bridge.json` 采样
- 侧车四个事件：`hp_down`、`mp_down`、`ep_up`、`orgasm`
- 侧车声明 `sdk: "2.0.x"` 与 `requires.paths`（`game_dir`），插件面板显示游戏目录路径输入框；构建期 `EXTENSIONS unity_bepinex5` 自动注入 `platforms` 与 BepInEx 5 文件要求
- 配置键 `paths.game_dir`、`port`（存 `<配置目录>/plugins/aliceincradle.json`），`on_config_changed` 重新解析并部署
