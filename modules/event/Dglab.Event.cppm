// Copyright (c) 2026 CrimsonSeraph(ltyy.leoyu@gmail.com)
// SPDX-License-Identifier: GPL-3.0-only

// Dglab.Event 聚合单元：事件层的 5 个分区（纯函数、映射与互斥、引擎、运行期宿主）。
// 消费方按硬规则先 include "event/DglabEventHeaders.hpp" 再 import Dglab.Event。

module;

#include "event/DglabEventHeaders.hpp"

export module Dglab.Event;

// 事件 schema 已独立成模块 Dglab.EventModel：这里转发导出，import Dglab.Event 仍能拿到 schema
// 分区单元对接口分区没有隐式可见性，用到的兄弟分区要显式 import
export import Dglab.EventModel;
export import :EventMapping;
export import :EventMath;
export import :EventEngine;
export import :EventRuntime;
