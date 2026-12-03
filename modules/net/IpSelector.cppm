// Copyright (c) 2026 CrimsonSeraph(ltyy.leoyu@gmail.com)
// SPDX-License-Identifier: GPL-3.0-only

// IpSelector 分区的接口单元，只放声明；实现单元见 src/net/IpSelector.cpp

module;

#include "net/DglabNetHeaders.hpp"

export module Dglab.Net:IpSelector;

// IpSelector - 中转服务的局域网 IPv4 地址选择器（QML 上下文属性 device.ipSelector）
export class IpSelector : public QObject {
    Q_OBJECT
    Q_PROPERTY(QVariantList candidates READ candidates NOTIFY candidatesChanged)
    Q_PROPERTY(QStringList blacklist READ blacklist NOTIFY listsChanged)
    Q_PROPERTY(QStringList whitelist READ whitelist NOTIFY listsChanged)
    Q_PROPERTY(QString selectedIp READ selected_ip NOTIFY selectedIpChanged)
    Q_PROPERTY(QString activeIp READ active_ip NOTIFY activeIpChanged)

public:
    /// @brief 构造网卡选择器
    /// @param parent 父对象
    explicit IpSelector(QObject* parent = nullptr);
    ~IpSelector() override = default;

    /// @brief 过滤后的候选网卡列表（name / description / address 三个字段）
    /// @return 网卡列表
    QVariantList candidates() const { return candidates_; }
    /// @brief 当前黑名单关键词（网卡名或描述包含则忽略）
    /// @return 关键词列表
    QStringList blacklist() const { return blacklist_; }
    /// @brief 当前白名单关键词（匹配则优先选择）
    /// @return 关键词列表
    QStringList whitelist() const { return whitelist_; }
    /// @brief 手动选中的地址（空字符串表示按名单自动选择）
    /// @return 地址；未手动选择时为空字符串
    QString selected_ip() const { return selected_ip_; }

    /// @brief 实际使用的地址：手动选中优先，其次按名单自动选择，都没有则回退 127.0.0.1
    /// @return 实际使用的地址
    QString active_ip() const;
    /// @brief 按名单自动选择地址（白名单优先，其次首个有效地址，无有效值回退 127.0.0.1）
    /// @return 自动选择的地址
    QString auto_select_ip() const;
    /// @brief 检查字符串是否包含任意关键词（大小写不敏感）
    /// @param str 待检查字符串
    /// @param keywords 关键词列表
    /// @return 命中任一关键词返回 true
    static bool contains_any_keyword(const QString& str, const QStringList& keywords);

    /// @brief 重新枚举候选地址并广播（名单变化或对话框打开时调用）
    Q_INVOKABLE void refresh_candidates();
    /// @brief 追加黑名单关键词并持久化
    /// @param keyword 关键词（空白或重复时忽略）
    /// @return 关键词被写入返回 true
    Q_INVOKABLE bool add_blacklist_keyword(const QString& keyword);
    /// @brief 删除黑名单关键词并持久化
    /// @param keyword 关键词
    /// @return 关键词被移除返回 true
    Q_INVOKABLE bool remove_blacklist_keyword(const QString& keyword);
    /// @brief 追加白名单关键词并持久化
    /// @param keyword 关键词（空白或重复时忽略）
    /// @return 关键词被写入返回 true
    Q_INVOKABLE bool add_whitelist_keyword(const QString& keyword);
    /// @brief 删除白名单关键词并持久化
    /// @param keyword 关键词
    /// @return 关键词被移除返回 true
    Q_INVOKABLE bool remove_whitelist_keyword(const QString& keyword);
    /// @brief 设置手动选中的地址并持久化（空字符串恢复自动选择）
    /// @param ip 选中的 IPv4 地址
    Q_INVOKABLE void set_selected_ip(const QString& ip);

signals:
    /// @brief 候选网卡列表变化时发出
    void candidatesChanged();
    /// @brief 黑白名单变化时发出
    void listsChanged();
    /// @brief 手动选中地址变化时发出
    void selectedIpChanged();
    /// @brief 实际使用地址变化时发出
    void activeIpChanged();

private:
    QVariantList candidates_; ///< 过滤后的候选网卡（name / description / address）
    QStringList blacklist_;   ///< 黑名单关键词（网卡名或描述包含则忽略）
    QStringList whitelist_;   ///< 白名单关键词（匹配则优先选择）
    QString selected_ip_;     ///< 手动选中的 IPv4 地址（空表示自动选择）

    /// @brief 判断网卡是否可作为候选（已启用、正在运行、非回环）
    /// @param interface 待判定网卡
    /// @return 可用返回 true
    static bool is_interface_usable(const QNetworkInterface& interface);
    /// @brief 取网卡描述（humanReadableName 为空时回退网卡名）
    /// @param interface 待描述网卡
    /// @return 网卡描述
    static QString describe_interface(const QNetworkInterface& interface);
    /// @brief 判断网卡是否被黑名单过滤
    /// @param interface 待判定网卡
    /// @return 被过滤返回 true
    bool is_interface_excluded(const QNetworkInterface& interface) const;
    /// @brief 取网卡的非回环 IPv4 地址（无则返回空字符串）
    /// @param interface 待取址网卡
    /// @return IPv4 地址；无则空字符串
    QString ipv4_of_interface(const QNetworkInterface& interface) const;
    /// @brief 从 user.json 读取名单与手动选中地址
    void load_config();
    /// @brief 把名单写入 user.json 并落盘
    void save_lists();
    /// @brief 把手动选中地址写入 user.json 并落盘
    void save_selected_ip();
};
