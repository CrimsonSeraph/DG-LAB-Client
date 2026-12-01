// Copyright (c) 2026 CrimsonSeraph(ltyy.leoyu@gmail.com)
// SPDX-License-Identifier: GPL-3.0-only

// Dglab.Rule：规则层。3 个分区（Rule / RuleGraph / RuleManager）。
// 依赖方向：Dglab.Rule → Dglab.Module（只在实现单元，取数值变化与模块数值）；
// 本模块接口不 import Dglab.Event / Dglab.EventModel——规则层没有任何事件 schema 类型。
module;

#include "rule/DglabRuleHeaders.hpp"

export module Dglab.Rule;

export import :Rule;
export import :RuleGraph;
export import :RuleManager;
