// Copyright (c) 2026 CrimsonSeraph(ltyy.leoyu@gmail.com)
// SPDX-License-Identifier: GPL-3.0-only

// AppPaths 分区的实现单元
// 模块声明之后不再出现 #include，项目头、Qt 头与标准库头全部留在 GMF

module;

#include "core/DglabCoreHeaders.hpp"

#include "core/DebugLog_macros.hpp"

#include <QCoreApplication>
#include <QDir>
#include <QStandardPaths>
#include <QStringList>

module Dglab.Core;

// 主模块实现单元对分区没有隐式可见性：自己的分区也要显式 import
import :AppPaths;
import :DebugLog;

namespace {
    /// @brief 把相对路径解析到指定基准目录，绝对路径原样归一化
    /// @param base 基准目录绝对路径
    /// @param path 相对或绝对路径，为空时返回基准目录
    /// @return 归一化后的绝对路径
    QString resolve_from(const QString& base, const QString& path) {
        if (path.isEmpty()) {
            return QDir::cleanPath(base);
        }
        if (QDir::isAbsolutePath(path)) {
            return QDir::cleanPath(path);
        }
        return QDir::cleanPath(QDir(base).filePath(path));
    }
}

QString AppPaths::app_dir() { return QDir::cleanPath(QCoreApplication::applicationDirPath()); }

QString AppPaths::resource_root() {
#ifdef Q_OS_MACOS
    return QDir::cleanPath(app_dir() + "/../Resources");
#else
    return app_dir();
#endif
}

QString AppPaths::config_dir() {
#ifdef Q_OS_MACOS
    // 每次现取，避免 bundle 移动后残留旧路径
    const QString app_config = QStandardPaths::writableLocation(QStandardPaths::AppConfigLocation);
    if (app_config.isEmpty()) {
        return QDir::cleanPath(resource_root() + "/config");
    }
    return QDir::cleanPath(app_config);
#else
    return QDir::cleanPath(resource_root() + "/config");
#endif
}

bool AppPaths::seed_config_dir(QString* error) {
#ifdef Q_OS_MACOS
    const QString target_dir = config_dir();
    if (!QDir().mkpath(target_dir)) {
        if (error != nullptr) {
            *error = QStringLiteral("无法创建配置目录: ") + target_dir;
        }
        return false;
    }

    const QDir source_dir(resource_root() + "/config");
    if (!source_dir.exists()) {
        return true;
    }

    const QDir target(target_dir);
    const QStringList names = source_dir.entryList(QStringList() << "*.json", QDir::Files);
    LOG_MODULE("AppPaths", "seed_config_dir", LOG_DEBUG,
        "配置目录播种开始: " << target_dir.toStdString() << "，候选配置数 " << names.size());
    for (const QString& name : names) {
        const QString source_path = source_dir.filePath(name);
        const QString target_path = target.filePath(name);
        // 用户改写优先，已存在的配置不覆盖
        if (QFile::exists(target_path)) {
            continue;
        }
        if (!QFile::copy(source_path, target_path)) {
            if (error != nullptr) {
                *error = QStringLiteral("无法复制配置文件: ") + source_path + QStringLiteral(" -> ") + target_path;
            }
            return false;
        }
        LOG_MODULE("AppPaths", "seed_config_dir", LOG_INFO, "已播种配置文件: " << name.toStdString());
    }
    LOG_MODULE("AppPaths", "seed_config_dir", LOG_INFO, "配置目录播种完成: " << target_dir.toStdString());
    return true;
#else
    // 其他平台的配置目录就在资源目录内，无需播种
    Q_UNUSED(error);
    LOG_MODULE("AppPaths", "seed_config_dir", LOG_DEBUG, "配置目录无需播种: " << config_dir().toStdString());
    return true;
#endif
}

QString AppPaths::resolve_resource(const QString& path) {
    return resolve_from(resource_root(), path);
}

QString AppPaths::resolve_app_relative(const QString& path) {
    return resolve_from(app_dir(), path);
}
