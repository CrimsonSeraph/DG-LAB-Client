// Copyright (c) 2026 CrimsonSeraph(ltyy.leoyu@gmail.com)
// SPDX-License-Identifier: GPL-3.0-only

// ModuleManager 分区的接口单元，只放声明；实现单元见 src/module/ModuleManager.cpp

module;

#include "module/DglabModuleHeaders.hpp"

export module Dglab.Module:ModuleManager;

// 分区单元对其它分区/模块没有隐式可见性，用到的要显式 import
import Dglab.EventModel;
import :DataListener;
import :Module;
import :PluginMeta;

// 插件元数据头归 plugin/，这里写成路径限定形式


// ModuleManager - 数值模块管理器（单例）
export class ModuleManager : public QObject, public IPluginHost {
    Q_OBJECT

public:
    // 插件加载状态
    enum class PluginLoadState {
        NotLoaded = 0, ///< 已扫描、未加载
        Loaded,        ///< 已加载（initialize 成功）
        Failed,        ///< 加载失败（error 记录原因）
        Disabled       ///< 已禁用（侧车 sdk 要求与宿主不符，error 记录原因）
    };

    /// @brief 插件状态信息（供 UI 展示）
    struct PluginInfo {
        std::string file_name;                              ///< 插件文件名（唯一标识）
        std::string file_path;                              ///< 插件完整路径
        std::string display_name;                           ///< 显示名称（侧车 name -> 已加载插件的 name() -> 动态库主干名）
        std::string version;                                ///< 插件版本（未加载为空）
        PluginLoadState state = PluginLoadState::NotLoaded; ///< 加载状态
        std::string error;                                  ///< 加载失败原因（成功为空）
        std::string banner;                                 ///< 头图文件名（侧车，无侧车为空）
        std::string author;                                 ///< 作者（侧车）
        std::string description;                            ///< 一句话简介（侧车）
        std::vector<std::string> tags;                      ///< 标签列表（侧车）
        std::string module_name;                            ///< 模块标识（= 已加载插件的 IPlugin::name()，规则引用与模块查询使用；未加载时为空）
        std::vector<EventDefinition> events;                ///< 事件声明列表（侧车，缺失为空）
        std::string plugin_id;                              ///< 插件标识（侧车 id，缺省为动态库主干名）
        std::string sdk_requirement;                        ///< 所需 SDK 版本（侧车 sdk）
        std::vector<PluginPathRequirement> requires_paths;  ///< 所需外部程序路径（侧车 requires.paths）
    };
    // 数据源
    /// @brief 数据源回调类型（通过数值 ID 获取最新值）
    using DataSource = std::function<int(const std::string& value_id)>;
    // 单例
    /// @brief 获取单例实例
    /// @return 单例引用
    static ModuleManager& instance();
    /// @brief 初始化：注册默认模块、扫描插件目录（可选扫描即加载）并启动周期调度器
    void init();
    // 模块查询
    /// @brief 获取所有模块名称
    /// @return 模块名称列表
    std::vector<std::string> get_module_names() const;
    /// @brief 按名称获取模块（只读；插件加载/卸载后指针可能失效，勿长期持有）
    /// @param module_name 模块名称
    /// @return 模块指针，不存在返回 nullptr
    const Module* get_module(const std::string& module_name) const;
    /// @brief 按模块名与数值 ID 获取数值（只读）
    /// @param module_name 模块名称
    /// @param value_id 数值 ID
    /// @return 数值指针，不存在返回 nullptr
    const ModuleValue* get_value(const std::string& module_name, const std::string& value_id) const;
    /// @brief 获取模块内所有数值中最小的查询周期（毫秒）
    /// @param module_name 模块名称
    /// @return 最小周期毫秒数，模块不存在返回 1000
    int get_module_min_period_ms(const std::string& module_name) const;
    /// @brief 按数值 ID 全局查找所在模块（跨模块遍历）
    /// @param value_id 数值 ID
    /// @return 模块名称，未找到返回空字符串
    std::string find_module_by_value_id(const std::string& value_id) const;
    /// @brief 获取挂载到指定通道的模块名称列表
    /// @param channel 通道（"A"/"B"）
    /// @return 模块名称列表
    std::vector<std::string> get_modules_for_channel(const std::string& channel) const;
    // 周期设置
    /// @brief 设置单个数值的查询周期（设置后自动重建调度器）
    /// @param module_name 模块名称
    /// @param value_id 数值 ID
    /// @param period 新的查询周期
    void set_value_period(const std::string& module_name, const std::string& value_id,
        QueryPeriod period);
    /// @brief 统一设置模块内所有数值的查询周期（设置后自动重建调度器）
    /// @param module_name 模块名称
    /// @param period 新的查询周期
    void set_module_period(const std::string& module_name, QueryPeriod period);
    /// @brief 统一设置所有模块所有数值的查询周期（模块页统一入口，自动重建调度器）
    /// @param period 新的查询周期
    void set_all_period(QueryPeriod period);
    /// @brief 设置数据源（默认使用模拟数据源）
    /// @param source 数据源回调
    void set_data_source(DataSource source);
    // 查询
    /// @brief 手动查询指定数值（立即查询，若变化则推送）
    /// @param module_name 模块名称
    /// @param value_id 数值 ID
    /// @return 查询到的数值，数值不存在返回 0
    int query_value(const std::string& module_name, const std::string& value_id);
    /// @brief 外部写入数值（如 GSI 数据接收后），变化时触发推送
    /// @param module_name 模块名称
    /// @param value_id 数值 ID
    /// @param value 最新数值
    void set_value(const std::string& module_name, const std::string& value_id, int value) override;
    /// @brief 获取当前调度基准周期（所有数值中的最短查询周期）
    /// @return 基准周期毫秒数
    int get_base_period_ms() const;
    // 插件管理
    /// @brief 获取插件扫描目录（config app.module.path，默认 <程序目录>/plugins）
    /// @return 插件目录绝对路径
    std::string get_plugin_dir() const;
    /// @brief 是否启用"扫描即加载"（config app.module.scan_load）
    /// @return 启用返回 true
    bool get_scan_load() const;
    /// @brief 获取全部插件状态信息（含未加载候选）
    /// @return 插件状态列表
    std::vector<PluginInfo> get_plugins() const;
    /// @brief 加载指定插件（按文件名）
    /// @param file_name 插件文件名
    /// @return 加载成功返回 true
    bool load_plugin(const std::string& file_name);
    /// @brief 卸载指定插件（按文件名）
    /// @param file_name 插件文件名
    /// @return 卸载成功返回 true
    bool unload_plugin(const std::string& file_name);
    /// @brief 判断指定插件是否已加载
    /// @param file_name 插件文件名
    /// @return 已加载返回 true
    bool is_plugin_loaded(const std::string& file_name) const;
    /// @brief 下载并安装插件包：下载 → 校验 SHA256 → 解压到暂存目录 → 校验结构与依赖 → 原子替换 → 重新扫描
    /// @param url 插件包下载地址（只接受 http / https）
    /// @param sha256 插件包期望的 SHA256（小写十六进制 64 位）
    /// @note 任一环节失败都只发 plugin_install_finished(ok=false)，插件目录保持安装前的样子
    void download_plugin(const std::string& url, const std::string& sha256);
    // 宿主能力（IPluginHost 实现）
    /// @brief 注册插件数值到模块管理器（插件通过 IPluginHost 调用）
    /// @param module_name 模块名称
    /// @param values 数值列表
    /// @param channels 挂载通道列表
    /// @return 成功返回 true
    bool register_module_values(const std::string& module_name,
        const std::vector<ModuleValue>& values,
        const std::vector<std::string>& channels) override;
    /// @brief 注销模块（插件卸载时调用）
    /// @param module_name 模块名称
    void unregister_module(const std::string& module_name) override;
    /// @brief 在宿主共享监听器上开始监听端口（HTTP 协议）
    /// @param port 监听端口
    /// @return 成功返回 true
    bool listen_data(int port) override;
    /// @brief 停止宿主共享监听器
    void stop_listening_data() override;
    /// @brief 注册数据处理器（转发到共享 DataListener）
    /// @param source 来源标识
    /// @param type 信息类型
    /// @param handler 数据处理回调
    /// @return 成功返回 true
    bool register_data_handler(const std::string& source, const std::string& type,
        const std::function<void(const QJsonObject&)>& handler) override;
    /// @brief 注销数据处理器
    /// @param source 来源标识
    /// @param type 信息类型
    void unregister_data_handler(const std::string& source, const std::string& type) override;
    /// @brief 读取宿主配置值（多配置合并后的最终值）
    /// @param key 点分隔配置路径
    /// @param default_value 默认值
    /// @return 配置值
    std::string get_config_value(const std::string& key,
        const std::string& default_value) override;
    /// @brief 写入宿主配置值（写入 user 配置）
    /// @param key 点分隔配置路径
    /// @param value 配置值
    void set_config_value(const std::string& key, const std::string& value) override;
    /// @brief 获取当前调度基准周期
    /// @return 基准周期毫秒数
    int base_period_ms() override;
    /// @brief 向宿主发送用户可见通知（转发为 plugin_notification 信号）
    /// @param title 标题
    /// @param message 内容
    void notify(const std::string& title, const std::string& message) override;

