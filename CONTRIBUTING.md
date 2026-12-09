# 贡献指南

## 构建

依赖：Qt 6.12.1（Core、Gui、Network、Qml、Quick、QuickControls2、QuickDialogs2、WebSockets、Bluetooth、Widgets、Concurrent）与支持 C++20 模块的编译器（GCC 14+ / Clang 20+ / MSVC 19.4+）；项目以 C++23 编译。各平台安装方式与打包细节见 [docs/architecture.md](docs/architecture.md)。

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DCMAKE_PREFIX_PATH=/path/to/qt
cmake --build build --config Release
```

- 插件默认不参与构建（`DGLAB_BUILD_PLUGINS=OFF`）；调试插件时追加 `-DDGLAB_BUILD_PLUGINS=ON`。
- 单个插件可单独构建：`cmake --build build --target dgl_<插件>_plugin --config Release`。
- 提交前构建需 0 error。

## 测试

- 默认构建不含单元测试；需要时用 `-DDGLAB_BUILD_TESTS=ON` 重新配置，构建后执行 `ctest`（产物在 `build/tests`），需全绿。
- 新增功能在本地手动验证主要场景。
- 影响游戏目录查找的改动，需确认插件能定位游戏目录、生成 GSI 配置并接收数据。
- CI 在 Windows / Linux / macOS 上执行构建检查。

## 代码规范

编码规范入口为 [CodingStyle.md](CodingStyle.md)。要点：

- 编码 UTF-8 无 BOM，换行 CRLF，文件末尾保留一个空行。
- 缩进 4 个空格。
- 命名：C++ 类 `PascalCase`，变量/函数 `snake_case`，常量/宏 `UPPER_CASE`，Python 脚本文件名 `PascalCase`；Qt 虚函数保持 Qt 原名（如 `paintEvent`）。
- 头文件用 `#pragma once`；分区顺序 `public:` → `protected:` → `private:` → `signals:` → `private slots:`；源文件的函数定义顺序与头文件声明顺序一致。
- 包含顺序：自定义模块 > 第三方库 > 标准库，每组内按字母序。
- 注释：复杂函数用 Doxygen（`/// @brief`）；独占一行的 `//` 后跟空格并与代码同缩进，行尾注释与代码间隔一个 Tab；注释说明功能。
- 日志使用 `LOG_MODULE` 宏，高频路径不输出成功日志。
- UI 颜色只取 `Theme` 令牌，默认主题为 `classic`。
- 文档与实现同步：改接口、字段或行为时同步更新对应文档；文档不用 `===` / `---` 作分割线。

核心层（Core / Event / EventModel / Module / Rule / Wave / Ble / Device / Net）使用 C++20 模块，Ui 层保持常规头文件 + TU 形态。改动模块时：

- 接口单元 `modules/<层>/<Name>.cppm`，实现单元 `src/<层>/<Name>.cpp`；两者都进 `dglab_modules` 的 `FILE_SET CXX_MODULES`，且只在该分组出现一次。
- 模块名 `Dglab.<层>`，分区 `<Name>` 与类同名，一个类一个分区；每层一个聚合单元 `modules/<层>/Dglab.<层>.cppm`，内容为 `export import :<分区>;`。
- 每层 GMF 头集合为 `include/<层>/Dglab<层>Headers.hpp`，是唯一来源：新增 Qt/标准库头加到这一份。`python scripts/check_module_gmf.py` 会核对。
- 接口单元里的顶层 `class` / `struct` / `enum` / `namespace` / 自由函数都要 `export`（Q_OBJECT 类用 `export class`）。
- Q_OBJECT 分区用 `dglab_add_module_moc(dglab_modules modules/<层>/<Name>.cppm moc_<Name>.inc)`，实现单元末尾 `#include "moc_<Name>.inc"`。

## 提交

- 从 `main` 建分支：`git checkout -b feature/your-feature-name` 或 `fix/bug-description`；提交前 `git fetch origin && git rebase origin/main`。
- 一个任务一个提交，格式：

```
<type>(<scope>): <subject>
- <body>
```

`type` 取 `feat` / `fix` / `docs` / `style` / `refactor` / `perf` / `test` / `chore`，`scope` 为模块名（如 `config`、`rule`、`ui`），两者用英文；`subject` 与 `body` 用中文，body 简述关键变动；关闭 Issue 在 footer 写 `Closes #123`。

- 提交前构建通过、`ctest` 全绿。
- PR 提交到 `main` 分支，内容写明解决什么问题（关联 Issue）、改动概述与破坏性变更；CI 失败先修复，再按审查意见修改。
- 插件与应用的发布流程见 [docs/distribution.md](docs/distribution.md)。

行为准则见 [CODE_OF_CONDUCT.md](CODE_OF_CONDUCT.md)。
