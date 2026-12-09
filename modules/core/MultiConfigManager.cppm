// Copyright (c) 2026 CrimsonSeraph(ltyy.leoyu@gmail.com)
// SPDX-License-Identifier: GPL-3.0-only

// MultiConfigManager 分区的接口单元，只放声明；实现单元见 src/core/MultiConfigManager.cpp

module;

#include "core/DglabCoreHeaders.hpp"

#include "core/DebugLog_macros.hpp"

export module Dglab.Core:MultiConfigManager;

import :ConfigManager;
import :DebugLog;
import :DebugLogUtils;

// MultiConfigManager - 多配置管理器（单例）
export class MultiConfigManager {
public:
    /// @brief 析构函数（保存所有配置并停止监控线程）
    ~MultiConfigManager();
    // 单例
    /// @brief 获取全局唯一实例
    /// @return 单例引用
    static MultiConfigManager& instance() {
        static MultiConfigManager instance;
        return instance;
    }
    /// @brief 注册配置文件（延迟加载）
    /// @param name 配置名称（唯一标识）
    /// @param file_path 文件路径
    /// @param auto_reload 是否自动热重载
    void register_config(const std::string& name,
        const std::string& file_path,
        bool auto_reload = false);
    /// @brief 获取指定名称的配置管理器
    /// @param name 配置名称
    /// @return 配置管理器指针（若未注册则抛出异常）
    std::shared_ptr<ConfigManager> get_config(const std::string& name);
    /// @brief 获取配置值（按优先级合并，返回最高优先级的有效值）
    /// @tparam T 值类型
    /// @param key_path 键路径
    /// @return 值的 optional，若不存在则 nullopt
    template<typename T>
    std::optional<T> get(const std::string& key_path) const;
    /// @brief 获取配置值（不加锁，需外部同步）
    /// @param key_path 配置键路径
    /// @return 配置值；不存在时为空
    template<typename T>
    std::optional<T> get_unsafe(const std::string& key_path) const;
    /// @brief 获取指定配置名称中的值
    /// @tparam T 值类型
    /// @param key_path 键路径
    /// @param key_name 配置名称
    /// @return 配置值；不存在时为空
    template<typename T>
    std::optional<T> get_with_name(const std::string& key_path, const std::string& key_name) const;
    /// @brief 获取指定配置名称中的值（不加锁）
    /// @param key_path 配置键路径
    /// @param key_name 配置名称
    /// @return 配置值；不存在时为空
    template<typename T>
    std::optional<T> get_with_name_unsafe(const std::string& key_path, const std::string& key_name) const;
    /// @brief 设置配置值到指定优先级的配置管理器
    /// @tparam T 值类型
    /// @param key_path 键路径
    /// @param value 值
    /// @param target_priority 目标优先级，-1 表示最高优先级
    /// @return 成功返回 true
    template<typename T>
    bool set_with_priority(const std::string& key_path,
        const T& value, int target_priority = -1);
    /// @brief 设置配置值到指定优先级的配置管理器（不加锁）
    template<typename T>
    bool set_with_priority_unsafe(const std::string& key_path,
        const T& value, int target_priority);
    /// @brief 设置配置值到指定名称的配置管理器
    /// @tparam T 值类型
    /// @param key_path 键路径
    /// @param value 值
    /// @param key_name 配置名称
    template<typename T>
    bool set_with_name(const std::string& key_path,
        const T& value, const std::string& key_name);
    /// @brief 设置配置值到指定名称的配置管理器（不加锁）
    template<typename T>
    bool set_with_name_unsafe(const std::string& key_path,
        const T& value, const std::string& key_name);
    // 批量操作
    /// @brief 加载所有已注册的配置
    /// @return 全部成功返回 true，若有失败或优先级冲突返回 false
    bool load_all();
    /// @brief 保存所有配置到文件
    /// @return 全部成功返回 true
    bool save_all();
    /// @brief 重新加载指定配置
    /// @param name 配置名称
    /// @return 成功返回 true
    bool reload(const std::string& name);
    // 热重载
    /// @brief 启用/禁用文件热重载（监控文件变化自动重载）
    /// @param enabled 启用热重载
    void enable_hot_reload(bool enabled);
    // 查询
    /// @brief 获取所有已注册配置名称
    /// @return 配置名称列表
    std::vector<std::string> get_config_names() const;
    /// @brief 获取按优先级排序的配置管理器列表（加锁）
    /// @return 配置管理器列表
    std::vector<std::shared_ptr<ConfigManager>> get_sorted_configs() const;
    /// @brief 获取按优先级排序的配置管理器列表（不加锁，需外部同步）
    /// @return 配置管理器列表
    std::vector<std::shared_ptr<ConfigManager>> get_sorted_configs_unsafe() const;
    // 优先级冲突检查
    /// @brief 检查是否存在优先级冲突（加锁）
    /// @param error_msg 输出冲突详情
    /// @return 存在冲突返回 true
    bool has_priority_conflict(std::string& error_msg) const;
    /// @brief 检查是否存在优先级冲突（不加锁）
    /// @param error_msg 冲突描述输出
    /// @return 存在冲突返回 true
    bool has_priority_conflict_unsafe(std::string& error_msg) const;
    // 辅助访问
    /// @brief 获取注册表互斥锁（用于高级同步）
    /// @return 互斥锁引用
    inline std::mutex& get_registry_mutex() { return registry_mutex_; }

private:
    // 友元声明（允许 unique_ptr 删除）
    friend struct std::default_delete<MultiConfigManager>;

