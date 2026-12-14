# Copyright (c) 2026 CrimsonSeraph(ltyy.leoyu@gmail.com)
# SPDX-License-Identifier: GPL-3.0-only

# CS2 GSI 插件：独立的 CMake 构建单元
# 默认不参与 app 构建，只在 -DDGLAB_BUILD_PLUGINS=ON 时由根 CMakeLists.txt 扫描加入；
# 单独发布走 .github/workflows/plugin-release.yml（同样打开该开关）
# SOURCES 与 META_DIR 都相对本目录，宿主侧公共源码由 dgl_add_plugin 以工程根目录为基准补上
dgl_add_plugin(
	dgl_gsi_plugin
	SOURCES
	CS2GsiPlugin.h
	CS2GsiPlugin.cpp
	QT_LIBS
	Qt::Core
	Qt::Network
	META_DIR
	meta
)

# 插件与宿主共用同一个 SDK 动态库；SDK 随应用分发，不打进插件 zip
target_link_libraries(dgl_gsi_plugin PRIVATE dglab_plugin_sdk)
