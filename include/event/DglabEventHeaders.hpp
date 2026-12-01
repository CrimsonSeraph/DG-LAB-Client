// Copyright (c) 2026 CrimsonSeraph(ltyy.leoyu@gmail.com)
// SPDX-License-Identifier: GPL-3.0-only

#pragma once

// Dglab.Event 的 GMF 头集合（唯一来源）：模块单元的 global module fragment、
// 门面头，以及任何 import Dglab.Event 的编译单元都只 include 这一份，
// 顺序是「先它，再 import」——否则 Qt 类型会在 BMI 与头文件之间重复定义。
//
// EventDefinition 的类型定义留在 include/event/EventDefinition.h 里（全局模块），
// 因为未迁移的 include/plugin/PluginMeta.h 与 include/device/DeviceValueBridge.h 按值持有它，
// 而 PluginMeta.h 又会经 include/module/ModuleManager.h 进入模块单元的 GMF：
// GMF 里不允许出现 import，所以这一层不能做成「门面头 + import」，只能在这里 include 头文件。
#include "event/EventDefinition.h"

#include <QJsonObject>
#include <QObject>
#include <QString>
#include <QStringList>
#include <QTimer>

#include <cstddef>
#include <cstdint>
#include <deque>
#include <map>
#include <optional>
#include <set>
#include <string>
#include <utility>
#include <vector>