    struct ConfigInfo {
        std::string file_path;
        std::shared_ptr<ConfigManager> manager;
        bool auto_reload;
        std::time_t last_mod_time;
        int priority = 0;
    };
    // 禁止外部构造（单例）
    MultiConfigManager() = default;
    /// @brief 启动文件监控线程
    void start_file_watcher();
    /// @brief 停止文件监控线程
    void stop_file_watcher();
    /// @brief 文件监控循环
    void file_watcher_loop();
    /// @brief 获取文件修改时间
    /// @param path 文件路径
    /// @return 修改时间戳
    std::time_t get_file_mod_time(const std::string& path) const;
    std::unordered_map<std::string, ConfigInfo> config_registry_;              ///< 配置注册表
    mutable std::mutex registry_mutex_;                                        ///< 注册表互斥锁
    bool hot_reload_enabled_ = false;                                          ///< 热重载开关
    mutable std::vector<std::shared_ptr<ConfigManager>> sorted_configs_cache_; ///< 排序缓存
    mutable bool cache_dirty_ = true;                                          ///< 缓存是否失效
    std::thread file_watcher_thread_;                                          ///< 文件监控线程
    std::atomic<bool> running_{false};                                         ///< 监控线程运行标志
};


// 模板方法实现

template<typename T>
inline std::optional<T> MultiConfigManager::get(const std::string& key_path) const {
    std::lock_guard<std::mutex> lock(registry_mutex_);
    return get_unsafe<T>(key_path);
}

template<typename T>
inline std::optional<T> MultiConfigManager::get_unsafe(const std::string& key_path) const {
    if (key_path == "__priority") {
        return std::nullopt;
    }
    try {
        auto sorted_configs = get_sorted_configs_unsafe();
        std::optional<T> result;

        auto try_get_from_config = [&](const auto& config) {
            try {
                auto value = config->template get<T>(key_path);
                if (value.has_value()) {
                    result = value;
                }
            }
            catch (const nlohmann::json::type_error& e) {
                // 读取按次触发，同一键的类型不匹配只上报一次，避免刷屏
                if (DebugLogUtil::should_log_once("config-type-mismatch:" + key_path)) {
                    LOG_MODULE("MultiConfigManager", "get_unsafe", LOG_WARN,
                        "配置 [" << key_path << "] 类型不匹配（优先级 "
                                 << config->template get<int>("__priority").value_or(0) << "）: " << e.what());
                }
            }
            catch (const nlohmann::json::out_of_range&) {
                // 键不存在 - 正常情况，不记录日志
            }
            catch (const std::exception& e) {
                LOG_MODULE("MultiConfigManager", "get_unsafe", LOG_ERROR,
                    "配置 [" << key_path << "] 读取失败（优先级 "
                             << config->template get<int>("__priority").value_or(0) << "）: " << e.what());
            }
        };

        for (const auto& config : sorted_configs) {
            try_get_from_config(config);
        }
        return result;
    }
    catch (const std::exception& e) {
        LOG_MODULE("MultiConfigManager", "get_unsafe", LOG_ERROR,
            "按优先级获取配置失败 [" << key_path << "]: " << e.what());
        return std::nullopt;
    }
}

