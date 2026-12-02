// Copyright (c) 2026 CrimsonSeraph(ltyy.leoyu@gmail.com)
// SPDX-License-Identifier: GPL-3.0-only

#pragma once

// Dglab.Ble 的 GMF 头集合（唯一来源）：模块单元、门面头，以及任何 import Dglab.Ble
// 的编译单元都只 include 这一份，顺序是「先它，再 import」。
//
// Qt Bluetooth 必须在这里：6 个 Q_OBJECT 分区的**声明**里直接出现
// QLowEnergyController / QLowEnergyService / QLowEnergyCharacteristic / QBluetoothDeviceInfo /
// QBluetoothUuid，消费方也要同一份头（否则类型在 BMI 与头文件之间被算成两个实体）。
// 本层不依赖 Dglab.Module / Dglab.Rule / Dglab.EventModel / Dglab.Wave：
// 接口级零外部模块依赖，只有实现单元 import Dglab.Core（DebugLog / AppConfig）。
#include <QBluetoothDeviceDiscoveryAgent>
#include <QBluetoothDeviceInfo>
#include <QBluetoothUuid>
#include <QLowEnergyCharacteristic>
#include <QLowEnergyController>
#include <QLowEnergyService>
#include <QByteArray>
#include <QHash>
#include <QList>
#include <QObject>
#include <QString>
#include <QStringList>
#include <QTimer>
#include <QVariantList>
#include <QVariantMap>
#include <QtGlobal>

#include <algorithm>
#include <limits>
#include <memory>
