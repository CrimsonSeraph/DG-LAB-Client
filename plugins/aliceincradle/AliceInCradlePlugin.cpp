// Copyright (c) 2026 CrimsonSeraph(ltyy.leoyu@gmail.com)
// SPDX-License-Identifier: GPL-3.0-only

#include "AliceInCradlePlugin.h"
#include "UnitySDKBepInEx5.h"

#include <QDir>
#include <QJsonValue>
#include <QRandomGenerator>
#include <QString>

#include <cstdlib>
#include <iterator>
#include <string>

namespace {

    // 插件配置键（config/plugins/<插件id>.json）与旧宿主配置键
    constexpr const char* k_game_dir_key = "paths.game_dir";
    constexpr const char* k_port_key = "port";
    constexpr const char* k_legacy_game_dir_key = "app.aliceincradle.game_dir";
    constexpr const char* k_legacy_port_key = "app.aliceincradle.port";
    constexpr int k_interval_ms = 250;

    // 数值表：ID、展示名、查询周期、来源字段（供模块页与 README 对照）
    struct ValueSpec {
        const char* id;
        const char* display_name;
        QueryPeriod period;
        const char* source;
    };

    const ValueSpec k_values[] = {
        {"hp", "当前生命", QueryPeriod::QUARTER_SECOND, "M2Attackable.hp"},
        {"maxhp", "最大生命", QueryPeriod::SECOND, "M2Attackable.maxhp"},
        {"mp", "当前魔力", QueryPeriod::QUARTER_SECOND, "M2Attackable.mp"},
        {"maxmp", "最大魔力", QueryPeriod::SECOND, "M2Attackable.maxmp"},
        {"ep", "兴奋度", QueryPeriod::QUARTER_SECOND, "M2MoverPr.ep"},
        {"orgasm", "高潮次数", QueryPeriod::QUARTER_SECOND, "EpManager.getOrgasmedTotal"},
    };

    // 读取项表：对应 DglabUnityBepInExRead（kind 0 字段 / 1 无参方法；type 0 int / 3 对象指针）
    struct ReadSpec {
        const char* key;
        const char* assembly;
        const char* class_name;
        const char* member;
        const char* instance_assembly;
        const char* instance_class;
        const char* from_key;
        int kind;
        int type;
    };

    constexpr ReadSpec k_reads[] = {
        {"hp", "unsafeAssem.dll", "M2Attackable", "hp", "Assembly-CSharp.dll", "PRNoel", "", 0, 0},
        {"maxhp", "unsafeAssem.dll", "M2Attackable", "maxhp", "Assembly-CSharp.dll", "PRNoel", "", 0, 0},
        {"mp", "unsafeAssem.dll", "M2Attackable", "mp", "Assembly-CSharp.dll", "PRNoel", "", 0, 0},
        {"maxmp", "unsafeAssem.dll", "M2Attackable", "maxmp", "Assembly-CSharp.dll", "PRNoel", "", 0, 0},
        {"ep", "unsafeAssem.dll", "M2MoverPr", "ep", "Assembly-CSharp.dll", "PRNoel", "", 0, 0},
        {"epcon", "Assembly-CSharp.dll", "PR", "EpCon", "Assembly-CSharp.dll", "PRNoel", "", 0, 3},
        {"orgasm", "Assembly-CSharp.dll", "EpManager", "getOrgasmedTotal", "", "", "epcon", 1, 0},
    };

    /// @brief 取随机监听端口
    /// @return 20000 到 59999 之间的端口
    int random_port() {
        return QRandomGenerator::global()->bounded(20000, 60000);
    }

    /// @brief 读取配置：短键缺失时回读旧键并迁入新键
    /// @param host 宿主上下文
    /// @param key 插件配置短键
    /// @param legacy_key 旧宿主配置键
    /// @param default_value 都缺失时的默认值
    /// @return 配置值
    std::string read_migrated(IPluginHost* host, const char* key, const char* legacy_key, const char* default_value) {
        std::string value = host->get_config_value(key, "");
        if (!value.empty()) {
            return value;
        }
        value = host->get_config_value(legacy_key, "");
        if (!value.empty()) {
            host->set_config_value(key, value);
            return value;
        }
        return default_value;
    }

} // namespace

