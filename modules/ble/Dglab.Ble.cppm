// Copyright (c) 2026 CrimsonSeraph(ltyy.leoyu@gmail.com)
// SPDX-License-Identifier: GPL-3.0-only

// Dglab.Ble：蓝牙直连层，8 个分区，其中 5 个是 Q_OBJECT
module;

#include "ble/DglabBleHeaders.hpp"

export module Dglab.Ble;

export import :CivetFrames;
export import :OpossumFrames;
export import :PawFrames;
export import :IOutputDevice;
export import :OpossumBleController;
export import :PawPrintsBleController;
export import :CivetBleController;
export import :BleDeviceManager;
