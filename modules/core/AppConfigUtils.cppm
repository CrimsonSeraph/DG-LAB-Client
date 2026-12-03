// Copyright (c) 2026 CrimsonSeraph(ltyy.leoyu@gmail.com)
// SPDX-License-Identifier: GPL-3.0-only

// AppConfigUtils 分区的接口单元：配置字段包装与模板实现，实现在本单元

module;

#include "core/DebugLog_macros.hpp"
#include "core/DglabCoreHeaders.hpp"

export module Dglab.Core:AppConfigUtils;

import :ConfigManager;
import :DebugLog;

// ConfigValue - 简单类型配置包装器
export template<typename T>
class ConfigValue {
public:
    ConfigValue() = default;
    ~ConfigValue() { change_callback_ = nullptr; }

    ConfigValue(std::shared_ptr<ConfigManager> config,
        const std::string& key_path,
        T default_value = T{})
        : config_(std::move(config))
        , key_path_(key_path)
        , default_value_(default_value) {}

    ConfigValue(const ConfigValue& other)
        : config_(other.config_)
        , key_path_(other.key_path_)
        , default_value_(other.default_value_)
        , cached_value_(other.cached_value_) {}

    /// @brief 拷贝赋值（复制底层值）
    /// @param other 源数值
    ConfigValue& operator=(const ConfigValue& other) {
        if (this != &other) {
            std::lock_guard<std::mutex> lock1(change_mutex_);
            std::lock_guard<std::mutex> lock2(other.change_mutex_);
            config_ = other.config_;
            key_path_ = other.key_path_;
            default_value_ = other.default_value_;
            cached_value_ = other.cached_value_;
            change_callback_ = other.change_callback_;
        }
        return *this;
    }

    ConfigValue(ConfigValue&& other) noexcept
        : config_(std::move(other.config_))
        , key_path_(std::move(other.key_path_))
        , default_value_(std::move(other.default_value_))
        , cached_value_(std::move(other.cached_value_))
        , change_callback_(std::move(other.change_callback_)) {}

    /// @brief 移动赋值（接管底层值）
    /// @param other 源数值
    ConfigValue& operator=(ConfigValue&& other) noexcept {
        if (this != &other) {
            std::lock_guard<std::mutex> lock(change_mutex_);
            config_ = std::move(other.config_);
            key_path_ = std::move(other.key_path_);
            default_value_ = std::move(other.default_value_);
            cached_value_ = std::move(other.cached_value_);
            change_callback_ = std::move(other.change_callback_);
        }
        return *this;
    }

    /// @brief 获取值（带缓存）
    /// @return 值引用
    const T& get() const {
        if (!cached_value_.has_value()) {
            if (config_) {
                cached_value_ = config_->template get<T>(key_path_, default_value_);
            }
            else {
                cached_value_ = default_value_;
            }
        }
        return cached_value_.value();
    }

    /// @brief 设置值
    /// @param value 待设置的值
    void set(const T& value) {
        if (config_) {
            if (config_->set(key_path_, value)) {
                cached_value_ = value;
                try {
                    config_->save();
                }
                catch (const std::exception& e) {
                    LOG_MODULE("ConfigValue", "set", LOG_WARN, "保存配置失败: " << e.what());
                }
                catch (...) {
                    LOG_MODULE("ConfigValue", "set", LOG_WARN, "保存配置失败: 未知异常");
                }
                if (change_callback_) {
                    try {
                        change_callback_(value);
                    }
                    catch (const std::exception& e) {
                        LOG_MODULE("ConfigValue", "set", LOG_ERROR, "配置变更回调失败: " << e.what());
                    }
                    catch (...) {
                        LOG_MODULE("ConfigValue", "set", LOG_ERROR, "配置变更回调失败: 未知异常");
                    }
                }
            }
        }
    }

    /// @brief 绑定变更回调
    /// @param callback 变更回调
    void on_change(std::function<void(const T&)> callback) {
        std::lock_guard<std::mutex> lock(change_mutex_);
        change_callback_ = std::move(callback);
    }

    /// @brief 清空缓存
    void invalidate_cache() const { cached_value_.reset(); }

    /// @brief 隐式转换为底层值
    /// @return 转换后的值
    operator T() const { return get(); }
    /// @brief 按值赋值
    /// @param value 待设置的值
    ConfigValue& operator=(const T& value) {
        set(value);
        return *this;
    }

