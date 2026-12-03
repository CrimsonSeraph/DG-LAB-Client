// Copyright (c) 2026 CrimsonSeraph(ltyy.leoyu@gmail.com)
// SPDX-License-Identifier: GPL-3.0-only

// ConfigStructs 分区的接口单元，只放声明；实现单元见 src/core/ConfigStructs.cpp

module;

#include "core/DglabCoreHeaders.hpp"

export module Dglab.Core:ConfigStructs;

// ConfigTemplate - 通用配置模板结构体

export template<typename Tag>
struct ConfigTemplate {
    // 基础字段
    std::string name;
    int value;
    bool enabled;

    // 容器字段
    std::vector<std::string> items;
    std::map<std::string, int> settings;

    // 时间字段
    std::chrono::seconds timeout;
    std::chrono::milliseconds interval;

    // 可选字段
    std::optional<std::string> description;
    std::optional<int> max_count;

    /// @brief JSON 序列化
    /// @param j 目标 JSON 对象
    /// @param config 待序列化配置
    inline static void to_json(nlohmann::json& j, const ConfigTemplate& config) {
        j = nlohmann::json{
            {"name", config.name},
            {"value", config.value},
            {"enabled", config.enabled},
            {"items", config.items},
            {"settings", config.settings},
            {"timeout", config.timeout.count()},
            {"interval", config.interval.count()}};

        if (config.description.has_value()) {
            j["description"] = config.description.value();
        }
        if (config.max_count.has_value()) {
            j["max_count"] = config.max_count.value();
        }
    }

    /// @brief JSON 反序列化
    /// @param j 源 JSON 对象
    /// @param config 待填充配置
    inline static void from_json(const nlohmann::json& j, ConfigTemplate& config) {
        j.at("name").get_to(config.name);
        j.at("value").get_to(config.value);
        j.at("enabled").get_to(config.enabled);
        j.at("items").get_to(config.items);
        j.at("settings").get_to(config.settings);

        config.timeout = std::chrono::seconds(j.value("timeout", 30));
        config.interval = std::chrono::milliseconds(j.value("interval", 1000));

        if (j.contains("description")) {
            config.description = j["description"].get<std::string>();
        }
        if (j.contains("max_count")) {
            config.max_count = j["max_count"].get<int>();
        }
    }

    /// @brief 配置验证
    /// @return 配置有效返回 true
    inline bool validate() const {
        return !name.empty() && value >= 0;
    }
};

// MainConfig - 主配置结构体

export struct MainConfig {
    std::string app_name_;
    std::string app_version_;
    bool debug_mode_ = false;
    int console_level_ = -1;
    bool is_only_type_info_ = false;
    int ui_log_level_ = -1;
    std::string python_path_;

    // 静态方法
    /// @brief 主配置转 JSON
    /// @param j 目标 JSON 对象
    /// @param config 主配置
    static void to_json(nlohmann::json& j, const MainConfig& config);
    /// @brief 从 JSON 载入主配置
    /// @param j 源 JSON 对象
    /// @param config 待填充配置
    static void from_json(const nlohmann::json& j, MainConfig& config);
    /// @brief 校验主配置
    /// @return 配置有效返回 true
    bool validate() const;
};

// SystemConfig - 系统配置结构体

export struct SystemConfig {
    int websocket_port_ = 9999;

    // 静态方法
    /// @brief 系统配置转 JSON
    /// @param j 目标 JSON 对象
    /// @param config 系统配置
    static void to_json(nlohmann::json& j, const SystemConfig& config);
    /// @brief 从 JSON 载入系统配置
    /// @param j 源 JSON 对象
    /// @param config 待填充配置
    static void from_json(const nlohmann::json& j, SystemConfig& config);
    /// @brief 校验系统配置
    /// @return 配置有效返回 true
    bool validate() const;
};

// UserConfig - 用户配置结构体

export struct UserConfig {
    std::string theme_ = "light";
    int ui_font_size_ = 16;

    // 静态方法
    /// @brief 用户配置转 JSON
    /// @param j 目标 JSON 对象
    /// @param config 用户配置
    static void to_json(nlohmann::json& j, const UserConfig& config);
    /// @brief 从 JSON 载入用户配置
    /// @param j 源 JSON 对象
    /// @param config 待填充配置
    static void from_json(const nlohmann::json& j, UserConfig& config);
    /// @brief 校验用户配置
    /// @return 配置有效返回 true
    bool validate() const;
};
