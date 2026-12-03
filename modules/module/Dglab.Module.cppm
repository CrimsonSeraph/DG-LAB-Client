// Copyright (c) 2026 CrimsonSeraph(ltyy.leoyu@gmail.com)
// SPDX-License-Identifier: GPL-3.0-only

// Dglab.Module：数值模块与插件宿主，4 个分区（Module / PluginMeta / DataListener / ModuleManager）
module;

#include "module/DglabModuleHeaders.hpp"

export module Dglab.Module;

export import :Module;
export import :PluginMeta;
export import :DataListener;
export import :ModuleManager;
