# Copyright (c) 2026 CrimsonSeraph(ltyy.leoyu@gmail.com)
# SPDX-License-Identifier: GPL-3.0-only

# 安装阶段收尾：剪除随包安装的 Qt Test 运行时、断言测试可执行文件未进入安装前缀、
# 断言插件 SDK 已随应用安装。
# 由根 CMakeLists 末尾的 install(SCRIPT ...) 在安装时执行，因此三平台同构；
# Windows 下 windeployqt 的部署脚本排在本脚本之前，Linux/macOS 的
# linuxdeployqt/macdeployqt 在 CI 中于本脚本之后执行，需由工作流断言再校验一次。
# 也可以用 cmake -P 直接跑做自测。

if(NOT DEFINED CMAKE_INSTALL_PREFIX OR "${CMAKE_INSTALL_PREFIX}" STREQUAL "")
	message(FATAL_ERROR "prune: 缺少 CMAKE_INSTALL_PREFIX，无法定位安装前缀")
endif()

# 前缀拼法
set(_prefix "${CMAKE_INSTALL_PREFIX}")
if(NOT IS_ABSOLUTE "${_prefix}")
	get_filename_component(_prefix "${_prefix}" ABSOLUTE)
endif()
if(NOT "$ENV{DESTDIR}" STREQUAL "")
	set(_prefix "$ENV{DESTDIR}${_prefix}")
endif()

# 去掉尾部斜杠，后续拼路径与 file(RELATIVE_PATH) 的根都按规范形式处理
while(_prefix MATCHES "/$")
	string(REGEX REPLACE "/$" "" _prefix "${_prefix}")
endwhile()

if(NOT IS_ABSOLUTE "${_prefix}")
	get_filename_component(_prefix "${_prefix}" ABSOLUTE)
endif()

if(NOT IS_DIRECTORY "${_prefix}")
	message(FATAL_ERROR "prune: 安装前缀不存在: ${_prefix}")
endif()

# 收集需要剪除的 Qt Test 路径：只认模块名精确匹配的文件与框架目录
# GLOB_RECURSE + LIST_DIRECTORIES true 会把沿途目录一并列出，所以目录候选还要按名字复核
function(dglab_prune_collect_qt_test out_var prefix)
	set(_hits "")
	# 文件：Windows Qt<major>*Test*.dll；Linux libQt<major>*Test*.so / .so.*；macOS libQt*Test*.dylib
	file(GLOB_RECURSE _files
		LIST_DIRECTORIES false
		"${prefix}/Qt*Test*.dll"
		"${prefix}/libQt*Test*.so"
		"${prefix}/libQt*Test*.so.*"
		"${prefix}/libQt*Test*.dylib"
	)
	foreach(_f IN LISTS _files)
		if(NOT IS_DIRECTORY "${_f}")
			list(APPEND _hits "${_f}")
		endif()
	endforeach()
	# 目录：Qt*Test*.framework 框架，或父目录名为 qml 的 QtTest（QML 测试插件层）
	file(GLOB_RECURSE _dirs
		LIST_DIRECTORIES true
		"${prefix}/Qt*Test*.framework"
		"${prefix}/QtTest"
	)
	foreach(_d IN LISTS _dirs)
		if(NOT IS_DIRECTORY "${_d}")
			continue()
		endif()
		get_filename_component(_name "${_d}" NAME)
		if(_name MATCHES "^Qt[0-9A-Za-z_]*Test[0-9A-Za-z_]*\\.framework$")
			list(APPEND _hits "${_d}")
			continue()
		endif()
		if(_name STREQUAL "QtTest")
			get_filename_component(_parent "${_d}" DIRECTORY)
			get_filename_component(_parent_name "${_parent}" NAME)
			if(_parent_name STREQUAL "qml")
				list(APPEND _hits "${_d}")
			endif()
		endif()
	endforeach()
	list(REMOVE_DUPLICATES _hits)
	set(${out_var} "${_hits}" PARENT_SCOPE)
endfunction()

