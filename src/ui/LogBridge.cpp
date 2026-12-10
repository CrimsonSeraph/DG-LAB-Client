// Copyright (c) 2026 CrimsonSeraph(ltyy.leoyu@gmail.com)
// SPDX-License-Identifier: GPL-3.0-only

#include "core/DglabCoreHeaders.hpp"
#include "core/DebugLog_macros.hpp"

#include "LogBridge.h"

#include <QDir>
#include <QFileInfo>
#include <QMetaObject>
#include <QTimer>

#include <algorithm>

import Dglab.Core;

namespace {

    constexpr int kMaxMessages = 400;

    /// @brief 手动日志目录下最近写入的日志文件
    /// @param dir 日志目录
    /// @return 日志文件路径；目录为空时返回空串
    QString newest_export_file(const QString& dir) {
        const QFileInfoList files = QDir(dir).entryInfoList({QStringLiteral("log_*.txt")}, QDir::Files, QDir::Time);
        return files.isEmpty() ? QString() : files.first().absoluteFilePath();
    }

    /// @brief 日志级别转展示文本
    /// @param level 日志级别
    /// @return 展示文本
    QString level_text(LogLevel level) {
        switch (level) {
        case LOG_DEBUG: return QStringLiteral("DEBUG");
        case LOG_INFO: return QStringLiteral("INFO");
        case LOG_WARN: return QStringLiteral("WARN");
        case LOG_ERROR: return QStringLiteral("ERROR");
        default: return QStringLiteral("NONE");
        }
    }

} // namespace

LogBridge::LogBridge(QObject* parent)
    : QObject(parent) {
}

LogBridge::~LogBridge() {
    // 先摘掉自己的日志通道：本对象先于配置单例析构，配置单例在静态析构期仍会 save_all()
    DebugLog::instance().unregister_log_sink("qt_ui");
}

void LogBridge::initialize() {
    exporter_.load_settings();
    exporter_.start_auto_log();

    flush_timer_ = new QTimer(this);
    flush_timer_->setInterval(200);
    connect(flush_timer_, &QTimer::timeout, this, &LogBridge::flush_pending);
    flush_timer_->start();

    level_filter_ = AppConfig::instance().get_value<int>("app.log.ui_log_level", 0);

    LogSink sink;
    sink.min_level = LOG_DEBUG; // 固定为 DEBUG，拦截所有日志，交由 refresh 过滤
    sink.callback = [this](const std::string& module, const std::string& method, LogLevel level,
                        const std::string& message) { on_log(module, method, level, message); };
    DebugLog::instance().register_log_sink("qt_ui", sink);
    // 底层通道级别不按 level_filter_ 限制，切回 DEBUG 时仍可回看历史日志
    DebugLog::instance().set_log_sink_level("qt_ui", LOG_DEBUG);

    LOG_MODULE("LogBridge", "initialize", LOG_INFO,
        "日志桥接初始化完成：界面级别 " << level_filter_ << "，刷新间隔 200 ms");

    emit levelFilterChanged();
}

int LogBridge::export_level() const {
    return exporter_.manual_settings().level;
}

int LogBridge::export_range() const {
    const LogExporter::ManualSettings& settings = exporter_.manual_settings();
    if (settings.only_level) {
        return 0;
    }
    return settings.level_above ? 1 : 2;
}

QString LogBridge::export_dir() const {
    return exporter_.manual_dir_absolute();
}

QString LogBridge::export_dir_config() const {
    return QString::fromStdString(exporter_.manual_settings().dir);
}

void LogBridge::clear() {
    LOG_MODULE("LogBridge", "clear", LOG_DEBUG, "清空日志面板：" << all_messages_.size() << " 条");
    all_messages_.clear();
    messages_.clear();
    emit messagesChanged();
}

bool LogBridge::exportLogs() {
    QStringList lines;
    for (const auto& item : messages_) {
        lines.append(item.toMap().value(QStringLiteral("text")).toString());
    }
    QString error;
    const bool ok = exporter_.export_log(lines.join(QLatin1Char('\n')), &error);
    if (!ok) {
        LOG_MODULE("LogBridge", "exportLogs", LOG_WARN, "日志导出失败：" << error.toStdString());
        emit statusMessage(QStringLiteral("日志导出失败：") + error);
        return false;
    }
    // 导出器内部按时间戳生成文件名，不回传路径：取目录中最新写入的那份作为本次结果
    last_export_path_ = newest_export_file(export_dir());
    LOG_MODULE("LogBridge", "exportLogs", LOG_INFO,
        "导出日志 " << lines.size() << " 行到 " << last_export_path_.toStdString());
    emit exportChanged();
    return true;
}

void LogBridge::refresh() {
    messages_.clear();
    for (const QVariant& v : all_messages_) {
        if (v.toMap().value(QStringLiteral("level")).toInt() >= level_filter_) {
            messages_.append(v);
        }
    }
    emit messagesChanged();
}

