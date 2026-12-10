// Copyright (c) 2026 CrimsonSeraph(ltyy.leoyu@gmail.com)
// SPDX-License-Identifier: GPL-3.0-only

#pragma once

// Dglab.Device 的 GMF 头集合唯一来源，只有 include 段
// 方向约束：只允许 Device → 其它模块；Ui 层 DeviceController 作为常规 TU
// 可以 import Dglab.Device 使用输出安全策略，模块接口不反向 import Dglab.Device
#include "ble/DglabBleHeaders.hpp"
#include "event/DglabEventHeaders.hpp"
#include "module/DglabModuleHeaders.hpp"

#include <QObject>

#include <array>
#include <cstdint>
#include <map>
#include <string>
#include <utility>
#include <vector>
