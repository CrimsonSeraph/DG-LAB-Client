// Copyright (c) 2026 CrimsonSeraph(ltyy.leoyu@gmail.com)
// SPDX-License-Identifier: GPL-3.0-only

// EventMapping 分区的实现单元
// 模块声明之后不再出现 #include，项目头、Qt 头与标准库头全部留在 GMF，末尾的 metaobject .inc 除外
module;

#include "core/DglabCoreHeaders.hpp"
#include "event/DglabEventHeaders.hpp"

#include "core/DebugLog_macros.hpp"

#include <chrono>
#include <cstddef>
#include <cstdint>
#include <map>
#include <optional>
#include <string>
#include <utility>
#include <vector>

module Dglab.Event;

// 主模块实现单元对分区没有隐式可见性：自己的分区也要显式 import
import Dglab.Core;
import Dglab.EventModel;
import :EventMapping;

namespace {

    /// @brief 子选项标识字典序比较（事件 id 优先）
    /// @param left 左侧标识
    /// @param right 右侧标识
    /// @return 左侧是否排在右侧之前
    bool option_key_less(const OptionKey& left, const OptionKey& right) {
        if (left.event_id != right.event_id) {
            return left.event_id < right.event_id;
        }
        return left.option_id < right.option_id;
    }

    /// @brief 模块默认通道归一（"A"/"B"/"AB"，其它回落 "AB"）
    /// @param channel 待归一的通道
    /// @return 归一后的模块默认通道
    std::string conflict_normalize_default_channel(const std::string& channel) {
        const std::string upper = normalize_channel(channel);
        if (upper == "A" || upper == "B" || upper == "AB") {
            return upper;
        }
        return DEFAULT_MODULE_CHANNEL;
    }

    /// @brief 条目实际生效的通道（空串表示跟随模块默认通道，AB 展开为 A 与 B）
    /// @param channel 条目配置的通道
    /// @param default_channel 模块默认通道
    /// @return 该条目实际生效的通道列表
    std::vector<std::string> effective_channels(const std::string& channel, const std::string& default_channel) {
        std::vector<std::string> channels;
        const std::string stored = normalize_channel(channel);
        if (stored == "A" || stored == "B") {
            channels.push_back(stored);
            return channels;
        }
        if (!stored.empty()) {
            return channels;
        }
        const std::string target = conflict_normalize_default_channel(default_channel);
        if (target != "B") {
            channels.push_back("A");
        }
        if (target != "A") {
            channels.push_back("B");
        }
        return channels;
    }

    /// @brief 通道集合是否包含指定通道
    /// @param channels 通道集合
    /// @param target 目标通道
    /// @return 是否命中
    bool contains_channel(const std::vector<std::string>& channels, const std::string& target) {
        for (const std::string& channel : channels) {
            if (channel == target) {
                return true;
            }
        }
        return false;
    }

    // 条目是否为指定通道上的候选（已启用、操作为 set、实际生效通道包含该通道）
    bool is_conflict_candidate(const OptionBinding& binding, const std::string& default_channel,
        const std::string& target) {
        if (!binding.enabled || binding.output.operation != EventOperation::SET) {
            return false;
        }
        return contains_channel(effective_channels(binding.output.channel, default_channel), target);
    }

} // namespace

/// @brief 通道名归一为大写
/// @param channel 待归一的通道
/// @return 大写通道名
std::string normalize_channel(const std::string& channel) {
    std::string result = channel;
    for (char& ch : result) {
        if (ch >= 'a' && ch <= 'z') {
            ch = static_cast<char>(ch - 'a' + 'A');
        }
    }
    return result;
}

/// @brief 子选项标识的展示文本
/// @param key 子选项键
/// @return 事件标识与子选项标识拼成的展示文本
std::string option_key_display(const OptionKey& key) {
    return key.event_id + "/" + key.option_id;
}

std::vector<OptionBinding> detect_set_conflicts(const std::string& channel, const std::string& default_channel,
    const std::vector<OptionBinding>& bindings) {
    std::vector<OptionBinding> conflicts;
    const std::string target = normalize_channel(channel);
    if (target != "A" && target != "B") {
        return conflicts;
    }
    for (const OptionBinding& binding : bindings) {
        if (!is_conflict_candidate(binding, default_channel, target)) {
            continue;
        }
        conflicts.push_back(binding);
    }
    return conflicts;
}

