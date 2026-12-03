// Copyright (c) 2026 CrimsonSeraph(ltyy.leoyu@gmail.com)
// SPDX-License-Identifier: GPL-3.0-only

// Console 分区的接口单元
module;

#include "core/DglabCoreHeaders.hpp"

export module Dglab.Core:Console;

// Console - 控制台管理类（单例，Windows 平台支持）
export class Console {
public:
    // 单例
    /// @brief 获取单例实例
    /// @return 单例引用
    static Console& get_instance();

    // 公共接口
    /// @brief 创建控制台（Windows 上实际创建，其他平台返回 false）
    /// @return 成功返回 true
    bool create();

    /// @brief 销毁控制台（Windows 上释放，其他平台无操作）
    void destroy();

    /// @brief 检查控制台是否已创建
    /// @return 已创建返回 true
    inline bool is_created() const { return is_created_; }

    // 禁止拷贝
    Console(const Console&) = delete;
    Console& operator=(const Console&) = delete;

private:
    // 构造/析构（单例私有）
    Console();
    ~Console();

    bool is_created_ = false; ///< 控制台是否已创建

#ifdef _WIN32
    /// @brief Windows 平台实际创建调试控制台
    /// @return 成功返回 true
    bool create_debug_console();
#endif
};
