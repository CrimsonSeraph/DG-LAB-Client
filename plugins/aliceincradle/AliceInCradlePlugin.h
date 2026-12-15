// Copyright (c) 2026 CrimsonSeraph(ltyy.leoyu@gmail.com)
// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include "PluginHost.h"

#include <QJsonObject>

#include <string>
#include <vector>

// AliceInCradlePlugin - Alice in Cradle 数据插件
// 定位游戏目录，经 UnitySDK.BepInEx5 扩展部署通用桥接，接收 status 信封后写入数值
class AliceInCradlePlugin : public IPlugin {
public:
    // 自描述
    /// @brief 获取插件名称（模块标识，供规则引用与模块查询）
    /// @return 模块标识
    std::string name() const override { return "aliceincradle"; }

    /// @brief 获取插件版本号
    /// @return 版本号
    std::string version() const override { return "0.1.0"; }

    /// @brief 获取插件 API 版本
    /// @return API 版本号
    std::string api_version() const override { return PLUGIN_API_VERSION; }

    /// @brief 获取插件能力标志（提供数值并消费读取端数据）
    /// @return 能力标志
    PluginCapability capabilities() const override {
        return PluginCapability::ProvidesValues | PluginCapability::ConsumesData;
    }

    // 生命周期
    /// @brief 初始化：注册数值、解析游戏目录、部署桥接并启动端口监听
    /// @return 成功返回 PluginError::Ok
    PluginError initialize() override;

    /// @brief 反初始化：注销数据处理器、停止监听并注销模块（与 initialize 对称）
    void uninitialize() override;

    /// @brief 卸载前检查：反初始化后无活动资源，允许卸载
    /// @return 允许卸载返回 true
    bool can_unload() const override { return true; }

    /// @brief 宿主修改插件配置后：路径变化重新解析并部署，端口变化重启监听
    /// @param key 发生变化的配置键
    void on_config_changed(const std::string& key) override;

private:
    // 数值与配置
    /// @brief 创建数值列表（数值表见 plugins/aliceincradle/README.md）
    /// @return 数值列表
    static std::vector<ModuleValue> create_default_values();

    /// @brief 读取配置中的游戏目录与端口
    void load_config();

    /// @brief 解析游戏目录：手动配置优先，缺失时自动查找并回写配置
    void resolve_game_dir();

    // 桥接部署与数据接收
    /// @brief 经 UnitySDK.BepInEx5 扩展部署通用桥接（读取项见 k_reads）
    /// @return 部署成功返回 true
    bool deploy_bridge();

    /// @brief 启动监听端口（失败时重新随机端口，最多 5 次）
    void start_listener();

    /// @brief 处理读取端上报的 status 信封
    /// @param data 信封中的 data 对象
    void on_status(const QJsonObject& data);

    std::string game_dir_;     ///< 游戏安装目录
    int port_ = 0;             ///< 监听端口
    bool initialized_ = false; ///< 初始化标志
};
