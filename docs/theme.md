# 主题系统（Theme）

颜色令牌、内置预设、对比度约束与扩展方式。代码入口：`include/ui/ThemeManager.h` 与 `src/ui/ThemeManager.cpp`，在 `main.cpp` 中以 `qmlRegisterSingletonInstance` 注册为 QML 单例 `Theme`。

## 令牌分工

- 颜色在 C++ 的 `Theme` 中定义，QML 只引用 `Theme.xxx` 语义令牌。
- 字号在 `Typography`，通用尺寸在 `Metrics`，组件专属度量在 `ComponentStyle`。
- 切换主题只更新 `Theme`，QML 属性绑定自动刷新，界面不重建。
- `ThemeManager::recompute()` 由主色 + 副色 + 明暗派生全部令牌。

## 令牌清单

| 令牌 | 类型 | 说明 |
| --- | --- | --- |
| `themeName` | string | 当前主题英文模式名（如 `light`、`charcoal_pink`、`custom`） |
| `displayName` | string | 当前主题中文名（如「浅色模式」） |
| `custom` | bool | 是否为自定义主/副色主题 |
| `dark` | bool | 明暗判定，决定文字与背景的派生方向 |
| `primary` / `secondary` | color | 用户选择的原始主色与副色 |
| `windowBg` | color | 窗口/页面底色 |
| `surface` | color | 卡片、对话框、画布底色 |
| `surfaceAlt` | color | 次级表面：区块、输入框、节点卡片 |
| `surfaceSubtle` | color | 最轻的表面：微弱分区 |
| `border` | color | 卡片/控件的描边色 |
| `divider` | color | 分隔线与网格线（画布网格以 0.4 不透明度绘制） |
| `textPrimary` | color | 主文字（对 `surface` 达 WCAG AAA） |
| `textSecondary` | color | 次级文字（对 `surface` / `surfaceAlt` 达 AA） |
| `textMuted` | color | 弱化文字（对 `surface` / `surfaceAlt` 达 AA） |
| `accent` | color | 强调色：选中态、焦点描边、连线、数值高亮 |
| `accentText` | color | 画在 `accent` 之上的对比文字 |
| `hover` / `pressed` | color | 强调色控件悬停 / 按下态（按下朝背离 `accentText` 的方向多走 0.42） |
| `selectionBg` | color | 选中项背景：`surface` 与 `accent` 调出的着色带（对 `surface` ≥1.20:1） |
| `selectionText` | color | 选中项文字（对 `selectionBg` ≥4.5:1），与 `selectionBg` 成对使用 |
| `success` / `warning` / `danger` | color | 语义色，逐主题校正到在 `surface` 上可读 |
| `focusRing` | color | 焦点环（对 `surface` / `surfaceAlt` 均 ≥3:1），由 `accent` 派生 |
| `textDisabled` | color | 禁用态文字，由 `textMuted` 派生（对 `surfaceDisabled` ≥3:1） |
| `surfaceDisabled` | color | 禁用态底色，由 `surface` 与 `surfaceSubtle` 各半混合 |
| `borderDisabled` | color | 禁用态描边，由 `border` 派生（对 `surfaceDisabled` ≥1.35:1） |
| `surfacePressed` | color | 中性控件按下底色：`surfaceAlt` 压暗 8%，其上 `textPrimary` ≥4.5:1 |
| `transparentFill` | color | 完全透明，供 `Shape` 填充与无描边按钮使用 |
| `dangerText` | color | 危险态填充文字，对 `danger` / `dangerHover` / `dangerPressed` 均 ≥4.5:1 |
| `dangerHover` | color | 危险态悬停底色，由 `danger` 朝远离 `surface` 方向混 10% |
| `dangerPressed` | color | 危险态按下底色：`danger` 向 `surface` 混 12%，再按填充文字侧校正到 AA |
| `dangerOnAlt` / `warningOnAlt` / `successOnAlt` | color | 语义色在 `surfaceAlt` 上的校正版本（≥4.5:1） |
| `presets` | list | 预设主题数组：`{ mode, name, primary, secondary, dark }` |

## 内置预设

每个预设只定义 `primary` / `secondary` 与明暗，其余令牌由 `recompute()` 派生。

