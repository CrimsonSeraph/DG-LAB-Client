// Copyright (c) 2026 CrimsonSeraph(ltyy.leoyu@gmail.com)
// SPDX-License-Identifier: GPL-3.0-only

#pragma once

// Dglab.EventModel 的 GMF 头集合（唯一来源）：模块单元、门面头，以及任何
// import Dglab.EventModel 的编译单元都只 include 这一份，顺序是「先它，再 import」。
// 本模块只承载事件 schema（EventCompare / EventTrigger / EventOption / EventDefinition
// 与三个解析函数），类型很少，头集合也就只有 QJsonObject + 标准库的 string / vector。
// 它是独立模块而不是 Dglab.Event 的分区：Dglab.Module 的 PluginMeta 分区要用这些类型，
// 而 Dglab.Event 的实现单元又要 import Dglab.Module —— 同模块分区会成环。
#include <QJsonObject>

#include <string>
#include <vector>
