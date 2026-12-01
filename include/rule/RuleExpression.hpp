// Copyright (c) 2026 CrimsonSeraph(ltyy.leoyu@gmail.com)
// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include <string>

// 规则表达式求值（QJSEngine）。**单列成常规 TU 的原因**：把 <QJSEngine> 放进模块单元的 GMF
// 会让 MSVC 19.52 在 IFC 收尾阶段崩在 module/utilities.h（error C1001）；而 QJSEngine 的
// thread_local 实例也不适合放进模块 purview。这里保留普通头 + 常规 TU，规则模块只调用这个函数。
// 行为与原 Rule::evaluate_expression 内的实现完全一致（含「同一表达式只报一次错」由调用方处理）。

/// @brief 用 QJSEngine 求值一条规则表达式
/// @param expression 表达式文本
/// @param ok 输出：求值是否成功（失败时为 false）
/// @param error 输出：失败时的错误文本（成功时为空）
/// @return 求值结果的整数值（失败时为 0）
int evaluate_rule_expression(const std::string& expression, bool& ok, std::string& error);
