# Copyright (c) 2026 CrimsonSeraph(ltyy.leoyu@gmail.com)
# SPDX-License-Identifier: GPL-3.0-only

# 构建期把插件调用的扩展要求注入到复制后的 plugin.json（script 模式，cmake -P 运行）
# 入参（-D）:
#   META_JSON  要注入的 plugin.json 路径（就地覆盖）
#   EXTENSIONS 分号分隔的扩展标识列表（目前支持 unity_bepinex5）

if(NOT DEFINED META_JSON OR NOT EXISTS "${META_JSON}")
	message(FATAL_ERROR "InjectPluginExtension: META_JSON 不存在: ${META_JSON}")
endif()
if(NOT EXTENSIONS)
	return()
endif()

file(READ "${META_JSON}" json)

# JSON 字符串数组序列化：把参数列表写成 JSON 数组文本
function(_json_array out)
	set(_items "")
	foreach(_item IN LISTS ARGN)
		string(REPLACE "\\" "\\\\" _item "${_item}")
		string(REPLACE "\"" "\\\"" _item "${_item}")
		if(_items STREQUAL "")
			set(_items "\"${_item}\"")
		else()
			set(_items "${_items}, \"${_item}\"")
		endif()
	endforeach()
	set(${out} "[${_items}]" PARENT_SCOPE)
endfunction()

# 判断 JSON 成员路径是否存在
function(_json_has out json)
	string(JSON _probe ERROR_VARIABLE _error GET "${json}" ${ARGN})
	if(_error)
		set(${out} FALSE PARENT_SCOPE)
	else()
		set(${out} TRUE PARENT_SCOPE)
	endif()
endfunction()

# BepInEx 5 必须文件要求（与 dglab_bepinex5_requirements 一致）
set(_bepinex5_files
	"{\"id\": \"bepinex5\", \"label\": \"BepInEx 5\", \"files\": [{\"name\": \"\", \"windows\": \"winhttp.dll\", \"macos\": \"libdoorstop.dylib\", \"linux\": \"libdoorstop.so\"}]}"
)

set(_extension_platforms "")
foreach(_ext IN LISTS EXTENSIONS)
	if(_ext STREQUAL "unity_bepinex5")
		list(APPEND _extension_platforms "windows-x64" "linux-x64" "macos-x64")
	else()
		message(FATAL_ERROR "InjectPluginExtension: 未知扩展 ${_ext}")
	endif()
endforeach()
list(REMOVE_DUPLICATES _extension_platforms)

# extensions：与已有列表合并去重
set(_extensions "")
_json_has(_has_extensions "${json}" extensions)
if(_has_extensions)
	string(JSON _existing_ext_count LENGTH "${json}" extensions)
	if(_existing_ext_count GREATER 0)
		math(EXPR _ext_last "${_existing_ext_count} - 1")
		foreach(_index RANGE 0 ${_ext_last})
			string(JSON _value GET "${json}" extensions ${_index})
			list(APPEND _extensions "${_value}")
		endforeach()
	endif()
endif()
foreach(_ext IN LISTS EXTENSIONS)
	list(APPEND _extensions "${_ext}")
endforeach()
list(REMOVE_DUPLICATES _extensions)
_json_array(_extensions_json ${_extensions})
string(JSON json SET "${json}" extensions "${_extensions_json}")

# platforms：与扩展支持平台取交集，无交集即报错阻止生成该插件
_json_has(_has_platforms "${json}" platforms)
set(_platforms "")
if(_has_platforms)
	string(JSON _platform_count LENGTH "${json}" platforms)
	if(_platform_count GREATER 0)
		math(EXPR _platform_last "${_platform_count} - 1")
		foreach(_index RANGE 0 ${_platform_last})
			string(JSON _value GET "${json}" platforms ${_index})
			if(_value IN_LIST _extension_platforms)
				list(APPEND _platforms "${_value}")
			endif()
		endforeach()
	else()
		set(_platforms ${_extension_platforms})
	endif()
else()
	set(_platforms ${_extension_platforms})
endif()
list(REMOVE_DUPLICATES _platforms)
if(NOT _platforms)
	message(FATAL_ERROR
		"InjectPluginExtension: 插件 platforms 与扩展支持平台无交集，无法生成: ${META_JSON}"
	)
endif()
_json_array(_platforms_json ${_platforms})
string(JSON json SET "${json}" platforms "${_platforms_json}")

# requires.paths：按游戏程序名（find.exe 第一项，忽略大小写）去重，再自动挂上 BepInEx 5 文件要求
if("unity_bepinex5" IN_LIST EXTENSIONS)
	set(_default_path
		"{\"id\": \"game_dir\", \"label\": \"游戏目录\", \"kind\": \"dir\", \"find\": {\"steam\": \"\", \"dirs\": [], \"exe\": [], \"prefer_steam\": true}, \"files\": [${_bepinex5_files}]}"
	)
	_json_has(_has_requires "${json}" requires)
	set(_has_paths FALSE)
	if(_has_requires)
		_json_has(_has_paths "${json}" requires paths)
	endif()
	if(NOT _has_paths)
		string(JSON json SET "${json}" requires "{\"paths\": [${_default_path}]}")
	else()
		string(JSON _path_count LENGTH "${json}" requires paths)
		set(_seen_exe "")
		if(_path_count GREATER 0)
			math(EXPR _path_last "${_path_count} - 1")
			set(_removals "")
			foreach(_index RANGE 0 ${_path_last})
				_json_has(_has_exe "${json}" requires paths ${_index} find exe)
				if(NOT _has_exe)
					continue()
				endif()
				string(JSON
					_exe_count
					ERROR_VARIABLE _exe_error
					LENGTH
					"${json}"
					requires
					paths
					${_index}
					find
					exe
				)
				if(_exe_error OR _exe_count EQUAL 0)
					continue()
				endif()
				string(JSON _exe GET "${json}" requires paths ${_index} find exe 0)
				string(TOLOWER "${_exe}" _exe_key)
				if(_exe_key IN_LIST _seen_exe)
					list(APPEND _removals "${_index}")
				else()
					list(APPEND _seen_exe "${_exe_key}")
				endif()
			endforeach()
			if(_removals)
				list(REVERSE _removals)
				foreach(_index IN LISTS _removals)
					string(JSON json REMOVE "${json}" requires paths ${_index})
				endforeach()
			endif()
		endif()
		string(JSON _path_count LENGTH "${json}" requires paths)
		set(_injected FALSE)
		if(_path_count GREATER 0)
			math(EXPR _path_last "${_path_count} - 1")
			foreach(_index RANGE 0 ${_path_last})
				_json_has(_has_exe "${json}" requires paths ${_index} find exe)
				if(NOT _has_exe)
					continue()
				endif()
				string(JSON
					_exe_count
					ERROR_VARIABLE _exe_error
					LENGTH
					"${json}"
					requires
					paths
					${_index}
					find
					exe
				)
				if(_exe_error OR _exe_count EQUAL 0)
					continue()
				endif()
				string(JSON
					json SET
					"${json}"
					requires
					paths
					${_index}
					files
					"[${_bepinex5_files}]"
				)
				set(_injected TRUE)
			endforeach()
		endif()
		if(NOT _injected)
			string(JSON
				json SET
				"${json}"
				requires
				paths
				${_path_count}
				"${_default_path}"
			)
		endif()
	endif()
endif()

file(WRITE "${META_JSON}" "${json}\n")
