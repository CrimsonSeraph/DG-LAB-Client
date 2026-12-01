// Copyright (c) 2026 CrimsonSeraph(ltyy.leoyu@gmail.com)
// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include <QObject>

#include <functional>
#include <string>
#include <vector>

// 规则层取数桥：EventRuntime 是模块分区（Dglab.Event:EventRuntime），它的 GMF 不能 include
// 含 import 的门面头，而 include/rule/RuleManager.h 现在是「头集合 + import Dglab.Core」的门面，
// 所以「读级联启用集合」与「订阅级联变更」两件事放到常规 TU（src/event/EventRuleBridge.cpp）。
// 规则层迁移后本桥应随之一并删除。

/// @brief 读取规则层当前启用的事件标识
/// @return 事件标识列表（"模块/事件"）
std::vector<std::string> rule_cascade_enabled_events();

/// @brief 订阅规则层级联变更
/// @param owner 连接生命周期归属对象
/// @param on_changed 变更回调
void subscribe_rule_cascade_changed(QObject* owner, const std::function<void()>& on_changed);
