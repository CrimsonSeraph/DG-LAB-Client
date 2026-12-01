// Copyright (c) 2026 CrimsonSeraph(ltyy.leoyu@gmail.com)
// SPDX-License-Identifier: GPL-3.0-only

#pragma once

// 门面头：EventMath 已迁到模块 Dglab.Event（分区 :EventMath）。
// include/ui/DeviceController.h 这类未迁移的头仍 #include "EventMath.h" 取类型；
// 按硬规则先让 GMF 头集合就位，再 import 模块。
// 注意：本头文件永远不能被任何模块的 GMF include——GMF 里不允许出现 import。
#include "event/DglabEventHeaders.hpp"

import Dglab.Event;
