# Copyright (c) 2026 CrimsonSeraph(ltyy.leoyu@gmail.com)
# SPDX-License-Identifier: GPL-3.0-only

# 插件构建单元示例：复制本目录到 plugins/<你的插件名>/ 后改目标名与源码列表
# 根 CMakeLists.txt 在 -DDGLAB_BUILD_PLUGINS=ON 时扫描 plugins/*/CMakeLists.txt，无需改动根文件
dgl_add_plugin(
	dgl_example_plugin
	SOURCES
	ExamplePlugin.h
	ExamplePlugin.cpp
	QT_LIBS
	Qt::Core
	META_DIR
	meta
)

# 插件与宿主共用同一个 SDK 动态库，SDK 随应用分发，不打进插件包
target_link_libraries(dgl_example_plugin PRIVATE dglab_plugin_sdk)