std::vector<SetConflictLoss> resolve_set_conflicts(const std::string& channel, const std::string& default_channel,
    std::vector<OptionBinding>& bindings) {
    std::vector<SetConflictLoss> losses;
    const std::string target = normalize_channel(channel);
    if (target != "A" && target != "B") {
        return losses;
    }
    // 选出保留项：edited_at 最大，相同时标识字典序最小
    std::optional<size_t> keep_index;
    for (size_t index = 0; index < bindings.size(); ++index) {
        const OptionBinding& binding = bindings[index];
        if (!is_conflict_candidate(binding, default_channel, target)) {
            continue;
        }
        if (!keep_index.has_value()) {
            keep_index = index;
            continue;
        }
        const OptionBinding& keep_binding = bindings[keep_index.value()];
        if (binding.output.edited_at > keep_binding.output.edited_at) {
            keep_index = index;
            continue;
        }
        const bool same_time = binding.output.edited_at == keep_binding.output.edited_at;
        if (same_time && option_key_less(binding.key, keep_binding.key)) {
            keep_index = index;
        }
    }
    if (!keep_index.has_value()) {
        return losses;
    }
    for (size_t index = 0; index < bindings.size(); ++index) {
        if (index == keep_index.value()) {
            continue;
        }
        OptionBinding& binding = bindings[index];
        if (!is_conflict_candidate(binding, default_channel, target)) {
            continue;
        }
        binding.enabled = false;
        SetConflictLoss loss;
        loss.key = binding.key;
        loss.channels = effective_channels(binding.output.channel, default_channel);
        losses.push_back(std::move(loss));
    }
    return losses;
}

namespace {

    const char* const PLUGINS_KEY_PREFIX = "app.plugins.";   // 映射键前缀
    const char* const CHANNELS_KEY_PREFIX = "app.channels."; // 全局通道配置键前缀
    const char* const PLUGINS_ROOT_KEY = "app.plugins";      // 旧通道配置所在的键（迁移来源）
    const char* const USER_CONFIG_NAME = "user";             // 写入的配置层
    const char* const IMPLICIT_OPTION_ID = "default";        // 无声明子选项事件的隐式映射键

    /// @brief 模块默认通道归一（"A"/"B"/"AB"，其它回落 AB）
    /// @param channel 待归一的通道
    /// @return 归一后的模块默认通道
    std::string normalize_default_channel(const std::string& channel) {
        const std::string upper = normalize_channel(channel);
        if (upper == "A" || upper == "B" || upper == "AB") {
            return upper;
        }
        return DEFAULT_MODULE_CHANNEL;
    }

    /// @brief 拼接映射键：app.plugins.<模块名>.<后缀>
    /// @param module_name 模块标识
    /// @param suffix 映射键后缀
    /// @return 拼接出的配置键
    std::string mapping_key(const std::string& module_name, const std::string& suffix) {
        std::string key = PLUGINS_KEY_PREFIX;
        key += module_name;
        if (!suffix.empty()) {
            key += ".";
            key += suffix;
        }
        return key;
    }

    /// @brief 拼接全局通道键：app.channels.<通道>
    /// @param channel 通道标识
    /// @return 拼接出的配置键
    std::string channel_key(const std::string& channel) {
        std::string key = CHANNELS_KEY_PREFIX;
        key += channel;
        return key;
    }

    /// @brief 通道合法性（归一大写后仅接受 "A"/"B"）
    /// @param channel 通道标识
    /// @return 是否为输出通道
    bool is_output_channel(const std::string& channel) {
        return channel == "A" || channel == "B";
    }

    /// @brief 读取配置子树（缺失或非对象返回空对象）
    /// @param key 配置键
    /// @return 配置子树；缺失时为空对象
    nlohmann::json read_subtree(const std::string& key) {
        const nlohmann::json default_value = nlohmann::json::object();
        const nlohmann::json value = AppConfig::instance().get_value<nlohmann::json>(key, default_value);
        return value.is_object() ? value : default_value;
    }

    /// @brief 写入配置子树到 user 层（配置系统未初始化时跳过，避免抛出）
    /// @param key 配置键
    /// @param value 子树内容
    void write_subtree(const std::string& key, const nlohmann::json& value) {
        AppConfig& config = AppConfig::instance();
        if (!config.is_initialized()) {
            LOG_MODULE("EventMapping", "write_subtree", LOG_WARN, "配置系统未初始化，映射写入已丢弃: " << key);
            return;
        }
        config.set_value_with_name<nlohmann::json>(key, value, USER_CONFIG_NAME);
    }

