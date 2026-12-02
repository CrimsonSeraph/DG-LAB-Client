// Copyright (c) 2026 CrimsonSeraph(ltyy.leoyu@gmail.com)
// SPDX-License-Identifier: GPL-3.0-only

#pragma once

// 门面头：IOutputDevice 已迁到模块 Dglab.Ble（分区 :IOutputDevice，Q_OBJECT 抽象接口）。
// tests/StubOutputDevice.h 这类未迁移的测试头仍 #include "IOutputDevice.h"；
// 按硬规则先让 GMF 头集合就位，再 import 模块。
// 注意：本头文件永远不能被任何模块的 GMF include——GMF 里不允许出现 import。
#include "ble/DglabBleHeaders.hpp"

import Dglab.Ble;