    /// @brief 是否已绑定配置管理器
    /// @return 已绑定返回 true
    bool is_initialized() const { return config_ != nullptr; }
    /// @brief 取绑定的配置管理器
    /// @return 配置管理器；未绑定时为空
    std::shared_ptr<ConfigManager> get_config_manager() const { return config_; }

private:
    std::shared_ptr<ConfigManager> config_;
    std::string key_path_;
    T default_value_;
    mutable std::optional<T> cached_value_;
    std::function<void(const T&)> change_callback_;
    mutable std::mutex change_mutex_;
};

// ConfigObject - 复杂类型配置包装器
export template<typename T>
concept ConfigSerializable = requires(T t, nlohmann::json& j) {
    { T::to_json(j, t) } -> std::same_as<void>;
    { T::from_json(j, t) } -> std::same_as<void>;
    { t.validate() } -> std::same_as<bool>;
};

export template<ConfigSerializable T>
class ConfigObject {
public:
    ConfigObject() = default;
    ~ConfigObject() { change_callback_ = nullptr; }

    ConfigObject(std::shared_ptr<ConfigManager> config,
        const std::string& key_path,
        const T& default_value = T{})
        : config_(std::move(config))
        , key_path_(key_path)
        , default_value_(default_value) {}

    ConfigObject(const ConfigObject& other)
        : config_(other.config_)
        , key_path_(other.key_path_)
        , default_value_(other.default_value_)
        , cached_value_(other.cached_value_) {}

    /// @brief 拷贝赋值（复制绑定与缓存）
    /// @param other 源对象
    ConfigObject& operator=(const ConfigObject& other) {
        if (this != &other) {
            std::lock_guard<std::mutex> lock1(change_mutex_);
            std::lock_guard<std::mutex> lock2(other.change_mutex_);
            config_ = other.config_;
            key_path_ = other.key_path_;
            default_value_ = other.default_value_;
            cached_value_ = other.cached_value_;
            change_callback_ = other.change_callback_;
        }
        return *this;
    }

    ConfigObject(ConfigObject&& other) noexcept
        : config_(std::move(other.config_))
        , key_path_(std::move(other.key_path_))
        , default_value_(std::move(other.default_value_))
        , cached_value_(std::move(other.cached_value_))
        , change_callback_(std::move(other.change_callback_)) {}

    /// @brief 移动赋值（接管绑定与缓存）
    /// @param other 源对象
    ConfigObject& operator=(ConfigObject&& other) noexcept {
        if (this != &other) {
            std::lock_guard<std::mutex> lock(change_mutex_);
            config_ = std::move(other.config_);
            key_path_ = std::move(other.key_path_);
            default_value_ = std::move(other.default_value_);
            cached_value_ = std::move(other.cached_value_);
            change_callback_ = std::move(other.change_callback_);
        }
        return *this;
    }

    /// @brief 获取配置对象
    /// @return 配置对象引用
    const T& get() const {
        if (!cached_value_.has_value()) {
            if (config_) {
                auto json_obj = config_->template get<nlohmann::json>(key_path_);
                if (json_obj.has_value()) {
                    T obj = {};
                    T::from_json(json_obj.value(), obj);
                    cached_value_ = obj;
                }
                else {
                    cached_value_ = default_value_;
                    nlohmann::json j;
                    T::to_json(j, default_value_);
                    config_->set(key_path_, j);
                }
            }
            else {
                cached_value_ = default_value_;
            }
        }
        return cached_value_.value();
    }

    /// @brief 设置配置对象
    /// @param value 待设置的配置
    void set(const T& value) {
        if (config_) {
            nlohmann::json j;
            T::to_json(j, value);
            if (config_->set(key_path_, j)) {
                cached_value_ = value;
                try {
                    config_->save();
                }
                catch (const std::exception& e) {
                    LOG_MODULE("ConfigObject", "set", LOG_WARN, "保存配置对象失败: " << e.what());
                }
                catch (...) {
                    LOG_MODULE("ConfigObject", "set", LOG_WARN, "保存配置对象失败: 未知异常");
                }
                if (change_callback_) {
                    try {
                        change_callback_(value);
                    }
                    catch (const std::exception& e) {
                        LOG_MODULE("ConfigObject", "set", LOG_ERROR, "配置对象变更回调失败: " << e.what());
                    }
                    catch (...) {
                        LOG_MODULE("ConfigObject", "set", LOG_ERROR, "配置对象变更回调失败: 未知异常");
                    }
                }
            }
        }
    }

    /// @brief 绑定配置变更回调
    /// @param callback 变更回调
    void on_change(std::function<void(const T&)> callback) {
        std::lock_guard<std::mutex> lock(change_mutex_);
        change_callback_ = std::move(callback);
    }

    /// @brief 丢弃缓存值
    void invalidate_cache() const { cached_value_.reset(); }

