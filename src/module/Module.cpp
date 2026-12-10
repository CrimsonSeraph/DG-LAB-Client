// Copyright (c) 2026 CrimsonSeraph(ltyy.leoyu@gmail.com)
// SPDX-License-Identifier: GPL-3.0-only

// Module 分区的实现单元（模块 Dglab.Module）
// 模块声明之后不再出现 #include，项目头、Qt 头与标准库头全部留在 GMF，末尾的 metaobject .inc 除外

module;

#include "core/DglabCoreHeaders.hpp"
#include "module/DglabModuleHeaders.hpp"

#include "core/DebugLog_macros.hpp"

#include <algorithm>
#include <cctype>

module Dglab.Module;

// 主模块实现单元对分区与其它模块没有隐式可见性
import Dglab.Core;
import :Module;

// 构造/析构（public）

Module::Module(const std::string& name, const std::vector<std::string>& channels)
    : name_(name)
    , channels_(channels) {
}

namespace {
    /// @brief 本地通道规范化（"A"/"a" -> "A"，无效返回空）
    /// @param channel 待归一的通道
    /// @return 大写通道名
    std::string normalize_channel_local(const std::string& channel) {
        std::string result = channel;
        size_t start = result.find_first_not_of(" \t");
        if (start == std::string::npos) return "";
        size_t end = result.find_last_not_of(" \t");
        result = result.substr(start, end - start + 1);
        std::transform(result.begin(), result.end(), result.begin(),
            [](unsigned char ch) { return static_cast<char>(std::toupper(ch)); });
        if (result == "A" || result == "B") return result;
        return "";
    }
} // namespace

bool Module::is_mounted_on_channel(const std::string& channel) const {
    std::string norm = normalize_channel_local(channel);
    for (const auto& ch : channels_) {
        if (ch == norm) {
            return true;
        }
    }
    return false;
}

// 公共接口实现（public）

void Module::mount_channel(const std::string& channel) {
    std::string norm = normalize_channel_local(channel);
    if (norm.empty()) {
        LOG_MODULE("Module", "mount_channel", LOG_WARN,
            "挂载通道被忽略，通道名无效: " << channel << "，模块: " << name_);
        return;
    }
    // 避免重复挂载
    for (const auto& ch : channels_) {
        if (ch == norm) {
            return;
        }
    }
    channels_.push_back(norm);
    LOG_MODULE("Module", "mount_channel", LOG_INFO, "模块已挂载通道: " << name_ << " <- " << norm);
}

void Module::unmount_channel(const std::string& channel) {
    std::string norm = normalize_channel_local(channel);
    channels_.erase(std::remove(channels_.begin(), channels_.end(), norm), channels_.end());
    LOG_MODULE("Module", "unmount_channel", LOG_DEBUG, "模块卸载通道: " << name_ << " <- " << norm);
}

int Module::get_min_period_ms() const {
    if (values_.empty()) {
        return query_period_to_ms(QueryPeriod::SECOND);
    }
    int min_period = query_period_to_ms(values_.front().get_query_period());
    for (const auto& value : values_) {
        // 取所有数值中最短的查询周期
        min_period = std::min(min_period, query_period_to_ms(value.get_query_period()));
    }
    return min_period;
}

void Module::add_value(const ModuleValue& value) {
    values_.push_back(value);
    LOG_MODULE("Module", "add_value", LOG_DEBUG,
        "模块注册数值: " << name_ << "/" << value.get_id() << "，查询周期: "
                         << query_period_to_text(value.get_query_period()));
}

void Module::set_all_values_period(QueryPeriod period) {
    for (auto& value : values_) {
        value.set_query_period(period);
    }
    LOG_MODULE("Module", "set_all_values_period", LOG_DEBUG,
        "模块整体调整查询周期: " << name_ << "，周期: " << query_period_to_text(period)
                                 << "，数值数量: " << values_.size());
}
