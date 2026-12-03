// Copyright (c) 2026 CrimsonSeraph(ltyy.leoyu@gmail.com)
// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include <QObject>
#include <QPointer>
#include <QStringList>
#include <QSystemTrayIcon>

class QAction;
class QMenu;
class QQuickWindow;

// TrayController - 系统托盘常驻（QML 上下文属性 tray）
class TrayController : public QObject {
    Q_OBJECT
    Q_PROPERTY(bool available READ available CONSTANT)

public:
    /// @brief 构造托盘控制器
    /// @param parent 父对象
    explicit TrayController(QObject* parent = nullptr);
    /// @brief 析构：撤掉托盘图标与菜单
    ~TrayController() override;

    /// @brief 创建托盘图标与菜单；系统托盘不可用时只记录一次告警并降级
    void initialize();

    /// @brief 绑定主窗口与迷你窗（engine.load 之后调用）
    /// @param main_window 主窗口
    /// @param mini_window 迷你窗，可为空
    void attach(QQuickWindow* main_window, QQuickWindow* mini_window);

    /// @brief 系统托盘能力（shell 是否提供通知区域），不代表本应用图标真的显示在其中
    /// @return 通知区域可用返回 true
    bool available() const { return available_; }

    /// @brief 托盘图标当前是否显示在常显区（false 表示被系统收进隐藏区）
    /// @return 图标显示在通知区域返回 true，被系统收进隐藏区返回 false
    bool reachable() const;


    /// @brief 托盘菜单项文本（启动日志与自检用）
    /// @return 菜单项文本列表
    QStringList menu_texts() const;

    /// @brief 主窗口关闭请求：托盘图标在通知区域时隐藏主窗口，否则结束应用
    Q_INVOKABLE void handleMainWindowClose();

signals:
    /// @brief 托盘发起退出（发出时配置已保存）
    void quitRequested();

private slots:
    /// @brief 托盘菜单「显示主窗口」：恢复并激活主窗口
    void on_show_main_window();
    /// @brief 托盘菜单「显示迷你窗」：恢复并激活迷你窗
    void on_show_mini_window();
    /// @brief 托盘菜单「退出」：配置保存后结束应用
    void on_quit();
    /// @brief 托盘图标被激活时恢复对应窗口
    /// @param reason 激活方式
    void on_tray_activated(QSystemTrayIcon::ActivationReason reason);

private:
    /// @brief 恢复窗口：显示、抬升并请求激活
    /// @param window 目标窗口，为空时忽略
    void show_window(QQuickWindow* window);
    /// @brief 保存配置、撤掉托盘图标并结束事件循环
    void quit_application();

    QSystemTrayIcon* tray_ = nullptr;
    QMenu* menu_ = nullptr;
    QAction* show_main_action_ = nullptr;
    QAction* show_mini_action_ = nullptr;
    QAction* quit_action_ = nullptr;
    QPointer<QQuickWindow> main_window_;
    QPointer<QQuickWindow> mini_window_;
    bool available_ = false;
};