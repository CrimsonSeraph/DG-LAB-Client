// Copyright (c) 2026 CrimsonSeraph(ltyy.leoyu@gmail.com)
// SPDX-License-Identifier: GPL-3.0-only

// Dglab.EventModel：事件 schema 模块，单分区
// 依赖约束：Dglab.Module 与 Dglab.Event 的接口层只依赖本模块，彼此没有反向边
// 单分区也保留聚合单元，与其它模块形状一致
module;

#include "event/DglabEventModelHeaders.hpp"

export module Dglab.EventModel;

export import :EventDefinition;
