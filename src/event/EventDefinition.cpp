// Copyright (c) 2026 CrimsonSeraph(ltyy.leoyu@gmail.com)
// SPDX-License-Identifier: GPL-3.0-only

// EventDefinition 分区的实现单元（模块 Dglab.EventModel）
// 模块声明之后不再出现 #include，项目头、Qt 头与标准库头全部留在 GMF

module;

#include "event/DglabEventModelHeaders.hpp"

#include <QJsonArray>
#include <QJsonObject>
#include <QJsonValue>
#include <QString>

module Dglab.EventModel;

// 主模块实现单元对分区没有隐式可见性：自己的分区也要显式 import
import :EventDefinition;

namespace {

    /// @brief 读取字符串字段（缺失或类型不符返回空串）
    /// @param object 来源对象
    /// @param key 字段名
    /// @return 字段值；缺失或类型不符时为空串
    std::string read_string_field(const QJsonObject& object, const char* key) {
        const QJsonValue value = object.value(QString::fromUtf8(key));
        if (!value.isString()) {
            return std::string();
        }
        return value.toString().toStdString();
    }

    /// @brief 解析子选项数组（缺失、非数组返回空列表，非法项跳过）
    /// @param value 子选项 JSON 值
    /// @return 解析出的子选项列表
    std::vector<EventOption> parse_options(const QJsonValue& value) {
        std::vector<EventOption> options;
        if (!value.isArray()) {
            return options;
        }
        const QJsonArray array = value.toArray();
        for (int index = 0; index < array.size(); ++index) {
            const QJsonValue item = array.at(index);
            if (!item.isObject()) {
                continue;
            }
            const QJsonObject object = item.toObject();
            EventOption option;
            option.id = read_string_field(object, "id");
            if (option.id.empty()) {
                continue;
            }
            option.label = read_string_field(object, "label");
            options.push_back(std::move(option));
        }
        return options;
    }

    /// @brief 判断列表中是否已存在同名事件
    /// @param definitions 事件声明集合
    /// @param id 事件标识
    /// @return 是否存在
    bool has_event_id(const std::vector<EventDefinition>& definitions, const std::string& id) {
        for (const auto& definition : definitions) {
            if (definition.id == id) {
                return true;
            }
        }
        return false;
    }

} // namespace

/// @brief 字符串转比较方式
/// @param text 比较方式文本
/// @return 对应的比较方式
EventCompare event_compare_from_string(const std::string& text) {
    if (text == "increase") {
        return EventCompare::INCREASE;
    }
    if (text == "decrease") {
        return EventCompare::DECREASE;
    }
    if (text == "cross_above") {
        return EventCompare::CROSS_ABOVE;
    }
    if (text == "cross_below") {
        return EventCompare::CROSS_BELOW;
    }
    return EventCompare::ANY;
}

/// @brief 解析单个事件声明
/// @param object 事件声明对象
/// @return 解析出的事件声明
EventDefinition parse_event_definition(const QJsonObject& object) {
    EventDefinition definition;
    definition.id = read_string_field(object, "id");
    if (definition.id.empty()) {
        return EventDefinition();
    }
    const QJsonValue trigger_value = object.value(QStringLiteral("trigger"));
    if (!trigger_value.isObject()) {
        return EventDefinition();
    }
    const QJsonObject trigger_object = trigger_value.toObject();
    EventTrigger trigger;
    trigger.value_id = read_string_field(trigger_object, "value");
    if (trigger.value_id.empty()) {
        return EventDefinition();
    }
    trigger.compare = event_compare_from_string(read_string_field(trigger_object, "compare"));
    const QJsonValue amount_value = trigger_object.value(QStringLiteral("amount"));
    if (amount_value.isDouble()) {
        trigger.amount = amount_value.toInt();
    }
    definition.label = read_string_field(object, "label");
    definition.trigger = trigger;
    definition.options = parse_options(object.value(QStringLiteral("options")));
    return definition;
}

/// @brief 解析事件声明文档
/// @param sidecar 事件声明旁挂对象
/// @return 解析出的事件声明列表
std::vector<EventDefinition> parse_event_definitions(const QJsonObject& sidecar) {
    std::vector<EventDefinition> definitions;
    const QJsonValue events_value = sidecar.value(QStringLiteral("events"));
    if (!events_value.isArray()) {
        return definitions;
    }
    const QJsonArray array = events_value.toArray();
    for (int index = 0; index < array.size(); ++index) {
        const QJsonValue item = array.at(index);
        if (!item.isObject()) {
            continue;
        }
        EventDefinition definition = parse_event_definition(item.toObject());
        if (definition.id.empty() || has_event_id(definitions, definition.id)) {
            continue;
        }
        definitions.push_back(std::move(definition));
    }
    return definitions;
}
