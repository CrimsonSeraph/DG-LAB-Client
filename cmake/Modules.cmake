# C++20 模块单元与 Q_OBJECT 桥接头的 moc 工具函数（与 Plugins.cmake 并列：一个管插件，一个管模块）
#
# dglab_add_module_moc(<目标> <Q_OBJECT 文件相对路径> <生成的 .inc 文件名>)
#  - 用 Qt6::moc -i 处理输入：moc 不认 C++20 模块，-i 表示「把输入当接口单元，输出里不带对
#    输入文件的 #include」。普通头文件同理 —— 实现 TU 已经 include 过该头，.inc 追加在文件末尾
#  - 生成 ${CMAKE_CURRENT_BINARY_DIR}/<inc>，实现单元用 #include "<inc>" 取 metaobject
#  - 建 <目标>_moc_<输入文件主干名> 自定义目标并挂到 <目标> 的依赖上，保证先 moc 再编译
#  - 顺带把构建目录放进 <目标> 的 PUBLIC 包含路径（幂等，重复调用无副作用）
#
# 两类输入：模块分区接口单元（modules/<层>/*.cppm），以及不迁入模块的 Q_OBJECT 桥接头
# （include/ui/*.h、tests/StubOutputDevice.h）。后者必须绕开 AUTOMOC —— AUTOMOC 汇总出来的
# _autogen/mocs_compilation.cpp 会间接 include 那些桥接头，而 CMake 不扫描 AUTOGEN 产物，该 TU
# 在 Ninja 生成器下拿不到模块搜索路径（cl: error C2230 could not find module）；GCC/AppleClang
# 没有等价的编译开关，所以只能在源头上让 AUTOGEN 产物里不含 import。
function(dglab_add_module_moc _target _interface _inc_name)
	if(NOT _target OR NOT _interface OR NOT _inc_name)
		message(FATAL_ERROR
			"dglab_add_module_moc(<目标> <Q_OBJECT 文件相对路径> <生成的 .inc>): 三个参数都不能为空，实际收到 '${_target}' '${_interface}' '${_inc_name}'"
		)
	endif()
	set(_interface_abs "${CMAKE_CURRENT_SOURCE_DIR}/${_interface}")
	if(NOT EXISTS "${_interface_abs}")
		message(FATAL_ERROR "dglab_add_module_moc(${_target}): 输入文件不存在: ${_interface_abs}")
	endif()
	if(NOT TARGET Qt6::moc)
		message(FATAL_ERROR "dglab_add_module_moc(${_target}): 找不到 Qt6::moc，确认 find_package(Qt6 ...) 在 include 本文件之前")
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
