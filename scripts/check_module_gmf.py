#!/usr/bin/env python3
# Copyright (c) 2026 CrimsonSeraph(ltyy.leoyu@gmail.com)
# SPDX-License-Identifier: GPL-3.0-only
"""校验 C++20 模块单元的 GMF 头集合约定。

规则（与 docs/architecture.md「C++20 模块」一节的 GMF 头集合规则一致）：
  1. 每个模块单元都必须 include 自己模块的 GMF 头集合 include/<层>/Dglab<Layer>Headers.hpp；
  2. 单元里出现 import Dglab.X; 时，它的 GMF 必须同时 include X 的头集合
     （否则类型会在 BMI 与头文件之间被算成两个实体）；
  3. 门面头（含 import 的头）绝不能出现在任何模块单元的 GMF 里。

覆盖的单元有两类，缺一不可：
  - 接口单元：modules/**/*.cppm，由根 CMakeLists.txt 的 FILE_SET CXX_MODULES 列出；
  - 实现单元：src/**/*.cpp 里声明主模块实现单元 module Dglab.<层>; 的文件，
    在 CMakeLists.txt 里作为 dglab_modules 的普通源文件列出（FILE_SET 只收接口单元）。
两类单元都要检查，否则实现单元一搬出 FILE_SET，覆盖就会悄悄变窄。

退出码：0 = 通过；1 = 有违规（逐条打印文件、缺失的头与原因）。
"""

import re
import sys
from pathlib import Path

# Windows 控制台（cp1252 / cp936 等）打印中文会抛 UnicodeEncodeError，
# 三平台 CI 都跑这个脚本，这里统一把标准输出改成 UTF-8。
for _stream in (sys.stdout, sys.stderr):
    if hasattr(_stream, "reconfigure"):
        _stream.reconfigure(encoding="utf-8", errors="replace")

ROOT = Path(__file__).resolve().parent.parent
CMAKE_LISTS = ROOT / "CMakeLists.txt"

# 模块 → GMF 头集合（相对仓库根）
MODULE_HEADERS = {
    "Dglab.Core": "include/core/DglabCoreHeaders.hpp",
    "Dglab.Event": "include/event/DglabEventHeaders.hpp",
    "Dglab.EventModel": "include/event/DglabEventModelHeaders.hpp",
    "Dglab.Module": "include/module/DglabModuleHeaders.hpp",
    "Dglab.Rule": "include/rule/DglabRuleHeaders.hpp",
    "Dglab.Wave": "include/wave/DglabWaveHeaders.hpp",
    "Dglab.Ble": "include/ble/DglabBleHeaders.hpp",
    "Dglab.Device": "include/device/DglabDeviceHeaders.hpp",
    "Dglab.Net": "include/net/DglabNetHeaders.hpp",
}

# 门面头：内含 import，绝不能进 GMF
FACADE_HEADERS = [
    "include/core/DebugLog.h",
    "include/core/LogExporter.h",
    "include/core/UpdateManager.h",
    "include/rule/RuleGraph.h",
    "include/wave/Wave.h",
    "include/wave/WaveLibrary.h",
    "include/event/EventMath.h",
    "include/ble/IOutputDevice.h",
]

IMPORT_RE = re.compile(r"^\s*import\s+(Dglab\.[A-Za-z]+)\s*;", re.M)
INCLUDE_RE = re.compile(r"^\s*#include\s+[\"<]([^\">]+)[\">]", re.M)
# 接口单元 module Dglab.<层>; / module Dglab.<层>:<分区>; 与实现单元 module Dglab.<层>;
MODULE_DECL_RE = re.compile(r"^\s*(?:export\s+)?module\s+(Dglab\.\w+)\s*(?::\s*(\w+))?\s*;", re.M)


def resolve_includes(includes):
    """把项目头按一层层 include 递归展开（只看 include/ 下的头），用于判断集合是否被传递包含。"""
    seen = set(includes)
    pending = list(includes)
    while pending:
        name = pending.pop()
        candidate = ROOT / "include" / name
        if not candidate.is_file():
            continue
        for inner in INCLUDE_RE.findall(candidate.read_text(encoding="utf-8", errors="replace")):
            if inner not in seen:
                seen.add(inner)
                pending.append(inner)
    return seen


