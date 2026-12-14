// Copyright (c) 2026 CrimsonSeraph(ltyy.leoyu@gmail.com)
// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include <QObject>
#include <QSet>
#include <QString>
#include <QVariantList>
#include <QVariantMap>

class QNetworkAccessManager;
class QUrl;

// ModuleBridge - 模块页桥接（QML 上下文属性 moduleBridge）
class ModuleBridge : public QObject {
    Q_OBJECT
    Q_PROPERTY(QVariantList modules READ modules NOTIFY dataChanged)
    Q_PROPERTY(QVariantList periodOptions READ period_options CONSTANT)
    Q_PROPERTY(int basePeriodMs READ base_period_ms NOTIFY dataChanged)
    Q_PROPERTY(int uniformPeriodIndex READ uniform_period_index NOTIFY dataChanged)
    Q_PROPERTY(QString selectedModule READ selected_module NOTIFY selectedChanged)
    Q_PROPERTY(QString selectedDisplayName READ selected_display_name NOTIFY selectedChanged)
    Q_PROPERTY(QVariantList selectedValues READ selected_values NOTIFY selectedChanged)

public:
    /// @brief 构造模块页桥接
    /// @param parent 父对象
    explicit ModuleBridge(QObject* parent = nullptr);

    /// @brief 接入模块管理器信号
    void initialize();

    /// @brief 模块页展示的模块条目（数值模块与事件模块）
    /// @return 每个模块一项的变体列表
    QVariantList modules() const;
    /// @brief 查询周期下拉选项
    /// @return 周期选项列表，下标与 uniform_period_index 一致
    QVariantList period_options() const;
    /// @brief 基准查询周期
    /// @return 基准周期毫秒数
    int base_period_ms() const;

    /// @brief 全部已注册数值周期一致时该周期在 periodOptions 的下标，不一致返回 -1
    /// @return 一致的周期下标，不一致返回 -1
    int uniform_period_index() const;

    /// @brief 当前选中模块的标识
    /// @return 模块标识，未选中时为空串
    QString selected_module() const { return selected_; }

    /// @brief 选中模块的展示名（命中插件取侧车 display_name，缺失回退模块标识）
    /// @return 展示名（无侧车 display_name 时为模块标识）
    QString selected_display_name() const;

    /// @brief 选中模块当前的数值列表
    /// @return 数值项列表
    QVariantList selected_values() const;

    /// @brief 统一设置所有数值的查询周期（index 为 periodOptions 下标）
    /// @param index periodOptions 的下标
    Q_INVOKABLE void applyAllPeriod(int index);

    /// @brief 启用/禁用插件（按插件文件名）
    /// @param file_name 插件文件名（动态库文件名）
    Q_INVOKABLE void togglePlugin(const QString& file_name);

    /// @brief 选中模块（用于数值展示弹窗）
    /// @param module_name 模块标识
    Q_INVOKABLE void selectModule(const QString& module_name);

    /// @brief 头图源：纯文件名交给 modulebanner 提供器，绝对 http(s) URL 先查本地缓存
    /// @param file_name 插件文件名（动态库文件名，提供器据此定位侧车目录）
    /// @param banner 侧车 banner 字段原值
    /// @return 可直接赋给 Image.source 的串；无图或不认识的写法返回空串
    Q_INVOKABLE QString bannerSource(const QString& file_name, const QString& banner);

    /// @brief 插件所需外部程序路径（侧车 requires.paths 与当前配置值）
    /// @param file_name 插件文件名（动态库文件名）
    /// @return 每项 {id, label, kind, value}
    Q_INVOKABLE QVariantList pluginPathRequirements(const QString& file_name);

    /// @brief 校验用户选择的路径：目录内自动查找所需程序，文件校验是否为所需程序
    /// @param file_name 插件文件名
    /// @param path_id 路径要求的 id
    /// @param path 用户选定的路径（本地路径）
    /// @return {ok, path, message}；ok 为真时 path 为校验后的路径
    Q_INVOKABLE QVariantMap validatePluginPath(const QString& file_name, const QString& path_id, const QString& path);

    /// @brief 保存插件路径到插件配置的 paths.<id> 并通知插件
    /// @param file_name 插件文件名
    /// @param path_id 路径要求的 id
    /// @param path 校验通过的本地路径
    /// @return 插件存在并写入成功返回 true
    Q_INVOKABLE bool setPluginPath(const QString& file_name, const QString& path_id, const QString& path);

    /// @brief 把 QML 文件对话框的 url 转成本地路径
    /// @param url file:// 地址
    /// @return 本地路径；非 file 地址原样返回
    Q_INVOKABLE QString localFilePath(const QUrl& url);

private:
    /// @brief 远程头图的本地缓存路径（<插件扫描目录>/<dll 主干名>/<文件名>）
    /// @param file_name 插件文件名（动态库文件名）
    /// @param banner 远程头图地址
    /// @return 缓存文件绝对路径；地址取不出可用文件名或插件目录未知时为空串
    static QString banner_cache_path(const QString& file_name, const QString& banner);

    /// @brief 命中本地缓存时给出 image:// 串，未命中时发起一次异步下载
    /// @param file_name 插件文件名
    /// @param banner 远程头图地址
    /// @return 可直接赋给 Image.source 的本地源；缓存尚未就绪返回空串
    QString cached_banner_source(const QString& file_name, const QString& banner);

    /// @brief 异步下载远程头图到缓存路径（同一路径只发起一次）
    /// @param banner 远程头图地址
    /// @param path 缓存目标路径
    void start_banner_download(const QString& banner, const QString& path);

    /// @brief 远程头图下载结束：写入缓存或记录失败，成功时驱动界面重新取源
    void on_banner_finished();

    QString selected_;
    QNetworkAccessManager* banner_network_ = nullptr; ///< 头图缓存下载的网络访问管理器（懒创建）
    QSet<QString> banner_cached_;                     ///< 已确认存在的缓存目标路径（命中后不再重复 stat）
    QSet<QString> banner_pending_;                    ///< 正在下载的缓存目标路径
    QSet<QString> banner_failed_;                     ///< 下载或写盘失败过的缓存目标路径（本次进程内不再重试）

signals:
    /// @brief 模块列表、周期或数值变化
    void dataChanged();
    /// @brief 选中模块或其数值变化
    void selectedChanged();

    /// @brief 插件启用/禁用结果（ok 为 false 时 error 为真实失败原因）
    /// @param file 插件文件名
    /// @param ok 是否启用成功
    /// @param error 失败原因（成功为空串）
    void pluginToggled(const QString& file, bool ok, const QString& error);
};
