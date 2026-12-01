// Copyright (c) 2026 CrimsonSeraph(ltyy.leoyu@gmail.com)
// SPDX-License-Identifier: GPL-3.0-only

// DebugLogUtils 分区的实现单元：只承载 should_log_once 的线程局部去重表。
// 这份状态必须落在真正的 TU 里——放进接口单元会把 thread_local 实例化进每个 import 本模块
// 的编译单元，而 MSVC 不会为它们拉入 __tlregdtor，链接期会报 LNK2001。
module;

#include "core/DglabCoreHeaders.hpp"

module Dglab.Core:DebugLogUtils;

// 分区单元对接口分区没有隐式可见性，必须显式 import 自己的分区
import :DebugLogUtils;

namespace DebugLogUtil {

    bool should_log_once(const std::string& key) {
        static thread_local std::set<std::string> reported;
        constexpr std::size_t kMaxKeys = 64;
        if (reported.size() >= kMaxKeys) {
            return false;
        }
        return reported.insert(key).second;
    }

} // namespace DebugLogUtil
