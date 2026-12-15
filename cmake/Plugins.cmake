# Copyright (c) 2026 CrimsonSeraph(ltyy.leoyu@gmail.com)
# SPDX-License-Identifier: GPL-3.0-only

function(dgl_add_plugin _target)
	cmake_parse_arguments(ARG "" "" "SOURCES;QT_LIBS;META_DIR;EXTENSIONS" ${ARGN})
	if(NOT ARG_SOURCES)
		message(FATAL_ERROR "dgl_add_plugin(${_target}): 缺少 SOURCES")
	endif()

	# 宿主侧的公共源码与头文件一律以工程根目录为基准：插件在自己的
	# plugins/<插件>/CMakeLists.txt 里调用本函数，CMAKE_CURRENT_SOURCE_DIR
	# 此时指向插件目录，相对路径会解析到插件目录下
	add_library(${_target} SHARED
		${ARG_SOURCES}
		# ModuleValue 为纯 C++ 模型，编入插件以便插件侧构造数值
		${PROJECT_SOURCE_DIR}/src/module/ModuleValue.cpp
	)
	target_compile_definitions(${_target} PRIVATE PLUGIN_BUILD)
	target_include_directories(${_target}
		PRIVATE
			${PROJECT_SOURCE_DIR}/include/plugin
			${PROJECT_SOURCE_DIR}/include/module
	)
	if(ARG_QT_LIBS)
		target_link_libraries(${_target} PRIVATE ${ARG_QT_LIBS})
	endif()
	# 扩展依赖：链接扩展接口目标（自动带上核心 SDK 与 PathFinder）
	foreach(_ext IN LISTS ARG_EXTENSIONS)
		if(_ext STREQUAL "unity_bepinex5")
			target_link_libraries(${_target} PRIVATE dglab_sdk_unity_bepinex5)
		else()
			message(FATAL_ERROR "dgl_add_plugin(${_target}): 未知扩展 ${_ext}")
		endif()
	endforeach()
	# 主干名恒等于目标名，侧车目录名才能与之对应
	set_target_properties(${_target} PROPERTIES PREFIX "")

	# 展示元数据侧车与动态库同位复制（未指定 META_DIR 时不追加）
	set(_meta_commands)
	set(_meta_dirs)
	if(ARG_META_DIR)
		# 侧车目录相对插件自己的源码目录解析（调用点是 plugins/<插件>/CMakeLists.txt），
		# 在配置期解析为绝对路径，构建后复制与安装共用
		foreach(_meta IN LISTS ARG_META_DIR)
			get_filename_component(_meta_abs
				"${_meta}"
				ABSOLUTE
				BASE_DIR
				"${CMAKE_CURRENT_SOURCE_DIR}"
			)
			list(APPEND _meta_dirs "${_meta_abs}")
		endforeach()
		list(APPEND _meta_commands
			COMMAND
			${CMAKE_COMMAND}
			-E
			make_directory
			"$<TARGET_FILE_DIR:${PROJECT_NAME}>/plugins/${_target}"
		)
		foreach(_meta IN LISTS _meta_dirs)
			list(APPEND _meta_commands
				COMMAND
				${CMAKE_COMMAND}
				-E
				copy_directory
				"${_meta}"
				"$<TARGET_FILE_DIR:${PROJECT_NAME}>/plugins/${_target}"
			)
		endforeach()
		# 构建期检测到扩展：向复制后的 plugin.json 注入扩展要求（platforms / requires.paths[].files）
		if(ARG_EXTENSIONS)
			list(APPEND _meta_commands
				COMMAND
				${CMAKE_COMMAND}
				"-DMETA_JSON=$<TARGET_FILE_DIR:${PROJECT_NAME}>/plugins/${_target}/plugin.json"
				"-DEXTENSIONS=${ARG_EXTENSIONS}"
				-P
				"${CMAKE_CURRENT_FUNCTION_LIST_DIR}/InjectPluginExtension.cmake"
			)
		endif()
	endif()

	# 构建后复制到构建目录，供本地运行/调试
	add_custom_command(
		TARGET ${_target}
		POST_BUILD
		COMMAND ${CMAKE_COMMAND} -E make_directory
			"$<TARGET_FILE_DIR:${PROJECT_NAME}>/plugins"
		COMMAND ${CMAKE_COMMAND} -E copy_if_different "$<TARGET_FILE:${_target}>"
			"$<TARGET_FILE_DIR:${PROJECT_NAME}>/plugins" ${_meta_commands}
		COMMENT "Copying ${_target} to plugins directory"
	)

	# 插件与宿主共用插件 SDK，SDK 装在应用目录、插件装在应用目录的 plugins 子目录
	# 因此插件需要指回上一级的 RPATH，否则打包与运行期都解析不到 SDK 动态库
	if(APPLE)
		set_target_properties(${_target} PROPERTIES INSTALL_RPATH "@loader_path/..")
	elseif(UNIX)
		set_target_properties(${_target} PROPERTIES INSTALL_RPATH "$ORIGIN/..")
	endif()

	# 只登记，不在这里 install
	set_property(GLOBAL APPEND PROPERTY DGLAB_PLUGIN_TARGETS ${_target})
	if(ARG_META_DIR)
		set_property(GLOBAL APPEND PROPERTY DGLAB_PLUGIN_METAS ${_target})
		set_property(GLOBAL PROPERTY DGLAB_PLUGIN_META_${_target} "${_meta_dirs}")
	endif()
	if(ARG_META_DIR AND ARG_EXTENSIONS)
		set_property(GLOBAL PROPERTY DGLAB_PLUGIN_META_INJECTED_${_target} TRUE)
	endif()
