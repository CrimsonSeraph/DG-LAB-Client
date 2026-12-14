// Copyright (c) 2026 CrimsonSeraph(ltyy.leoyu@gmail.com)
// SPDX-License-Identifier: GPL-3.0-only

#include "AliceInCradlePlugin.h"
#include "PathFinder.h"

#include <QByteArray>
#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <QJsonValue>
#include <QRandomGenerator>
#include <QString>

#include <cstdlib>

namespace {

    // 插件配置键（config/plugins/<插件id>.json）与旧宿主配置键
    constexpr const char* k_game_dir_key = "paths.game_dir";
    constexpr const char* k_port_key = "port";
    constexpr const char* k_legacy_game_dir_key = "app.aliceincradle.game_dir";
    constexpr const char* k_legacy_port_key = "app.aliceincradle.port";

    // 部署位置：<exe>/plugins/dgl_aliceincradle_plugin/ 下的子目录到 <游戏目录>/BepInEx/plugins/<目标目录>/
    constexpr const char* k_plugin_source_dir = "dgl_aliceincradle_plugin";
    constexpr const char* k_deploy_dir = "AliceInCradleDglab";
    constexpr const char* k_reader_name = "aliceincradle_reader.dll";
    constexpr const char* k_shim_name = "AliceInCradleDglab.dll";
    constexpr const char* k_port_file = "port.txt";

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

    /// @brief 取插件自身的部署目录
    /// @return <exe>/plugins/dgl_aliceincradle_plugin 的绝对路径
    QString plugin_dir() {
        return QDir(QCoreApplication::applicationDirPath()).filePath(QString("plugins/%1").arg(k_plugin_source_dir));
    }

    /// @brief 复制文件并覆盖已有目标
    /// @param source 源文件
    /// @param target 目标文件
    /// @return 复制成功返回 true
    bool copy_file(const QString& source, const QString& target) {
        if (!QFile::exists(source)) {
            return false;
        }
        if (QFile::exists(target)) {
            QFile::remove(target);
        }
        return QFile::copy(source, target);
    }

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
    deploy_reader();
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
        deploy_reader();
        return;
    }
    if (key == k_game_dir_key) {
        load_config();
        resolve_game_dir();
        deploy_reader();
    }
}

// 数值与配置（private）

std::vector<ModuleValue> AliceInCradlePlugin::create_default_values() {
    std::vector<ModuleValue> values;
    values.reserve(sizeof(k_values) / sizeof(k_values[0]));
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
    PLUGIN_LOG(this, PluginLogLevel::Warn,
        "未找到 Alice in Cradle 游戏目录，请在插件配置 paths.game_dir 指定");
}

// 读取端部署与数据接收（private）

bool AliceInCradlePlugin::deploy_reader() {
    if (game_dir_.empty()) {
        return false;
    }
    const QString game_path = QString::fromStdString(game_dir_);
    if (!QDir(game_path).exists()) {
        PLUGIN_LOG(this, PluginLogLevel::Warn, "游戏目录不存在，跳过部署: " << game_dir_);
        return false;
    }
    if (!QDir(game_path).exists("BepInEx")) {
        PLUGIN_LOG(this, PluginLogLevel::Warn, "游戏目录下没有 BepInEx，跳过部署");
        if (host_) {
            host_->notify("未安装 BepInEx",
                "Alice in Cradle 插件需要 BepInEx 5 才能加载游戏内读取端，请在游戏目录安装后重新启用插件。");
        }
        return false;
    }

    const QString target_dir = QDir(game_path).filePath(
        QString("BepInEx/plugins/%1").arg(k_deploy_dir));
    if (!QDir().mkpath(target_dir)) {
        PLUGIN_LOG(this, PluginLogLevel::Warn, "无法创建部署目录: " << target_dir.toStdString());
        return false;
    }

    const QDir source_dir(plugin_dir());
    const QString reader_source = source_dir.filePath(QString("ingame/%1").arg(k_reader_name));
    const QString shim_source = source_dir.filePath(QString("shim/%1").arg(k_shim_name));
    if (!copy_file(reader_source, QDir(target_dir).filePath(k_reader_name))) {
        PLUGIN_LOG(this, PluginLogLevel::Warn, "缺少读取端文件: " << reader_source.toStdString());
        return false;
    }
    if (!copy_file(shim_source, QDir(target_dir).filePath(k_shim_name))) {
        PLUGIN_LOG(this, PluginLogLevel::Warn, "缺少 shim 文件: " << shim_source.toStdString());
        return false;
    }

    QFile port_file(QDir(target_dir).filePath(k_port_file));
    if (!port_file.open(QIODevice::WriteOnly | QIODevice::Truncate)) {
        PLUGIN_LOG(this, PluginLogLevel::Warn, "无法写入端口文件: " << port_file.fileName().toStdString());
        return false;
    }
    port_file.write(QByteArray::number(port_));
    port_file.close();

    PLUGIN_LOG(this, PluginLogLevel::Info, "已部署读取端到: " << target_dir.toStdString() << "，端口: " << port_);
    if (host_) {
        host_->notify("需要重启游戏",
            "已把读取端部署到游戏目录，重启 Alice in Cradle 后生效。");
    }
    return true;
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
