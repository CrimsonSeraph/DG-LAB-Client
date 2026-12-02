// Copyright (c) 2026 CrimsonSeraph(ltyy.leoyu@gmail.com)
// SPDX-License-Identifier: GPL-3.0-only

#pragma once

// 门面头：DebugLog / DebugLogUtil 在模块 Dglab.Core，LOG_MODULE 宏在 DebugLog_macros.hpp
// 顺序是「先 include GMF 头集合与宏头，再 import Dglab.Core」
// 包含本头的编译单元必须链接 dglab_modules
// 本头不可被模块的 GMF include，约定见 docs/architecture.md 的「模块与分区」
#include "DglabCoreHeaders.hpp"

#include "DebugLog_macros.hpp"

#include <sstream>

import Dglab.Core;
