// Copyright (c) 2026 CrimsonSeraph(ltyy.leoyu@gmail.com)
// SPDX-License-Identifier: GPL-3.0-only

#pragma once

// Dglab.Wave 的 GMF 头集合（唯一来源）：模块单元、门面头，以及任何 import Dglab.Wave
// 的编译单元都只 include 这一份，顺序是「先它，再 import」。
//
// 波形层在**接口**里暴露 nlohmann::json（Wave / WaveImportExport 的签名），所以它必须在集合里。
// 本层不依赖 Dglab.Module / Dglab.Rule / Dglab.EventModel：接口级零外部模块依赖，
// 只有实现单元（WaveLibrary.cpp）import Dglab.Core 取 AppConfig。
//
// miniz（<miniz.h>，C 头 + 宏）**不进**这份集合：只有实现单元 WaveImportExport.cpp 用它，
// 实现单元不产出 BMI，放它自己的 GMF 即可，不给消费方添负担。
#include <nlohmann/json.hpp>

#include <QByteArray>
#include <QObject>
#include <QString>
#include <QStringList>

#include <map>
#include <string>
#include <utility>
#include <vector>
