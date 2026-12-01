// Copyright (c) 2026 CrimsonSeraph(ltyy.leoyu@gmail.com)
// SPDX-License-Identifier: GPL-3.0-only

// 接口单元的 GMF 只放 Qt / 标准库头；导出签名用到 QString，消费方也要能看见它
module;

#include "core/DglabCoreHeaders.hpp"

export module Dglab.Core:ProcessChecker;

export class ProcessChecker {
public:
    /// @brief 检查指定名称的进程是否在运行
    /// @param processName 进程名（Windows下可带 .exe 扩展名，Unix下通常不带）
    /// @param caseSensitive 是否区分大小写（默认：Windows不区分，Unix区分，但本函数统一提供参数，默认false即忽略大小写）
    /// @return true 如果存在匹配的进程
    static bool isRunning(const QString& processName, bool caseSensitive = false);
};