    /// @brief 读取整数字段（缺失或类型不符返回默认值）
    /// @param object 配置对象
    /// @param key 字段名
    /// @param default_value 字段缺失时的取值
    /// @return 字段值或默认值
    int read_int(const nlohmann::json& object, const char* key, int default_value) {
        const nlohmann::json::const_iterator it = object.find(key);
        if (it == object.end() || !it->is_number()) {
            return default_value;
        }
        return static_cast<int>(it->get<double>());
    }

    /// @brief 读取 64 位整数字段（缺失或类型不符返回默认值）
    /// @param object 配置对象
    /// @param key 字段名
    /// @param default_value 字段缺失时的取值
    /// @return 字段值或默认值
    std::int64_t read_int64(const nlohmann::json& object, const char* key, std::int64_t default_value) {
        const nlohmann::json::const_iterator it = object.find(key);
        if (it == object.end() || !it->is_number()) {
            return default_value;
        }
        return static_cast<std::int64_t>(it->get<double>());
    }

    // 读取浮点字段（缺失或类型不符返回默认值）
    double read_double(const nlohmann::json& object, const char* key, double default_value) {
        const nlohmann::json::const_iterator it = object.find(key);
        if (it == object.end() || !it->is_number()) {
            return default_value;
        }
        return it->get<double>();
    }

    /// @brief 读取字符串字段（缺失或类型不符返回默认值）
    /// @param object 配置对象
    /// @param key 字段名
    /// @param default_value 字段缺失时的取值
    /// @return 字段值或默认值
    std::string read_string(const nlohmann::json& object, const char* key, const std::string& default_value) {
        const nlohmann::json::const_iterator it = object.find(key);
        if (it == object.end() || !it->is_string()) {
            return default_value;
        }
        return it->get<std::string>();
    }

    /// @brief 事件激活窗口帧数归一（0 及以下按 1 帧，超过上限截断）
    /// @param frames 原始帧数
    /// @return 归一后的帧数
    int normalize_frames(int frames) {
        if (frames <= 0) {
            return 1;
        }
        return frames > MAX_EVENT_FRAMES ? MAX_EVENT_FRAMES : frames;
    }

    /// @brief 子选项映射 JSON 转值类型
    /// @param object 子选项映射对象
    /// @return 解析出的子选项输出配置
    OptionOutput parse_option_output(const nlohmann::json& object) {
        OptionOutput output;
        output.channel = normalize_channel(read_string(object, "channel", output.channel));
        const std::string operation_text = read_string(object, "operation", std::string());
        if (!operation_text.empty()) {
            output.operation = event_operation_from_string(operation_text);
        }
        const std::string mode_text = read_string(object, "mode", std::string());
        if (!mode_text.empty()) {
            output.mode = option_mode_from_string(mode_text);
        }
        output.value = read_int(object, "value", output.value);
        output.percent = read_int(object, "percent", output.percent);
        output.step = read_int(object, "step", output.step);
        output.edited_at = read_int64(object, "edited_at", output.edited_at);
        return output;
    }

    /// @brief 子选项映射值类型转 JSON
    /// @param output 子选项输出配置
    /// @return 序列化出的 JSON 对象
    nlohmann::json make_option_output_json(const OptionOutput& output) {
        nlohmann::json object = nlohmann::json::object();
        object["channel"] = normalize_channel(output.channel);
        object["operation"] = event_operation_to_string(output.operation);
        object["mode"] = option_mode_to_string(output.mode);
        object["value"] = output.value;
        object["percent"] = output.percent;
        object["step"] = output.step;
        object["edited_at"] = output.edited_at;
        return object;
    }