| 中文名       | mode                    | primary   | secondary | 明暗 |
| ------------ | ----------------------- | --------- | --------- | ---- |
| 浅色模式     | `light`                 | `#E8F0FE` | `#D4E6F1` | 浅色 |
| 深色模式     | `night`                 | `#2C3E50` | `#1A252F` | 深色 |
| 炭黑甜粉     | `charcoal_pink`         | `#1A1A1D` | `#E6397C` | 深色 |
| 深海奶白     | `deepsea_cream`         | `#122E8A` | `#F5EFEA` | 浅色 |
| 藤紫钛绿     | `vine_purple_tea_green` | `#91C53A` | `#5E55A2` | 深色 |
| 无白茶花     | `offwhite_camellia`     | `#F1DDDF` | `#E72D48` | 浅色 |
| 捣蓝清水     | `dark_blue_clear_blue`  | `#113056` | `#91D5D3` | 深色 |
| 克莱因黄     | `klein_yellow`          | `#002EA6` | `#FFE76F` | 深色 |
| 马尔斯玫瑰   | `mars_green_rose`       | `#01847F` | `#F9D2E4` | 深色 |
| 爱马仕深蓝   | `hermes_orange_navy`    | `#FF770F` | `#000026` | 深色 |
| 蒂芙尼奶酪   | `tiffany_blue_cheese`   | `#81D8CF` | `#F8F5D6` | 浅色 |
| 中国红黄     | `china_red_yellow`      | `#FF0000` | `#FAEAD3` | 浅色 |
| 凡戴克棕卡其 | `vandyke_brown_khaki`   | `#492D22` | `#D8C7B5` | 浅色 |
| 普鲁士雾灰   | `prussian_blue_fog`     | `#003153` | `#E5DDD7` | 浅色 |
| 午夜蓝       | `midnight_blue`         | `#142240` | `#5B8DEF` | 深色 |
| 森野绿       | `forest_green`          | `#16332A` | `#7BC98A` | 深色 |
| 经典         | `classic`               | `#111111` | `#F1E3A6` | 深色 |

自定义主/副色不进入 `presets`，`custom` 是独立模式。

## 派生与对比度

`recompute()` 的派生顺序：

1. 由 `primary` / `secondary` 的亮度分出底色与强调色，`dark` 决定底色偏白还是偏黑。
2. 校正背景（`ensure_background`）：浅色主题的底色保证纯黑文字可达 7.05:1，深色主题保证纯白文字可达 7.05:1。
3. 校正文字（`ensure_contrast`）：`textPrimary` 在 `surface` 上 7:1，`textSecondary` / `textMuted` 在 `surface` 与 `surfaceAlt` 上 4.5:1。
4. 校正 `accent`、`accentText`、`border`、`divider` 与 `success` / `warning` / `danger`。
5. 派生交互态：`hover` = `accent` 朝背离底色方向混 14%；`pressed` = `accent` 朝背离 `accentText` 的方向混 42%。
6. 派生选中态：`selectionBg` = `surface` 与 `accent` 的着色带（深色 0.30 / 浅色 0.16），先保证对 `surface` ≥1.20:1，再让其上 `textPrimary` 达 4.5:1；`selectionText` = `accent` 对 `selectionBg` 校正到 4.5:1。
7. 派生焦点与禁用令牌：`focusRing` 取校正后的 `accent`（对两个表面 ≥3:1）；`surfaceDisabled`、`textDisabled`、`borderDisabled` 依次派生并在底色上校验。
8. 派生危险态填充：`dangerText` 取黑/白中在 `danger` 上达标者；`dangerHover` 混 10%；`dangerPressed` 先向 `surface` 混 12%，不达 AA 时朝远离文字的方向推移。

校正按 1% 步进向黑或白逼近直到达标（`relative_luminance` / `contrast_ratio` / `ensure_contrast` / `ensure_background` / `selection_band`，均在 `ThemeManager.cpp`）；`selectionText` 的搜索目标取 4.55:1，留出 16 位通道量化余量。

下表为各预设计算后的关键令牌（近似整数值，实际以运行时 `QColor` 为准）：

