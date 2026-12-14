// Copyright (c) 2026 CrimsonSeraph(ltyy.leoyu@gmail.com)
// SPDX-License-Identifier: GPL-3.0-only

#pragma once

// 插件 SDK 导出宏：与 PathFinder.h、SdkLog.h 同一份守卫定义
#ifndef DGLAB_SDK_EXPORT
#if defined(_WIN32)
#if defined(DGLAB_SDK_BUILD)
#define DGLAB_SDK_EXPORT __declspec(dllexport)
#else
#define DGLAB_SDK_EXPORT __declspec(dllimport)
#endif
#elif defined(__GNUC__) || defined(__clang__)
#define DGLAB_SDK_EXPORT __attribute__((visibility("default")))
#else
#define DGLAB_SDK_EXPORT
#endif
#endif

#ifdef __cplusplus
extern "C" {
#endif

/// @brief 判断宿主版本是否满足所需版本：major 相等且 minor 不小于要求，patch 忽略
/// @param host 宿主版本，如 "2.3.1"
/// @param required 所需版本，如 "2.0.x"、"2.0"、"2.0.5"
/// @return 满足返回 1，格式非法或 major 不等返回 0
DGLAB_SDK_EXPORT int dglab_version_compatible(const char* host, const char* required);

/// @brief 判断本 SDK 版本是否满足所需版本
/// @param required 所需版本，如 "2.0.x"
/// @return 满足返回 1，其余返回 0
DGLAB_SDK_EXPORT int dglab_sdk_satisfies(const char* required);

#ifdef __cplusplus
}
#endif
