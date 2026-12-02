// Copyright (c) 2026 CrimsonSeraph(ltyy.leoyu@gmail.com)
// SPDX-License-Identifier: GPL-3.0-only

// Dglab.Ble：蓝牙直连层。8 个分区，其中 5 个是 Q_OBJECT
// （IOutputDevice / OpossumBleController / PawPrintsBleController / CivetBleController /
//   BleDeviceManager——后者的接口单元同时声明 CoyoteBleController 与 CoyoteBleDevice），
// 每个 Q_OBJECT 分区都用 dglab_add_module_moc 单独生成 metaobject。
// 依赖方向：接口级零外部模块依赖（Qt Bluetooth 在 GMF 头集合里）；实现单元 import Dglab.Core。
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
