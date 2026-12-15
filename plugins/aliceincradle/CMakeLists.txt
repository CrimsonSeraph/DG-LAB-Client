# Copyright (c) 2026 CrimsonSeraph(ltyy.leoyu@gmail.com)
# SPDX-License-Identifier: GPL-3.0-only

# Alice in Cradle 数据插件：宿主插件；游戏内桥接由 UnitySDK.BepInEx5 扩展提供
# 默认不参与 app 构建，只在 -DDGLAB_BUILD_PLUGINS=ON 时由根 CMakeLists.txt 扫描加入；
# 单独发布走 .github/workflows/plugin-release.yml（同样打开该开关）
# SOURCES 与 META_DIR 都相对本目录，宿主侧公共源码由 dgl_add_plugin 以工程根目录为基准补上
dgl_add_plugin(
	dgl_aliceincradle_plugin
	SOURCES
	AliceInCradlePlugin.h
	AliceInCradlePlugin.cpp
	QT_LIBS
	Qt::Core
	META_DIR
	meta
	EXTENSIONS
	unity_bepinex5
)
