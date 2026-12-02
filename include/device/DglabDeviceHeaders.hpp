// Copyright (c) 2026 CrimsonSeraph(ltyy.leoyu@gmail.com)
// SPDX-License-Identifier: GPL-3.0-only

#pragma once

// Dglab.Device 的 GMF 头集合（唯一来源）。Dglab.Device 只有一个分区（DeviceValueBridge）。
//
// 声明里直接出现别的模块的类型，所以两份头集合都要带上：
//   ble/DglabBleHeaders.hpp          —— PawPrintsBleController / CivetBleController（设备信号来源）
//   event/DglabEventHeaders.hpp      —— EventRuntime* 与（经其转发导出的）EventDefinition
//   module/DglabModuleHeaders.hpp    —— ModuleValue（永久桥接）与 ModuleManager 的类型；实现单元 import Dglab.Module
// 方向：只允许 Device → 其它模块；没有模块的接口 import Dglab.Device（Ui 层在阶段 10 由实现单元 import）。
#include "ble/DglabBleHeaders.hpp"
#include "event/DglabEventHeaders.hpp"
#include "module/DglabModuleHeaders.hpp"

#include <QObject>

#include <string>
#include <vector>
