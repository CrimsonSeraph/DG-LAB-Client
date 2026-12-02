// Copyright (c) 2026 CrimsonSeraph(ltyy.leoyu@gmail.com)
// SPDX-License-Identifier: GPL-3.0-only

#pragma once

// 门面头：UpdateManager 在模块 Dglab.Core（分区 :UpdateManager，Q_OBJECT）
// 未迁移头 include/ui/UpdateBridge.h 与 main.cpp / src/ui/UpdateBridge.cpp 仍 include 本头取类型
// 先让 GMF 头集合就位再 import；本头不可被模块的 GMF include
#include "DglabCoreHeaders.hpp"

import Dglab.Core;
