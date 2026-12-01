// Copyright (c) 2026 CrimsonSeraph(ltyy.leoyu@gmail.com)
// SPDX-License-Identifier: GPL-3.0-only

#include "event/EventRuleBridge.hpp"

#include "DebugLog.h"
#include "RuleManager.h"

std::vector<std::string> rule_cascade_enabled_events() {
    return RuleManager::instance().get_cascade_enabled_events();
}

void subscribe_rule_cascade_changed(QObject* owner, const std::function<void()>& on_changed) {
    QObject::connect(&RuleManager::instance(), &RuleManager::cascade_changed, owner,
        [on_changed]() { on_changed(); });
}