void LogBridge::setLevelFilter(int level) {
    const int new_level = std::clamp(level, 0, 4);
    if (level_filter_ == new_level) {
        return;
    }
    level_filter_ = new_level;

    auto& config = AppConfig::instance();
    config.set_value<int>("app.log.ui_log_level", level_filter_);
    config.save_all();
    LOG_MODULE("LogBridge", "setLevelFilter", LOG_INFO, "日志面板级别切换为 " << level_filter_);
    emit levelFilterChanged();

    // 切换级别后，立即重新过滤并刷新显示
    refresh();
}

void LogBridge::setExportLevel(int level) {
    LogExporter::ManualSettings settings = exporter_.manual_settings();
    settings.level = std::clamp(level, 0, 3);
    exporter_.set_manual_settings(settings);
    save_export_settings();
    LOG_MODULE("LogBridge", "setExportLevel", LOG_DEBUG, "手动导出级别设置为 " << settings.level);
}

void LogBridge::setExportRange(int range) {
    LogExporter::ManualSettings settings = exporter_.manual_settings();
    const int clamped = std::clamp(range, 0, 2);
    settings.only_level = (clamped == 0);
    settings.level_above = (clamped != 2);
    exporter_.set_manual_settings(settings);
    save_export_settings();
    LOG_MODULE("LogBridge", "setExportRange", LOG_DEBUG,
        "手动导出范围设置为 " << clamped << "（0 仅该级别 / 1 及以上 / 2 及以下）");
}

bool LogBridge::setExportDir(const QString& dir) {
    const QString trimmed = dir.trimmed();
    if (trimmed.isEmpty()) {
        LOG_MODULE("LogBridge", "setExportDir", LOG_WARN, "导出目录为空，已拒绝");
        emit statusMessage(QStringLiteral("导出目录不能为空"));
        return false;
    }
    // 相对路径按程序目录解析
    QDir target(trimmed);
    if (target.isRelative()) {
        target.setPath(AppPaths::resolve_app_relative(trimmed));
    }
    if (!target.exists() && !QDir().mkpath(target.absolutePath())) {
        LOG_MODULE("LogBridge", "setExportDir", LOG_WARN,
            "导出目录创建失败：" << target.absolutePath().toStdString());
        emit statusMessage(QStringLiteral("导出目录创建失败：") + target.absolutePath());
        return false;
    }
    LogExporter::ManualSettings settings = exporter_.manual_settings();
    settings.dir = trimmed.toStdString();
    exporter_.set_manual_settings(settings);
    save_export_settings();
    LOG_MODULE("LogBridge", "setExportDir", LOG_INFO, "日志导出目录设置为 " << settings.dir);
    return true;
}

void LogBridge::on_log(const std::string& module, const std::string& method, LogLevel level,
    const std::string& message) {
    // 日志可能来自任意线程：统一排队到主线程处理
    const QString line = QStringLiteral("[%1] %2::%3  %4")
                             .arg(level_text(level), QString::fromStdString(module),
                                 QString::fromStdString(method), QString::fromStdString(message));
    const int level_value = static_cast<int>(level);
    const QString level_name = level_text(level);
    QMetaObject::invokeMethod(
        this,
        [this, line, level_value, level_name]() {
            QVariantMap item;
            item.insert(QStringLiteral("level"), level_value);
            item.insert(QStringLiteral("levelText"), level_name);
            item.insert(QStringLiteral("text"), line);
            all_messages_.append(item);
            dirty_ = true;
        },
        Qt::QueuedConnection);
}

void LogBridge::flush_pending() {
    if (!dirty_) {
        return;
    }
    dirty_ = false;
    if (all_messages_.size() > kMaxMessages) {
        all_messages_ = all_messages_.mid(all_messages_.size() - kMaxMessages);
    }
    // 数据变动后，重新按当前级别过滤并刷新 UI 列表
    refresh();
}

void LogBridge::save_export_settings() {
    // 只写手动导出的四项键：自动日志设置不归本桥接维护，避免顺带重写 app.log.auto.*
    auto& config = AppConfig::instance();
    const LogExporter::ManualSettings& settings = exporter_.manual_settings();
    config.set_value_with_name<int>("app.log.manual.export_level", settings.level, "user");
    config.set_value_with_name<bool>("app.log.manual.export_only_level", settings.only_level, "user");
    config.set_value_with_name<bool>("app.log.manual.export_level_above", settings.level_above, "user");
    config.set_value_with_name<std::string>("app.log.manual.export_dir", settings.dir, "user");
    config.save_all();
    emit exportSettingsChanged();
}

// moc -i 的原始输出：元对象定义（
#include "moc_LogBridge.inc"
