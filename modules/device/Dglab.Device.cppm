// Copyright (c) 2026 CrimsonSeraph(ltyy.leoyu@gmail.com)
// SPDX-License-Identifier: GPL-3.0-only

// Dglab.Device：设备数值桥。1 个分区（DeviceValueBridge，Q_OBJECT）。
// 依赖方向：Device → Ble / Event（+ EventModel 经 Event 转发）/ Module（ModuleValue 永久桥接）/ Core。
// 没有任何模块的接口 import Dglab.Device —— Ui 层在阶段 10 由实现单元 import。
module;

#include "device/DglabDeviceHeaders.hpp"

export module Dglab.Device;

export import :DeviceValueBridge;
