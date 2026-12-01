// Copyright (c) 2026 CrimsonSeraph(ltyy.leoyu@gmail.com)
// SPDX-License-Identifier: GPL-3.0-only

// 根分区：类型仍定义在 include/event/EventDefinition.h（全局模块），这里只把名字导出。
// 原因见 include/event/DglabEventHeaders.hpp 的注释：未迁移的 PluginMeta.h / DeviceValueBridge.h
// 按值持有这些类型，而 PluginMeta.h 会进入模块单元的 GMF（GMF 不允许 import）。
// EventDefinition.cpp 因此保持为常规 TU，仍由普通源分组编译。
module;

#include "event/DglabEventHeaders.hpp"

export module Dglab.Event:EventDefinition;

export using ::EventCompare;
export using ::EventTrigger;
export using ::EventOption;
export using ::EventDefinition;
export using ::event_compare_from_string;
export using ::parse_event_definition;
export using ::parse_event_definitions;
