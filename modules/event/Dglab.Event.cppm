// Copyright (c) 2026 CrimsonSeraph(ltyy.leoyu@gmail.com)
// SPDX-License-Identifier: GPL-3.0-only

// Dglab.Event 的聚合单元：事件层 5 个分区（纯函数、映射与互斥、引擎、运行期宿主）

module;

#include "event/DglabEventHeaders.hpp"

export module Dglab.Event;

// 事件 schema 已独立成模块 Dglab.EventModel：这里转发导出，import Dglab.Event 仍能拿到 schema
export import Dglab.EventModel;
export import :EventMapping;
export import :EventMath;
export import :EventEngine;
export import :EventRuntime;
