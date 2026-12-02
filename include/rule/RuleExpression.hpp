// Copyright (c) 2026 CrimsonSeraph(ltyy.leoyu@gmail.com)
// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include <string>

// 规则表达式求值（QJSEngine），保留普通头 + 常规 TU，规则模块只调用这个函数
// 不进模块的原因见 docs/architecture.md 的「迁移遗留清单」

/// @brief 用 QJSEngine 求值一条规则表达式
/// @param expression 表达式文本
/// @param ok 输出：求值是否成功（失败时为 false）
/// @param error 输出：失败时的错误文本（成功时为空）
/// @return 求值结果的整数值（失败时为 0）
int evaluate_rule_expression(const std::string& expression, bool& ok, std::string& error);
