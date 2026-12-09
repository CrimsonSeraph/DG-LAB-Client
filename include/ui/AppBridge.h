// Copyright (c) 2026 CrimsonSeraph(ltyy.leoyu@gmail.com)
// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include "AppVersion.h"

#include <QObject>
#include <QString>
#include <QTimer>

// AppBridge - 应用级状态桥接（QML 上下文属性 app）
// 职责：向 QML 暴露只读应用信息（名称/版本）、页面导航状态与一次性反馈浮层（Toast）
class AppBridge : public QObject {
    Q_OBJECT
    Q_PROPERTY(QString appName READ app_name NOTIFY appInfoChanged)
    Q_PROPERTY(QString appVersion READ app_version NOTIFY appInfoChanged)
    Q_PROPERTY(int currentPage READ current_page WRITE set_current_page NOTIFY currentPageChanged)
    Q_PROPERTY(int pageCount READ page_count CONSTANT)
    // 兼容保留：setStatus 转调 showToast，状态栏不绑定这两个属性
    Q_PROPERTY(QString statusText READ status_text NOTIFY statusTextChanged)
    Q_PROPERTY(int statusLevel READ status_level NOTIFY statusTextChanged)
    Q_PROPERTY(QString toastText READ toast_text NOTIFY toastChanged)
    Q_PROPERTY(int toastLevel READ toast_level NOTIFY toastChanged)

public:
    enum Page {
        HomePage = 0,
        ConfigPage = 1,
        AboutPage = 2,
        PluginCenterPage = 3,
        WavePage = 4,
        MiniGamePage = 5,
        LogPage = 6,
        DevicePage = 7,
        MarketPage = 8
    };
    Q_ENUM(Page)

    /// @brief 反馈消息级别（0=info / 1=success / 2=warning / 3=danger），同时决定 Toast 描边色
    enum StatusLevel {
        StatusInfo = 0,
        StatusSuccess = 1,
        StatusWarning = 2,
        StatusDanger = 3
    };
    Q_ENUM(StatusLevel)

    /// @brief 构造应用级桥接
    /// @param parent 父对象
    explicit AppBridge(QObject* parent = nullptr);

    /// @brief 从配置读取应用名称与版本
    void initialize();

    /// @brief 应用名称
    /// @return 应用名称文本
    QString app_name() const { return app_name_; }
    /// @brief 应用版本号
    /// @return 版本号文本
    QString app_version() const { return app_version_; }
    /// @brief 当前页面
    /// @return 页码（Page 枚举值）
    int current_page() const { return current_page_; }
    /// @brief 页面总数（Page 枚举项数）
    /// @return 页面总数
    int page_count() const { return static_cast<int>(Page::MarketPage) + 1; }
    /// @brief 兼容保留的状态栏文本
    /// @return 文本（与最近一次 Toast 同源）
    QString status_text() const { return status_text_; }
    /// @brief 兼容保留的状态栏级别
    /// @return 级别（StatusLevel）
    int status_level() const { return status_level_; }
    /// @brief 当前提示浮层文本
    /// @return 文本，无提示时为空串
    QString toast_text() const { return toast_text_; }
    /// @brief 当前提示浮层级别
    /// @return 级别（StatusLevel）
    int toast_level() const { return toast_level_; }

    /// @brief 写入当前页面（QML 写 currentPage 的入口）
    /// @param page 目标页码（Page 枚举，越界时忽略）
    void set_current_page(int page);
    /// @brief 切换到指定页面
    /// @param page 目标页码（Page 枚举，越界时忽略）
    Q_INVOKABLE void navigate(int page);

    /// @brief 打开指定插件的详情页（目标插件不存在时只切页并提示）
    /// @param plugin_key 插件键（插件文件名或模块标识，两者都接受）
    Q_INVOKABLE void openPluginDetail(const QString& plugin_key);

    /// @brief 弹出一次性反馈浮层；空文本立即隐藏
    /// @param text 提示文本（空串时立即隐藏）
    /// @param level 提示级别（StatusLevel）
    Q_INVOKABLE void showToast(const QString& text, int level = StatusInfo);

    /// @brief 兼容旧调用点：等价于 showToast
    /// @param text 提示文本
    /// @param level 提示级别（StatusLevel）
    Q_INVOKABLE void setStatus(const QString& text, int level = StatusInfo);

private:
    QString app_name_ = QStringLiteral("DG-LAB-Client");
    QString app_version_ = QStringLiteral(APP_VERSION);
    int current_page_ = HomePage;
    QString status_text_;
    int status_level_ = StatusInfo;
    QString toast_text_;
    int toast_level_ = StatusInfo;
    QTimer toast_timer_;

signals:
    /// @brief 应用名称或版本变化
    void appInfoChanged();
    /// @brief 当前页面变化
    void currentPageChanged();
    /// @brief 状态栏文本或级别变化
    void statusTextChanged();
    /// @brief 提示浮层文本或级别变化
    void toastChanged();

    /// @brief 请求定位到指定插件详情（由 UiConnector 在插件中心页设置选中项）
    /// @param plugin_key 插件键
    void pluginDetailRequested(const QString& plugin_key);
};
