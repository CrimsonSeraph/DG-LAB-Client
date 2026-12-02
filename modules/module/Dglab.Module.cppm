// Copyright (c) 2026 CrimsonSeraph(ltyy.leoyu@gmail.com)
// SPDX-License-Identifier: GPL-3.0-only

// Dglab.Module：数值模块与插件宿主，4 个分区（Module / PluginMeta / DataListener / ModuleManager）
// ModuleValue 是永久桥接（普通头 + 常规 TU，随插件一起编译），不在此列
// 依赖方向：Dglab.Module → Dglab.EventModel，没有反向边
module;

#include "module/DglabModuleHeaders.hpp"

export module Dglab.Module;

export import :Module;
export import :PluginMeta;
export import :DataListener;
export import :ModuleManager;
