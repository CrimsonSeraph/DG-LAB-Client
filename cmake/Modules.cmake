# C++20 模块单元的工具函数（与 Plugins.cmake 并列：一个管插件，一个管模块）
#
# dglab_add_module_moc(<目标> <接口单元相对路径> <生成的 .inc 文件名>)
#  - 用 Qt6::moc -i 处理分区接口单元（moc 不认模块，但认 -i：把输入当作接口单元，
#    输出里不带对输入文件的 #include）
#  - 生成 ${CMAKE_CURRENT_BINARY_DIR}/<inc>，实现单元用 #include "<inc>" 取 metaobject
#  - 建 <目标>_moc_<接口单元主干名> 自定义目标并挂到 <目标> 的依赖上，保证先 moc 再编译
#  - 顺带把构建目录放进 <目标> 的 PUBLIC 包含路径（幂等，重复调用无副作用）
function(dglab_add_module_moc _target _interface _inc_name)
	if(NOT _target OR NOT _interface OR NOT _inc_name)
		message(FATAL_ERROR
			"dglab_add_module_moc(<目标> <接口单元相对路径> <生成的 .inc>): 三个参数都不能为空，实际收到 '${_target}' '${_interface}' '${_inc_name}'"
		)
	endif()
	set(_interface_abs "${CMAKE_CURRENT_SOURCE_DIR}/${_interface}")
	if(NOT EXISTS "${_interface_abs}")
		message(FATAL_ERROR "dglab_add_module_moc(${_target}): 接口单元不存在: ${_interface_abs}")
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
	# 目标上的 CMAKE_AUTOMOC 也会扫到接口单元：它见到 Q_OBJECT 就要求该文件 include
	# "<Stem>.moc"。我们的 metaobject 走 moc -i + 实现单元 include .inc 这条路，
	# 所以对接口单元关掉 AUTOMOC（否则报 AutoMoc error）。
	set_source_files_properties("${_interface_abs}" PROPERTIES SKIP_AUTOMOC ON)
	# 实现单元里 #include "moc_<Name>.inc"：构建目录必须在包含路径里
	target_include_directories(${_target} PUBLIC "${CMAKE_CURRENT_BINARY_DIR}")
endfunction()

# dglab_fix_automoc_module_import(<目标> <模块库目标>)
#  - Ninja 生成器不扫描 AUTOGEN 产物（VS 生成器给所有文件都开 ScanSourceForModuleDependencies），
#    于是「Q_OBJECT 头里 import Dglab.X;」的类经 AUTOMOC 汇总进 _autogen/mocs_compilation.cpp 后
#    拿不到模块引用，cl 报 error C2230: could not find module 'Dglab.X'。
#  - 这里让 cl 按模块名到模块库的 IFC 输出目录里查找（/ifcSearchDir），并把 IFC 的产出排到编译之前
#    （add_dependencies 保证依赖目标先构建完，再编本源）。
#  - 只对 MSVC + Ninja 生效：VS 生成器本来就扫这些文件，其它生成器的模块查找机制不同。
function(dglab_fix_automoc_module_import _target _modules)
	if(NOT MSVC OR NOT CMAKE_GENERATOR MATCHES "Ninja")
		return()
	endif()
	target_compile_options(${_target} PRIVATE
		"/ifcSearchDir${CMAKE_CURRENT_BINARY_DIR}/CMakeFiles/${_modules}.dir")
	add_dependencies(${_target} ${_modules})
endfunction()

