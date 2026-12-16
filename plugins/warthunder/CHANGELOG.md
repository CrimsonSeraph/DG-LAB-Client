# Changelog

本文档记录 warthunder 插件的 notable 版本变更。

## [Unreleased]

## [0.4.0] - 2026-12-17

### Changed

- 配置键改为短键 `endpoint`、`period_ms`（存 `<配置目录>/plugins/warthunder.json`），旧 `app.module.warthunder.*` 首次读取时迁入
- 侧车声明 `sdk: "2.0.x"`

## [0.3.0] - 2026-11-22

### Changed

- 改为链接插件 SDK，运行期需要 `dglab_plugin_sdk` 与程序同级

## [0.2.0] - 2026-10-27

### Added

- 遥测数值 3 → 12：速度、马赫、高度、垂直速度、迎角、过载、油门、转速、起落架、襟翼、有效性
- 解析改为表驱动：键名大小写与空格不敏感、主键到后备键、缺失不覆盖旧值
- 侧车事件扩到 8 个，覆盖五种比较规则
- README 补数值表、事件表与阈值换算