template<typename T>
inline std::optional<T> MultiConfigManager::get_with_name(const std::string& key_path, const std::string& key_name) const {
    std::lock_guard<std::mutex> lock(registry_mutex_);
    return get_with_name_unsafe<T>(key_path, key_name);
}

template<typename T>
inline std::optional<T> MultiConfigManager::get_with_name_unsafe(const std::string& key_path, const std::string& key_name) const {
    if (key_path == "__priority") {
        return std::nullopt;
    }
    try {
        for (auto& [name, info] : config_registry_) {
            if (info.manager && name == key_name) {
                auto value = info.manager->template get<T>(key_path);
                if (value.has_value()) {
                    return value;
                }
                LOG_MODULE("MultiConfigManager", "get_with_name_unsafe", LOG_WARN,
                    "配置 [" << key_path << "] 在 [" << key_name << "] 中不存在");
                return std::nullopt;
            }
        }
        LOG_MODULE("MultiConfigManager", "get_with_name_unsafe", LOG_WARN,
            "未找到名称为 " << key_name << " 的配置管理器");
        return std::nullopt;
    }
    catch (const std::exception& e) {
        LOG_MODULE("MultiConfigManager", "get_with_name_unsafe", LOG_ERROR,
            "按名称获取配置失败 [" << key_path << "]: [" << key_name << "] " << e.what());
        return std::nullopt;
    }
}

template<typename T>
inline bool MultiConfigManager::set_with_priority(const std::string& key_path,
    const T& value, int target_priority) {
    std::lock_guard<std::mutex> lock(registry_mutex_);
    return set_with_priority_unsafe<T>(key_path, value, target_priority);
}

template<typename T>
inline bool MultiConfigManager::set_with_priority_unsafe(const std::string& key_path,
    const T& value, int target_priority) {
    if (target_priority == -1) {
        auto it = std::max_element(config_registry_.begin(), config_registry_.end(),
            [](const auto& a, const auto& b) {
                return a.second.priority < b.second.priority;
            });
        if (it != config_registry_.end() && it->second.manager) {
            bool success = it->second.manager->set(key_path, value);
            if (success) {
                it->second.manager->save();
                return true;
            }
        }
        return false;
    }

    for (auto& [name, info] : config_registry_) {
        if (info.manager && info.priority == target_priority) {
            bool success = info.manager->set(key_path, value);
            if (success) {
                info.manager->save();
            }
            return success;
        }
    }

    LOG_MODULE("MultiConfigManager", "set_with_priority_unsafe", LOG_WARN,
        "未找到优先级为 " << target_priority << " 的配置管理器");
    return false;
}

template<typename T>
inline bool MultiConfigManager::set_with_name(const std::string& key_path,
    const T& value, const std::string& key_name) {
    std::lock_guard<std::mutex> lock(registry_mutex_);
    return set_with_name_unsafe<T>(key_path, value, key_name);
}

template<typename T>
inline bool MultiConfigManager::set_with_name_unsafe(const std::string& key_path,
    const T& value, const std::string& key_name) {
    for (auto& [name, info] : config_registry_) {
        if (info.manager && name == key_name) {
            bool success = info.manager->set(key_path, value);
            if (success) {
                info.manager->save();
            }
            return success;
        }
    }
    LOG_MODULE("MultiConfigManager", "set_with_name_unsafe", LOG_WARN,
        "未找到名称为 " << key_name << " 的配置管理器");
    return false;
}
