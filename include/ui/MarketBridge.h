// Copyright (c) 2026 CrimsonSeraph(ltyy.leoyu@gmail.com)
// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include <QByteArray>
#include <QElapsedTimer>
#include <QHash>
#include <QList>
#include <QObject>
#include <QString>
#include <QStringList>
#include <QVariantList>

class QJsonObject;
class QNetworkAccessManager;
class QNetworkReply;

// MarketBridge - 插件市场桥接（QML 上下文属性 market）
// 清单落盘：拉取成功后写 <config>/market/registry.json，启动只读这份缓存不联网
class MarketBridge : public QObject {
    Q_OBJECT
    Q_PROPERTY(QString sourceUrl READ source_url CONSTANT)
    Q_PROPERTY(bool loading READ loading NOTIFY stateChanged)
    Q_PROPERTY(QString lastError READ last_error NOTIFY stateChanged)
    Q_PROPERTY(QVariantList plugins READ plugins NOTIFY pluginsChanged)
    Q_PROPERTY(QString updatedAt READ updated_at NOTIFY pluginsChanged)

public:
    /// @brief 构造插件市场桥接
    /// @param parent 父对象
    explicit MarketBridge(QObject* parent = nullptr);

    /// @brief 接入模块管理器的安装进度与结果信号
    void initialize();

    /// @brief 清单源地址（app.market.registry_url）
    /// @return 清单源地址
    QString source_url() const { return source_url_; }
    /// @brief 是否正在拉取清单
    /// @return 正在拉取返回 true
    bool loading() const { return loading_; }
    /// @brief 最近一次刷新失败的原因
    /// @return 失败原因，刷新成功时为空串
    QString last_error() const { return last_error_; }
    /// @brief 插件清单条目（含已装版本、三态与下载进度）
    /// @return 每个插件一项的变体列表
    QVariantList plugins() const;
    /// @brief 清单生成时间（registry 的 generatedAt）
    /// @return 清单生成时间文本，未知时为空串
    QString updated_at() const { return updated_at_; }

    /// @brief 重新拉取插件清单
    Q_INVOKABLE void refresh();

    /// @brief 安装或更新指定插件；依赖缺失与平台无包都在下载前拒绝
    /// @param id 清单里的插件标识
    Q_INVOKABLE void install(const QString& id);

    /// @brief 该插件是否需要 SDK 不兼容确认
    /// @param id 清单里的插件标识
    /// @return 清单声明了 sdk 且宿主 SDK 不满足时返回 true
    Q_INVOKABLE bool sdk_confirmation_required(const QString& id);

    /// @brief SDK 不兼容提示文本
    /// @param id 清单里的插件标识
    /// @return 需要 SDK x.y，当前 a.b；兼容时为空串
    Q_INVOKABLE QString sdk_warning_for(const QString& id);

private:
    /// @brief 清单项（变体已按当前平台筛好）
    struct MarketItem {
        QString id;                  ///< 插件标识（与侧车 plugin.json 的 id 同一套）
        QString name;                ///< 显示名称
        QString version;             ///< 清单里的版本
        QString description;         ///< 一句话简介
        QString banner;              ///< 头图源（只有绝对 http(s) 地址才保留）
        QStringList tags;            ///< 标签
        QStringList dependencies;    ///< 依赖的插件标识
        QString download_url;        ///< 当前平台的下载地址（无可用变体为空）
        QString sha256;              ///< 当前平台安装包的 SHA256
        QString sdk_requirement;     ///< 所需 SDK 版本（清单 sdk 字段）
        QString sdk_warning;         ///< SDK 不兼容提示（兼容时为空串）
        bool sdk_compatible = true;  ///< 宿主 SDK 是否满足清单 sdk 要求（未声明按兼容处理）
        QString local_version;       ///< 本地已装版本（未装为空）
        QString status;              ///< install / update / installed / installing
        QString status_text;         ///< 状态文案
        QString action_text;         ///< 操作按钮文案
        QString error;               ///< 该项的失败原因
        bool has_variant = false;    ///< 当前平台是否存在可用安装包
        bool action_enabled = false; ///< 操作按钮是否可用
        double progress = 0.0;       ///< 下载进度 0-1
    };