def cmake_module_sources():
    """从根 CMakeLists.txt 的 dglab_modules 定义区取两路清单：(接口单元, 实现单元)。"""
    lines = CMAKE_LISTS.read_text(encoding="utf-8", errors="replace").splitlines()
    try:
        start = next(i for i, l in enumerate(lines) if l.startswith("add_library(dglab_modules"))
    except StopIteration:
        raise SystemExit("CMakeLists.txt 里找不到 add_library(dglab_modules ...)")
    try:
        end = next(i for i in range(start, len(lines)) if lines[i].startswith("target_link_libraries(dglab_modules"))
    except StopIteration:
        raise SystemExit("CMakeLists.txt 里找不到 dglab_modules 的 target_link_libraries(...)")
    interface, impl = [], []
    for line in lines[start:end]:
        rel = line.strip()
        if rel.endswith(".cppm"):
            interface.append(rel)
        elif rel.endswith(".cpp"):
            impl.append(rel)
    return interface, impl


def implementation_units():
    """src/**/*.cpp 里声明主模块实现单元 module Dglab.<层>; 的文件（按声明判定，不依赖 CMake）。"""
    found = []
    for path in sorted(ROOT.glob("src/*/*.cpp")):
        text = path.read_text(encoding="utf-8", errors="replace")
        m = MODULE_DECL_RE.search(text)
        if m is None:
            continue   # 常规 TU（Ui 层、ModuleValue 等）不是模块单元
        found.append((path.relative_to(ROOT).as_posix(), m.group(1), m.group(2), text))
    return found


def interface_units():
    found = []
    for path in sorted(ROOT.glob("modules/*/*.cppm")):
        text = path.read_text(encoding="utf-8", errors="replace")
        m = MODULE_DECL_RE.search(text)
        if m is None:
            continue
        found.append((path.relative_to(ROOT).as_posix(), m.group(1), m.group(2), text))
    return found


def rel(path):
    return path.relative_to(ROOT).as_posix()


def main() -> int:
    problems = []
    iface = interface_units()
    impl = implementation_units()
    cmake_iface, cmake_impl = cmake_module_sources()

    # 覆盖守卫：源码里的单元必须都登记在 CMakeLists.txt（否则构建根本不编译它，
    # 而检查会悄悄少看一个单元）；反过来，CMake 里的每个单元也必须能在源码里找到。
    iface_names = {name for name, _, _, _ in iface}
    impl_names = {name for name, _, _, _ in impl}
    for name in sorted(iface_names - set(cmake_iface)):
        problems.append((name, "接口单元没有列进 FILE_SET CXX_MODULES"))
    for name in sorted(set(cmake_iface) - iface_names):
        problems.append((name, "FILE_SET CXX_MODULES 里的文件找不到 module Dglab. 声明（或已不存在）"))
    for name in sorted(impl_names - set(cmake_impl)):
        problems.append((name, "实现单元没有列进 dglab_modules 的普通源列表（构建不会编译它）"))
    for name in sorted(set(cmake_impl) - impl_names):
        problems.append((name, "列在 dglab_modules 的 .cpp 里找不到 module Dglab. 声明（应留在普通源列表之外）"))
    for name in sorted(set(cmake_iface) & impl_names):
        problems.append((name, "实现单元不能进 FILE_SET CXX_MODULES（CMake 要求该文件集只放接口单元）"))
    for name, module, partition, _ in impl:
        if partition is not None:
            problems.append((name, "实现单元必须是主模块实现单元 module " + module + ";，不能是分区实现单元"))

    for name, module, _, text in iface + impl:
        includes = set(INCLUDE_RE.findall(text))
        reachable = resolve_includes(includes)
        # 规则 1：自己的头集合
        own = MODULE_HEADERS.get(module)
        if own and not any(h.endswith(Path(own).name) for h in reachable):
            problems.append((name, "缺少自己模块的 GMF 头集合 " + own))
        # 规则 2：import 了的模块要带上它的头集合
        for imported in set(IMPORT_RE.findall(text)):
            header = MODULE_HEADERS.get(imported)
            if header and not any(h.endswith(Path(header).name) for h in reachable):
                problems.append((name, "import " + imported + " 但 GMF 缺少 " + header))
        # 规则 3：门面头不许进 GMF
        for inc in includes:
            for facade in FACADE_HEADERS:
                if inc.endswith(Path(facade).name):
                    problems.append((name, "GMF 里出现门面头 " + facade + "（门面头内含 import，不能进 GMF）"))

    units = len(iface) + len(impl)
    if problems:
        print("模块 GMF 约定检查失败：")
        for name, why in problems:
            print("  " + name + "：" + why)
        print("共 " + str(len(problems)) + " 处违规。规则见 docs/architecture.md「C++20 模块」一节的 GMF 头集合规则。")
        return 1
    print("模块 GMF 约定检查通过：检查了 " + str(units) + " 个模块单元"
          + "（接口单元 " + str(len(iface)) + " 个 + 主模块实现单元 " + str(len(impl)) + " 个）")
    return 0


if __name__ == "__main__":
    sys.exit(main())
