// Copyright (c) 2026 CrimsonSeraph(ltyy.leoyu@gmail.com)
// SPDX-License-Identifier: GPL-3.0-only

// Dglab.Core 的接口单元：只汇总本层分区，不写任何声明。
// 消费方 import Dglab.Core; 即可拿到本层已迁移的全部分区。
module;

#include "core/DglabCoreHeaders.hpp"

export module Dglab.Core;

export import :AppConfig;
export import :AppConfigUtils;
export import :ConfigManager;
export import :ConfigStructs;
export import :Console;
export import :DebugLog;
export import :DebugLogUtils;
export import :DefaultConfigs;
export import :LogExporter;
export import :MultiConfigManager;
export import :ProcessChecker;
export import :UpdateManager;
