// Copyright (c) 2026 CrimsonSeraph(ltyy.leoyu@gmail.com)
// SPDX-License-Identifier: GPL-3.0-only

#pragma once

// Dglab.Event 的 GMF 头集合（唯一来源）：模块单元的 global module fragment、
// 门面头，以及任何 import Dglab.Event 的编译单元都只 include 这一份，
// 顺序是「先它，再 import」——否则 Qt 类型会在 BMI 与头文件之间重复定义。
//
// 事件 schema 已单独成模块 Dglab.EventModel（见 include/event/DglabEventModelHeaders.hpp）：
// Dglab.Event 的分区签名里用到这些类型，所以本头集合把 EventModel 的头集合一起带上，
// 消费方需要「两份头集合都就位，再 import Dglab.Event」。
#include "event/DglabEventModelHeaders.hpp"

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
