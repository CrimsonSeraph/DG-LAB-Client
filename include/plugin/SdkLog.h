// Copyright (c) 2026 CrimsonSeraph(ltyy.leoyu@gmail.com)
// SPDX-License-Identifier: GPL-3.0-only

#pragma once

// 插件 SDK 导出宏：与 PathFinder.h、PythonRunner.h 同一份守卫定义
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

// 上报级别：取值与 IPlugin.h 里 PluginLogLevel 的枚举序号一一对应，宿主按同一个整数映射：
// 0 -> PluginLogLevel::Debug -> LOG_DEBUG
// 1 -> PluginLogLevel::Info  -> LOG_INFO
// 2 -> PluginLogLevel::Warn  -> LOG_WARN
// 3 -> PluginLogLevel::Error -> LOG_ERROR
// 4 -> PluginLogLevel::None  -> LOG_NONE（SDK 自身不会上报该级别，留给宿主过滤）
#define DGLAB_SDK_LOG_DEBUG 0
#define DGLAB_SDK_LOG_INFO 1
#define DGLAB_SDK_LOG_WARN 2
#define DGLAB_SDK_LOG_ERROR 3
#define DGLAB_SDK_LOG_NONE 4

extern "C" {

/// @brief SDK 诊断回调类型
/// @param level 上报级别，取值见 DGLAB_SDK_LOG_*
/// @param function SDK 内的函数名（静态字符串，只在回调期间有效）
/// @param message 诊断信息（UTF-8，SDK 已截断到定长缓冲区，只在回调期间有效）
/// @param user 注册时传入的上下文指针，SDK 原样回传
typedef void (*DglabSdkLogCallback)(int level, const char* function, const char* message, void* user);

/// @brief 注册 SDK 诊断回调（宿主在日志系统就绪后调用；传空回调即注销）
/// @param callback 回调函数，可为空；未注册时 SDK 的诊断静默丢弃，行为与未加日志时完全一致
/// @param user 回调上下文指针，SDK 不解释也不释放
DGLAB_SDK_EXPORT void dglab_sdk_set_log_callback(DglabSdkLogCallback callback, void* user);

} // extern "C"

// SDK 内部上报入口：只在建立本动态库时可见，插件拿到的头文件里不存在该声明
#if defined(DGLAB_SDK_BUILD)

namespace dglab_sdk_internal {

    /// @brief 上报一条 SDK 诊断（未注册回调时静默丢弃；线程安全且不抛异常）
    /// @param level 上报级别，取值见 DGLAB_SDK_LOG_*
    /// @param function SDK 内的函数名（调用期静态字符串）
    /// @param message 诊断信息（UTF-8，可为空；超过定长上限时截断）
    void report_log(int level, const char* function, const char* message) noexcept;

} // namespace dglab_sdk_internal

#endif // DGLAB_SDK_BUILD
