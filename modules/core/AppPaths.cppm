// Copyright (c) 2026 CrimsonSeraph(ltyy.leoyu@gmail.com)
// SPDX-License-Identifier: GPL-3.0-only

// AppPaths 分区的接口单元，只放声明；实现单元见 src/core/AppPaths.cpp

module;

#include "core/DglabCoreHeaders.hpp"

export module Dglab.Core:AppPaths;

// AppPaths - 全项目唯一的运行时路径解析入口
// 所有随包资源与配置目录的相对路径都要经此类换算为绝对路径
export class AppPaths {
public:
    /// @brief 可执行文件所在目录
    /// @return 归一化后的绝对目录路径
    static QString app_dir();

    /// @brief 资源根目录（macOS 为 bundle 的 Contents/Resources，其他平台为程序目录）
    /// @return 归一化后的绝对目录路径
    static QString resource_root();

    /// @brief 运行期可写的配置目录（macOS 为用户配置目录，其他平台为资源根目录下的 config）
    /// @return 归一化后的绝对目录路径
    static QString config_dir();

    /// @brief 把随包配置复制到配置目录，已存在的文件保留不覆盖
    /// @param error 输出错误信息（可选，失败时写入）
    /// @return 成功返回 true；源目录不存在视为成功
    static bool seed_config_dir(QString* error);

    /// @brief 把路径解析为资源目录下的绝对路径
    /// @param path 相对路径，为空时返回资源根目录，绝对路径原样归一化返回
    /// @return 归一化后的绝对路径
    static QString resolve_resource(const QString& path);

    /// @brief 把路径解析为程序目录下的绝对路径
    /// @param path 相对路径，为空时返回程序目录，绝对路径原样归一化返回
    /// @return 归一化后的绝对路径
    static QString resolve_app_relative(const QString& path);
};
