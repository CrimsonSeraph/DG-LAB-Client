// Copyright (c) 2026 CrimsonSeraph(ltyy.leoyu@gmail.com)
// SPDX-License-Identifier: GPL-3.0-only

// PluginMeta 分区的实现单元（模块 Dglab.Module）
// 模块声明之后不再出现 #include，项目头、Qt 头与标准库头全部留在 GMF，末尾的 metaobject .inc 除外

module;

#include "core/DglabCoreHeaders.hpp"
#include "module/DglabModuleHeaders.hpp"

#include "core/DebugLog_macros.hpp"

#include <QDir>
#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonParseError>
#include <QString>

#include <string>
#include <vector>

module Dglab.Module;

// 主模块实现单元对分区与其它模块没有隐式可见性
import Dglab.Core;
import Dglab.EventModel;
import :PluginMeta;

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

    /// @brief 读取字符串数组字段（缺失、类型不符或空数组返回空列表）
    /// @param object 来源对象
    /// @param key 字段名
    /// @return 字段值列表；缺失时为空列表
    std::vector<std::string> read_string_list_field(const QJsonObject& object, const char* key) {
        std::vector<std::string> list;
        const QJsonValue value = object.value(QString::fromUtf8(key));
        if (!value.isArray()) {
            return list;
        }
        const QJsonArray array = value.toArray();
        for (int index = 0; index < array.size(); ++index) {
            const QJsonValue item = array.at(index);
            if (!item.isString()) {
                continue;
            }
            const QString text = item.toString();
            if (!text.isEmpty()) {
                list.push_back(text.toStdString());
            }
        }
        return list;
    }

    /// @brief 解析 requires.paths[].files：与程序同目录的附加文件要求
    /// @param object paths[] 的一项
    /// @return 要求集合列表
    std::vector<PluginRequiredFileSet> parse_file_requirements(const QJsonObject& object) {
        std::vector<PluginRequiredFileSet> sets;
        const QJsonValue files_value = object.value(QStringLiteral("files"));
        if (!files_value.isArray()) {
            return sets;
        }
        const QJsonArray entries = files_value.toArray();
        for (int index = 0; index < entries.size(); ++index) {
            if (!entries.at(index).isObject()) {
                continue;
            }
            const QJsonObject entry = entries.at(index).toObject();
            PluginRequiredFileSet set;
            set.id = read_string_field(entry, "id");
            set.label = read_string_field(entry, "label");
            const QJsonArray files = entry.value(QStringLiteral("files")).toArray();
            for (int file_index = 0; file_index < files.size(); ++file_index) {
                if (!files.at(file_index).isObject()) {
                    continue;
                }
                const QJsonObject file_object = files.at(file_index).toObject();
                PluginRequiredFile file;
                file.name = read_string_field(file_object, "name");
                file.windows = read_string_field(file_object, "windows");
                file.macos = read_string_field(file_object, "macos");
                file.linux = read_string_field(file_object, "linux");
                set.files.push_back(std::move(file));
            }
            if (set.id.empty() && set.files.empty()) {
                continue;
            }
            sets.push_back(std::move(set));
        }
        return sets;
    }

    /// @brief 读取一项 requires.paths 的 find 对象
    /// @param object paths[] 的一项
    /// @return 路径要求
    PluginPathRequirement parse_path_requirement(const QJsonObject& object) {
        PluginPathRequirement item;
        item.id = read_string_field(object, "id");
        item.label = read_string_field(object, "label");
        item.kind = read_string_field(object, "kind");
        const QJsonObject find = object.value(QStringLiteral("find")).toObject();
        item.steam_name = read_string_field(find, "steam");
        item.dir_names = read_string_list_field(find, "dirs");
        item.exe_names = read_string_list_field(find, "exe");
        const QJsonValue prefer = find.value(QStringLiteral("prefer_steam"));
        item.prefer_steam = prefer.isBool() ? prefer.toBool() : true;
        item.file_requirements = parse_file_requirements(object);
        return item;
    }

    /// @brief 解析 requires.paths
    /// @param object 侧车顶层对象
    /// @return 路径要求列表（id 为空的项跳过）
    std::vector<PluginPathRequirement> parse_requires_paths(const QJsonObject& object) {
        std::vector<PluginPathRequirement> items;
        const QJsonObject requires_object = object.value(QStringLiteral("requires")).toObject();
        const QJsonArray paths = requires_object.value(QStringLiteral("paths")).toArray();
        for (int index = 0; index < paths.size(); ++index) {
            if (!paths.at(index).isObject()) {
                continue;
            }
            PluginPathRequirement item = parse_path_requirement(paths.at(index).toObject());
            if (item.id.empty()) {
                continue;
            }
            items.push_back(std::move(item));
        }
        return items;
    }

    /// @brief 把 JSON 标量转成配置文本
    /// @param value JSON 值
    /// @return 文本；对象、数组与空值返回空串
    std::string value_to_text(const QJsonValue& value) {
        if (value.isString()) {
            return value.toString().toStdString();
        }
        if (value.isBool()) {
            return value.toBool() ? "true" : "false";
        }
        if (value.isDouble()) {
            const double number = value.toDouble();
            if (number == static_cast<double>(static_cast<long long>(number))) {
                return std::to_string(static_cast<long long>(number));
            }
            return QString::number(number).toStdString();
        }
        return std::string();
    }

    /// @brief 解析 config[]
    /// @param object 侧车顶层对象
    /// @return 配置默认值列表（id 为空的项跳过）
    std::vector<PluginConfigDefault> parse_config_defaults(const QJsonObject& object) {
        std::vector<PluginConfigDefault> items;
        const QJsonArray config = object.value(QStringLiteral("config")).toArray();
        for (int index = 0; index < config.size(); ++index) {
            if (!config.at(index).isObject()) {
                continue;
            }
            const QJsonObject entry = config.at(index).toObject();
            PluginConfigDefault item;
            item.id = read_string_field(entry, "id");
            item.label = read_string_field(entry, "label");
            item.type = read_string_field(entry, "type");
            item.default_value = value_to_text(entry.value(QStringLiteral("default")));
            if (item.id.empty()) {
                continue;
            }
            items.push_back(std::move(item));
        }
        return items;
    }

} // namespace