    /// @brief 从旧 app.plugins.<模块>.channels.<通道> 迁移首个存在的配置到全局键（键按字典序遍历）
    /// @param channel 通道标识
    /// @param config 读出的通道配置
    /// @return 是否迁移到旧配置
    bool migrate_channel_config(const std::string& channel, EventChannelConfig& config) {
        const nlohmann::json plugins = read_subtree(PLUGINS_ROOT_KEY);
        for (nlohmann::json::const_iterator plugin_it = plugins.begin(); plugin_it != plugins.end(); ++plugin_it) {
            if (!plugin_it->is_object()) {
                continue;
            }
            const nlohmann::json::const_iterator channels_it = plugin_it->find("channels");
            if (channels_it == plugin_it->end() || !channels_it->is_object()) {
                continue;
            }
            const nlohmann::json::const_iterator entry_it = channels_it->find(channel);
            if (entry_it == channels_it->end() || !entry_it->is_object()) {
                continue;
            }
            config.limit = read_int(*entry_it, "limit", config.limit);
            config.safety = read_int(*entry_it, "safety", config.safety);
            write_channel_config(channel, config);
            LOG_MODULE("EventMapping", "migrate_channel_config", LOG_INFO,
                "通道配置已从旧模块键迁移: 通道 " << channel << "，limit " << config.limit << "，safety "
                                                 << config.safety);
            return true;
        }
        return false;
    }

    /// @brief 当前毫秒时间戳
    /// @return 自纪元起的毫秒数
    std::int64_t now_millis() {
        const auto now = std::chrono::system_clock::now().time_since_epoch();
        return std::chrono::duration_cast<std::chrono::milliseconds>(now).count();
    }

} // namespace

/// @brief 事件操作转字符串标识
/// @param operation 事件操作
/// @return 稳定的字符串标识
std::string event_operation_to_string(EventOperation operation) {
    switch (operation) {
    case EventOperation::SET: return "set";
    case EventOperation::DECREASE: return "decrease";
    case EventOperation::RAMP_UP: return "ramp_up";
    case EventOperation::RAMP_DOWN: return "ramp_down";
    case EventOperation::INCREASE: break;
    }
    return "increase";
}

/// @brief 字符串标识转事件操作
/// @param text 字符串标识
/// @return 对应的事件操作；无法识别时为 increase
EventOperation event_operation_from_string(const std::string& text) {
    if (text == "set") {
        return EventOperation::SET;
    }
    if (text == "decrease") {
        return EventOperation::DECREASE;
    }
    if (text == "ramp_up") {
        return EventOperation::RAMP_UP;
    }
    if (text == "ramp_down") {
        return EventOperation::RAMP_DOWN;
    }
    return EventOperation::INCREASE;
}

/// @brief 取值模式转字符串标识
/// @param mode 取值模式
/// @return 稳定的字符串标识
std::string option_mode_to_string(OptionMode mode) {
    return mode == OptionMode::PERCENT ? "percent" : "value";
}

/// @brief 字符串标识转取值模式
/// @param text 字符串标识
/// @return 对应的取值模式
OptionMode option_mode_from_string(const std::string& text) {
    return text == "percent" ? OptionMode::PERCENT : OptionMode::VALUE;
}

/// @brief 合并规则转字符串标识
/// @param rule 合并规则
/// @return 稳定的字符串标识
std::string merge_rule_to_string(MergeRule rule) {
    switch (rule) {
    case MergeRule::MAX: return "max";
    case MergeRule::MIN: return "min";
    case MergeRule::WEIGHTED: return "weighted";
    case MergeRule::MULTIPLY: break;
    }
    return "multiply";
}

/// @brief 字符串标识转合并规则
/// @param text 字符串标识
/// @return 对应的合并规则
MergeRule merge_rule_from_string(const std::string& text) {
    if (text == "max") {
        return MergeRule::MAX;
    }
    if (text == "min") {
        return MergeRule::MIN;
    }
    if (text == "weighted") {
        return MergeRule::WEIGHTED;
    }
    return MergeRule::MULTIPLY;
}

/// @brief 数据类型转字符串标识
/// @param type 事件数据类型
/// @return 稳定的字符串标识
std::string event_data_type_to_string(EventDataType type) {
    switch (type) {
    case EventDataType::PERCENT: return "percent";
    case EventDataType::WAVE: return "wave";
    case EventDataType::STRENGTH: break;
    }
    return "strength";
}

/// @brief 字符串标识转数据类型
/// @param text 字符串标识
/// @return 对应的事件数据类型
EventDataType event_data_type_from_string(const std::string& text) {
    if (text == "percent") {
        return EventDataType::PERCENT;
    }
    if (text == "wave") {
        return EventDataType::WAVE;
    }
    return EventDataType::STRENGTH;
}

