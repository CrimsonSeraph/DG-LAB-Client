#!/usr/bin/env python3
# Copyright (c) 2026 CrimsonSeraph(ltyy.leoyu@gmail.com)
# SPDX-License-Identifier: GPL-3.0-only
"""校验 C++ 头文件与接口单元是否符合 CodingStyle.md 第 4、5、5.1、5.2 节。

检查范围（只查排版约定，不碰语义）：
  1. 头文件引入（第 4 节）：#include 的类别分组顺序、组内大小写敏感字母序、
     同一类别不留空行、不重复包含、模块单元的 include/import 位置与分区 import 顺序；
  2. 分区顺序（第 5 节）：public → public slots → protected → private → signals → private slots；
  3. 分区内成员顺序（第 5.1 节）与特殊成员位置（第 5.2 节）。

规范未定义的内容不判违规，只在结尾提示：公有分区里的常量、嵌套类型 / using 别名、
#if 条件块里的 include。

退出码：0 = 通过；1 = 有违规（逐条打印 文件:行号: 原因）。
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
SCAN_DIRS = ("include", "modules", "src", "plugins")
SOURCE_SUFFIXES = (".h", ".hpp", ".cpp", ".cppm")

# 第 5 节分区顺序：数值越小越靠前
PARTITION_ORDER = {
    "public": 0,
    "public slots": 1,
    "protected": 2,
    "protected slots": 3,
    "private": 4,
    "signals": 5,
    "private slots": 6,
}
PARTITION_CHAIN = "public → public slots → protected → private → signals → private slots"

# 第 4 节类别顺序：数值越小越靠前
CATEGORY_ORDER = {"gmf": 0, "project": 1, "third": 2, "qt": 3, "std": 4}
CATEGORY_NAME = {"gmf": "GMF 头集合", "project": "本项目其它头", "third": "第三方", "qt": "Qt", "std": "标准库"}

STD_HEADERS = frozenset(
    """
    algorithm array atomic bit bitset cassert cctype cerrno cfloat charconv chrono cinttypes
    climits clocale cmath codecvt compare complex concepts condition_variable coroutine csetjmp
    csignal cstdarg cstddef cstdint cstdio cstdlib cstring ctime cuchar cwchar cwctype deque
    exception execution expected filesystem flat_map fstream functional future generator
    initializer_list ios iosfwd iostream istream iterator latch limits list locale map mdspan
    memory mutex new numbers numeric optional ostream print queue random ranges ratio regex
    semaphore set shared_mutex source_location span spanstream sstream stack stacktrace stdexcept
    stop_token streambuf string string_view strstream system_error thread tuple type_traits
    typeindex typeinfo unordered_map unordered_set utility valarray variant vector version
    """.split()
)

THIRD_PARTY_PREFIXES = ("nlohmann/", "miniz.h", "qrcodegen.hpp", "UnityResolve.hpp", "windows.h", "sys/", "dlfcn.h")

# 非自包含的第三方头：它直接用 std::views / std::string_view 却没自己 include，
# 只能放在标准库组之后，因此豁免类别顺序（仍检查重复与组内字母序）。
INCLUDE_ORDER_EXCEPTIONS = {("src/plugin/UnitySDK.cpp", "UnityResolve.hpp")}

INCLUDE_RE = re.compile(r"^\s*#include\s+([<\"])([^>\"]+)[>\"]")
IMPORT_RE = re.compile(r"^\s*(?:export\s+)?import\s+([^;]+);")
LABEL_RE = re.compile(r"^\s*(public|protected|private)\s*:\s*$")
SLOT_LABEL_RE = re.compile(r"^\s*(public|protected|private)\s+(slots|Q_SLOTS)\s*:\s*$")
SIGNAL_LABEL_RE = re.compile(r"^\s*(signals|Q_SIGNALS)\s*:\s*$")
CLASS_RE = re.compile(r"^\s*(?:export\s+)?(class|struct)\s+([A-Za-z_]\w*)\s*[^;]*$")
MOC_RE = re.compile(r"^moc_.*\.inc$")

# 第 5.1 / 5.2 节：分区内成员类别顺序（数值越小越靠前）
# friend 恒为 -3（第 5.2 节：紧接 private: 之后第一行）；
# type / alias 与公有分区常量规范未定义，不参与排序。
MEMBER_RANK = {
    "public": {"ctor/dtor": 0, "static func": 1, "func": 2, "invokable": 2, "override": 2, "assign": 2, "var": 3, "static var": 3},
    "protected": {"ctor/dtor": 0, "override": 0, "assign": 1, "static func": 1, "func": 1, "invokable": 1, "var": 2, "static var": 2, "const": 2},
    "private": {"static var": 0, "const": 1, "ctor/dtor": 2, "static func": 2.5, "func": 3, "invokable": 3, "override": 3, "assign": 3, "var": 4},
}
SKIPPED_KINDS = {"type", "alias"}
FUNCTION_KINDS = {"func", "override", "invokable", "static func"}


def strip_code(text):
    """把注释与字符串/字符字面量替换成空格，保持行列位置不变。"""
    out = []
    i, state = 0, 0  # 0 代码 1 行注释 2 块注释 3 字符串 4 字符
    while i < len(text):
        ch = text[i]
        nxt = text[i + 1] if i + 1 < len(text) else ""
        if state == 0:
            if ch == "/" and nxt == "/":
                state, i = 1, i + 2
                out.append("  ")
                continue
            if ch == "/" and nxt == "*":
                state, i = 2, i + 2
                out.append("  ")
                continue
            if ch == '"':
                state, i = 3, i + 1
                out.append(" ")
                continue
            if ch == "'":
                state, i = 4, i + 1
                out.append(" ")
                continue
            out.append(ch)
            i += 1
            continue
        if state == 1:
            if ch == "\n":
                state = 0
                out.append("\n")
            else:
                out.append(" ")
            i += 1
            continue
        if state == 2:
            if ch == "*" and nxt == "/":
                state, i = 0, i + 2
                out.append("  ")
                continue
            out.append("\n" if ch == "\n" else " ")
            i += 1
            continue
        if ch == "\\":
            out.append("  ")
            i += 2
            continue
        if (state == 3 and ch == '"') or (state == 4 and ch == "'"):
            state = 0
            out.append(" ")
            i += 1
            continue
        out.append("\n" if ch == "\n" else " ")
        i += 1
    return "".join(out)


def strip_angle(text):
    """去掉成对的 <> 模板实参，便于判断声明里有没有顶层括号 / 等号。"""
    out, depth = [], 0
    for ch in text:
        if ch == "<":
            depth += 1
            continue
        if ch == ">":
            if depth:
                depth -= 1
                continue
        if depth == 0:
            out.append(ch)
    return "".join(out)


def body_brace(flat):
    """找函数体 / 初始化列表的左花括号：跳过形参默认值里的 {}（例如 channels = {}）。"""
    depth = 0
    for index, ch in enumerate(flat):
        if ch == "(":
            depth += 1
        elif ch == ")":
            depth = max(0, depth - 1)
        elif ch == "{" and depth == 0:
            return index
    return -1


def classify_member(text, class_name):
    """把一条成员声明归类：ctor/dtor、func、override、static func、const、var ……"""
    decl = " ".join(text.split())
    if decl.startswith("friend "):
        return "friend"
    if re.match(r"^(struct|class|enum|union)\b", decl):
        return "type"
    if re.match(r"^(using|typedef)\b", decl):
        return "alias"
    flat = strip_angle(decl)
    body = flat[:body_brace(flat)] if body_brace(flat) >= 0 else flat
    is_operator = re.search(r"\boperator\s*(=|[<>!+\-*/%^&|~]=?|\[\]|\(\)|new|delete|\"\")", decl) is not None
    assign_op = re.search(r"\boperator\s*=", decl) is not None
    paren = body.find("(")
    eq = body.find("=")
    looks_like_fn = (
        paren >= 0
        and (eq < 0 or eq > paren)
        and re.search(r"\)\s*(const\s*)?(override\s*)?(final\s*)?(noexcept\s*)?(&&\s*|&\s*)?(=\s*(default|delete|0)\s*)?[;]?$", body) is not None
    )
    if is_operator or looks_like_fn:
        if assign_op:
            return "assign"
        name = re.search(r"(~?[A-Za-z_]\w*)\s*\(", decl)
        if name and name.group(1).lstrip("~") == class_name:
            return "ctor/dtor"
        if re.search(r"\boverride\b", body):
            return "override"
        if body.strip().startswith("static "):
            return "static func"
        if decl.startswith("Q_INVOKABLE "):
            return "invokable"
        return "func"
    head = body.strip()
    # const 指向的指针成员不是常量成员（例如 const IOutputDevice* last_output_）
    if re.match(r"^(static\s+)?(inline\s+)?const\s", head) and re.search(r"\*\s*\w+\s*(=|;|\[)", head):
        return "var"
    if re.match(r"^(static\s+)?(inline\s+)?(constexpr|const)\b", head):
        return "const"
    if head.startswith("static "):
        return "static var"
    return "var"


class ClassInfo:
    def __init__(self, path, name, line):
        self.path = path
        self.name = name
        self.line = line
        self.order = []          # [(label, line)]
        self.members = {}        # label -> [(line, text, kind)]


def parse_classes(path, text):
    """解析文件里所有带访问分区的类 / 结构体。"""
    lines = strip_code(text).split("\n")
    classes = []
    depth = 0
    stack = []
    for index, line in enumerate(lines):
        lineno = index + 1
        trimmed = line.strip()
        depth_before = depth
        match = CLASS_RE.match(trimmed)
        if match and not re.search(r"\benum\s+class\b", trimmed):
            brace, semi = line.find("{"), line.find(";")
            if brace >= 0 and (semi < 0 or semi > brace):
                stack.append({"info": ClassInfo(path, match.group(2), lineno), "level": depth_before + 1, "label": None, "pending": None})
        current = stack[-1] if stack else None
        if current and depth_before == current["level"]:
            info = current["info"]
            label = None
            if SLOT_LABEL_RE.match(line):
                label = trimmed.rstrip(":").strip().replace("Q_SLOTS", "slots")
            elif SIGNAL_LABEL_RE.match(line):
                label = trimmed.rstrip(":").strip().replace("Q_SIGNALS", "signals")
            elif LABEL_RE.match(line):
                label = trimmed.rstrip(":").strip()
            label = " ".join(label.split()) if label else None
            is_brace = bool(re.match(r"^\}\s*;?$", trimmed)) or trimmed in ("{", "};") or trimmed.startswith("#")
            if label:
                current["label"] = label
                current["pending"] = None
                info.order.append((label, lineno))
                info.members.setdefault(label, [])
            elif current["label"] and trimmed and not is_brace and not re.match(
                r"^(Q_OBJECT|Q_GADGET|Q_PROPERTY|Q_DECLARE|Q_ENUM|Q_INTERFACES|Q_FLAG|Q_CLASSINFO)\b", trimmed
            ):
                if current["pending"]:
                    current["pending"][1] += " " + trimmed
                else:
                    current["pending"] = [lineno, trimmed]
                    info.members[current["label"]].append(current["pending"])
                if re.search(r"[;{}]\s*$", trimmed):
                    current["pending"] = None
        for ch in line:
            if ch == "{":
                depth += 1
            elif ch == "}":
                depth -= 1
                while stack and depth < stack[-1]["level"]:
                    info = stack.pop()["info"]
                    for label in info.members:
                        info.members[label] = [
                            (lineno_, classify_member(text_, info.name)) for lineno_, text_ in info.members[label]
                        ]
                    classes.append(info)
    return classes


def project_header_names():
    names = set()
    for folder in ("include", "src", "plugins"):
        base = ROOT / folder
        if not base.is_dir():
            continue
        for path in base.rglob("*"):
            if path.suffix in (".h", ".hpp"):
                names.add(path.name)
    names.add("AppVersion.h")  # 构建期由 CMake 生成
    return names


PROJECT_HEADERS = project_header_names()


def categorize(include_path):
    name = Path(include_path).name
    normalized = include_path.replace("\\", "/")
    if re.match(r"^Dglab\w*Headers\.hpp$", name):
        return "gmf"
    if any(normalized.startswith(prefix) for prefix in THIRD_PARTY_PREFIXES):
        return "third"
    if name in STD_HEADERS:
        return "std"
    if re.match(r"^Q[A-Z]", name) or re.match(r"^Qt[A-Z]", name) or normalized.startswith("Qt"):
        return "qt"
    if name in PROJECT_HEADERS:
        return "project"
    return None


def check_includes(path, text, problems, notes):
    relative = path.relative_to(ROOT).as_posix()
    lines = text.split("\n")
    entries = []
    group = 0
    last_line = -10
    if_depth = 0
    for index, line in enumerate(lines):
        trimmed = line.strip()
        if re.match(r"^#\s*(if|ifdef|ifndef)\b", trimmed):
            if_depth += 1
        match = INCLUDE_RE.match(line)
        if match:
            name = match.group(2)
            if not MOC_RE.match(Path(name).name):
                if entries and any(not x.strip() for x in lines[last_line + 1:index]):
                    group += 1
                category = categorize(name)
                if category is None:
                    notes.append(f"{relative}:{index + 1}: 无法归类的 include「{name}」，按第三方处理")
                    category = "third"
                entries.append({"line": index + 1, "name": name, "category": category, "group": group, "guarded": if_depth > 0})
            last_line = index
        if re.match(r"^#\s*endif\b", trimmed):
            if_depth = max(0, if_depth - 1)

    top = []
    for entry in entries:
        if top and entry["line"] - top[-1]["line"] > 50:
            break
        top.append(entry)
    plain = [entry for entry in top if not entry["guarded"]]
    relative_posix = path.relative_to(ROOT).as_posix()
    for previous, current in zip(plain, plain[1:]):
        if (relative_posix, current["name"]) in INCLUDE_ORDER_EXCEPTIONS:
            continue
        if CATEGORY_ORDER[current["category"]] < CATEGORY_ORDER[previous["category"]]:
            problems.append(
                f"{relative}:{current['line']}: 类别顺序错误：{CATEGORY_NAME[current['category']]}「{current['name']}」"
                f"排在{CATEGORY_NAME[previous['category']]}「{previous['name']}」之后"
            )
    groups = {}
    for entry in plain:
        groups.setdefault(entry["group"], []).append(entry)
    for key in sorted(groups):
        items = groups[key]
        names = {entry["category"] for entry in items}
        if len(names) > 1:
            problems.append(
                f"{relative}:{items[0]['line']}: 同一组内混了多个类别（" + "、".join(sorted(CATEGORY_NAME[x] for x in names)) + "），类别之间应空一行"
            )
        for previous, current in zip(items, items[1:]):
            if current["name"] < previous["name"]:
                problems.append(f"{relative}:{current['line']}: 组内未按字母序：「{previous['name']}」之后是「{current['name']}」")
    seen = {}
    for entry in top:
        if entry["name"] in seen:
            problems.append(f"{relative}:{entry['line']}: 重复包含「{entry['name']}」（首次出现在第 {seen[entry['name']]} 行）")
        else:
            seen[entry["name"]] = entry["line"]
    for entry in top:
        if entry["guarded"]:
            notes.append(f"{relative}:{entry['line']}: 条件块内的 include「{entry['name']}」不参与分组顺序检查")

    check_module_unit(relative, text, problems)


def check_module_unit(relative, text, problems):
    """模块单元：include 只能在全局模块片段里，import 只能在模块声明之后。"""
    lines = text.split("\n")
    module_decl = None
    gmf_start = None
    for index, line in enumerate(lines):
        if module_decl is None and re.match(r"^\s*(export\s+)?module\s+(Dglab\.|:)", line):
            module_decl = index
        if gmf_start is None and re.match(r"^\s*module\s*;\s*$", line):
            gmf_start = index
    if module_decl is None:
        return
    for index, line in enumerate(lines):
        match = INCLUDE_RE.match(line)
        if match and not MOC_RE.match(Path(match.group(2)).name):
            if index > module_decl:
                problems.append(f"{relative}:{index + 1}: include「{match.group(2)}」出现在模块声明之后，只能写在全局模块片段里")
            if gmf_start is not None and index < gmf_start:
                problems.append(f"{relative}:{index + 1}: include「{match.group(2)}」出现在全局模块片段（module;）之前")
        if index < module_decl and IMPORT_RE.match(line):
            problems.append(f"{relative}:{index + 1}: import 出现在模块声明之前")
    module_imports, partition_seen = [], False
    for index, line in enumerate(lines):
        match = IMPORT_RE.match(line)
        if not match or index < module_decl:
            continue
        name = match.group(1).strip()
        if name.startswith(":"):
            partition_seen = True
            continue
        if partition_seen:
            problems.append(f"{relative}:{index + 1}: 分区 import 之后又出现模块 import「{name}」，分区 import 应紧随模块 import 之后")
        module_imports.append((index + 1, name))
    for previous, current in zip(module_imports, module_imports[1:]):
        if current[1] < previous[1]:
            problems.append(f"{relative}:{current[0]}: import 未按字母序：「{previous[1]}」之后是「{current[1]}」")


def check_classes(path, text, problems, notes):
    relative = path.relative_to(path.parents[len(path.relative_to(ROOT).parts) - 1]).as_posix() if False else path.relative_to(ROOT).as_posix()
    for info in parse_classes(path, text):
        labels = [label for label, _ in info.order]
        for previous, current in zip(info.order, info.order[1:]):
            if PARTITION_ORDER[current[0]] < PARTITION_ORDER[previous[0]]:
                problems.append(
                    f"{relative}:{current[1]}: 类 {info.name} 的分区「{current[0]}:」排在「{previous[0]}:」之后，"
                    f"应为 {PARTITION_CHAIN}"
                )
        if "protected slots" in labels:
            notes.append(f"{relative}:{info.line}: 类 {info.name} 使用了 protected slots，规范未定义该分区内成员顺序")
        for label, line in info.order:
            members = info.members.get(label, [])
            ranks = MEMBER_RANK.get(label)
            for member_line, kind in members:
                if kind == "top":
                    continue
        for label, line in info.order:
            members = info.members.get(label, [])
            for member_line, kind in members:
                if kind == "invokable" and label != "public":
                    problems.append(f"{relative}:{member_line}: Q_INVOKABLE 方法应放在 public: 分区（第 5.2 节）")
                if label in ("signals", "public slots", "private slots", "protected slots") and kind not in FUNCTION_KINDS and kind not in ("type", "alias"):
                    problems.append(
                        f"{relative}:{member_line}: {label}: 分区只能声明函数，出现了一条 {kind} 成员"
                    )
            if not MEMBER_RANK.get(label):
                continue
            ranked = [(member_line, kind, MEMBER_RANK[label].get(kind)) for member_line, kind in members]
            ranked = [item for item in ranked if item[2] is not None and item[1] not in SKIPPED_KINDS]
            for previous, current in zip(ranked, ranked[1:]):
                if current[2] < previous[2]:
                    problems.append(
                        f"{relative}:{current[0]}: {label}: 分区内部顺序错误：{current[1]} 排在 {previous[1]}（第 {previous[0]} 行）之后"
                    )


def iter_sources():
    for folder in SCAN_DIRS:
        base = ROOT / folder
        if not base.is_dir():
            continue
        for path in sorted(base.rglob("*")):
            if path.suffix in SOURCE_SUFFIXES:
                yield path


def main(argv):
    targets = [Path(arg) for arg in argv] or list(iter_sources())
    problems, notes = [], []
    for path in targets:
        text = path.read_text(encoding="utf-8", errors="replace")
        if path.suffix in (".h", ".hpp", ".cpp", ".cppm"):
            check_includes(path, text, problems, notes)
        if path.suffix in (".h", ".hpp", ".cppm"):
            check_classes(path, text, problems, notes)
    for note in dict.fromkeys(notes):
        print(f"提示: {note}")
    for problem in dict.fromkeys(problems):
        print(f"违规: {problem}")
    print(f"\n检查 {len(targets)} 个文件：{len(dict.fromkeys(problems))} 处违规、{len(dict.fromkeys(notes))} 条提示")
    return 1 if problems else 0


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