// 生命周期（public）

PluginError AliceInCradlePlugin::initialize() {
    if (initialized_) {
        return PluginError::AlreadyInitialized;
    }
    if (!host_) {
        return PluginError::NotInitialized;
    }

    host_->register_module_values(name(), create_default_values(), {"A", "B"});
    load_config();
    resolve_game_dir();
    start_listener();
    deploy_bridge();
    host_->register_data_handler(name(), "status",
        [this](const QJsonObject& data) { on_status(data); });

    initialized_ = true;
    PLUGIN_LOG(this, PluginLogLevel::Info, "Alice in Cradle 插件初始化完成，游戏目录: " << (game_dir_.empty() ? std::string("未找到") : game_dir_) << "，端口: " << port_);
    return PluginError::Ok;
}

void AliceInCradlePlugin::uninitialize() {
    if (!initialized_) {
        return;
    }
    if (host_) {
        host_->unregister_data_handler(name(), "status");
        host_->stop_listening_data();
        host_->unregister_module(name());
    }
    initialized_ = false;
    PLUGIN_LOG(this, PluginLogLevel::Info, "Alice in Cradle 插件已反初始化");
}

void AliceInCradlePlugin::on_config_changed(const std::string& key) {
    if (!initialized_ || !host_) {
        return;
    }
    if (key == k_port_key) {
        const int new_port = std::atoi(host_->get_config_value(k_port_key, "0").c_str());
        if (new_port <= 0 || new_port == port_) {
            return;
        }
        host_->stop_listening_data();
        port_ = new_port;
        start_listener();
        deploy_bridge();
        return;
    }
    if (key == k_game_dir_key) {
        load_config();
        resolve_game_dir();
        deploy_bridge();
    }
}

// 数值与配置（private）

std::vector<ModuleValue> AliceInCradlePlugin::create_default_values() {
    std::vector<ModuleValue> values;
    values.reserve(std::size(k_values));
    for (const ValueSpec& spec : k_values) {
        values.emplace_back(spec.id, spec.display_name, spec.period, spec.source, 0);
    }
    return values;
}

void AliceInCradlePlugin::load_config() {
    if (!host_) {
        return;
    }
    game_dir_ = read_migrated(host_, k_game_dir_key, k_legacy_game_dir_key, "");
    port_ = std::atoi(read_migrated(host_, k_port_key, k_legacy_port_key, "0").c_str());
    if (!game_dir_.empty() && !QDir(QString::fromStdString(game_dir_)).exists()) {
        // 手动目录已失效，清空后交给自动查找
        game_dir_.clear();
    }
}

void AliceInCradlePlugin::resolve_game_dir() {
    if (!game_dir_.empty()) {
        return;
    }

    const char* const dirs[] = {"AliceInCradle"};
    const char* const exes[] = {"AliceInCradle.exe"};
    DglabSearchProfile profile{};
    profile.steam_name = "Alice in Cradle";
    profile.dir_names = dirs;
    profile.dir_count = 1;
    profile.exe_names = exes;
    profile.exe_count = 1;
    profile.prefer_steam = 1;
    // 游戏与 BepInEx 5 同目录：命中游戏后自动校验同目录的 loader 文件
    profile.requirements = dglab_bepinex5_requirements();

    DglabFindResult found{};
    const int code = dglab_find_program(&profile, &found);
    if (code == DGLAB_FIND_FOUND && found.found != 0 && QDir(QString::fromUtf8(found.path)).exists()) {
        game_dir_ = found.path;
        // 自动命中即回写配置，后续启动不再重复查找
        if (host_) {
            host_->set_config_value(k_game_dir_key, game_dir_);
        }
        PLUGIN_LOG(this, PluginLogLevel::Info, "自动找到游戏目录: " << game_dir_);
        return;
    }
    if (code == DGLAB_SDK_ERROR_REQUIREMENT) {
        PLUGIN_LOG(this, PluginLogLevel::Warn, "找到游戏但缺少 BepInEx 5: " << std::string(found.detail));
        return;
    }
    PLUGIN_LOG(this, PluginLogLevel::Warn,
        "未找到 Alice in Cradle 游戏目录，请在插件配置 paths.game_dir 指定");
}