/// @brief 读取插件元数据
/// @param plugin_dir 插件目录
/// @param stem 插件文件名主干
/// @return 读出的插件元数据
PluginMeta read_plugin_meta(const std::string& plugin_dir, const std::string& stem) {
    PluginMeta meta;
    if (plugin_dir.empty() || stem.empty()) {
        return meta;
    }
    const QDir plugin_root(QString::fromStdString(plugin_dir));
    QFile meta_file(plugin_root.filePath(QString::fromStdString(stem) + QStringLiteral("/plugin.json")));
    if (!meta_file.exists() || !meta_file.open(QIODevice::ReadOnly)) {
        if (meta_file.exists()) {
            LOG_MODULE("PluginMeta", "read_plugin_meta", LOG_WARN,
                "插件元数据无法打开: " << meta_file.fileName().toStdString());
        }
        return meta;
    }
    // 容错：坏 JSON 或顶层非对象一律视为无侧车，由调用方回退到既有展示名称
    QJsonParseError parse_error;
    const QJsonDocument document = QJsonDocument::fromJson(meta_file.readAll(), &parse_error);
    meta_file.close();
    if (parse_error.error != QJsonParseError::NoError || !document.isObject()) {
        LOG_MODULE("PluginMeta", "read_plugin_meta", LOG_WARN,
            "插件元数据解析失败: " << meta_file.fileName().toStdString() << "，原因: "
                                   << parse_error.errorString().toStdString() << "，顶层为对象: "
                                   << (document.isObject() ? "是" : "否"));
        return meta;
    }
    const QJsonObject object = document.object();
    meta.display_name = read_string_field(object, "name");
    meta.author = read_string_field(object, "author");
    meta.description = read_string_field(object, "description");
    meta.banner = read_string_field(object, "banner");
    meta.version = read_string_field(object, "version");
    meta.tags = read_string_list_field(object, "tags");
    meta.events = parse_event_definitions(object);
    meta.id = read_string_field(object, "id");
    meta.sdk_requirement = read_string_field(object, "sdk");
    meta.requires_paths = parse_requires_paths(object);
    meta.config_defaults = parse_config_defaults(object);
    meta.platforms = read_string_list_field(object, "platforms");
    meta.extensions = read_string_list_field(object, "extensions");
    if (meta.display_name.empty()) {
        LOG_MODULE("PluginMeta", "read_plugin_meta", LOG_WARN,
            "插件元数据缺少 name 字段，回退到动态库名: " << stem);
    }
    meta.found = true;
    LOG_MODULE("PluginMeta", "read_plugin_meta", LOG_DEBUG,
        "插件元数据已读取: " << stem << "，名称: " << meta.display_name
                             << "，版本: " << meta.version);
    return meta;
}
