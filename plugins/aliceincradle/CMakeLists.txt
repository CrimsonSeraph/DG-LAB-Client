# Copyright (c) 2026 CrimsonSeraph(ltyy.leoyu@gmail.com)
# SPDX-License-Identifier: GPL-3.0-only

# Alice in Cradle 数据插件：宿主插件与游戏内读取端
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
)

# 插件与宿主共用同一个 SDK 动态库；SDK 随应用分发，不打进插件 zip
target_link_libraries(dgl_aliceincradle_plugin PRIVATE dglab_plugin_sdk)

# 游戏内读取端：直接编 UnitySDK 与 SdkLog，不链接 Qt；仅 Windows 游戏，其它平台不出产物
if(WIN32)
	add_library(aliceincradle_reader SHARED
		ingame/AliceReader.h
		ingame/AliceReader.cpp
		${PROJECT_SOURCE_DIR}/src/plugin/UnitySDK.cpp
		${PROJECT_SOURCE_DIR}/src/plugin/SdkLog.cpp
	)
	target_compile_definitions(aliceincradle_reader PRIVATE DGLAB_SDK_BUILD)
	target_include_directories(aliceincradle_reader
		PRIVATE ${PROJECT_SOURCE_DIR}/include/plugin
	)
	target_link_libraries(aliceincradle_reader PRIVATE UnityResolve ws2_32)
	set_target_properties(aliceincradle_reader PROPERTIES PREFIX "")
	add_custom_command(
		TARGET aliceincradle_reader
		POST_BUILD
		COMMAND ${CMAKE_COMMAND} -E make_directory
			"$<TARGET_FILE_DIR:dgl_aliceincradle_plugin>/plugins/dgl_aliceincradle_plugin/ingame"
		COMMAND ${CMAKE_COMMAND} -E copy_if_different
			"$<TARGET_FILE:aliceincradle_reader>"
			"$<TARGET_FILE_DIR:dgl_aliceincradle_plugin>/plugins/dgl_aliceincradle_plugin/ingame"
		COMMENT "Copying aliceincradle_reader to plugins directory"
	)
	install(
		FILES "$<TARGET_FILE:aliceincradle_reader>"
		DESTINATION "${CMAKE_INSTALL_BINDIR}/plugins/dgl_aliceincradle_plugin/ingame"
	)
	# shim 由 dotnet 独立构建；构建产物落在插件输出目录时随安装包一起分发
	install(
		FILES "$<TARGET_FILE_DIR:dgl_aliceincradle_plugin>/plugins/dgl_aliceincradle_plugin/shim/AliceInCradleDglab.dll"
		DESTINATION "${CMAKE_INSTALL_BINDIR}/plugins/dgl_aliceincradle_plugin/shim"
		OPTIONAL
	)
endif()
