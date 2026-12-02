// Copyright (c) 2026 CrimsonSeraph(ltyy.leoyu@gmail.com)
// SPDX-License-Identifier: GPL-3.0-only

#pragma once

// Dglab.Core 的 GMF 头集合唯一来源，只有 include 段
// 任何 import Dglab.Core 的编译单元都要在本文件就位之后再 import
// 导出签名里用到 nlohmann::json，所以 <nlohmann/json.hpp> 也在这里
// 新增分区要用的 GMF 头加到这里，不要另抄一份集合
// 约定见 docs/architecture.md 的「模块与分区」
#include <nlohmann/json.hpp>

#include <QFile>
#include <QFutureWatcher>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonValue>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QObject>
#include <QString>
#include <QTimer>

#include <algorithm>
#include <atomic>
#include <chrono>
#include <concepts>
#include <cstddef>
#include <ctime>
#include <functional>
#include <map>
#include <memory>
#include <mutex>
#include <optional>
#include <ostream>
#include <set>
#include <sstream>
#include <stdexcept>
#include <string>
#include <thread>
#include <type_traits>
#include <unordered_map>
#include <utility>
#include <vector>