endfunction()

# 统一安装所有已登记插件；必须在主程序 install(TARGETS ... BUNDLE DESTINATION .) 之后调用
function(dgl_install_plugins)
	if(NOT DGLAB_INSTALL_PLUGINS)
		message(STATUS "dgl_install_plugins: skipped (DGLAB_INSTALL_PLUGINS=OFF)")
		return()
	endif()
	get_property(_plugins GLOBAL PROPERTY DGLAB_PLUGIN_TARGETS)
	get_property(_meta_plugins GLOBAL PROPERTY DGLAB_PLUGIN_METAS)
	foreach(_t IN LISTS _plugins)
		if(WIN32)
			install(TARGETS ${_t} RUNTIME DESTINATION "${CMAKE_INSTALL_BINDIR}/plugins")
			set(_module_dest "${CMAKE_INSTALL_BINDIR}/plugins")
		elseif(APPLE)
			# 必须放进 .app 内，dmg/zip 才会打包，codesign --deep 和公证才会覆盖
			install(
				TARGETS ${_t}
				LIBRARY DESTINATION "${PROJECT_NAME}.app/Contents/MacOS/plugins"
			)
			set(_module_dest "${PROJECT_NAME}.app/Contents/MacOS/plugins")
		else()
			install(TARGETS ${_t} LIBRARY DESTINATION "plugins")
			set(_module_dest "plugins")
		endif()
		# 侧车目录随动态库安装到同一目录下的 <目标名> 子目录
		if(_t IN_LIST _meta_plugins)
			get_property(_injected GLOBAL PROPERTY DGLAB_PLUGIN_META_INJECTED_${_t})
			if(_injected)
				# 扩展注入后的侧车在构建输出目录
				install(
					DIRECTORY "$<TARGET_FILE_DIR:${PROJECT_NAME}>/plugins/${_t}/"
					DESTINATION "${_module_dest}/${_t}"
				)
			else()
				get_property(_meta_dirs GLOBAL PROPERTY DGLAB_PLUGIN_META_${_t})
				foreach(_meta IN LISTS _meta_dirs)
					install(DIRECTORY "${_meta}/" DESTINATION "${_module_dest}/${_t}")
				endforeach()
			endif()
		endif()
	endforeach()
endfunction()
