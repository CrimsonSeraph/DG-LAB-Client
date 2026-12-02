// Copyright (c) 2026 CrimsonSeraph(ltyy.leoyu@gmail.com)
// SPDX-License-Identifier: GPL-3.0-only

#pragma once

// 门面头：IOutputDevice 在模块 Dglab.Ble（分区 :IOutputDevice，Q_OBJECT 抽象接口）
// 未迁移的测试头 tests/StubOutputDevice.h 仍 include 本头
// 先让 GMF 头集合就位再 import；本头不可被模块的 GMF include
#include "ble/DglabBleHeaders.hpp"

import Dglab.Ble;