    // 插件配置文件（<config_dir>/plugins/<插件id>.json）
    /// @brief 读取插件配置值；文件缺失时回落到侧车 config[] 缺省值，再回落调用方默认值
    /// @param plugin_id 插件标识
    /// @param key 配置键（短键，如 port 或 paths.game_dir）
    /// @param default_value 调用方默认值
    /// @return 配置值
    std::string plugin_config_get(const std::string& plugin_id, const std::string& key, const std::string& default_value);

    /// @brief 写入插件配置值并持久化到插件配置文件
    /// @param plugin_id 插件标识
    /// @param key 配置键
    /// @param value 配置值文本
    void plugin_config_set(const std::string& plugin_id, const std::string& key, const std::string& value);

    /// @brief 通知已加载插件其配置键变更（调用 IPlugin::on_config_changed）
    /// @param plugin_id 插件标识
    /// @param key 变更的配置键
    void plugin_config_notify(const std::string& plugin_id, const std::string& key);

private:
    /// @brief 单个插件条目（内部结构）
    struct PluginEntry {
        std::string file_name;                              ///< 插件文件名
        std::string file_path;                              ///< 插件完整路径
        QLibrary* library = nullptr;                        ///< 动态库句柄（未加载为空）
        IPlugin* instance = nullptr;                        ///< 插件实例（未加载为空）
        PluginLoadState state = PluginLoadState::NotLoaded; ///< 加载状态
        std::string error;                                  ///< 加载失败原因
        std::string display_name;                           ///< 显示名称（加载后为插件 name()）
        std::string version;                                ///< 插件版本
        PluginMeta meta;                                    ///< 展示元数据（侧车 plugin.json）
        std::string plugin_id;                              ///< 插件标识（侧车 id，缺省为动态库主干名）
        std::unique_ptr<IPluginHost> host;                  ///< 每插件一份的宿主上下文代理
    };

