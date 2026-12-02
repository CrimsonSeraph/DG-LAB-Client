// Copyright (c) 2026 CrimsonSeraph(ltyy.leoyu@gmail.com)
// SPDX-License-Identifier: GPL-3.0-only

#pragma once

// 门面头：WaveLibrary 已迁到模块 Dglab.Wave（分区 :WaveLibrary）。
// include/ui/WaveBridge.h 与几个 .cpp/测试仍 #include "WaveLibrary.h"；
// 按硬规则先让 GMF 头集合就位，再 import 模块。
// 注意：本头文件永远不能被任何模块的 GMF include——GMF 里不允许出现 import。
#include "wave/DglabWaveHeaders.hpp"

import Dglab.Wave;
