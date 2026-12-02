// Copyright (c) 2026 CrimsonSeraph(ltyy.leoyu@gmail.com)
// SPDX-License-Identifier: GPL-3.0-only

#pragma once

// Dglab.Device 的 GMF 头集合唯一来源，只有 include 段，本模块只有一个分区（DeviceValueBridge）
// 声明里出现 BLE / Event / Module 三层的类型，三份头集合都要带上
// 方向约束：只允许 Device → 其它模块，没有模块的接口 import Dglab.Device
// 约定见 docs/architecture.md 的「模块与分区」
#include "ble/DglabBleHeaders.hpp"
#include "event/DglabEventHeaders.hpp"
#include "module/DglabModuleHeaders.hpp"

#include <QObject>

#include <string>
#include <vector>
