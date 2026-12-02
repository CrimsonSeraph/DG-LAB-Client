// Copyright (c) 2026 CrimsonSeraph(ltyy.leoyu@gmail.com)
// SPDX-License-Identifier: GPL-3.0-only

// Dglab.Ble：蓝牙直连层。9 个分区，其中 6 个是 Q_OBJECT
// （IOutputDevice / CoyoteBleController / OpossumBleController / PawPrintsBleController /
//   CivetBleController / BleDeviceManager），每个都用 dglab_add_module_moc 单独生成 metaobject。
// 依赖方向：接口级零外部模块依赖（Qt Bluetooth 在 GMF 头集合里）；实现单元 import Dglab.Core。
module;

#include "ble/DglabBleHeaders.hpp"

export module Dglab.Ble;

export import :CivetFrames;
export import :OpossumFrames;
export import :PawFrames;
export import :IOutputDevice;
export import :CoyoteBleController;
export import :OpossumBleController;
export import :PawPrintsBleController;
export import :CivetBleController;
export import :BleDeviceManager;
