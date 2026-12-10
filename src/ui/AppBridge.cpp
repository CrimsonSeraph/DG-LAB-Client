// Copyright (c) 2026 CrimsonSeraph(ltyy.leoyu@gmail.com)
// SPDX-License-Identifier: GPL-3.0-only

#include "core/DglabCoreHeaders.hpp"
#include "core/DebugLog_macros.hpp"

#include "AppBridge.h"
#include "AppVersion.h"

import Dglab.Core;

namespace {
    // 一次性反馈浮层的驻留时长
    constexpr int toast_duration_ms = 3000;
} // namespace

AppBridge::AppBridge(QObject* parent)
    : QObject(parent) {
    toast_timer_.setSingleShot(true);
    toast_timer_.setInterval(toast_duration_ms);
    // 定时器到期只清空文本：Toast 是否可见由 QML 绑定 toastText.length 决定
    QObject::connect(&toast_timer_, &QTimer::timeout, this, [this]() {
        toast_text_.clear();
        emit toastChanged();
    });
}

void AppBridge::initialize() {
    const auto& config = AppConfig::instance();
    app_name_ = QString::fromStdString(config.get_value<std::string>("app.name", "DG-LAB-Client"));
    app_version_ = QString::fromStdString(config.get_value<std::string>("app.version", APP_VERSION));
    LOG_MODULE("AppBridge", "initialize", LOG_INFO,
        "应用信息已就绪：" << app_name_.toStdString() << " " << app_version_.toStdString());
    emit appInfoChanged();
}

void AppBridge::set_current_page(int page) {
    if (page < 0 || page >= page_count() || page == current_page_) {
        return;
    }
    current_page_ = page;
    LOG_MODULE("AppBridge", "set_current_page", LOG_DEBUG, "页面切换到 " << page);
    emit currentPageChanged();
}

void AppBridge::navigate(int page) {
    set_current_page(page);
}

void AppBridge::openPluginDetail(const QString& plugin_key) {
    set_current_page(PluginCenterPage);
    if (plugin_key.isEmpty()) {
        LOG_MODULE("AppBridge", "openPluginDetail", LOG_DEBUG, "未指定插件键，只切到插件中心页");
        return;
    }
    LOG_MODULE("AppBridge", "openPluginDetail", LOG_INFO,
        "打开插件详情：" << plugin_key.toStdString());
    emit pluginDetailRequested(plugin_key);
}

void AppBridge::showToast(const QString& text, int level) {
    // 同一条提示连续重复只记一次：V4 未发现可用设备这类按次下达的路径会连发同一个 Toast
    static std::string last_toast_log;
    const std::string toast_log = std::to_string(level) + "|" + text.left(200).toStdString();
    if (toast_log != last_toast_log) {
        last_toast_log = toast_log;
        LOG_MODULE("AppBridge", "showToast", LOG_DEBUG,
            "界面提示（级别 " << level << "）：" << text.left(200).toStdString());
    }
    toast_text_ = text;
    toast_level_ = level;
    // 空文本立即隐藏；非空则重新起算 3 秒（连续消息只续期，不叠加多个倒计时）
    if (toast_text_.isEmpty()) {
        toast_timer_.stop();
    }
    else {
        toast_timer_.start();
    }
    emit toastChanged();
}

void AppBridge::setStatus(const QString& text, int level) {
    showToast(text, level);
}

// moc -i 的原始输出：元对象定义（自管 moc，见 cmake/Modules.cmake 的 dglab_add_module_moc）
#include "moc_AppBridge.inc"
