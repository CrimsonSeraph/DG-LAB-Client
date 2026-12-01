// Copyright (c) 2026 CrimsonSeraph(ltyy.leoyu@gmail.com)
// SPDX-License-Identifier: GPL-3.0-only

// Dglab.Event 聚合单元：事件层的 6 个分区（纯函数、映射、互斥、引擎、运行期宿主）。
// 消费方按硬规则先 include "event/DglabEventHeaders.hpp" 再 import Dglab.Event。

module;

#include "event/DglabEventHeaders.hpp"

export module Dglab.Event;

// 事件 schema 已独立成模块 Dglab.EventModel：这里转发导出，import Dglab.Event 仍能拿到 schema
export import Dglab.EventModel;
export import :EventMapping;
export import :EventConflict;
export import :EventMath;
export import :EventEngine;
export import :EventRuntime;
