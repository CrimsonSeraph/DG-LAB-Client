# Changelog

本文档记录 gsi 插件的 notable 版本变更。

## [Unreleased]

## [0.9.0] - 2026-12-16

### Changed

- 游戏目录查找改用插件 SDK 的 `dglab_find_program`，线索由侧车 `requires.paths` 声明
- 配置键改为短键 `paths.cs_dir`、`config_path`、`port`（存 `<配置目录>/plugins/gsi.json`），旧 `app.gsi.*` 首次读取时迁入
- 新增 `on_config_changed`：面板修改游戏目录后重读并重建 GSI 配置文件
- 侧车声明 `sdk: "2.0.x"` 与 `requires.paths`，插件面板显示 CS2 游戏目录路径输入框

## [0.8.0] - 2026-11-22

### Changed

- 改用插件 SDK 查找游戏目录，不再依赖本机 Python

## [0.7.0] - 2026-10-27

### Added

- 新增 `round_phase` 与 `activity` 两个非数值映射数值，数值 23 → 25
- 侧车事件 3 → 31，覆盖全部 25 个数值与五种比较规则
- README 补数值表、事件表与映射表
