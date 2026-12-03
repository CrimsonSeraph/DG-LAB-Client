// Copyright (c) 2026 CrimsonSeraph(ltyy.leoyu@gmail.com)
// SPDX-License-Identifier: GPL-3.0-only

#pragma once

// LOG_MODULE 宏的唯一出处，宏不随模块导出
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