    /// @brief 解引用取配置对象
    const T& operator*() const { return get(); }
    /// @brief 取配置对象指针
    const T* operator->() const { return &get(); }
    /// @brief 按值赋值（整体覆盖配置）
    /// @param value 待设置的配置
    ConfigObject& operator=(const T& value) {
        set(value);
        return *this;
    }

    /// @brief 是否已绑定配置管理器
    /// @return 已绑定返回 true
    bool is_initialized() const { return config_ != nullptr; }
    /// @brief 取绑定的配置管理器
    /// @return 配置管理器；未绑定时为空
    std::shared_ptr<ConfigManager> get_config_manager() const { return config_; }

private:
    std::shared_ptr<ConfigManager> config_;
    std::string key_path_;
    T default_value_;
    mutable std::optional<T> cached_value_;
    std::function<void(const T&)> change_callback_;
    mutable std::mutex change_mutex_;
};

// 自动注册字段（宏辅助）
export template<typename T>
struct FieldMap {
    static_assert(!std::is_same_v<T, T>, "FieldMap 未针对此类型进行专门化");
};

// BEGIN_FIELD_MAP / FIELD / END_FIELD_MAP 已迁到 include/core/AppConfig_macros.hpp

// 配置构建器
export template<typename T>
class ConfigBuilder {
public:
    ConfigBuilder() = default;

    /// @brief 按成员指针写入字段
    /// @param field_ptr 成员指针
    /// @param value 字段值
    /// @return 构建器引用
    template<typename FieldType>
    ConfigBuilder& set_field(FieldType T::* field_ptr, FieldType value) {
        config_.*field_ptr = value;
        return *this;
    }

    /// @brief 按字段名写入字段
    /// @param field_name 字段名
    /// @param value 字段值
    /// @return 构建器引用
    template<typename FieldType>
    ConfigBuilder& set_field(const std::string& field_name, FieldType value) {
        FieldMap<T>::set(config_, field_name, value);
        return *this;
    }

    /// @brief 取出构建结果
    /// @return 配置对象
    T build() const { return config_; }
    /// @brief 构建并校验
    /// @return 配置对象；校验失败时为空
    std::optional<T> build_and_validate() const {
        if (config_.validate()) return config_;
        return std::nullopt;
    }

private:
    T config_;
};

// 配置验证器
export template<typename T>
class ConfigValidator {
public:
    using ValidatorFunc = std::function<bool(const T&)>;

    /// @brief 注册校验规则
    /// @param rule_name 规则名
    /// @param validator 校验函数
    void add_validator(const std::string& rule_name, ValidatorFunc validator) {
        validators_[rule_name] = std::move(validator);
    }

    /// @brief 按已注册规则校验配置
    /// @param config 待校验配置
    /// @param errors 错误信息输出
    /// @return 通过返回 true
    bool validate(const T& config, std::vector<std::string>& errors) const {
        bool valid = true;
        errors.clear();
        for (const auto& [name, validator] : validators_) {
            if (!validator(config)) {
                errors.push_back(name);
                valid = false;
            }
        }
        return valid;
    }

private:
    std::map<std::string, ValidatorFunc> validators_;
};

// 配置监听器接口
export template<typename T>
class ConfigListener {
public:
    virtual ~ConfigListener() = default;
    virtual void on_config_changed(const std::string& key_path, const T& old_value, const T& new_value) = 0;
    virtual void on_config_loaded(const T& value) = 0;
    virtual void on_config_saved() = 0;
};

// 配置更新器（批量更新）
export template<typename T>
class ConfigUpdater {
public:
    /// @brief 追加一条更新项
    /// @param key_path 键路径
    /// @param value 值
    void add_update(const std::string& key_path, const T& value) {
        updates_[key_path] = value;
    }

    /// @brief 追加一条函数型更新项
    /// @param key_path 键路径
    /// @param func 更新函数
    template<typename UpdaterFunc>
    void add_update_func(const std::string& key_path, UpdaterFunc func) {
        func_updates_[key_path] = func;
    }

    /// @brief 清空所有更新项
    void clear() {
        updates_.clear();
        func_updates_.clear();
    }

    /// @brief 更新项数量
    /// @return 数量
    size_t size() const { return updates_.size() + func_updates_.size(); }

    /// @brief 取值型更新项
    /// @return 更新项列表引用
    const auto& get_updates() const { return updates_; }
    /// @brief 取函数型更新项
    /// @return 更新项列表引用
    const auto& get_func_updates() const { return func_updates_; }

private:
    std::map<std::string, T> updates_;
    std::map<std::string, std::function<T(const T&)>> func_updates_;
};
