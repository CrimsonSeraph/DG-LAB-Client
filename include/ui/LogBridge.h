// Copyright (c) 2026 CrimsonSeraph(ltyy.leoyu@gmail.com)
// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include "DebugLog.h"
#include "LogExporter.h"

#include <QObject>
#include <QString>
#include <QStringList>
#include <QVariantList>

class QTimer;

// LogBridge - 界面日志桥接（QML 上下文属性 logBridge）
class LogBridge : public QObject {
    Q_OBJECT
    Q_PROPERTY(QVariantList messages READ messages NOTIFY messagesChanged)
    Q_PROPERTY(int levelFilter READ level_filter NOTIFY levelFilterChanged)
    Q_PROPERTY(int exportLevel READ export_level NOTIFY exportSettingsChanged)
    Q_PROPERTY(int exportRange READ export_range NOTIFY exportSettingsChanged)
    Q_PROPERTY(QString exportDir READ export_dir NOTIFY exportSettingsChanged)
    Q_PROPERTY(QString exportDirConfig READ export_dir_config NOTIFY exportSettingsChanged)
    Q_PROPERTY(QString lastExportPath READ last_export_path NOTIFY exportChanged)

public:
    /// @brief 构造界面日志桥接
    /// @param parent 父对象
    explicit LogBridge(QObject* parent = nullptr);
    /// @brief 析构：注销日志通道
    ~LogBridge() override;

    /// @brief 注册日志通道、启动自动日志并读取导出目录
    void initialize();

    /// @brief 当前过滤后的日志列表（供 QML 列表绑定）
    /// @return 日志项列表
    QVariantList messages() const { return messages_; }
    /// @brief 界面日志级别过滤
    /// @return 当前过滤级别（0 DEBUG / 1 INFO / 2 WARN / 3 ERROR）
    int level_filter() const { return level_filter_; }

    /// @brief 手动导出级别（0 DEBUG / 1 INFO / 2 WARN / 3 ERROR）
    /// @return 导出级别（0 DEBUG / 1 INFO / 2 WARN / 3 ERROR）
    int export_level() const;

    /// @brief 手动导出范围（0 仅该级别 / 1 该级别及以上 / 2 该级别及以下）
    /// @return 导出范围（0 仅该级别 / 1 该级别及以上 / 2 该级别及以下）
    int export_range() const;

    /// @brief 手动导出目录（相对路径解析后的绝对路径）
    /// @return 目录绝对路径
    QString export_dir() const;

    /// @brief 手动导出目录配置值原文（相对路径原样保留）
    /// @return 配置原文（相对路径原样保留）
    QString export_dir_config() const;

    /// @brief 最近一次成功导出的日志文件完整路径（未导出过为空）
    /// @return 文件完整路径（未导出过为空串）
    QString last_export_path() const { return last_export_path_; }

    /// @brief 清空界面日志缓存与列表
    Q_INVOKABLE void clear();
    /// @brief 按当前导出设置导出日志文件
    /// @return 导出成功返回 true
    Q_INVOKABLE bool exportLogs();

    /// @brief 重新根据当前级别过滤 all_messages_ 并刷新 UI（用于手动刷新或清空后恢复）
    Q_INVOKABLE void refresh();

    /// @brief 设置界面日志级别（0 DEBUG / 1 INFO / 2 WARN / 3 ERROR）
    /// @param level 级别（0 DEBUG / 1 INFO / 2 WARN / 3 ERROR）
    Q_INVOKABLE void setLevelFilter(int level);

    /// @brief 设置手动导出级别（0 DEBUG / 1 INFO / 2 WARN / 3 ERROR）
    /// @param level 导出级别（0 DEBUG / 1 INFO / 2 WARN / 3 ERROR）
    Q_INVOKABLE void setExportLevel(int level);

    /// @brief 设置手动导出范围（0 仅该级别 / 1 该级别及以上 / 2 该级别及以下）
    /// @param range 导出范围（0 仅该级别 / 1 该级别及以上 / 2 该级别及以下）
    Q_INVOKABLE void setExportRange(int range);

    /// @brief 设置手动导出目录（相对路径基于程序目录解析，目录不存在则创建）
    /// @return 成功返回 true；空路径或创建失败返回 false 并发出 statusMessage
    /// @param dir 目录（相对路径基于程序目录解析）
    Q_INVOKABLE bool setExportDir(const QString& dir);

private:
    /// @brief 日志通道回调：按级别过滤后缓存并合并刷新
    void on_log(const std::string& module, const std::string& method, LogLevel level,
        const std::string& message);
    /// @brief 把累积的日志追加进列表并广播
    void flush_pending();

    /// @brief 把手动导出设置写入 user.json 并通知界面
    void save_export_settings();

    QVariantList all_messages_; ///< 全量日志缓存（不受 UI 级别过滤影响）
    QVariantList messages_;     ///< 当前过滤后供 UI 显示的日志列表
    bool dirty_ = false;
    QTimer* flush_timer_ = nullptr;
    int level_filter_ = 0;
    QString last_export_path_;
    LogExporter exporter_;

signals:
    /// @brief 过滤后的日志列表变化
    void messagesChanged();
    /// @brief 界面日志级别过滤变化
    void levelFilterChanged();

    /// @brief 手动导出设置（级别 / 范围 / 目录）变化
    void exportSettingsChanged();

    /// @brief 导出成功（lastExportPath 已更新）
    void exportChanged();

    /// @brief 导出失败原因（成功不发出，成功走 exportChanged）
    /// @param message 失败原因
    void statusMessage(const QString& message);
};
