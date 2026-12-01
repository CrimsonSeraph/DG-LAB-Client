// Copyright (c) 2026 CrimsonSeraph(ltyy.leoyu@gmail.com)
// SPDX-License-Identifier: GPL-3.0-only

// 本分区由原 include/core/DefaultConfigs.h 迁入模块；同名头文件已删除，模块单元只在这里出现。

module;

#include "core/DglabCoreHeaders.hpp"

export module Dglab.Core:DefaultConfigs;

// DefaultConfigs - 默认配置工厂命名空间
export namespace DefaultConfigs {

    /// @brief 根据配置名称获取对应的默认配置 JSON
    /// @param config_name 配置名称（"main" / "system" / "user" / 其他）
    /// @return 默认配置的 JSON 对象
    nlohmann::json get_default_config(const std::string& config_name);

} // namespace DefaultConfigs
