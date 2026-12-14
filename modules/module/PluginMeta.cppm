// Copyright (c) 2026 CrimsonSeraph(ltyy.leoyu@gmail.com)
// SPDX-License-Identifier: GPL-3.0-only

// PluginMeta 分区的接口单元，只放声明；实现单元见 src/module/PluginMeta.cpp

module;

#include "module/DglabModuleHeaders.hpp"

export module Dglab.Module:PluginMeta;

// 分区单元对其它分区/模块没有隐式可见性，用到的要显式 import
import Dglab.EventModel;

export {
    // PluginPathRequirement - 侧车 requires.paths[] 的一项路径要求
    struct PluginPathRequirement {
        std::string id;                     ///< 路径标识，同时是配置键 paths.<id>
        std::string label;                  ///< 展示名
        std::string kind;                   ///< dir / exe
        std::string steam_name;             ///< Steam steamapps/common 下的目录名
        std::vector<std::string> dir_names; ///< 非 Steam 安装根下的常见目录名
        std::vector<std::string> exe_names; ///< 可执行文件名
        bool prefer_steam = true;           ///< 是否先查 Steam
    };

    // PluginConfigDefault - 侧车 config[] 的一项配置默认值
    struct PluginConfigDefault {
        std::string id;            ///< 配置键（短键，如 port 或 paths.game_dir）
        std::string label;         ///< 展示名
        std::string type;          ///< 值类型（int / string / bool）
        std::string default_value; ///< 缺省值文本
    };

    // PluginMeta - 插件展示元数据（侧车 plugin.json 的解析结果）
    struct PluginMeta {
        std::string id;                                    ///< 插件标识
        std::string display_name;                          ///< 展示名称（JSON 字段 name）
        std::string author;                                ///< 作者
        std::string description;                           ///< 一句话简介
        std::string banner;                                ///< 头图文件名（相对侧车目录）
        std::string version;                               ///< 插件版本
        std::string sdk_requirement;                       ///< 所需 SDK 版本（JSON 字段 sdk，如 2.0.x）
        std::vector<std::string> tags;                     ///< 标签列表
        std::vector<EventDefinition> events;               ///< 事件声明列表（缺失为空）
        std::vector<PluginPathRequirement> requires_paths; ///< 所需外部程序路径
        std::vector<PluginConfigDefault> config_defaults;  ///< 配置缺省值
        bool found = false;                                ///< 侧车存在且解析成功
    };

    /// @brief 读取插件展示元数据侧车
    /// @param plugin_dir 插件目录（动态库所在目录的绝对路径）
    /// @param stem 动态库主干名（不含扩展名，同时也是侧车目录名）
    /// @return 元数据；参数为空、侧车缺失、JSON 损坏或顶层非对象时返回空元数据（found 为 false）
    PluginMeta read_plugin_meta(const std::string& plugin_dir, const std::string& stem);
}
