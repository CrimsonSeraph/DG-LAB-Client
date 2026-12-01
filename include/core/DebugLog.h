// Copyright (c) 2026 CrimsonSeraph(ltyy.leoyu@gmail.com)
// SPDX-License-Identifier: GPL-3.0-only

#pragma once

// 门面头：DebugLog 与 DebugLogUtil 已迁到模块 Dglab.Core，但仍有 8 个未迁移的头文件与 35 个
// .cpp 靠 #include "DebugLog.h" 拿 DebugLog 类型与 LOG_MODULE 宏。宏不随模块导出，所以：
//   1) 先 include Dglab.Core 的 GMF 头集合（唯一来源，见该文件的说明——MSVC 要求先 include 再 import）；
//   2) 再 import 模块；
//   3) 最后 include 宏头拿 LOG_MODULE。
// 包含本头文件的编译单元因此必须链接 dglab_modules。
// 注意：本头文件永远不能被任何模块的 GMF include——GMF 里不允许出现 import。
#include <sstream>

#include "DglabCoreHeaders.hpp"

import Dglab.Core;

#include "DebugLog_macros.hpp"
