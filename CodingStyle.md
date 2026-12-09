# DG-LAB-Client CodingStyle

基于 Qt/QML 的桌面应用，通过动态库插件（`IPlugin`）扩展功能。本项目遵循明确的编码风格规范，以保证代码的可读性与一致性。

## 目录结构

```text
.
├── include/      # C++ 头文件（.h, .hpp 等）
├── modules/      # C++20 模块接口单元（.cppm），按层分目录
├── src/          # C++ 源文件（.cpp，模块实现单元也在这里）与 QML 界面（src/ui/qml/）
├── plugins/      # 动态库插件源码（gsi、warthunder）
├── assets/       # 资源文件（图片、字体、音频等）
├── config/       # 配置文件（.json）
├── docs/         # 开发文档（主题令牌等）
├── licenses/     # 第三方许可证文本
├── python/       # 插件附带的 Python 脚本（宿主提供调用能力）
└── third_party/  # 第三方源码
```

## 编码规范

### 1. 文件编码与换行

- **字符编码**: UTF-8 without BOM
- **换行符**: CRLF（Windows 风格）
- **文件末尾**: 必须保留一个空行

### 2. 缩进与空白

- **缩进方式**: 4 个空格（不使用 Tab）
    > 若使用 Tab，必须设置为等同于 4 个空格且最后文件保存时转换为 4 个空格
- **行最大长度**: 暂不作严格限制，但建议不超过 120 字符
- **括号风格**: 左括号与语句同行（K&R 风格）

```cpp
// 正确示例
if (condition) {
    do_something();
}
```

### 3. 命名规则

| 元素        | 风格                        | 示例                        |
| ----------- | --------------------------- | --------------------------- |
| 类名        | 双驼峰（PascalCase）        | `MainWindow`, `DataBase`    |
| 变量名      | 小写 + 下划线（snake_case） | `user_name`, `max_count`    |
| 函数名      | 小写 + 下划线（snake_case） | `get_data()`, `save_file()` |
| 常量/宏     | 全大写 + 下划线             | `MAX_BUFFER_SIZE`           |
| Python 模块 | 双驼峰（PascalCase）        | `FileUtils.py`              |

> **注意**: 在 Python 模块中，文件名使用 PascalCase 以区分于变量和函数，但模块内的函数和变量仍使用 snake_case。 **例外**: 重载 Qt 的虚函数（如 `paintEvent`、`mousePressEvent`）时，保持 Qt 原有的命名风格，不必强制改为 snake_case。

### 4. 导入顺序（C++ 与 Python）

- **顺序规则**:
    1. 自定义模块/头文件
    2. 第三方库
    3. 标准库

- **内部排序**: 每组内按字母顺序排列（**大小写敏感**）；C++ `#include` 由 clang-format 自动维护（见第 11 节），Python `import` 需手动遵循本规则

#### C++ 模块的 #include 与 import

- 模块单元由语言强制：`#include` 只写在全局模块片段（`module;` 之后、`export module` 之前），`import` 只写在模块声明之后，禁止相互穿插
- 普通 TU（包括 Ui 层、main.cpp、测试）：全部 `#include` 成组在前，全部 `import` 成组在后，禁止出现 import 之后再 #include
- 同一类别的行之间不留空行；类别之间空一行，`import` 不参与 clang-format 排序，需手动维护
- `#include` 组内顺序：本项目 GMF 头集合 → 本项目其它头 → 第三方 → Qt → 标准库
- `import` 组内顺序：`import Dglab.<模块>;` 按模块名大小写敏感字母序，分区 import（`import :<Partition>;`）紧随其后
- 例外：Q_OBJECT 分区实现单元末尾的 `#include "moc_<Name>.inc"` 必须留在文件最后，不受上面的分组约束

#### C++ 示例（`#include`）

```cpp
// 自定义头文件
#include "main_window.h"
#include "utils.h"

// 第三方库（例如 Qt）
#include <QApplication>
#include <QPushButton>

// 标准库
#include <iostream>
#include <vector>
```

#### Python 示例（`import`）

```python
# 自定义模块
from python import helper
from config import settings

# 第三方库
import numpy
import PyQt5

# 标准库
import json
import os
```

### 5. 头文件中的各项定义顺序

类声明中各分区必须按以下顺序排列（若某分区为空，可省略）:

```
public: → public slots: → protected: → private: → signals: → private slots:
```

#### 5.1 各分区内部成员排列顺序

- **`public` 分区**
    1. 构造函数 / 析构函数
    2. 公共接口（普通成员函数）
    3. 公共成员变量（极少使用）

- **`public slots` 分区** Qt 公有槽函数声明

- **`protected` 分区**
    1. 重写的虚函数（`override`）
    2. 其他受保护方法
    3. 受保护成员变量

