// Copyright (c) 2026 CrimsonSeraph(ltyy.leoyu@gmail.com)
// SPDX-License-Identifier: GPL-3.0-only

#pragma once

// Dglab.Rule 的 GMF 头集合唯一来源，只有 include 段
// 接口里暴露 nlohmann::json（RuleGraph / RuleManager 签名），所以 <nlohmann/json.hpp> 在集合里
// RuleManager 声明里出现 std::shared_ptr<ConfigManager>，所以带上 Core 的 GMF 头集合
// 约定见 docs/architecture.md 的「模块与分区」
#include "core/DglabCoreHeaders.hpp"

#include <nlohmann/json.hpp>

#include <QJsonObject>
#include <QObject>
#include <QString>
#include <QStringList>

#include <functional>
#include <map>
#include <memory>
#include <mutex>
#include <optional>
#include <regex>
#include <set>
#include <sstream>
#include <stdexcept>
#include <string>
#include <unordered_map>
#include <vector>