    /// @brief 后台安装任务的结果（校验、解压、依赖校验与替换都在后台线程完成）
    struct InstallOutcome {
        bool ok = false; ///< 安装是否成功
        QString error;   ///< 失败原因（成功为空）
        QString target;  ///< 安装目标目录名（zip 顶层目录）
    };

    // 构造/析构（单例私有）
    ModuleManager();
    ~ModuleManager() override;

    /// @brief 重建调度器（以所有数值中最短查询周期为基准）
    void rebuild_scheduler();

    /// @brief 周期变化通知：通知已加载插件（on_host_period_changed）并发出 period_changed 信号
    void emit_period_changed();

    /// @brief 查询单个数值并检测变化（需已持有锁）
    /// @param module 模块引用
    /// @param value 数值引用
    /// @return 是否发生变化
    bool query_value_locked(Module& module, ModuleValue& value);

    /// @brief 解析插件扫描目录（相对路径相对于程序目录解析）
    /// @return 插件目录绝对路径
    std::string resolve_plugin_dir() const;

    /// @brief 扫描插件目录（*.dll / *.so / *.dylib），重建插件候选列表
    void scan_plugins();

    /// @brief 加载单个插件条目（动态加载、版本校验、依赖校验、初始化）
    /// @param entry 插件条目
    /// @return 加载成功返回 true
    bool load_plugin_entry(PluginEntry& entry);

    /// @brief 卸载单个插件条目（卸载前检查、反初始化、资源清理、销毁与卸载）
    /// @param entry 插件条目
    void unload_plugin_entry(PluginEntry& entry);

