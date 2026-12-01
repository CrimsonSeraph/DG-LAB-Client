// Copyright (c) 2026 CrimsonSeraph(ltyy.leoyu@gmail.com)
// SPDX-License-Identifier: GPL-3.0-only

// Dglab.EventModel：事件 schema 模块。单独成模块（而不是 Dglab.Event 的分区）是为了断开
// 「Dglab.Module 的 PluginMeta 需要 EventDefinition」与「Dglab.Event 的实现单元需要
// Dglab.Module」之间的代码环：两边都只依赖 Dglab.EventModel，接口层没有反向边。
// 单分区也保留聚合单元，与其它 9 个模块形状一致（分区命名、import 语句都统一）。
module;

#include "event/DglabEventModelHeaders.hpp"

export module Dglab.EventModel;

export import :EventDefinition;
