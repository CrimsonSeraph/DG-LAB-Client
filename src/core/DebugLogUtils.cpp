// Copyright (c) 2026 CrimsonSeraph(ltyy.leoyu@gmail.com)
// SPDX-License-Identifier: GPL-3.0-only

// DebugLogUtils 分区的实现单元：只承载 should_log_once 的线程局部去重表
// 该状态必须落在真正的 TU 里，接口单元只留声明
module;

#include "core/DglabCoreHeaders.hpp"

module Dglab.Core;

// 主模块实现单元对分区没有隐式可见性：自己的分区也要显式 import
import :DebugLogUtils;

namespace DebugLogUtil {

    /// @brief 同一去重键是否首次打点
    /// @param key 去重键
    /// @return 是否为该键首次打点
    bool should_log_once(const std::string& key) {
        static thread_local std::set<std::string> reported;
        constexpr std::size_t kMaxKeys = 64;
        if (reported.size() >= kMaxKeys) {
            return false;
        }
        return reported.insert(key).second;
    }

} // namespace DebugLogUtil
