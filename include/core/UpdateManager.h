// Copyright (c) 2026 CrimsonSeraph(ltyy.leoyu@gmail.com)
// SPDX-License-Identifier: GPL-3.0-only

#pragma once

// 门面头：UpdateManager 已迁到模块 Dglab.Core（首个 Q_OBJECT 分区），但未迁移的头文件
// include/ui/UpdateBridge.h 与 main.cpp / src/ui/UpdateBridge.cpp 仍 #include "UpdateManager.h"
// 取它的类型；按硬规则先让 GMF 头集合就位，再 import 模块。
// 注意：本头文件永远不能被任何模块的 GMF include——GMF 里不允许出现 import。
#include "DglabCoreHeaders.hpp"

import Dglab.Core;
