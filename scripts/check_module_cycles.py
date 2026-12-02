#!/usr/bin/env python3
# Copyright (c) 2026 CrimsonSeraph(ltyy.leoyu@gmail.com)
# SPDX-License-Identifier: GPL-3.0-only
"""静态检查 C++20 模块的分区级循环依赖。

为什么需要它：CMake 的模块依赖图里，**一个分区名由接口单元与实现单元共同提供**。于是
    modules/ble/CoyoteBleController.cppm   import :BleDeviceManager;
    src/ble/BleDeviceManager.cpp           import :CoyoteBleController;
会各自指向对方的两个提供者，构成 3 节点的环。Visual Studio 生成器对这种环不报错（构建照过），
Ninja 生成器会直接失败：Circular dependency detected in the C++ module import graph。
因此把规则做成静态检查，进 CI，让两种生成器都挡得住。

建模（与 CMake 一致）：
  节点 = 提供者单元（接口 .cppm 与实现 .cpp 各算一个提供者；聚合单元 Dglab.<层>.cppm 单独一个节点）
  边   = import Dglab.X;        → 模块 X 的**全部**单元（聚合 + 各分区接口/实现）
         import Dglab.X:Y;      → 模块 X 中分区 Y 的全部提供者
         import :Y;             → 本模块中分区 Y 的全部提供者
检测到环 → 打印环上的单元、边与行号，非 0 退出。
"""

import re
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent

LAYER_MODULE = {
    "core": "Dglab.Core",
    "event": "Dglab.Event",
    "eventmodel": "Dglab.EventModel",
    "module": "Dglab.Module",
    "rule": "Dglab.Rule",
    "wave": "Dglab.Wave",
    "ble": "Dglab.Ble",
    "device": "Dglab.Device",
    "net": "Dglab.Net",
}

MODULE_DECL_RE = re.compile(r"^\s*(?:export\s+)?module\s+(Dglab\.\w+)(?::(\w+))?\s*;", re.M)
IMPORT_MODULE_RE = re.compile(r"^\s*(?:export\s+)?import\s+(Dglab\.\w+)\s*;", re.M)
IMPORT_PARTITION_QUALIFIED_RE = re.compile(r"^\s*(?:export\s+)?import\s+(Dglab\.\w+):(\w+)\s*;", re.M)
IMPORT_PARTITION_LOCAL_RE = re.compile(r"^\s*(?:export\s+)?import\s+:(\w+)\s*;", re.M)


def line_of(text, offset):
    return text.count("\n", 0, offset) + 1


def collect_units():
    """返回 [(相对路径, 模块名, 分区名或 None, 文本)]。"""
    units = []
    for path in sorted(ROOT.glob("modules/*/*.cppm")):
        text = path.read_text(encoding="utf-8", errors="replace")
        m = MODULE_DECL_RE.search(text)
        if m is None:
            continue
        units.append((path.relative_to(ROOT).as_posix(), m.group(1), m.group(2), text))
    for path in sorted(ROOT.glob("src/*/*.cpp")):
        text = path.read_text(encoding="utf-8", errors="replace")
        m = MODULE_DECL_RE.search(text)
        if m is None:
            continue   # 常规 TU（含 Ui 层与 ModuleValue 等未迁代码）不参与模块图
        units.append((path.relative_to(ROOT).as_posix(), m.group(1), m.group(2), text))
    return units


def build_graph(units):
    by_module = {}
    for idx, (name, module, partition, _) in enumerate(units):
        by_module.setdefault(module, []).append(idx)
    providers = {}   # (module, partition) -> [idx]
    for idx, (_, module, partition, _) in enumerate(units):
        providers.setdefault((module, partition), []).append(idx)
    edges = []       # (src_idx, dst_idx, 行号, 该 import 的原文)
    for idx, (name, module, _, text) in enumerate(units):
        for m in IMPORT_MODULE_RE.finditer(text):
            for dst in by_module.get(m.group(1), []):
                edges.append((idx, dst, line_of(text, m.start()), m.group(0).strip()))
        for m in IMPORT_PARTITION_QUALIFIED_RE.finditer(text):
            for dst in providers.get((m.group(1), m.group(2)), []):
                edges.append((idx, dst, line_of(text, m.start()), m.group(0).strip()))
        for m in IMPORT_PARTITION_LOCAL_RE.finditer(text):
            for dst in providers.get((module, m.group(1)), []):
                edges.append((idx, dst, line_of(text, m.start()), m.group(0).strip()))
    return edges


def find_cycle(units, edges):
    """Tarjan SCC，返回第一个大小 > 1 的连通分量（或自环）。"""
    adj = {i: [] for i in range(len(units))}
    for src, dst, _, _ in edges:
        adj[src].append(dst)
    index = {}
    low = {}
    on_stack = {}
    stack = []
    counter = [0]
    result = []

    def strongconnect(v):
        index[v] = low[v] = counter[0]
        counter[0] += 1
        stack.append(v)
        on_stack[v] = True
        for w in adj[v]:
            if w not in index:
                strongconnect(w)
                low[v] = min(low[v], low[w])
            elif on_stack.get(w):
                low[v] = min(low[v], index[w])
        if low[v] == index[v]:
            component = []
            while True:
                w = stack.pop()
                on_stack[w] = False
                component.append(w)
                if w == v:
                    break
            if len(component) > 1:
                result.append(component)

    sys.setrecursionlimit(10000)
    for v in range(len(units)):
        if v not in index:
            strongconnect(v)
    return result


def main() -> int:
    units = collect_units()
    edges = build_graph(units)
    cycles = find_cycle(units, edges)
    if not cycles:
        print("模块依赖图无环：检查了 " + str(len(units)) + " 个单元、" + str(len(edges)) + " 条 import 边")
        return 0
    print("模块依赖图存在循环依赖（CMake/Ninja 会因此失败）：")
    for component in cycles:
        members = set(component)
        print("  环上有 " + str(len(members)) + " 个单元：")
        for idx in component:
            print("    - " + units[idx][0])
        for src, dst, line, text in edges:
            if src in members and dst in members:
                print("      边：" + units[src][0] + ":" + str(line) + "  " + text + "  ->  " + units[dst][0])
        print("  解法：把具体类型从接口签名里挪到实现层（例如参数改成 QObject*，实现单元再 qobject_cast 还原），")
        print("        让 A.iface 不再依赖 B，也就不再与 B.impl -> A 成环。")
    return 1


if __name__ == "__main__":
    sys.exit(main())