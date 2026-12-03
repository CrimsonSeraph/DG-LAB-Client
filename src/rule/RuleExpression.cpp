// Copyright (c) 2026 CrimsonSeraph(ltyy.leoyu@gmail.com)
// SPDX-License-Identifier: GPL-3.0-only

#include "rule/RuleExpression.hpp"

#include <QJSEngine>
#include <QJSValue>
#include <QString>

/// @brief 计算规则表达式
/// @param expression 规则表达式
/// @param ok 求值是否成功
/// @param error 失败原因
/// @return 表达式求值结果
int evaluate_rule_expression(const std::string& expression, bool& ok, std::string& error) {
    // 每个线程一个引擎：表达式求值廉价，但反复构造引擎代价高（与原实现一致）
    static thread_local QJSEngine engine;
    const QJSValue result = engine.evaluate(QString::fromStdString(expression));
    if (result.isError()) {
        ok = false;
        error = result.toString().toStdString();
        return 0;
    }
    ok = true;
    error.clear();
    return result.toInt();
}
