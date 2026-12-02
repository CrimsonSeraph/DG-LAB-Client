// Copyright (c) 2026 CrimsonSeraph(ltyy.leoyu@gmail.com)
// SPDX-License-Identifier: GPL-3.0-only

// Dglab.Rule：规则层，2 个分区（Rule / RuleManager，规则图的声明在后者里）
// 依赖方向：实现单元 → Dglab.Module（取数值变化与模块数值）
// 本模块接口不 import Dglab.Event / Dglab.EventModel
module;

#include "rule/DglabRuleHeaders.hpp"

export module Dglab.Rule;

export import :Rule;
export import :RuleManager;
