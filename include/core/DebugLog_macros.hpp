// Copyright (c) 2026 CrimsonSeraph(ltyy.leoyu@gmail.com)
// SPDX-License-Identifier: GPL-3.0-only

#pragma once

// LOG_MODULE 宏的唯一出处，宏不随模块导出
// 未迁移的头/源文件经门面头 include/core/DebugLog.h 拿到它
// 模块实现单元在自己的 GMF 里 include 本文件
// 本文件无 #include，宏体用到的 std::ostringstream 由包含方准备
#define LOG_MODULE(module, method, level, ...)                                                                       \
    do {                                                                                                             \
        LogLevel moduleLevel = DebugLog::instance().get_log_level(module);                                           \
        bool shouldLog = DebugLog::instance().is_only_type_info() ? (level == moduleLevel) : (level >= moduleLevel); \
        if (shouldLog) {                                                                                             \
            std::ostringstream oss;                                                                                  \
            oss << __VA_ARGS__;                                                                                      \
            DebugLog::instance().log(module, method, level, oss.str());                                              \
        }                                                                                                            \
    } while (0)