- **`private` 分区**
    1. 静态成员变量
    2. 常量（`static constexpr` / `const`）
    3. 私有构造函数（单例等）
    4. 私有辅助函数
    5. 成员变量

- **`signals` 分区** Qt 信号声明（无实现）

- **`private slots` 分区** Qt 私有槽函数声明

#### 5.2 特殊成员的放置位置（按优先级）

- **友元声明**: 紧接在 `private:` 标签之后的第一行
- **静态成员变量**: 放在 `private:` 区的最开头（常量之前）
- **静态成员函数**: 放在所属分区（`public` / `private`）的普通成员函数之前
- **`Q_INVOKABLE` 方法**: 放在 `public:` 区，并显式添加 `Q_INVOKABLE` 宏

#### 5.3 模板函数与静态工具函数

- **模板函数**: 仅声明在头文件中，定义放入同名的 `类名_impl.h` 文件（同一目录）。
- **静态工具函数**: 不要放在类声明内，应独立到 `_util.h` / `_util.cpp` 文件中。

### 6. 源文件组织规范

- **声明与定义一一对应**：头文件中声明的每个成员函数，在 `类名_impl.h`（模板）或 `类名.cpp`（普通函数）中有且只有一个定义；源文件中不应出现头文件未声明的成员函数定义。
- 函数定义的顺序**必须**与头文件中各分区的声明顺序严格一致，即先按 `public:` → `public slots:` → `protected:` → `private:` → `signals:` → `private slots:` 的分区先后，再按分区内的声明先后。
- 每个分区内，函数定义的顺序也必须与头文件中声明的顺序相同。
- 在类体内直接给出实现的内联函数不占源文件位置，跳过即可；模板函数（定义在 `_impl.h`）同样遵循本节顺序要求。
- 文件级 `static` 辅助函数与匿名命名空间不受本节顺序约束，但**必须定义在所有使用它的函数之前**。
- 若头文件有调整（新增、删除、移动成员函数），源文件需同步调整定义顺序。
- 自查方法：按头文件顺序列出声明、按源文件顺序列出定义，两者应能逐位对应且无逆序。

### 7. 注释与文档注释

只写用途、约束与前置要求; 不写设计原因, 原因写进 `docs/`。

- 统一用 `//` 行注释; 全文禁止 `/* */` 块注释, 文件头的版权与 SPDX 两行也用 `//`
- 注释内不出现句号 `。`、分割线 (`----` `====`) 与序号 (`1)` `(1)`)
- 声明的文档注释用 `///` 加 `@brief` `@param` `@return` `@note`; 成员、常量与枚举值用行尾 `///<`; 其它位置一律 `//`
- 简单函数可以只留一行 `// 用途`, 省略全部标签
- 长说明 (协议、状态机、目录职责) 迁到最近的 `docs/` 或目录 README, 代码里留一行指针

### 8. 日志规范（LOG_MODULE 宏）

项目中使用 `LOG_MODULE` 宏输出调试信息。请遵循以下原则:

#### 8.1 添加调试信息的位置

- 函数入口/出口（尤其是复杂逻辑、状态改变、资源分配释放等）
- 关键分支（`if`/`else`、`switch`）和循环开始/结束
- 错误处理路径、异常路径
- 重要变量值的变更前后
- 外部调用（API、系统调用）前后

#### 8.2 减少不必要的调试信息

- 过于频繁调用的函数（如每帧调用的更新函数）中避免输出每次调用，可改为采样或条件输出
- 移除明显冗余的日志（例如连续输出相同信息，或与上下文重复的信息）
- 避免在热点路径（高频循环）中输出日志

#### 8.3 日志级别使用

| 级别        | 用途                                        |
| ----------- | ------------------------------------------- |
| `LOG_ERROR` | 严重错误，影响功能                          |
| `LOG_WARN`  | 可恢复的异常情况                            |
| `LOG_INFO`  | 重要的状态变化、模块初始化/销毁、用户操作等 |
| `LOG_DEBUG` | 详细调试信息，默认可能在 Release 版本禁用   |

> 根据实际情况选择合适的级别，不要滥用 `LOG_INFO` 和 `LOG_ERROR`。

#### 8.4 目标

调试信息充分但不过量，能帮助定位问题，不影响性能或淹没关键信息。

### 9. 注释的放置与格式

- 独占一行的注释: 放在被注释代码上方, 缩进与代码一致, `//` 后跟一个空格
- 行尾注释: 与代码之间用一个 Tab 分隔, `//` 后跟一个空格; 成员与常量用 `///<`

### 10. 其他约定