# 硬断言：测试目标统一输出到 ${CMAKE_BINARY_DIR}/tests 且没有任何 install(TARGETS ..._test)，
# 安装前缀下出现测试可执行文件说明安装规则泄漏了测试目标
file(GLOB_RECURSE _test_exes
	LIST_DIRECTORIES false
	"${_prefix}/*_test"
	"${_prefix}/*_test.exe"
)
set(_stray_exes "")
foreach(_f IN LISTS _test_exes)
	if(IS_DIRECTORY "${_f}")
		continue()
	endif()
	if(UNIX)
		# Unix 下同名文件可能只是数据文件，带可执行位才算测试程序
		execute_process(
			COMMAND /bin/sh -c "test -x \"$1\"" sh "${_f}"
			OUTPUT_QUIET ERROR_QUIET
			RESULT_VARIABLE _exec_rc
		)
		if(NOT _exec_rc EQUAL 0)
			continue()
		endif()
	endif()
	list(APPEND _stray_exes "${_f}")
endforeach()
if(_stray_exes)
	set(_stray_rel "")
	foreach(_f IN LISTS _stray_exes)
		file(RELATIVE_PATH _rel "${_prefix}" "${_f}")
		string(APPEND _stray_rel "\n  ${_rel}")
	endforeach()
	message(FATAL_ERROR
		"prune: 安装前缀下发现测试可执行文件:${_stray_rel}\n"
		"请在 install 规则里移除测试目标，而不是在本脚本里掩盖"
	)
endif()

# qmltooling 是 QML 调试插件，由工作流单独剔除，这里不碰
dglab_prune_collect_qt_test(_qt_test_hits "${_prefix}")
if(NOT _qt_test_hits)
	message(STATUS "prune: 未发现 Qt Test 运行时，安装前缀已干净")
else()
	list(SORT _qt_test_hits)
	foreach(_hit IN LISTS _qt_test_hits)
		# 框架目录或 qml/QtTest 目录已连带删掉时，其内部命中不再重复报告
		if(NOT EXISTS "${_hit}")
			continue()
		endif()
		file(RELATIVE_PATH _rel "${_prefix}" "${_hit}")
		if(IS_DIRECTORY "${_hit}")
			file(REMOVE_RECURSE "${_hit}")
		else()
			file(REMOVE "${_hit}")
		endif()
		message(STATUS "prune: removed ${_rel}")
	endforeach()
endif()

# 断言插件 SDK 随应用分发：Windows 在 bin/，Linux 在前缀根，macOS 在 .app/Contents/MacOS
set(_sdk_dirs
	"${_prefix}"
	"${_prefix}/bin"
	"${_prefix}/DG-LAB-Client.app/Contents/MacOS"
)
set(_sdk_hits "")
foreach(_dir IN LISTS _sdk_dirs)
	foreach(_name
		dglab_plugin_sdk.dll
		libdglab_plugin_sdk.so
		libdglab_plugin_sdk.dylib
	)
		if(EXISTS "${_dir}/${_name}")
			list(APPEND _sdk_hits "${_dir}/${_name}")
		endif()
	endforeach()
	# 带版本号的 .so 是同一个库的实体文件，同样算安装到位
	file(GLOB _versioned "${_dir}/libdglab_plugin_sdk.so.*")
	if(_versioned)
		list(APPEND _sdk_hits ${_versioned})
	endif()
endforeach()

if(NOT _sdk_hits)
	message(FATAL_ERROR
		"prune: 未找到插件 SDK 运行时，期望下列任一路径存在:\n"
		"  ${_prefix}/dglab_plugin_sdk.dll\n"
		"  ${_prefix}/libdglab_plugin_sdk.so\n"
		"  ${_prefix}/libdglab_plugin_sdk.dylib\n"
		"  ${_prefix}/bin/dglab_plugin_sdk.dll\n"
		"  ${_prefix}/DG-LAB-Client.app/Contents/MacOS/libdglab_plugin_sdk.dylib\n"
		"插件 SDK 必须随应用分发，请检查 install(TARGETS dglab_plugin_sdk ...) 是否被移除"
	)
endif()
list(REMOVE_DUPLICATES _sdk_hits)
foreach(_sdk IN LISTS _sdk_hits)
	file(RELATIVE_PATH _rel "${_prefix}" "${_sdk}")
	message(STATUS "prune: plugin SDK present: ${_rel}")
endforeach()
