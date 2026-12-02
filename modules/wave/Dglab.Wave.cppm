// Copyright (c) 2026 CrimsonSeraph(ltyy.leoyu@gmail.com)
// SPDX-License-Identifier: GPL-3.0-only

// Dglab.Wave：波形层。5 个分区（Wave / TagCatalog / TagRule / WaveImportExport / WaveLibrary）。
// 依赖方向：接口级零外部模块依赖；只有实现单元 WaveLibrary.cpp import Dglab.Core（AppConfig）。
module;

#include "wave/DglabWaveHeaders.hpp"

export module Dglab.Wave;

export import :Wave;
export import :TagCatalog;
export import :TagRule;
export import :WaveImportExport;
export import :WaveLibrary;