    /// @brief 按文件名查找插件条目
    /// @param file_name 插件文件名
    /// @return 插件条目指针，不存在返回 nullptr
    PluginEntry* find_plugin_entry(const std::string& file_name);

    /// @brief 按文件名查找插件条目（只读）
    /// @param file_name 插件文件名
    /// @return 插件条目指针，不存在返回 nullptr
    const PluginEntry* find_plugin_entry(const std::string& file_name) const;

    /// @brief 关闭并删除插件包临时文件，清空当前下载的错误信息
    void reset_install_state();

    /// @brief 结束一次插件包安装并广播结果（失败路径也走这里）
    /// @param target 安装目标目录名
    /// @param ok 是否成功
    /// @param error 失败原因
    void finish_install(const QString& target, bool ok, const QString& error);

    std::vector<Module> modules_; ///< 模块列表
    mutable std::mutex mutex_;    ///< 保护模块数据（plugins_ 仅主线程访问）
    bool initialized_ = false;    ///< 初始化标志（幂等）
    QTimer* timer_ = nullptr;     ///< 调度定时器
    int tick_count_ = 0;          ///< 调度计数（以基准周期递增）
    int base_period_ms_ = 1000;   ///< 基准周期（毫秒）
    DataSource data_source_;      ///< 数据源回调

    std::vector<PluginEntry> plugins_;        ///< 插件条目列表（仅主线程访问）
    std::string plugin_dir_;                  ///< 插件扫描目录（绝对路径）
    bool scan_load_ = false;                  ///< 扫描即加载开关
    DataListener* shared_listener_ = nullptr; ///< 宿主共享数据接收器

    QNetworkAccessManager* install_network_ = nullptr;          ///< 插件包下载的网络访问管理器（懒创建）
    QNetworkReply* install_reply_ = nullptr;                    ///< 当前插件包下载回复
    QFile* install_file_ = nullptr;                             ///< 插件包临时文件句柄
    QFutureWatcher<InstallOutcome>* install_watcher_ = nullptr; ///< 后台校验解压任务
    QString install_temp_path_;                                 ///< 插件包临时文件路径
    QString install_expected_sha256_;                           ///< 期望 SHA256（已转小写）
    QString install_error_;                                     ///< 当前安装的错误信息
    bool install_write_error_ = false;                          ///< 临时文件写入失败标志
    bool install_busy_ = false;                                 ///< 是否已有安装任务在进行

signals:
    /// @brief 数值变化时发出（用于触发规则计算与界面刷新）
    /// @param module_name 模块名称
    /// @param value_id 数值 ID
    /// @param new_value 最新数值
    void value_changed(const QString& module_name, const QString& value_id, int new_value);

    /// @brief 查询周期设置变化时发出（用于刷新界面周期显示）
    void period_changed();

    /// @brief 插件加载/卸载/失败时发出（用于刷新模块页与插件状态显示）
    void plugin_state_changed();

    /// @brief 模块注销完成时发出（插件卸载路径，供事件层丢弃该模块的状态）
    /// @param module_name 模块名称
    void module_unregistered(const QString& module_name);

    /// @brief 插件请求用户可见通知时发出（如 GSI 配置更新需重启游戏）
    /// @param title 标题
    /// @param message 内容
    void plugin_notification(const QString& title, const QString& message);

    /// @brief 插件包下载进度（解压前每收到一段数据发一次）
    /// @param target 安装目标目录名（顶层目录要解压后才知道，下载阶段为空串）
    /// @param received 已接收字节数
    /// @param total 总字节数（服务端未给出时为 -1）
    void plugin_install_progress(const QString& target, qint64 received, qint64 total);

    /// @brief 插件包安装结束（成功与失败都发）
    /// @param target 安装目标目录名（解压前就失败时为空串）
    /// @param ok 是否成功
    /// @param error 失败原因（成功为空）
    void plugin_install_finished(const QString& target, bool ok, const QString& error);

private slots:
    /// @brief 调度定时器触发（按基准周期执行到期数值的查询）
    void on_timer_tick();

    /// @brief 插件包数据可读：写入临时文件并累计体积
    void on_install_ready_read();

    /// @brief 插件包下载结束：把校验与解压交给后台线程
    void on_install_download_finished();

    /// @brief 后台校验解压任务完成：重新扫描插件目录并发出安装结果
    void on_install_task_finished();
};
