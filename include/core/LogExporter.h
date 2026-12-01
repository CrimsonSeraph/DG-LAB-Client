// Copyright (c) 2026 CrimsonSeraph(ltyy.leoyu@gmail.com)
// SPDX-License-Identifier: GPL-3.0-only

#pragma once

// 门面头：LogExporter 已迁到模块 Dglab.Core，但未迁移的头文件 include/ui/LogBridge.h 仍然
// #include "LogExporter.h" 取它的类型；按硬规则先让 GMF 头集合就位，再 import 模块。
// 注意：本头文件永远不能被任何模块的 GMF include——GMF 里不允许出现 import。
#include "DglabCoreHeaders.hpp"

import Dglab.Core;