| mode | surface | surfaceAlt | textPrimary | textSecondary | textMuted | accent | border | textPrimary/surface |
| --- | --- | --- | --- | --- | --- | --- | --- | --- |
| `light` | `#F6F9FF` | `#F2F7FE` | `#4F565A` | `#697176` | `#6B7175` | `#697278` | `#D0D5D8` | 7.10 |
| `night` | `#1A252F` | `#2C3640` | `#E6E8EA` | `#A6AEB5` | `#969FA8` | `#959EA7` | `#4C555D` | 12.65 |
| `charcoal_pink` | `#1A1A1D` | `#2C2C2F` | `#FCE7EF` | `#F5ACC8` | `#F084AE` | `#EC6599` | `#4C4C4F` | 14.76 |
| `deepsea_cream` | `#FBF9F7` | `#FAF6F3` | `#08153E` | `#1E3890` | `#596DAD` | `#122E8A` | `#B3BCDA` | 16.87 |
| `vine_purple_tea_green` | `#574F97` | `#655D9F` | `#FEFEFD` | `#D7EAB7` | `#D7EAB7` | `#D7EAB7` | `#7C76AE` | 7.00 |
| `offwhite_camellia` | `#FAF2F3` | `#F7ECED` | `#681420` | `#C42F45` | `#A84C59` | `#CE2840` | `#F7BCC4` | 11.14 |
| `dark_blue_clear_blue` | `#113056` | `#244164` | `#F2FAFA` | `#D1EDED` | `#BBE5E4` | `#91D5D3` | `#455E7B` | 12.53 |
| `klein_yellow` | `#002EA6` | `#143FAD` | `#FFFCEE` | `#FFF5C3` | `#FFF0A6` | `#FFE76F` | `#385CBA` | 10.52 |
| `mars_green_rose` | `#01635F` | `#156F6C` | `#FFFDFE` | `#FCECF4` | `#FBE3EE` | `#FAD7E7` | `#398582` | 7.00 |
| `hermes_orange_navy` | `#000026` | `#141437` | `#FFEFE2` | `#FFC69A` | `#FFAB6A` | `#FF770F` | `#383856` | 18.15 |
| `tiffany_blue_cheese` | `#FCFBEF` | `#FBFAE8` | `#385D59` | `#4C7A75` | `#587774` | `#4A7B76` | `#C3DDDA` | 7.00 |
| `china_red_yellow` | `#FDF7EE` | `#FCF3E7` | `#730000` | `#DC0B0B` | `#C63B3B` | `#E10000` | `#FFADAD` | 11.43 |
| `vandyke_brown_khaki` | `#F0EAE3` | `#EAE0D6` | `#21140F` | `#52382D` | `#6C5C55` | `#492D22` | `#C5BCB8` | 14.97 |
| `prussian_blue_fog` | `#F5F2F0` | `#F1ECE9` | `#001625` | `#0D3B5C` | `#4B6D84` | `#003153` | `#ADBDC8` | 16.50 |
| `midnight_blue` | `#142240` | `#27344F` | `#EBF1FD` | `#BACFF8` | `#99B8F5` | `#6F9BF1` | `#48536A` | 13.94 |
| `forest_green` | `#16332A` | `#29433B` | `#EFF9F1` | `#C8E8CE` | `#ADDEB6` | `#7BC98A` | `#496059` | 12.61 |
| `classic` | `#111111` | `#242424` | `#FDFCF4` | `#F9F3DA` | `#F6EEC8` | `#F1E3A6` | `#454545` | 18.32 |

### 对比度约束

| 约束                                                           | 下限   |
| -------------------------------------------------------------- | ------ |
| `textPrimary` / `surface`                                      | 7.0:1  |
| `textPrimary` / `surfaceAlt`、`windowBg`                       | 4.5:1  |
| `textSecondary` / `surface`、`surfaceAlt`                      | 4.5:1  |
| `textMuted` / `surface`、`surfaceAlt`                          | 4.5:1  |
| `border` / `surface`、`surfaceAlt`                             | 1.35:1 |
| `divider` / `surface`、`surfaceAlt`                            | 1.15:1 |
| `danger`、`warning`、`success` / `surface`                     | 4.5:1  |
| `accentText` / `accent`、`hover`、`pressed`                    | 4.5:1  |
| `selectionBg` / `surface`                                      | 1.20:1 |
| `textPrimary` / `selectionBg`（下拉委托）                      | 4.5:1  |
| `selectionText` / `selectionBg`                                | 4.5:1  |
| `dangerText` / `danger`、`dangerHover`、`dangerPressed`        | 4.5:1  |
| `dangerOnAlt` / `warningOnAlt` / `successOnAlt` / `surfaceAlt` | 4.5:1  |
| `focusRing` / `surface`、`surfaceAlt`                          | 3.0:1  |
| `textDisabled` / `surfaceDisabled`                             | 3.0:1  |
| `borderDisabled` / `surfaceDisabled`                           | 1.35:1 |
| `surfacePressed` / `textPrimary`                               | 4.5:1  |

