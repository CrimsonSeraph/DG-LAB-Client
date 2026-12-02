// Copyright (c) 2026 CrimsonSeraph(ltyy.leoyu@gmail.com)
// SPDX-License-Identifier: GPL-3.0-only

#pragma once

// 门面头：Wave 已迁到模块 Dglab.Wave（分区 :Wave）。
// include/ui/WaveBridge.h 这类未迁移的头与若干测试仍 #include "Wave.h" 取类型；
// 按硬规则先让 GMF 头集合就位，再 import 模块。
// 注意：本头文件永远不能被任何模块的 GMF include——GMF 里不允许出现 import。
#include "wave/DglabWaveHeaders.hpp"

import Dglab.Wave;
