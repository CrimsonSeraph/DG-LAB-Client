// Copyright (c) 2026 CrimsonSeraph(ltyy.leoyu@gmail.com)
// SPDX-License-Identifier: GPL-3.0-only

#pragma once

// Dglab.Wave 的 GMF 头集合唯一来源，只有 include 段
// 接口里暴露 nlohmann::json（Wave / WaveImportExport 签名），所以 <nlohmann/json.hpp> 在集合里
// 本层不依赖其它模块，只有实现单元 import Dglab.Core 取 AppConfig
// miniz 只在实现单元 WaveImportExport.cpp 用，不进本集合
// 约定见 docs/architecture.md 的「模块与分区」
#include <nlohmann/json.hpp>

#include <QByteArray>
#include <QObject>
#include <QString>
#include <QStringList>

#include <map>
#include <string>
#include <utility>
#include <vector>
