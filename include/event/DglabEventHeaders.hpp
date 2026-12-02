// Copyright (c) 2026 CrimsonSeraph(ltyy.leoyu@gmail.com)
// SPDX-License-Identifier: GPL-3.0-only

#pragma once

// Dglab.Event 的 GMF 头集合唯一来源，只有 include 段
// 分区签名里用到 Dglab.EventModel 的 schema 类型，所以带上 EventModel 的头集合
// 消费方要两份头集合都就位，再 import Dglab.Event
// 约定见 docs/architecture.md 的「模块与分区」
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