    /// @brief 清单缓存目录（配置目录下的 market 子目录，配置目录取 AppConfig 的 ./config）
    /// @return 目录绝对路径
    static QString resolve_cache_dir();
    /// @brief 远程版本是否比本地版本新
    /// @param remote 清单版本
    /// @param local 本地版本
    /// @return 需要更新时返回 true
    static bool is_newer(const QString& remote, const QString& local);
    /// @brief 下载前被拒的安装：记一条警告并把失败结果发给界面
    /// @param id 清单里的插件标识
    /// @param reason 拒绝原因
    void reject_install(const QString& id, const QString& reason);
    /// @brief 本地已装插件版本表
    /// @return 插件标识到版本的映射（侧车缺失时版本为空串，目录名与侧车 id 各登记一次）
    QHash<QString, QString> installed_versions() const;
    /// @brief 当前平台键（windows-x64 / linux-arm64 等）
    /// @return 平台键，系统或架构无法判定时为空串
    QString platform_key() const;
    /// @brief 按清单 JSON 重建条目；正在安装的项保留进度
    /// @param root 清单根对象
    void apply_manifest(const QJsonObject& root);
    /// @brief 校验清单 JSON 并应用到条目表（网络与缓存两条路径共用）
    /// @param payload 清单原文
    /// @param fallback_time 清单缺 generatedAt 时用作清单时间的串
    /// @param error 失败原因（成功时不变）
    /// @return 应用成功返回 true
    bool apply_manifest_payload(const QByteArray& payload, const QString& fallback_time, QString& error);
    /// @brief 启动时读取清单缓存；缓存缺失或损坏都只按「无缓存」处理，不联网也不抛错
    /// @return 读到了可用缓存返回 true
    bool load_manifest_cache();
    /// @brief 把清单写入缓存；内容与已有缓存一致时跳过写盘
    /// @param payload 清单原文（写入前规范化为紧凑 JSON）
    /// @return 已是最新或写入成功返回 true
    bool store_manifest_cache(const QByteArray& payload);
    /// @brief 清单缓存文件路径（<缓存目录>/registry.json）
    /// @return 文件绝对路径
    QString manifest_cache_path() const;
    /// @brief 重算单项的三态、状态文案与按钮可用性
    /// @param item 清单项
    /// @param installing 该项是否正在安装
    void refresh_item_state(MarketItem& item, bool installing) const;
    /// @brief 按标识查找清单项
    /// @param id 插件标识
    /// @return 清单项指针，不存在返回 nullptr
    MarketItem* find_item(const QString& id);
    QNetworkAccessManager* network_ = nullptr; ///< 清单请求的网络访问管理器（懒创建）
    QNetworkReply* manifest_reply_ = nullptr;  ///< 当前清单请求回复
    QElapsedTimer fetch_timer_;                ///< 当前清单拉取的计时（只用于日志耗时）
    QList<MarketItem> items_;                  ///< 清单项（仅主线程访问）
    QString source_url_;                       ///< 清单源地址（config app.market.registry_url）
    QString updated_at_;                       ///< 清单生成时间（registry 的 generatedAt）
    QString last_error_;                       ///< 最近一次刷新失败的原因
    QString installing_id_;                    ///< 正在安装的插件标识（空串表示空闲）
    bool loading_ = false;                     ///< 是否正在拉取清单

signals:
    /// @brief 加载状态或错误信息变化
    void stateChanged();
    /// @brief 清单条目或清单生成时间变化
    void pluginsChanged();

    /// @brief 清单刷新结束
    /// @param ok 是否成功
    /// @param error 失败原因（成功为空）
    void refreshFinished(bool ok, const QString& error);

    /// @brief 安装结束（成功与失败都发）
    /// @param id 清单里的插件标识
    /// @param ok 是否成功
    /// @param error 失败原因（成功为空）
    void installFinished(const QString& id, bool ok, const QString& error);

private slots:
    /// @brief 清单请求结束：解析条目并重算三态
    void on_manifest_reply();
    /// @brief 插件包下载进度：回写到当前安装项
    /// @param target 安装目标目录名（下载阶段为空串）
    /// @param received 已接收字节数
    /// @param total 总字节数
    void on_install_progress(const QString& target, qint64 received, qint64 total);
    /// @brief 插件包安装结束：回写结果并重算该项的三态
    /// @param target 安装目标目录名
    /// @param ok 是否成功
    /// @param error 失败原因
    void on_install_finished(const QString& target, bool ok, const QString& error);
};
