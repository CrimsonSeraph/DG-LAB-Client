# Copyright (c) 2026 CrimsonSeraph(ltyy.leoyu@gmail.com)
# SPDX-License-Identifier: GPL-3.0-only

# C++20 模块单元与 Q_OBJECT 桥接头的 moc 工具函数（与 Plugins.cmake 并列）
#
# dglab_add_module_moc(<目标> <Q_OBJECT 文件相对路径> <生成的 .inc 文件名>)
#  - 用 Qt6::moc -i 处理输入
#  — 实现 TU 已经 include 过该头，.inc 追加在文件末尾
#  - 生成 ${CMAKE_CURRENT_BINARY_DIR}/<inc>，实现单元用 #include "<inc>" 取 metaobject
#  - 建 <目标>_moc_<输入文件主干名> 自定义目标并挂到 <目标> 的依赖上，保证先 moc 再编译
#  - 顺带把构建目录放进 <目标> 的 PUBLIC 包含路径
#
# 两类输入：模块分区接口单元（modules/<层>/*.cppm），以及不迁入模块的 Q_OBJECT 桥接头

function(dglab_add_module_moc _target _interface _inc_name)
	if(NOT _target OR NOT _interface OR NOT _inc_name)
		message(FATAL_ERROR
			"dglab_add_module_moc(<目标> <Q_OBJECT 文件相对路径> <生成的 .inc>): 三个参数都不能为空，实际收到 '${_target}' '${_interface}' '${_inc_name}'"
		)
	endif()
	set(_interface_abs "${CMAKE_CURRENT_SOURCE_DIR}/${_interface}")
	if(NOT EXISTS "${_interface_abs}")
		message(FATAL_ERROR
			"dglab_add_module_moc(${_target}): 输入文件不存在: ${_interface_abs}"
		)
	endif()
	if(NOT TARGET Qt6::moc)
		message(FATAL_ERROR
			"dglab_add_module_moc(${_target}): 找不到 Qt6::moc，确认 find_package(Qt6 ...) 在 include 本文件之前"
		)
	endif()
	get_filename_component(_stem "${_interface}" NAME_WE)
	set(_inc_path "${CMAKE_CURRENT_BINARY_DIR}/${_inc_name}")
	add_custom_command(
		OUTPUT "${_inc_path}"
		COMMAND Qt6::moc -i "${_interface_abs}" -o "${_inc_path}"
		DEPENDS "${_interface_abs}"
		COMMENT "moc ${_stem} -> ${_inc_name}"
		VERBATIM
	)
	add_custom_target(${_target}_moc_${_stem} DEPENDS "${_inc_path}")
	add_dependencies(${_target} ${_target}_moc_${_stem})
	# 目标上的 CMAKE_AUTOMOC 也会扫到输入文件：它见到 Q_OBJECT 就要求该文件 include
	# "<Stem>.moc"。我们的 metaobject 走 moc -i + 实现单元 include .inc 这条路，
	# 所以对输入文件关掉 AUTOMOC（否则报 AutoMoc error，并且会把它拖进 mocs_compilation.cpp）。
	set_source_files_properties("${_interface_abs}" PROPERTIES SKIP_AUTOMOC ON)
	# 实现单元里 #include "moc_<Name>.inc"：构建目录必须在包含路径里
	target_include_directories(${_target} PUBLIC "${CMAKE_CURRENT_BINARY_DIR}")
endfunction()
