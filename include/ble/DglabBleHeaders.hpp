// Copyright (c) 2026 CrimsonSeraph(ltyy.leoyu@gmail.com)
// SPDX-License-Identifier: GPL-3.0-only

#pragma once

// Dglab.Ble 的 GMF 头集合唯一来源，只有 include 段
// 6 个 Q_OBJECT 分区的声明里直接出现 Qt Bluetooth 与 QBluetoothUuid 类型，消费方要用同一份头
// 本层不依赖其它模块，只有实现单元 import Dglab.Core
// 约定见 docs/architecture.md 的「模块与分区」
#include <QBluetoothDeviceDiscoveryAgent>
#include <QBluetoothDeviceInfo>
#include <QBluetoothUuid>
#include <QByteArray>
#include <QHash>
#include <QList>
#include <QLowEnergyCharacteristic>
#include <QLowEnergyController>
#include <QLowEnergyService>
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
