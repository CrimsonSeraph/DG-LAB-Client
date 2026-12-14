// Copyright (c) 2026 CrimsonSeraph(ltyy.leoyu@gmail.com)
// SPDX-License-Identifier: GPL-3.0-only

#pragma once

// 插件 API 版本（三段语义版本）：主程序加载时按 major 相等且 minor 不小于要求判定，patch 忽略
// 破坏性变更递增 major，新增接口递增 minor，修复递增 patch
#define PLUGIN_API_VERSION "2.0.0"

#include "PluginVersion.h"

// PLUGIN_EXPORT - 动态库导出宏（统一跨平台符号导出）
#if defined(_WIN32)
// Windows：__declspec(dllexport)
#define PLUGIN_EXPORT __declspec(dllexport)
#elif defined(__GNUC__) || defined(__clang__)
// GCC / Clang（Linux/macOS/MinGW）：默认可见性导出
#define PLUGIN_EXPORT __attribute__((visibility("default")))
#else
#define PLUGIN_EXPORT
#endif

#ifdef PLUGIN_BUILD
// 构建插件动态库：类接口标记为导出（保证 vtable 随 DLL 导出）
#define PLUGIN_API PLUGIN_EXPORT
#else
// 宿主侧：接口仅用于声明，无需导入标记（宿主通过 QLibrary 解析导出函数）
#define PLUGIN_API
#endif
