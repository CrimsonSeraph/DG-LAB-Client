// Copyright (c) 2026 CrimsonSeraph(ltyy.leoyu@gmail.com)
// SPDX-License-Identifier: GPL-3.0-only

#include "core/DglabCoreHeaders.hpp"

#include "DebugLog.h"
#include "TrayController.h"

#include <QAction>
#include <QCoreApplication>
#include <QIcon>
#include <QMenu>
#include <QQuickWindow>
#include <QRect>

import Dglab.Core;

namespace {

    // 托盘图标：复用窗口图标资源，按托盘像素尺寸取多档
    QIcon tray_icon() {
        QIcon icon;
        icon.addFile(QStringLiteral(":/icon/assets/icon/dglab-client-256.png"));
        icon.addFile(QStringLiteral(":/icon/assets/icon/dglab-client-64.png"));
        icon.addFile(QStringLiteral(":/icon/assets/icon/dglab-client-32.png"));
        icon.addFile(QStringLiteral(":/icon/assets/icon/dglab-client-16.png"));
        return icon;
    }

} // namespace

TrayController::TrayController(QObject* parent)
    : QObject(parent) {
}

TrayController::~TrayController() {
    if (tray_ != nullptr) {
        tray_->setContextMenu(nullptr);
        tray_->hide();
    }
    delete menu_;
    menu_ = nullptr;
}

void TrayController::initialize() {
    available_ = QSystemTrayIcon::isSystemTrayAvailable();
    if (!available_) {
        LOG_MODULE("TrayController", "initialize", LOG_WARN,
            "系统托盘不可用：主窗口关闭将直接退出，不提供托盘常驻");
        return;
    }

    tray_ = new QSystemTrayIcon(tray_icon(), this);
    tray_->setToolTip(QStringLiteral("DG-LAB-Client"));

    menu_ = new QMenu();
    show_main_action_ = menu_->addAction(QStringLiteral("显示主窗口"));
    show_mini_action_ = menu_->addAction(QStringLiteral("显示迷你窗"));
    quit_action_ = menu_->addAction(QStringLiteral("退出"));
    connect(show_main_action_, &QAction::triggered, this, &TrayController::on_show_main_window);
    connect(show_mini_action_, &QAction::triggered, this, &TrayController::on_show_mini_window);
    connect(quit_action_, &QAction::triggered, this, &TrayController::on_quit);

    tray_->setContextMenu(menu_);
    connect(tray_, &QSystemTrayIcon::activated, this, &TrayController::on_tray_activated);
    tray_->show();

    LOG_MODULE("TrayController", "initialize", LOG_INFO,
        "托盘已就绪，菜单 " << menu_texts().size() << " 项: "
                            << menu_texts().join(QStringLiteral(" / ")).toStdString());
    if (!reachable()) {
        LOG_MODULE("TrayController", "initialize", LOG_WARN,
            "托盘图标不在通知区域（Windows 11 把新图标收进折叠区，应用无法强制显示）："
            "主窗口关闭将直接退出；把图标从折叠区拖到常显区域后才会常驻");
    }
}

bool TrayController::reachable() const {
    if (tray_ == nullptr || !tray_->isVisible()) {
        return false;
    }
#ifdef Q_OS_WIN
    // 图标在通知区域时 shell 给出非空矩形，被收进折叠区时给出空矩形
    return !tray_->geometry().isEmpty();
#else
    return true;
#endif
}

void TrayController::attach(QQuickWindow* main_window, QQuickWindow* mini_window) {
    main_window_ = main_window;
    mini_window_ = mini_window;
    if (main_window_.isNull()) {
        LOG_MODULE("TrayController", "attach", LOG_WARN, "主窗口为空，托盘菜单无法恢复主窗口");
    }
    if (mini_window_.isNull()) {
        LOG_MODULE("TrayController", "attach", LOG_WARN, "迷你窗为空，托盘菜单无法显示迷你窗");
    }
}

QStringList TrayController::menu_texts() const {
    QStringList texts;
    if (menu_ == nullptr) {
        return texts;
    }
    for (QAction* action : menu_->actions()) {
        if (!action->isSeparator()) {
            texts.append(action->text());
        }
    }
    return texts;
}

void TrayController::handleMainWindowClose() {
    // 隐藏到托盘的前提是图标真的在通知区域里：图标收在折叠区时用户够不到托盘菜单，
    // 隐藏窗口只会留下一个看不见、也退不掉的进程，此时按关闭即退出处理
    if (reachable() && !main_window_.isNull()) {
        main_window_->hide();
        LOG_MODULE("TrayController", "handleMainWindowClose", LOG_DEBUG, "主窗口已隐藏到托盘");
        return;
    }
    if (main_window_.isNull()) {
        LOG_MODULE("TrayController", "handleMainWindowClose", LOG_WARN, "主窗口指针已失效：主窗口关闭即退出应用");
    }
    else {
        LOG_MODULE("TrayController", "handleMainWindowClose", LOG_INFO,
            "托盘图标不在通知区域（系统折叠区）：主窗口关闭即退出应用");
    }
    quit_application();
}

void TrayController::on_show_main_window() {
    show_window(main_window_);
}

void TrayController::on_show_mini_window() {
    show_window(mini_window_);
}

void TrayController::on_quit() {
    emit quitRequested();
    quit_application();
}

// 双击图标恢复主窗口；右键菜单由 setContextMenu 自行弹出
void TrayController::on_tray_activated(QSystemTrayIcon::ActivationReason reason) {
    if (reason == QSystemTrayIcon::DoubleClick) {
        show_window(main_window_);
    }
}

void TrayController::show_window(QQuickWindow* window) {
    if (window == nullptr) {
        LOG_MODULE("TrayController", "show_window", LOG_WARN, "目标窗口为空，无法显示");
        return;
    }
    if (window->windowState() & Qt::WindowMinimized) {
        window->showNormal();
    }
    else {
        window->show();
    }
    window->raise();
    window->requestActivate();
}

void TrayController::quit_application() {
    LOG_MODULE("TrayController", "quit_application", LOG_INFO, "退出应用：保存配置并结束事件循环");
    AppConfig::instance().save_all();
    if (tray_ != nullptr) {
        tray_->hide();
    }
    QCoreApplication::quit();
}

// moc -i 的原始输出：元对象定义（自管 moc，见 cmake/Modules.cmake 的 dglab_add_module_moc）
#include "moc_TrayController.inc"