- 头文件使用 `#pragma once` 进行防止重复包含。
- 未在本规范中明确提及的内容（如 switch 语句格式、异常处理方式等），可保持个人习惯，后续逐步补充。
- 模板成员的定义并入所属分区的接口单元 (`modules/<layer>/<Name>.cppm`)。
- 模块、分区与 GMF 头集合的约定见 [docs/architecture.md](docs/architecture.md#分层与模块)。

### 11. 自动格式化（VS Code / Prettier / clang-format）

格式化规则由仓库根目录下的配置文件统一管理，VS Code 打开本项目时通过 `.vscode/settings.json` 自动生效，保存时自动格式化（`editor.formatOnSave`）:

| 文件类型 | 工具 | 配置文件 |
| --- | --- | --- |
| C/C++（.cpp / .h / .hpp） | ms-vscode.cpptools（clang-format 后端） | `.clang-format` |
| JSON / Markdown / YAML | Prettier | `.prettierrc.json` / `.prettierignore` |

也可在命令行手动格式化 C++ 文件: `clang-format -i -style=file <文件>`

#### 11.1 clang-format 关键规则（.clang-format）

- 缩进: 4 空格，不使用 Tab
- 括号: 左括号与语句同行（K&R），但 `else` / `catch` 单独成行
- 访问修饰符: `public:` / `private:` 顶格
- 指针/引用: 靠类型（`QWidget* parent`、`const std::string& s`）
- 模板: `template<typename T>`（关键字后无空格）
- 控制语句: `if (x)`（关键字与左括号之间有空格）
- 构造函数初始化列表: 冒号独立行，初始化项逗号前导换行
- 行最大长度: 不限（保留现有长行，如 LOG_MODULE 调用）
- 短语句: `case 0: stmt; break;` 与 `if (x) return y;` 保持单行
- 头文件排序: 分组（引号内 / Qt / 标准库）保留，组内按字母序（**大小写敏感**）
- `case` 标签与 `switch` 同级；`#ifdef` 顶格；namespace 内容整体缩进 4
- 手排数据块（如 `src/core/DefaultConfigs.cpp` 中的嵌套 JSON 字面量）使用 `// clang-format off` / `// clang-format on` 注释保护，禁止重排

#### 11.2 Prettier 关键规则（.prettierrc.json）

- 缩进: 4 空格；`endOfLine: auto`（按文件现状保持 CRLF / LF）
- `printWidth: 100`；Markdown 使用 `proseWrap: never`（不重排长行段落）
- YAML 单独覆盖为 2 空格缩进（与现有 workflow 文件一致）
- 不参与格式化的目录: `doc/html/`、`build/`、`out/`、`venv/` 及 `CMakeUserPresets.json`（见 `.prettierignore`）

## 开发环境

- **Qt 版本**: 6.12.x
- **编译器**: MSVC / MinGW（支持 C++23 及以上）
- **Python 版本**: 3.9+
- **构建工具**: CMake

## 模块与分区约定（C++20 模块）

核心半边（Core / Event / EventModel / Module / Rule / Wave / Ble / Device / Net）使用 C++20 模块；**Ui 层保持常规头文件 + TU 形态**（见 `docs/architecture.md` 的「分层与模块」）。改动时按下面约定：

- **文件放哪**：接口单元 `modules/<层>/<Name>.cppm`，实现单元 `src/<层>/<Name>.cpp`，两者**必须都在** `dglab_modules` 的 `FILE_SET CXX_MODULES` 里，也**不能**再出现在普通源分组里（否则同一个 .cpp 被编两次 → `C7684`/`C7621`）。每层一个聚合单元 `modules/<层>/Dglab.<层>.cppm`，只写 `export import :<分区>;`。
- **命名**：模块 `Dglab.<层>`（首字母大写），分区 `<Name>` 与类同名；一个类一个分区。
- **GMF 头集合**：每层一份 `include/<层>/Dglab<层>Headers.hpp`，是**唯一来源**：模块单元、门面头、以及任何 `import` 该模块的编译单元都先 `#include` 它再 import。新增 Qt/标准库头加到这一份里，不要每个单元各抄一份。`python scripts/check_module_gmf.py` 会核对（已是构建依赖）。
- **要 export 什么**：接口单元里的顶层 `class` / `struct` / `enum` / `namespace` / 自由函数都要 `export`（Q_OBJECT 类用 `export class`，其余可包进 `export { … }`）；漏了会报「identifier not found」这类费解错误。
- **不要重复声明**：未迁移头里对模块类型的前置声明必须删掉——它会遮蔽 import 带来的实体（`C7756` / `use of undefined type`）。
- **宏 / 第三方 / Qt**：宏不随模块导出（`LOG_MODULE` 等仍靠 `core/DebugLog_macros.hpp` 这类零 include 的宏头）；三方与 Qt 头只放 GMF；门面头（内含 `import`）绝不能被 GMF include。
- **moc**：Q_OBJECT 分区用 `dglab_add_module_moc(dglab_modules modules/<层>/<Name>.cppm moc_<Name>.inc)`，实现单元末尾 `#include "moc_<Name>.inc"`。不要手工跑 moc。

细节与常见错误见 `docs/architecture.md` 的「C++20 模块」一节。