/// @brief 读取通道配置
/// @param channel 通道标识
/// @return 通道配置；非法通道返回默认配置
EventChannelConfig read_channel_config(const std::string& channel) {
    EventChannelConfig config;
    const std::string normalized = normalize_channel(channel);
    if (!is_output_channel(normalized)) {
        return config;
    }
    const nlohmann::json object = read_subtree(channel_key(normalized));
    // 判据是被迁移的字段本身是否缺失：出厂默认只写 ramp 子键，子树非空不代表 limit/safety 已迁移
    if (!object.contains("limit") && !object.contains("safety")) {
        migrate_channel_config(normalized, config);
        return config;
    }
    config.limit = read_int(object, "limit", config.limit);
    config.safety = read_int(object, "safety", config.safety);
    return config;
}

/// @brief 读取模块输出配置
/// @param module_name 模块标识
/// @return 模块输出配置；缺失字段取默认值
OutputConfig read_output_config(const std::string& module_name) {
    OutputConfig config;
    if (module_name.empty()) {
        return config;
    }
    const nlohmann::json object = read_subtree(mapping_key(module_name, "output"));
    config.wave = read_string(object, "wave", config.wave);
    const std::string merge_text = read_string(object, "merge", std::string());
    if (!merge_text.empty()) {
        config.merge = merge_rule_from_string(merge_text);
    }
    return config;
}

/// @brief 读取模块默认通道
/// @param module_name 模块标识
/// @return 模块默认通道
std::string read_default_channel(const std::string& module_name) {
    if (module_name.empty()) {
        return DEFAULT_MODULE_CHANNEL;
    }
    const nlohmann::json object = read_subtree(mapping_key(module_name, std::string()));
    return normalize_default_channel(read_string(object, "channel", DEFAULT_MODULE_CHANNEL));
}

/// @brief 读取事件配置
/// @param module_name 模块标识
/// @param definition 事件声明
/// @return 事件配置；缺失字段取默认值
EventConfig read_event_config(const std::string& module_name, const EventDefinition& definition) {
    EventConfig config;
    if (module_name.empty() || definition.id.empty()) {
        return config;
    }
    const nlohmann::json object = read_subtree(mapping_key(module_name, "events." + definition.id));
    // 事件启用只由级联集合决定（apply_cascade_enabled），不读 user.json 的开关
    config.dataType = event_data_type_from_string(read_string(object, "dataType", std::string()));
    config.wave = read_string(object, "wave", config.wave);
    const std::string merge_text = read_string(object, "merge", std::string());
    if (!merge_text.empty()) {
        config.merge = merge_rule_from_string(merge_text);
    }
    config.weight = read_double(object, "weight", config.weight);
    config.frames = normalize_frames(read_int(object, "frames", config.frames));
    nlohmann::json options_object = nlohmann::json::object();
    const nlohmann::json::const_iterator options_it = object.find("options");
    if (options_it != object.end() && options_it->is_object()) {
        options_object = *options_it;
    }
    // 声明无子选项时映射固定使用隐式键 default
    if (definition.options.empty()) {
        const nlohmann::json::const_iterator it = options_object.find(IMPLICIT_OPTION_ID);
        if (it != options_object.end() && it->is_object()) {
            config.options[IMPLICIT_OPTION_ID] = parse_option_output(*it);
        }
        else {
            config.options[IMPLICIT_OPTION_ID] = OptionOutput();
        }
        return config;
    }
    for (const auto& option : definition.options) {
        const nlohmann::json::const_iterator it = options_object.find(option.id);
        if (it != options_object.end() && it->is_object()) {
            config.options[option.id] = parse_option_output(*it);
        }
        else {
            config.options[option.id] = OptionOutput();
        }
    }
    return config;
}

std::map<std::string, EventConfig> read_event_configs(const std::string& module_name,
    const std::vector<EventDefinition>& definitions) {
    std::map<std::string, EventConfig> configs;
    for (const auto& definition : definitions) {
        if (definition.id.empty()) {
            continue;
        }
        configs[definition.id] = read_event_config(module_name, definition);
    }
    return configs;
}

/// @brief 读取通道上限值
/// @param channel 通道标识
/// @return 通道上限
int channel_limit(const std::string& channel) {
    return read_channel_config(channel).limit;
}

/// @brief 读取通道安全值
/// @param channel 通道标识
/// @return 通道安全值
int channel_safety(const std::string& channel) {
    return read_channel_config(channel).safety;
}