17 套预设的上述组合均在运行时达到下限：`accentText` 在 `pressed` 上普遍 7:1 以上；`hover` 与 `pressed` 的对比度最紧的是克莱因黄、藤紫钛绿、马尔斯玫瑰、经典（1.06–1.10，这四套的 `accent` 接近白色、`accentText` 为深色，`pressed` 取朝白方向的物理上限）。

选中态由 `selectionBg` 与 `selectionText` 成对承担：`selectionBg` 上只画 `textPrimary`（下拉委托）或 `selectionText`（导航选中）。

| mode            | `selectionBg` | `selectionText` | `textPrimary` | `accent`  | `pressed` |
| --------------- | ------------- | --------------- | ------------- | --------- | --------- |
| `light`         | `#E0E4E9`     | `#5E656A`       | `#4F565A`     | `#697277` | `#3D4245` |
| `night`         | `#3F4953`     | `#B2B8BF`       | `#E6E8EA`     | `#959EA7` | `#C2C7CC` |
| `charcoal_pink` | `#593142`     | `#F088B1`       | `#FCE7EF`     | `#EC6599` | `#F4A6C4` |
| `classic`       | `#54503E`     | `#F1E3A6`       | `#FDFCF4`     | `#F1E3A6` | `#F7EFCB` |

## 新增预设

1. 在 `src/ui/ThemeManager.cpp` 的 `build_presets()` 中追加一行：

    ```cpp
    { QStringLiteral("my_theme"), QStringLiteral("我的主题"), QColor(0x12, 0x34, 0x56), QColor(0xAB, 0xCD, 0xEF), true },
    ```

    字段依次为 `mode`（英文名，持久化与 `applyPreset` 使用）、`name`（中文名）、`primary`、`secondary`、`dark`。

2. 同步更新 `include/ui/ThemeManager.h` 注释中的预设数量，以及本文档的预设表。
3. QML 无需改动：预设自动出现在配置页「选择主题」对话框（`Theme.presets`），点击后由 `UiConnector` 调用 `Theme.applyPreset(mode)` 生效。

## 自定义主题

- 配置页「自定义主题」按钮打开 `customThemeDialog`，主/副色由 `AppColorDialog` 选择：颜色预览 + HEX 输入（`#RRGGBB` / `#RGB`，非法时显示错误行并禁用「确定」）+ 色相 / 饱和度 / 明度三条滑杆，HSV 与 HEX 的换算在 `UiConnector`。取色对话框为应用内实现，底色、描边与文字随 `Theme` 令牌变化。
- 保存时 `UiConnector` 调用 `Theme.applyCustom(primary, secondary)`，主题名记为 `custom`。
- 持久化到 `user.json` 的 `app.ui.custom.primary` / `app.ui.custom.secondary`，当前模式名记在 `app.ui.theme`。
- 自定义主题与预设共用同一套派生与对比度校正。

## 控件约定

原生控件不带主题，输入类控件统一使用 `src/ui/qml/components/` 下的封装（全部从 `Theme` 取色）：

| 控件 | 基于 | 说明 |
| --- | --- | --- |
| `AppSpinBox` | `SpinBox` | 内容区、上下指示器、背景全部主题化 |
| `AppTextField` | `TextField` | 文字/占位符/选区/背景主题化，聚焦描边转焦点环 |
| `AppTextArea` | `TextArea` | 同上，用于表达式等长文本 |
| `AppComboBox` | `ComboBox` | 内容区、指示器、弹层、委托全部主题化 |
| `AppCheckBox` | `CheckBox` | 指示器与文字主题化，选中态用强调色 |
| `AppButton` / `NavButton` | `Button` | 强调/危险/中性三态，按下用 `pressed` / `dangerPressed` / `surfacePressed`；导航选中态为 `selectionBg` + `selectionText` |
| `AppColorDialog` | `AppDialog` | 取色对话框：颜色预览块、HEX 输入与三条 HSV 滑杆 |

组件状态（尺寸与透明度取 `Metrics.focusRingWidth` / `focusRingOffset` / `disabledOpacity`）：

| 状态 | 表现 |
| --- | --- |
| 焦点 | `activeFocus` 或 `visualFocus` 时画 `focusRing` 描边，宽 `Metrics.focusRingWidth` |
| 禁用 | `enabled === false`：底色 `surfaceDisabled`、文字 `textDisabled`、描边 `borderDisabled`，透明度 `Metrics.disabledOpacity` |
| 只读 | 输入框保留正常底色与描边，文字降为 `textSecondary` |

新增输入控件复用这些封装，尺寸常量放在 `ComponentStyle`。
