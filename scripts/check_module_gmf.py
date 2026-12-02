#!/usr/bin/env python3
# Copyright (c) 2026 CrimsonSeraph(ltyy.leoyu@gmail.com)
# SPDX-License-Identifier: GPL-3.0-only
"""校验 C++20 模块单元的 GMF 头集合约定。

规则（与 docs/build.md 的「GMF 头集合规则」一致）：
  1. 每个模块单元（modules/**/*.cppm 与 src/**/*.cpp 里属于 FILE_SET CXX_MODULES 的文件）
     都必须 include 自己模块的 GMF 头集合 include/<层>/Dglab<Layer>Headers.hpp；
  2. 单元里出现 import Dglab.X; 时，它的 GMF 必须同时 include X 的头集合
     （否则类型会在 BMI 与头文件之间被算成两个实体）；
  3. 门面头（含 import 的头）绝不能出现在任何模块单元的 GMF 里。

退出码：0 = 通过；1 = 有违规（逐条打印文件、缺失的头与原因）。
"""

import re
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent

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

# 模块名 → 单元所在目录前缀（用于判断「自己的模块」）
MODULE_DIRS = {
    "Dglab.Core": ("modules/core/",),
    "Dglab.Event": ("modules/event/",),
    "Dglab.EventModel": ("modules/eventmodel/",),
    "Dglab.Module": ("modules/module/",),
    "Dglab.Rule": ("modules/rule/",),
    "Dglab.Wave": ("modules/wave/",),
    "Dglab.Ble": ("modules/ble/",),
    "Dglab.Device": ("modules/device/",),
    "Dglab.Net": ("modules/net/",),
}

IMPORT_RE = re.compile(r"^\s*import\s+(Dglab\.[A-Za-z]+)\s*;", re.M)
PARTITION_IMPORT_RE = re.compile(r"^\s*import\s+:[A-Za-z]+\s*;", re.M)
INCLUDE_RE = re.compile(r"^\s*#include\s+[\"<]([^\">]+)[\">]", re.M)
MODULE_DECL_RE = re.compile(r"^\s*(?:export\s+)?module\s+Dglab\.([A-Za-z]+)", re.M)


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


def module_units():
    """列出属于 FILE_SET CXX_MODULES 的单元：modules/**/*.cppm 与已知的模块实现单元。"""
    units = sorted(ROOT.glob("modules/*/*.cppm"))
    impl = []
    for layer in ("core", "event", "eventmodel", "module", "rule", "wave", "ble", "device", "net"):
        for path in sorted((ROOT / "src" / layer).glob("*.cpp")):
            text = path.read_text(encoding="utf-8", errors="replace")
            if re.search(r"^\s*module\s+Dglab\.", text, re.M):
                impl.append(path)
    return units + impl


def rel(path):
    return path.relative_to(ROOT).as_posix()


def main() -> int:
    problems = []
    units = module_units()
    for path in units:
        text = path.read_text(encoding="utf-8", errors="replace")
        name = rel(path)
        decl = MODULE_DECL_RE.search(text)
        if decl is None:
            problems.append((name, "找不到 module Dglab.<层> 声明"))
            continue
        module = "Dglab." + decl.group(1)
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
    if problems:
        print("模块 GMF 约定检查失败：" )
        for name, why in problems:
            print("  " + name + "：" + why)
        print("共 " + str(len(problems)) + " 处违规。规则见 docs/build.md 的「GMF 头集合规则」。")
        return 1
    print("模块 GMF 约定检查通过：检查了 " + str(len(units)) + " 个模块单元")
    return 0


if __name__ == "__main__":
    sys.exit(main())