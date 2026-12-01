// Copyright (c) 2026 CrimsonSeraph(ltyy.leoyu@gmail.com)
// SPDX-License-Identifier: GPL-3.0-only

#pragma once

// 本文件是 Dglab.Core 的 GMF 头集合唯一来源，只有 include 段、不含任何 import。
//
// 为什么需要它：MSVC 会把模块单元 GMF 里 include 的头一起带进 BMI。任何 import Dglab.Core 的
// 编译单元，若在 import 之后才文本包含同一个头，同一份声明会被算成两个实体，报出
// QTextStream / QCborTag / std::_Stop_callback_base 这类「重定义」。
//
// 硬规则：任何 import Dglab.Core 的编译单元（含 Dglab.Core 自己的实现单元、含其它模块的单元）
// 都必须在本文件就位之后再 import；门面头 include/core/DebugLog.h 就是这么做的。
// 新增分区要用的 GMF 头请加到本文件，不要另抄一份集合。
#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonValue>
#include <QString>

#include <algorithm>
#include <cstddef>
#include <functional>
#include <map>
#include <mutex>
#include <ostream>
#include <set>
#include <string>
