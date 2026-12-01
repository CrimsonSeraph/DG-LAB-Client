# 将 Qt 运行时（DLL/插件/QML 模块）部署到可执行文件所在目录。
# 由根 CMakeLists 的 POST_BUILD 以 `cmake -P` 调用。
#
# 是否重新部署，由"目标可执行文件真实导入了哪些 Qt DLL"决定：扫描 exe 的 PE 导入名
# （Qt6<模块>[d].dll），逐个确认 TARGET_DIR 下存在同名文件，另加 QtQuick Controls 的
# QML 插件检查。
#
# 不用手工模块清单来判断，因为 windeployqt 只按真实导入部署：被链接但未引用符号的
# 模块（如 Qt 6 里近乎纯头文件的 Concurrent）不会产出 DLL，按清单校验会长期误报。
# 反过来，新增模块一旦真被引用就会出现在导入表里，旧构建目录只有部分 Qt DLL 时
# 仍会触发补部署。
#
# 入参：
#   WINDEPLOYQT     windeployqt 可执行文件
#   TARGET_FILE     目标可执行文件
#   TARGET_DIR      目标可执行文件所在目录
#   QML_DIR         项目 QML 源目录（供 windeployqt 扫描 QML 依赖）
#   DEPLOY_MODE     Debug 传 --debug，否则传 --release

if(NOT EXISTS "${WINDEPLOYQT}")
	message(STATUS "windeployqt not found, skip Qt runtime deployment")
	return()
endif()

# 计算目标目录里仍缺少的 Qt 运行时文件；结果写入 out_var
function(dglab_qt_deploy_missing out_var)
	set(_missing "")
	file(STRINGS "${TARGET_FILE}" _imports REGEX "Qt6[A-Za-z0-9_]*\\.dll")
	set(_dlls "")
	foreach(_entry IN LISTS _imports)
		# 导入名在 PE 表里是 NUL 分隔的独立字符串；这里再切一次，防止相邻字符粘连
		string(REGEX MATCH "Qt6[A-Za-z0-9_]*\\.dll" _dll "${_entry}")
		list(APPEND _dlls "${_dll}")
	endforeach()
	if(_dlls)
		list(REMOVE_DUPLICATES _dlls)
		foreach(_dll IN LISTS _dlls)
			if(NOT EXISTS "${TARGET_DIR}/${_dll}")
				list(APPEND _missing "${_dll}")
			endif()
		endforeach()
	else()
		# 读不出导入表（非 PE 文件、被占用等）时无法判断，按缺失处理以强制部署
		list(APPEND _missing "Qt runtime (导入表不可读)")
	endif()

	# QtQuick Controls 的 QML 插件：Debug 构建文件名带 d 后缀
	file(GLOB _controls
		"${TARGET_DIR}/qml/QtQuick/Controls/qtquickcontrols2plugin*.dll"
	)
	if(NOT _controls)
		list(APPEND _missing "QtQuick.Controls (QML Plugin)")
	endif()

	set("${out_var}" "${_missing}" PARENT_SCOPE)
endfunction()

dglab_qt_deploy_missing(_missing)
if(NOT _missing)
	message(STATUS "Qt runtime complete in ${TARGET_DIR}, skip deployment")
	return()
endif()

message(STATUS
	"Deploying Qt runtime to ${TARGET_DIR} (missing: ${_missing}) ..."
)
set(_args
	${DEPLOY_MODE}
	--no-translations
	--no-system-d3d-compiler
	--no-compiler-runtime
)
if(EXISTS "${QML_DIR}")
	list(APPEND _args --qmldir "${QML_DIR}")
endif()
list(APPEND _args "${TARGET_FILE}")

execute_process(
	COMMAND "${WINDEPLOYQT}" ${_args}
	RESULT_VARIABLE _result
	OUTPUT_VARIABLE _output
	ERROR_VARIABLE _error
)
if(NOT _result EQUAL 0)
	message(WARNING "windeployqt failed (${_result}): ${_error}")
	return()
endif()

dglab_qt_deploy_missing(_still_missing)
if(_still_missing)
	message(WARNING "windeployqt 后仍缺少 Qt 运行时文件: ${_still_missing}")
else()
	message(STATUS "Qt runtime deployed to ${TARGET_DIR}")
endif()