// 桥接部署与数据接收（private）

bool AliceInCradlePlugin::deploy_bridge() {
    if (game_dir_.empty()) {
        return false;
    }
    DglabUnityBepInExRead reads[std::size(k_reads)];
    for (std::size_t index = 0; index < std::size(k_reads); ++index) {
        DglabUnityBepInExRead& item = reads[index];
        item = DglabUnityBepInExRead{};
        item.key = k_reads[index].key;
        item.assembly = k_reads[index].assembly;
        item.class_name = k_reads[index].class_name;
        item.member = k_reads[index].member;
        item.instance_assembly = k_reads[index].instance_assembly;
        item.instance_class = k_reads[index].instance_class;
        item.from_key = k_reads[index].from_key;
        item.kind = k_reads[index].kind;
        item.type = k_reads[index].type;
    }
    DglabUnityBepInExDeploy request{};
    request.game_dir = game_dir_.c_str();
    request.plugin_id = name().c_str();
    request.port = port_;
    request.interval_ms = k_interval_ms;
    request.reads = reads;
    request.read_count = static_cast<int>(std::size(k_reads));

    char reason[512] = {};
    const int code = dglab_unity_bepinex_deploy(&request, reason, static_cast<int>(sizeof(reason)));
    if (code == DGLAB_UNITY_BEPINEX_OK) {
        PLUGIN_LOG(this, PluginLogLevel::Info, "已通过 UnitySDK.BepInEx5 扩展部署桥接，端口: " << port_);
        if (host_) {
            host_->notify("需要重启游戏", "已部署游戏内桥接，重启 Alice in Cradle 后生效。");
        }
        return true;
    }
    const std::string detail = reason[0] != '\0' ? reason : "未知原因";
    PLUGIN_LOG(this, PluginLogLevel::Warn, "部署桥接失败(" << code << "): " << detail);
    if (host_ && code == DGLAB_UNITY_BEPINEX_ERROR_REQUIRE) {
        host_->notify("未安装 BepInEx 5",
            "Alice in Cradle 插件需要游戏目录安装 BepInEx 5，安装后重新启用插件。");
    }
    return false;
}

void AliceInCradlePlugin::start_listener() {
    if (!host_) {
        return;
    }
    if (port_ <= 0) {
        port_ = random_port();
    }
    for (int attempt = 0; attempt < 5; ++attempt) {
        if (host_->listen_data(port_)) {
            host_->set_config_value(k_port_key, std::to_string(port_));
            PLUGIN_LOG(this, PluginLogLevel::Info, "端口监听已启动: " << port_);
            return;
        }
        port_ = random_port();
    }
    PLUGIN_LOG(this, PluginLogLevel::Error, "连续 5 次端口监听失败，数据接收不可用");
}

void AliceInCradlePlugin::on_status(const QJsonObject& data) {
    if (!host_) {
        return;
    }
    for (const ValueSpec& spec : k_values) {
        const QJsonValue value = data.value(QString::fromLatin1(spec.id));
        if (value.isDouble()) {
            host_->set_value(name(), spec.id, static_cast<int>(value.toDouble()));
        }
    }
}

extern "C" {

PLUGIN_EXPORT const char* get_plugin_api_version() { return PLUGIN_API_VERSION; }

PLUGIN_EXPORT IPlugin* create_plugin() { return new AliceInCradlePlugin(); }

PLUGIN_EXPORT void destroy_plugin(IPlugin* plugin) { delete plugin; }

} // extern "C"
