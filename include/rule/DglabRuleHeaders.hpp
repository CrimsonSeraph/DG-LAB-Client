// Copyright (c) 2026 CrimsonSeraph(ltyy.leoyu@gmail.com)
// SPDX-License-Identifier: GPL-3.0-only

#pragma once

// Dglab.Rule 的 GMF 头集合（唯一来源）：模块单元、门面头，以及任何 import Dglab.Rule
// 的编译单元都只 include 这一份，顺序是「先它，再 import」。
//
// 规则层是唯一在**接口**里暴露 nlohmann::json 的层（RuleGraph / RuleManager 的签名），
// 所以 <nlohmann/json.hpp> 必须在这份集合里——不在这里就会出现「头文件版本与 BMI 不一致」的
// 重复定义（与 Dglab.Core 同一条硬规则）。
// RuleManager 的声明里出现 std::shared_ptr<ConfigManager>（Dglab.Core），
// 所以本集合也带上 Core 的 GMF 头集合：消费方 import Dglab.Rule 时会间接 import Dglab.Core。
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