/// @brief 写入通道配置
/// @param channel 通道标识
/// @param config 通道配置
void write_channel_config(const std::string& channel, const EventChannelConfig& config) {
    const std::string normalized = normalize_channel(channel);
    if (!is_output_channel(normalized)) {
        return;
    }
    // 合并写：通道子树还带 ramp 等同级键，整份替换会把它们抹掉
    nlohmann::json object = read_subtree(channel_key(normalized));
    object["limit"] = config.limit;
    object["safety"] = config.safety;
    write_subtree(channel_key(normalized), object);
    LOG_MODULE("EventMapping", "write_channel_config", LOG_INFO,
        "通道配置已写入: 通道 " << normalized << "，limit " << config.limit << "，safety " << config.safety);
}

/// @brief 写入模块输出配置
/// @param module_name 模块标识
/// @param config 输出配置
void write_output_config(const std::string& module_name, const OutputConfig& config) {
    if (module_name.empty()) {
        return;
    }
    nlohmann::json object = nlohmann::json::object();
    object["wave"] = config.wave;
    object["merge"] = merge_rule_to_string(config.merge);
    write_subtree(mapping_key(module_name, "output"), object);
}

/// @brief 写入模块默认通道
/// @param module_name 模块标识
/// @param channel 默认通道
void write_default_channel(const std::string& module_name, const std::string& channel) {
    if (module_name.empty()) {
        return;
    }
    write_subtree(mapping_key(module_name, "channel"), normalize_default_channel(channel));
}

void write_event_config(const std::string& module_name, const std::string& event_id,
    const EventConfig& config) {
    if (module_name.empty() || event_id.empty()) {
        return;
    }
    nlohmann::json options_object = nlohmann::json::object();
    for (const auto& [option_id, output] : config.options) {
        options_object[option_id] = make_option_output_json(output);
    }
    nlohmann::json object = nlohmann::json::object();
    object["dataType"] = event_data_type_to_string(config.dataType);
    object["wave"] = config.wave;
    object["merge"] = merge_rule_to_string(config.merge);
    object["weight"] = config.weight;
    object["frames"] = config.frames;
    object["options"] = options_object;
    write_subtree(mapping_key(module_name, "events." + event_id), object);
    LOG_MODULE("EventMapping", "write_event_config", LOG_INFO,
        "事件配置已写入: " << module_name << "/" << event_id << "，帧数 " << config.frames << "，子选项数 "
                          << config.options.size());
}

void write_option_output(const std::string& module_name, const std::string& event_id,
    const std::string& option_id, OptionOutput& output) {
    if (module_name.empty() || event_id.empty() || option_id.empty()) {
        return;
    }
    output.edited_at = now_millis();
    write_subtree(mapping_key(module_name, "events." + event_id + ".options." + option_id),
        make_option_output_json(output));
}

/// @brief 汇总各事件的子选项绑定
/// @param configs 按事件标识索引的配置
/// @return 收集到的子选项绑定列表
std::vector<OptionBinding> collect_option_bindings(const std::map<std::string, EventConfig>& configs) {
    std::vector<OptionBinding> bindings;
    for (const auto& [event_id, config] : configs) {
        for (const auto& [option_id, output] : config.options) {
            OptionBinding binding;
            binding.key.event_id = event_id;
            binding.key.option_id = option_id;
            binding.output = output;
            binding.enabled = config.enabled;
            bindings.push_back(std::move(binding));
        }
    }
    return bindings;
}

void remove_option_output(const std::string& module_name, const std::string& event_id,
    const std::string& option_id) {
    if (module_name.empty() || event_id.empty() || option_id.empty()) {
        return;
    }
    const std::string key = mapping_key(module_name, "events." + event_id + ".options");
    nlohmann::json options_object = read_subtree(key);
    if (options_object.find(option_id) == options_object.end()) {
        return;
    }
    options_object.erase(option_id);
    write_subtree(key, options_object);
    LOG_MODULE("EventMapping", "remove_option_output", LOG_DEBUG,
        "子选项映射已清除: " << module_name << "/" << event_id << "." << option_id);
}

std::vector<std::string> apply_set_conflicts(const std::string& module_name, const std::string& channel,
    const std::string& default_channel, std::vector<OptionBinding>& bindings) {
    std::vector<std::string> cleared;
    const std::vector<SetConflictLoss> losses = resolve_set_conflicts(channel, default_channel, bindings);
    for (const SetConflictLoss& loss : losses) {
        remove_option_output(module_name, loss.key.event_id, loss.key.option_id);
        cleared.push_back(option_key_display(loss.key));
    }
    return cleared;
}
