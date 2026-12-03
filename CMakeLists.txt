# 要求 CMake 最低版本 3.28（C++20 模块依赖扫描）
cmake_minimum_required(VERSION 3.28)
# project() 的 VERSION 只接受字面量；版本号在下方从配置读取后注入
project(DG-LAB-Client LANGUAGES CXX)

# ---------------------------------------------------------------------------
# C++20 模块的编译器门槛（详见 docs/build.md 的「C++20 模块」一节）
# 模块分区、IFC 与 moc -i 的接线都要求：GCC >= 14 / Clang(含 AppleClang) >= 16 / MSVC >= 19.4。
# 低于门槛时这里的报错比后面一堆看不懂的模块诊断更容易定位。
# ---------------------------------------------------------------------------
if(CMAKE_CXX_COMPILER_ID STREQUAL "GNU")
	set(_dglab_mod_min 14)
	set(_dglab_mod_min_desc "GCC 14")
elseif(CMAKE_CXX_COMPILER_ID MATCHES "Clang")
	# AppleClang 有自己的版本口径（与上游 LLVM 版本号不同）
	set(_dglab_mod_min 16)
	set(_dglab_mod_min_desc "Clang/AppleClang 16")
elseif(CMAKE_CXX_COMPILER_ID STREQUAL "MSVC")
	set(_dglab_mod_min 19)
	set(_dglab_mod_min_desc "MSVC 19.4 (cl 19.40)")
else()
	message(WARNING
		"未识别的编译器 ${CMAKE_CXX_COMPILER_ID}：跳过 C++20 模块门槛检查，若模块构建失败请先确认编译器版本"
	)
	set(_dglab_mod_min 0)
endif()
if(_dglab_mod_min GREATER 0)
	if(CMAKE_CXX_COMPILER_VERSION VERSION_LESS _dglab_mod_min)
		message(FATAL_ERROR
			"C++20 模块需要 ${_dglab_mod_min_desc} 或更高，当前是 ${CMAKE_CXX_COMPILER_ID} ${CMAKE_CXX_COMPILER_VERSION}。\n"
			"见 docs/build.md 的「C++20 模块」一节（含各平台工具链版本与安装方式）。"
		)
	endif()
	if(CMAKE_CXX_COMPILER_ID STREQUAL "AppleClang")
		# CMake 的 C++20 模块扫描只认 Clang / GCC / MSVC 三个 ID，AppleClang 不在其中
		message(FATAL_ERROR
			"AppleClang 不支持 CMake 的 C++20 模块扫描（CMake 只认 Clang / GCC / MSVC 三个编译器 ID）。"
			"macOS 请改用 Homebrew 的 LLVM Clang：brew install llvm 后把 CC / CXX 指到 "
			"$(brew --prefix llvm)/bin/clang(++)。详见 docs/build.md 的「C++20 模块」一节。"
		)
	endif()
	if(CMAKE_CXX_COMPILER_ID STREQUAL "MSVC")
		# MSVC 的工具集版本要单独看：19.4 门槛对应 _MSC_VER >= 1940，实测 14.52 工具集（cl 19.52）可用
		if(MSVC_TOOLSET_VERSION AND MSVC_TOOLSET_VERSION LESS 144)
			message(FATAL_ERROR
				"C++20 模块需要 MSVC 工具集 14.4x 及以上，当前工具集 ${MSVC_TOOLSET_VERSION}（cl ${CMAKE_CXX_COMPILER_VERSION}）。参考 docs/build.md。"
			)
		endif()
	endif()
	message(STATUS
		"C++20 模块编译器门槛通过：${CMAKE_CXX_COMPILER_ID} ${CMAKE_CXX_COMPILER_VERSION}（要求 >= ${_dglab_mod_min_desc}）"
	)
endif()
# 版本号单一来源
# config/main.json 的 app.version 是唯一来源：运行期由 AppConfig 读取该字段，
# 构建期由 CMake 读同一个字段并生成 AppVersion.h，源码与 README 内不再写死版本号
set(DGLAB_VERSION_JSON "${CMAKE_CURRENT_SOURCE_DIR}/config/main.json")
file(READ "${DGLAB_VERSION_JSON}" _dglab_main_json)
string(JSON APP_VERSION GET "${_dglab_main_json}" app version)
if(NOT APP_VERSION MATCHES "^[0-9]+\\.[0-9]+\\.[0-9]+$")
	message(FATAL_ERROR
		"config/main.json 的 app.version 必须是 主.次.修订 三段数字形式，实际读到: '${APP_VERSION}'"
	)
endif()

# CPack 与工程版本统一取 JSON 里的同一个值
string(REPLACE "." ";" _dglab_version_parts "${APP_VERSION}")
list(GET _dglab_version_parts 0 PROJECT_VERSION_MAJOR)
list(GET _dglab_version_parts 1 PROJECT_VERSION_MINOR)
list(GET _dglab_version_parts 2 PROJECT_VERSION_PATCH)
set(PROJECT_VERSION "${APP_VERSION}")

# 生成 AppVersion.h 供 C++ 引用（宏展开为字符串字面量）
set(DGLAB_GENERATED_DIR "${CMAKE_CURRENT_BINARY_DIR}/generated")
configure_file(
	cmake/AppVersion.h.in
	"${DGLAB_GENERATED_DIR}/AppVersion.h"
	@ONLY
)
message(STATUS
	"APP_VERSION = ${APP_VERSION} (来源: config/main.json 的 app.version)"
)

if(APPLE AND NOT CMAKE_OSX_DEPLOYMENT_TARGET)
	set(
		CMAKE_OSX_DEPLOYMENT_TARGET
		"12.0"
		CACHE
			STRING
			"Minimum macOS version"
		FORCE
	)
endif()

# 引入 Qt 相关设置
include(qt.cmake)

# 引入 CMake 脚本
include(cmake/Modules.cmake)
include(cmake/Plugins.cmake)

# 设置 C++ 标准
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
# 打开 C++20 模块的依赖扫描：每个模块单元先编出 IFC，引用方再拿 IFC 编译。
# 因此 CMake 需 >= 3.28、编译器需 GCC >= 14 / Clang >= 16 / MSVC >= 19.4。
# 阶段 0 只打开开关（尚无 .cppm，产物不变），源码迁移见 docs/module-graph.json
set(CMAKE_CXX_SCAN_FOR_MODULES ON)

# 第三方 C 源码（third_party/miniz 为 C89 风格实现）需要启用 C 语言
enable_language(C)

# Qt 相关设置（自动处理 moc/rcc；已无 .ui 文件，不再需要 AUTOUIC）
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)

# 构建开关
# 单元测试默认不构建（OFF）：普通构建与发布构建都不编 14 个测试目标，测试产物也不进
# 应用输出目录；需要跑测试时显式传 -DDGLAB_BUILD_TESTS=ON（见 docs/build.md）
option(DGLAB_BUILD_TESTS "构建单元测试" OFF)

# 插件默认不构建（OFF）：插件独立构建、独立发布，app 安装包与压缩包里不含插件；
# 本地调试插件时显式传 -DDGLAB_BUILD_PLUGINS=ON（见 docs/build.md）
option(DGLAB_BUILD_PLUGINS "构建 plugins/ 下的插件" OFF)

# 第三方库：nlohmann/json 单头文件（MIT）
# 单文件 release（v3.12.0），来源与许可见 third_party/nlohmann/README.md
set(NLOHMANN_JSON_INCLUDE_DIR
	"${CMAKE_CURRENT_SOURCE_DIR}/third_party/nlohmann/include"
)
set(NLOHMANN_JSON_HEADER "${NLOHMANN_JSON_INCLUDE_DIR}/nlohmann/json.hpp")

# 头文件缺失或版本漂移都在配置期直接报错，不留运行期隐患
if(NOT EXISTS "${NLOHMANN_JSON_HEADER}")
	message(FATAL_ERROR
		"nlohmann/json 单头文件缺失: ${NLOHMANN_JSON_HEADER}\n"
		"请从 https://github.com/nlohmann/json/releases/download/v3.12.0/json.hpp 下载后放入该路径"
	)
endif()
file(READ "${NLOHMANN_JSON_HEADER}" _nlohmann_json_head LIMIT 8192)
if(NOT _nlohmann_json_head MATCHES "#define NLOHMANN_JSON_VERSION_MAJOR +3")
	message(FATAL_ERROR
		"nlohmann/json 版本断言失败：期望 NLOHMANN_JSON_VERSION_MAJOR 3（见 ${NLOHMANN_JSON_HEADER}）"
	)
endif()
if(NOT _nlohmann_json_head MATCHES "#define NLOHMANN_JSON_VERSION_MINOR +12")
	message(FATAL_ERROR
		"nlohmann/json 版本断言失败：期望 NLOHMANN_JSON_VERSION_MINOR 12（见 ${NLOHMANN_JSON_HEADER}）"
	)
endif()
if(NOT _nlohmann_json_head MATCHES "#define NLOHMANN_JSON_VERSION_PATCH +0")
	message(FATAL_ERROR
		"nlohmann/json 版本断言失败：期望 NLOHMANN_JSON_VERSION_PATCH 0（见 ${NLOHMANN_JSON_HEADER}）"
	)
endif()

add_library(nlohmann_json INTERFACE)
target_include_directories(nlohmann_json
	INTERFACE "${NLOHMANN_JSON_INCLUDE_DIR}"
)
message(STATUS
	"nlohmann/json = 3.12.0 (来源: third_party/nlohmann/include/nlohmann/json.hpp)"
)

# 第三方库：miniz（zip 归档读写，MIT）
# 单文件 amalgamation（3.0.2），来源与生成方式见 third_party/miniz/README.md
add_library(miniz STATIC
	third_party/miniz/miniz.c
	third_party/miniz/miniz.h
)
target_include_directories(miniz
	PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/third_party/miniz
)

# 查找 Qt
# 项目使用的 Qt 模块清单：find_package 与 target_link_libraries 的取值来源。
# 构建后部署不读这份清单 —— windeployqt 按可执行文件的真实导入部署（见
# cmake/deploy_qt.cmake），因此这里多列的模块不会导致部署检查误报。
set(DGLAB_QT_MODULES
	Core
	Gui
	Network
	Qml
	Quick
	QuickControls2
	QuickDialogs2
	WebSockets
	Bluetooth
	Widgets
	Concurrent
)

find_package(QT NAMES Qt6 Qt5 REQUIRED COMPONENTS Core)
find_package(Qt${QT_VERSION_MAJOR} REQUIRED COMPONENTS ${DGLAB_QT_MODULES})

if(QT_VERSION_MAJOR EQUAL 6)
	qt_standard_project_setup()
endif()

#  项目源文件列表
#  约定：
#    - 按模块分组为独立变量，末尾统一汇总到 PROJECT_SOURCES；
#    - 每个模块内先列源文件(.cpp)，再列头文件(.h/.hpp)；
#    - 资源(.qrc) 与配置(.json) 单独分组

# 程序入口
set(ENTRY_SOURCES
	main.cpp
)

# 核心基础设施（core）

# 配置系统
# 配置系统：AppConfig / ConfigManager / MultiConfigManager / ConfigStructs / DefaultConfigs
# 已整体迁到模块 Dglab.Core（见下方 dglab_modules），不再有独立源码组

# 日志系统
# 日志：DebugLog / LogExporter 已迁到模块 Dglab.Core（见下方 dglab_modules），这里只留桥接头
set(CORE_LOG
	include/core/DglabCoreHeaders.hpp
	include/core/DebugLog_macros.hpp
	include/core/DebugLog.h
	include/core/AppConfig_macros.hpp
	include/core/LogExporter.h
)

# 工具类：ProcessChecker 已迁到模块 Dglab.Core（见下方 dglab_modules），不再有独立源码组

# 更新系统
# 更新系统：UpdateManager 已迁到模块 Dglab.Core（见下方 dglab_modules），
# 这里只留门面头做源码分组；实现单元由 CXX_MODULES 文件集承载，不要再列进普通源列表
# （否则同一个 .cpp 会被编两次：一次模块单元、一次常规 TU → C7684/C7621）
set(CORE_UPDATE
	include/core/UpdateManager.h
)

# 规则引擎（rule）
# 规则层：Rule / RuleGraph / RuleManager 已迁到模块 Dglab.Rule（见 CXX_MODULES 文件集）。
# 这里只留门面头 RuleGraph.h（未迁移的 include/ui/RuleGraphBridge.h 仍在用）与 GMF 头集合。
set(RULE
	# 源文件（常规 TU：QJSEngine 求值不能进模块单元，见 include/rule/RuleExpression.hpp）
	src/rule/RuleExpression.cpp
	# 头文件
	include/rule/DglabRuleHeaders.hpp
	include/rule/RuleExpression.hpp
	include/rule/RuleGraph.h
)

# 数值模块（module）
# 模块层：Module / PluginMeta / DataListener / ModuleManager 已迁到模块 Dglab.Module（见 CXX_MODULES 文件集）。
# ModuleValue 是**永久桥接**：普通头 + 常规 TU，且 src/module/ModuleValue.cpp 要被编进每个插件
# （cmake/Plugins.cmake 显式引用它），因此不进 FILE_SET、也不迁进模块。
set(MODULE
	# 源文件（仅永久桥接）
	src/module/ModuleValue.cpp
	# 头文件
	include/module/DglabModuleHeaders.hpp
	include/module/ModuleValue.h
)

# 事件（event）：插件事件声明与用户映射
# 事件层：6 个分区已迁到模块 Dglab.Event（见下方 dglab_modules 的 CXX_MODULES 文件集），
# 这里只留「仍由常规 TU 编译」的源与还没搬进模块的头：
#   EventDefinition.cpp —— 根分区的类型定义仍留在头里（全局模块），函数实现由常规 TU 编译
#   EventRuleBridge.cpp —— 规则层取数桥，隔离含 import 的门面头，避免污染模块单元的 GMF
# 事件层：源与实现单元都已在模块里（Dglab.Event / Dglab.EventModel），这里只留头集合与门面头。
# EventRuleBridge 已在阶段 6 删除（EventRuntime 直接 import Dglab.Rule）。
set(EVENT
	# 头文件
	include/event/DglabEventHeaders.hpp
	include/event/DglabEventModelHeaders.hpp
	include/event/EventMath.h
)

# 蓝牙（ble）：扫描入口（CoyoteBleController）、郊狼 V3 / 负鼠 V1 输出驱动、
# 爪印 V1.1 与灵猫 V1 输入侧直连，以及按 MAC 登记输出驱动的链路管理器（BleDeviceManager）
# 蓝牙层：8 个分区已迁到模块 Dglab.Ble（见 CXX_MODULES 文件集）。
# 这里只留 GMF 头集合与门面头 IOutputDevice.h（tests/StubOutputDevice.h 仍在用）。
set(BLE
	# 头文件
	include/ble/DglabBleHeaders.hpp
	include/ble/IOutputDevice.h
)

# 设备数值桥（device）：输入类设备的通知 → 数值模块（爪印 → paw，灵猫 → civet）
# 设备数值桥已迁到模块 Dglab.Device（见 CXX_MODULES 文件集），这里只留 GMF 头集合。
set(DEVICE
	# 头文件
	include/device/DglabDeviceHeaders.hpp
)

# 网络（net）：应用内中转服务
# 中转服务与网卡选择器已迁到模块 Dglab.Net（见 CXX_MODULES 文件集），这里只留 GMF 头集合。
set(NET
	# 头文件
	include/net/DglabNetHeaders.hpp
)

# 波形（wave）
# 波形层：5 个分区已迁到模块 Dglab.Wave（见 CXX_MODULES 文件集）。
# 这里只留 GMF 头集合与两个门面头（include/ui/WaveBridge.h 等未迁移代码仍在用）。
set(WAVE
	# 头文件
	include/wave/DglabWaveHeaders.hpp
	include/wave/Wave.h
	include/wave/WaveLibrary.h
)

# 插件接口（plugin）：仅头文件
set(PLUGIN_HEADERS
	include/plugin/IPlugin.h
	include/plugin/PluginHost.h
	include/plugin/plugin_export.h
)

# 第三方库（QR 码生成，MIT）
set(THIRD_PARTY_QRCODE
	# 源文件
	third_party/qrcodegen/qrcodegen.cpp
	# 头文件
	third_party/qrcodegen/qrcodegen.hpp
)

# 界面层（ui）

# QML 桥接
set(UI_QML
	# 源文件
	src/ui/ThemeManager.cpp
	src/ui/AppBridge.cpp
	src/ui/UiConnector.cpp
	src/ui/TrayController.cpp
	src/ui/DeviceController.cpp
	src/ui/HomeBridge.cpp
	src/ui/ModuleBridge.cpp
	src/ui/MarketBridge.cpp
	src/ui/ModuleBannerImageProvider.cpp
	src/ui/WaveBridge.cpp
	src/ui/QrImageProvider.cpp
	src/ui/RuleGraphBridge.cpp
	src/ui/LogBridge.cpp
	src/ui/EventBridge.cpp
	# 头文件
	include/ui/ThemeManager.h
	include/ui/AppBridge.h
	include/ui/UiConnector.h
	include/ui/TrayController.h
	include/ui/DeviceController.h
	include/ui/HomeBridge.h
	include/ui/ModuleBridge.h
	include/ui/MarketBridge.h
	include/ui/ModuleBannerImageProvider.h
	include/ui/WaveBridge.h
	include/ui/QrImageProvider.h
	include/ui/RuleGraphBridge.h
	include/ui/LogBridge.h
	include/ui/EventBridge.h
)

# 更新桥接 + 版本注意事项桥接
set(UI_UPDATE
	# 源文件
	src/ui/UpdateBridge.cpp
	src/ui/NoticeBridge.cpp
	# 头文件
	include/ui/UpdateBridge.h
	include/ui/NoticeBridge.h
)

# 资源与配置
set(RESOURCES
	DGLABClient.qrc
)

set(CONFIGS
	config/main.json
	config/system.json
	config/user.json
	config/rules/rules.json
)

# 汇总
set(PROJECT_SOURCES
	${ENTRY_SOURCES}
	${CORE_LOG}
	${CORE_UPDATE}
	${RULE}
	${MODULE}
	${EVENT}
	${BLE}
	${DEVICE}
	${NET}
	${WAVE}
	${PLUGIN_HEADERS}
	${THIRD_PARTY_QRCODE}
	${UI_QML}
	${UI_UPDATE}
	${RESOURCES}
	${CONFIGS}
)

# Windows 可执行文件图标：app.rc 只描述 exe 的图标资源（资源管理器里显示的那个），
# 仅在 Windows 下加入目标源，Linux / macOS（CI 的 linux、macos 工作流）不受影响
if(WIN32)
	list(APPEND PROJECT_SOURCES
		app.rc
	)
endif()

# 创建可执行文件
if(QT_VERSION_MAJOR EQUAL 6)
	qt_add_executable(${PROJECT_NAME} ${PROJECT_SOURCES})
else()
	add_executable(${PROJECT_NAME} ${PROJECT_SOURCES})
endif()

if(APPLE)
	set_target_properties(${PROJECT_NAME} PROPERTIES MACOSX_BUNDLE TRUE)
endif()

if(WIN32)
	set_target_properties(${PROJECT_NAME}
		PROPERTIES WIN32_EXECUTABLE TRUE
	)
endif()

# QML 模块（界面层）
# 采用 /qt/qml 作为模块默认资源前缀（qrc:/qt/qml/Dglab/...），并为子目录生成 qmldir
if(QT_VERSION_MAJOR EQUAL 6)
	qt_policy(SET QTP0001 NEW)
	qt_policy(SET QTP0004 NEW)

	# style/ 下全部是 QML 单例（设计令牌）：QT_QML_SINGLETON_TYPE 是逐文件属性，
	# 一次 set_source_files_properties 写多组同名属性只有最后一组生效，故一个文件一条
	set_source_files_properties(src/ui/qml/style/Metrics.qml
		PROPERTIES QT_QML_SINGLETON_TYPE TRUE
	)
	set_source_files_properties(src/ui/qml/style/Typography.qml
		PROPERTIES QT_QML_SINGLETON_TYPE TRUE
	)
	set_source_files_properties(src/ui/qml/style/Responsive.qml
		PROPERTIES QT_QML_SINGLETON_TYPE TRUE
	)
	set_source_files_properties(src/ui/qml/style/ComponentStyle.qml
		PROPERTIES QT_QML_SINGLETON_TYPE TRUE
	)

	qt_add_qml_module(
		${PROJECT_NAME}
		URI
		Dglab
		VERSION
		1.0
		QML_FILES
		src/ui/qml/MainWindow.qml
		src/ui/qml/MiniWindow.qml
		src/ui/qml/pages/HomePage.qml
		src/ui/qml/pages/ConfigPage.qml
		src/ui/qml/pages/AboutPage.qml
		src/ui/qml/pages/PluginCenterPage.qml
		src/ui/qml/pages/WavePage.qml
		src/ui/qml/pages/MiniGamePage.qml
		src/ui/qml/pages/LogPage.qml
		src/ui/qml/pages/DevicePage.qml
		src/ui/qml/pages/MarketPage.qml
		src/ui/qml/pages/plugin/PluginCard.qml
		src/ui/qml/pages/plugin/PluginDetail.qml
		src/ui/qml/pages/plugin/EventMappingPanel.qml
		src/ui/qml/pages/home/DashboardDeviceCard.qml
		src/ui/qml/pages/home/DashboardChannelRow.qml
		src/ui/qml/pages/home/DashboardChannelCard.qml
		src/ui/qml/pages/home/DashboardPluginCard.qml
		src/ui/qml/pages/home/DashboardTriggerFeed.qml
		src/ui/qml/pages/home/DashboardWaveCard.qml
		src/ui/qml/dialogs/WaveSelectDialog.qml
		src/ui/qml/dialogs/WaveEditorDialog.qml
		src/ui/qml/dialogs/WaveExportDialog.qml
		src/ui/qml/dialogs/WaveConflictDialog.qml
		src/ui/qml/dialogs/WaveTagDialog.qml
		src/ui/qml/dialogs/RuleEditorDialog.qml
		src/ui/qml/dialogs/RuleDiscardDialog.qml
		src/ui/qml/dialogs/UpdateDialog.qml
		src/ui/qml/dialogs/IpSelectDialog.qml
		src/ui/qml/dialogs/NoticeDialog.qml
		src/ui/qml/components/AppIcon.qml
		src/ui/qml/components/NavButton.qml
		src/ui/qml/components/GlassCard.qml
		src/ui/qml/components/AppButton.qml
		src/ui/qml/components/AppSpinBox.qml
		src/ui/qml/components/AppTextField.qml
		src/ui/qml/components/AppTextArea.qml
		src/ui/qml/components/AppComboBox.qml
		src/ui/qml/components/AppCheckBox.qml
		src/ui/qml/components/AppSwitch.qml
		src/ui/qml/components/AppSlider.qml
		src/ui/qml/components/AppTabs.qml
		src/ui/qml/components/AppChip.qml
		src/ui/qml/components/AppTagStrip.qml
		src/ui/qml/components/TagStripMath.js
		src/ui/qml/components/AppCard.qml
		src/ui/qml/components/AppField.qml
		src/ui/qml/components/AppSparkline.qml
		src/ui/qml/components/AppStatusButton.qml
		src/ui/qml/components/AppSegment.qml
		src/ui/qml/components/AppDialog.qml
		src/ui/qml/components/AppColorDialog.qml
		src/ui/qml/components/AppMenu.qml
		src/ui/qml/components/ConfirmDialog.qml
		src/ui/qml/components/WavePreview.qml
		src/ui/qml/components/StatusBadge.qml
		src/ui/qml/components/PageHeader.qml
		src/ui/qml/components/Toast.qml
		src/ui/qml/components/ShieldsBadge.qml
		src/ui/qml/style/Metrics.qml
		src/ui/qml/style/Typography.qml
		src/ui/qml/style/Responsive.qml
		src/ui/qml/style/ComponentStyle.qml
	)
endif()

# 构建后部署 Qt 运行时（Windows）
# 直接运行构建输出目录中的可执行文件需要 Qt DLL / 平台插件 / QML 模块；
# 这里在构建后调用 windeployqt 部署到可执行文件目录（已部署则跳过）
if(WIN32)
	get_target_property(_qt_qmake_location
		Qt${QT_VERSION_MAJOR}::qmake
		IMPORTED_LOCATION
	)
	get_filename_component(_qt_binary_dir "${_qt_qmake_location}" DIRECTORY)
	find_program(WINDEPLOYQT_EXECUTABLE
		NAMES
		windeployqt
		windeployqt6
		HINTS
		"${_qt_binary_dir}"
	)
	if(WINDEPLOYQT_EXECUTABLE)
		add_custom_command(
			TARGET ${PROJECT_NAME}
			POST_BUILD
			COMMAND "${CMAKE_COMMAND}" "-DWINDEPLOYQT=${WINDEPLOYQT_EXECUTABLE}"
				"-DTARGET_FILE=$<TARGET_FILE:${PROJECT_NAME}>"
				"-DTARGET_DIR=$<TARGET_FILE_DIR:${PROJECT_NAME}>"
				"-DQML_DIR=${CMAKE_CURRENT_SOURCE_DIR}/src/ui/qml"
				"-DDEPLOY_MODE=$<IF:$<CONFIG:Debug>,--debug,--release>" -P
				"${CMAKE_CURRENT_SOURCE_DIR}/cmake/deploy_qt.cmake"
			COMMENT "Deploying Qt runtime to build output directory"
		)
		message(STATUS
			"windeployqt found: ${WINDEPLOYQT_EXECUTABLE} (build output deployment enabled)"
		)
	else()
		message(WARNING
			"windeployqt not found; Qt runtime will not be deployed to build output"
		)
	endif()
endif()

# 复制配置文件、Python脚本、资源、样式表（构建后）
add_custom_command(
	TARGET ${PROJECT_NAME}
	POST_BUILD
	COMMAND ${CMAKE_COMMAND} -E copy_directory "${CMAKE_CURRENT_SOURCE_DIR}/config"
		"$<TARGET_FILE_DIR:${PROJECT_NAME}>/config"
	COMMENT "Copying configuration files to output directory"
)
add_custom_command(
	TARGET ${PROJECT_NAME}
	POST_BUILD
	COMMAND ${CMAKE_COMMAND} -E copy_directory "${CMAKE_CURRENT_SOURCE_DIR}/python"
		"$<TARGET_FILE_DIR:${PROJECT_NAME}>/python"
	COMMENT "Copying Python scripts to output directory"
)
if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/assets/")
	add_custom_command(
		TARGET ${PROJECT_NAME}
		POST_BUILD
		COMMAND ${CMAKE_COMMAND} -E copy_directory
			"${CMAKE_CURRENT_SOURCE_DIR}/assets"
			"$<TARGET_FILE_DIR:${PROJECT_NAME}>/assets"
		COMMENT "Copying assets to output directory"
	)
endif()
# 查找 Python
find_package(Python 3.9 COMPONENTS Interpreter Development REQUIRED)

# macOS：移除 Qt 链接参数中对已废弃 AGL.framework 的引用
# Qt 6.5.x 及更早版本的官方 macOS 二进制在其 .prl 文件中带有 "-framework AGL"，
# 而新版 macOS（15+/26+）SDK 已移除 AGL.framework，链接时会报：
#   ld: framework 'AGL' not found
# Qt 在安装时会把 .prl 中的框架依赖写入导入目标的多个属性，常见存放位置：
#   - INTERFACE_LINK_LIBRARIES
#   - INTERFACE_LINK_OPTIONS
#   - IMPORTED_LINK_DEPENDENT_LIBRARIES / IMPORTED_LINK_DEPENDENT_LIBRARIES_<CONFIG>
#   - IMPORTED_LINK_INTERFACE_LIBRARIES / IMPORTED_LINK_INTERFACE_LIBRARIES_<CONFIG>
# 这里对项目用到的所有 Qt 导入目标的上述属性统一剥离 AGL 引用，兼容
# "-framework AGL" 单条目、"-framework" 与 "AGL" 分列两个条目、"-lAGL"、
# "-Wl,-framework,AGL"、AGL.framework / AGL.dylib 路径等多种写法
# 注意：必须使用带版本号的 Qt${QT_VERSION_MAJOR}::Xxx 目标；
# 无版本号目标（Qt::Xxx）只是 ALIAS，不允许被 set_target_properties 修改

# 从列表变量中移除 AGL 相关条目（结果写回父作用域同名变量）
function(dgl_strip_agl_list _var_name)
	set(_entries ${${_var_name}})
	set(_clean "")
	set(_changed FALSE)
	list(LENGTH _entries _len)
	set(_i 0)
	while(_i LESS _len)
		list(GET _entries ${_i} _cur)
		if(_cur
			STREQUAL
			"-framework AGL"
			OR
			_cur
			STREQUAL
			"AGL"
			OR
			_cur
			STREQUAL
			"-lAGL"
		)
			# 单条目形式，直接丢弃
			set(_changed TRUE)
			math(EXPR _i "${_i} + 1")
			continue()
		endif()
		if(_cur STREQUAL "-framework")
			# 检查下一项是否是要被移除的 AGL，若是则成对丢弃
			math(EXPR _j "${_i} + 1")
			set(_next "")
			if(_j LESS _len)
				list(GET _entries ${_j} _next)
			endif()
			if(_next STREQUAL "AGL")
				set(_changed TRUE)
				math(EXPR _i "${_i} + 2")
				continue()
			endif()
		endif()
		if(_cur
			MATCHES
			"AGL\.(framework|dylib)$"
			OR
			_cur
			MATCHES
			"-Wl,.*AGL"
			OR
			_cur
			MATCHES
			"-framework,AGL"
		)
			# 路径形式 / 链接器直传形式
			set(_changed TRUE)
		else()
			list(APPEND _clean "${_cur}")
		endif()
		math(EXPR _i "${_i} + 1")
	endwhile()
	set(${_var_name} "${_clean}" PARENT_SCOPE)
	if(_changed)
		set(_DGL_AGL_STRIPPED TRUE PARENT_SCOPE)
	endif()
endfunction()

# 剥离单个 Qt 导入目标上所有可能携带 AGL 引用的属性
function(dgl_strip_agl_target _target)
	if(NOT TARGET ${_target})
		return()
	endif()
	set(_DGL_AGL_STRIPPED FALSE)

	# 现代链接属性
	foreach(_prop IN ITEMS INTERFACE_LINK_LIBRARIES INTERFACE_LINK_OPTIONS)
		get_target_property(_val ${_target} ${_prop})
		if(_val)
			dgl_strip_agl_list(_val)
			set_target_properties(${_target} PROPERTIES ${_prop} "${_val}")
		endif()
	endforeach()

	# 旧式 IMPORTED_LINK_* 属性（含按配置区分的变体）
	foreach(_prop
		IN
		ITEMS
		IMPORTED_LINK_DEPENDENT_LIBRARIES
		IMPORTED_LINK_INTERFACE_LIBRARIES
	)
		get_target_property(_val ${_target} ${_prop})
		if(NOT _val STREQUAL "_val-NOTFOUND")
			dgl_strip_agl_list(_val)
			set_target_properties(${_target} PROPERTIES ${_prop} "${_val}")
		endif()
		foreach(_cfg IN ITEMS DEBUG RELEASE RELWITHDEBINFO MINSIZEREL)
			get_target_property(_val ${_target} ${_prop}_${_cfg})
			if(NOT _val STREQUAL "_val-NOTFOUND")
				dgl_strip_agl_list(_val)
				set_target_properties(${_target} PROPERTIES ${_prop}_${_cfg} "${_val}")
			endif()
		endforeach()
	endforeach()

	if(_DGL_AGL_STRIPPED)
		message(STATUS "Removed deprecated AGL framework reference from ${_target}")
	endif()
endfunction()

if(APPLE)
	# 对项目用到的所有 Qt 目标执行剥离
	foreach(_qt_comp IN ITEMS Core Gui Network Qml Quick)
		dgl_strip_agl_target(Qt${QT_VERSION_MAJOR}::${_qt_comp})
	endforeach()

	# 诊断输出：确认剥离后不再出现 AGL（便于在 CI 日志中核对）
	foreach(_qt_comp IN ITEMS Core Gui Network Qml Quick)
		set(_t Qt${QT_VERSION_MAJOR}::${_qt_comp})
		if(TARGET ${_t})
			get_target_property(_ill ${_t} INTERFACE_LINK_LIBRARIES)
			get_target_property(_ild ${_t} IMPORTED_LINK_DEPENDENT_LIBRARIES_RELEASE)
			message(STATUS "[AGL-DIAG] ${_t} INTERFACE_LINK_LIBRARIES        = ${_ill}")
			message(STATUS
				"[AGL-DIAG] ${_t} IMPORTED_LINK_DEPENDENT_LIBRARIES_RELEASE = ${_ild}"
			)
		endif()
	endforeach()

	# Qt 6.5 及更早版本仍需要 OpenGL.framework（与 AGL 无关，正常链接即可）
	find_library(OPENGL_FRAMEWORK OpenGL)
	if(OPENGL_FRAMEWORK)
		target_link_libraries(${PROJECT_NAME} PRIVATE "${OPENGL_FRAMEWORK}")
		message(STATUS
			"Linking explicitly against OpenGL.framework: ${OPENGL_FRAMEWORK}"
		)
	else()
		message(WARNING "OpenGL.framework not found; Qt may need it at link time")
	endif()
endif()

# 链接库
target_link_libraries(${PROJECT_NAME}
	PUBLIC
		Qt::Core
		Qt::Gui
		Qt::Network
		Qt::Qml
		Qt::Quick
		Qt::QuickControls2
		Qt::QuickDialogs2
		Qt::WebSockets
		Qt::Bluetooth
		Qt::Widgets
		Qt::Concurrent
	PRIVATE
		nlohmann_json
		miniz
)
target_include_directories(${PROJECT_NAME}
	PRIVATE
		# 生成目录：AppVersion.h（版本号由 config/main.json 注入）
		${DGLAB_GENERATED_DIR}
		${CMAKE_CURRENT_SOURCE_DIR}/include
		# 头文件按分类存放于 include/ 子目录，全部加入包含路径以便源码以文件名直接引用
		${CMAKE_CURRENT_SOURCE_DIR}/include/core
		${CMAKE_CURRENT_SOURCE_DIR}/include/rule
		${CMAKE_CURRENT_SOURCE_DIR}/include/module
		${CMAKE_CURRENT_SOURCE_DIR}/include/event
		${CMAKE_CURRENT_SOURCE_DIR}/include/plugin
		${CMAKE_CURRENT_SOURCE_DIR}/include/wave
		${CMAKE_CURRENT_SOURCE_DIR}/include/ble
		# include/net 与 include/device 已删除：阶段 11 审计确认没有任何源/头以裸文件名依赖它们，
		# 头集合一律写成 "net/DglabNetHeaders.hpp" / "device/DglabDeviceHeaders.hpp" 的路径限定形式
		${CMAKE_CURRENT_SOURCE_DIR}/include/ui
		# 第三方库（QR 码生成）
		${CMAKE_CURRENT_SOURCE_DIR}/third_party/qrcodegen
)

# C++20 模块库：全部模块的单元（清单见 docs/module-graph.json）
# 接口单元在 modules/<层>/，同名实现单元仍在 src/<层>/
# FILE_SET CXX_MODULES 只放接口单元（.cppm）：CMake 要求这个文件集里的每个文件都提供接口单元，
# 实现单元放进去会被直接判错。实现单元写成主模块实现单元 module Dglab.<层>;，作为普通源文件编译，
# 列在下方 target_sources(dglab_modules PRIVATE ...) 里。改回分区实现单元 module Dglab.<层>:<分区>;
# 会让 Ninja 生成器报 circular dependency / multiple rules generate <分区>.ifc（详见 docs/build.md）。
add_library(dglab_modules STATIC)
target_sources(dglab_modules
	PUBLIC
	FILE_SET CXX_MODULES
	FILES
	modules/core/Dglab.Core.cppm
	modules/core/Console.cppm
	modules/core/ProcessChecker.cppm
	modules/core/DebugLog.cppm
	modules/core/DebugLogUtils.cppm
	modules/core/AppConfig.cppm
	modules/core/AppConfigUtils.cppm
	modules/core/ConfigManager.cppm
	modules/core/MultiConfigManager.cppm
	modules/core/ConfigStructs.cppm
	modules/core/DefaultConfigs.cppm
	modules/core/LogExporter.cppm
	modules/core/UpdateManager.cppm
	modules/eventmodel/Dglab.EventModel.cppm
	modules/eventmodel/EventDefinition.cppm
	modules/event/Dglab.Event.cppm
	modules/event/EventMapping.cppm
	modules/event/EventMath.cppm
	modules/event/EventEngine.cppm
	modules/event/EventRuntime.cppm
	modules/module/Dglab.Module.cppm
	modules/module/Module.cppm
	modules/module/PluginMeta.cppm
	modules/module/DataListener.cppm
	modules/module/ModuleManager.cppm
	modules/rule/Dglab.Rule.cppm
	modules/rule/Rule.cppm
	modules/rule/RuleManager.cppm
	modules/wave/Dglab.Wave.cppm
	modules/wave/Wave.cppm
	modules/wave/TagCatalog.cppm
	modules/wave/TagRule.cppm
	modules/wave/WaveImportExport.cppm
	modules/wave/WaveLibrary.cppm
	modules/ble/Dglab.Ble.cppm
	modules/ble/CivetFrames.cppm
	modules/ble/OpossumFrames.cppm
	modules/ble/PawFrames.cppm
	modules/ble/IOutputDevice.cppm
	modules/ble/OpossumBleController.cppm
	modules/ble/PawPrintsBleController.cppm
	modules/ble/CivetBleController.cppm
	modules/ble/BleDeviceManager.cppm
	modules/device/Dglab.Device.cppm
	modules/device/DeviceValueBridge.cppm
	modules/net/Dglab.Net.cppm
	modules/net/DglabRelayServer.cppm
	modules/net/IpSelector.cppm
)
# >>> dglab 模块实现单元（迁移脚本生成，勿手改） >>>
# 实现单元一律是主模块实现单元（module Dglab.<层>;）：作为普通源文件编译，不进 FILE_SET。
target_sources(dglab_modules
	PRIVATE
		src/core/AppConfig.cpp
		src/core/ConfigManager.cpp
		src/core/ConfigStructs.cpp
		src/core/Console.cpp
		src/core/DebugLog.cpp
		src/core/DebugLogUtils.cpp
		src/core/DefaultConfigs.cpp
		src/core/LogExporter.cpp
		src/core/MultiConfigManager.cpp
		src/core/ProcessChecker.cpp
		src/core/UpdateManager.cpp
		src/event/EventDefinition.cpp
		src/event/EventEngine.cpp
		src/event/EventMapping.cpp
		src/event/EventMath.cpp
		src/event/EventRuntime.cpp
		src/module/DataListener.cpp
		src/module/Module.cpp
		src/module/ModuleManager.cpp
		src/module/PluginMeta.cpp
		src/rule/Rule.cpp
		src/rule/RuleManager.cpp
		src/wave/TagCatalog.cpp
		src/wave/TagRule.cpp
		src/wave/Wave.cpp
		src/wave/WaveImportExport.cpp
		src/wave/WaveLibrary.cpp
		src/ble/BleDeviceManager.cpp
		src/ble/CivetBleController.cpp
		src/ble/IOutputDevice.cpp
		src/ble/OpossumBleController.cpp
		src/ble/PawPrintsBleController.cpp
		src/device/DeviceValueBridge.cpp
		src/net/DglabRelayServer.cpp
		src/net/IpSelector.cpp
)
# <<< dglab 模块实现单元 <<<
# 分区接口在 GMF 里 include Qt 头与 nlohmann，导出签名也暴露它们：链接本目标即拿到同名头
# Qt::Network 是 PUBLIC：UpdateManager 的声明里有 QNetworkAccessManager / QNetworkReply，
# 门面头（= GMF 头集合）也包含它们，所有消费方都要有 Network 的包含路径；
# Qt::Concurrent 只在实现单元用（<QtConcurrent>），保持 PRIVATE。
# Qt::WebSockets 是 PUBLIC：DglabRelayServer 的声明里有 QWebSocket* / QWebSocketServer* 成员与参数
target_link_libraries(dglab_modules
	PUBLIC
		Qt::Core
		Qt::Network
		Qt::Bluetooth
		Qt::WebSockets
		nlohmann_json
)
# Qt::Qml 只在实现单元用：Rule.cpp 的 GMF 用 <QJSEngine> 求值规则表达式
# Qt::Gui 同理：CoyoteBleController.cpp 的 GMF 用 <QGuiApplication>（取应用名做配对广播名）
target_link_libraries(dglab_modules PRIVATE Qt::Concurrent Qt::Qml Qt::Gui)
target_include_directories(dglab_modules
	PUBLIC
		# 模块单元的 GMF 用 #include "core/..." 引用共享头集合与宏头
		${CMAKE_CURRENT_SOURCE_DIR}/include
		# AppVersion.h：AppConfig / DefaultConfigs 的 GMF 要用（构建期由 config/main.json 生成）
		${DGLAB_GENERATED_DIR}
		# 过渡用（模块层尚未迁移，它们的头用裸文件名互相包含）：
		# include/module —— ModuleValue.h（永久桥接）
		# include/plugin —— PluginHost.h 内部的裸 IPlugin.h
		# third_party/miniz —— ModuleManager.cpp 与 WaveImportExport.cpp 的 GMF 用到 miniz.h
		${CMAKE_CURRENT_SOURCE_DIR}/include/module
		${CMAKE_CURRENT_SOURCE_DIR}/include/plugin
		${CMAKE_CURRENT_SOURCE_DIR}/third_party/miniz
		# moc 生成的 .inc 落在构建目录：接口单元与实现单元都要能找到（见下方 dglab_add_module_moc）
		${CMAKE_CURRENT_BINARY_DIR}
)
# 首个 Q_OBJECT 分区：元对象由 moc -i 生成为构建目录里的 moc_UpdateManager.inc，
# 再由 src/core/UpdateManager.cpp 末尾 #include（moc 不认识模块，这是唯一可行的接线）
dglab_add_module_moc(
	dglab_modules
	modules/core/UpdateManager.cppm
	moc_UpdateManager.inc
)
dglab_add_module_moc(
	dglab_modules
	modules/event/EventRuntime.cppm
	moc_EventRuntime.inc
)
dglab_add_module_moc(
	dglab_modules
	modules/module/ModuleManager.cppm
	moc_ModuleManager.inc
)
dglab_add_module_moc(
	dglab_modules
	modules/module/DataListener.cppm
	moc_DataListener.inc
)
dglab_add_module_moc(
	dglab_modules
	modules/rule/RuleManager.cppm
	moc_RuleManager.inc
)
dglab_add_module_moc(
	dglab_modules
	modules/wave/WaveLibrary.cppm
	moc_WaveLibrary.inc
)
dglab_add_module_moc(
	dglab_modules
	modules/ble/IOutputDevice.cppm
	moc_IOutputDevice.inc
)
dglab_add_module_moc(
	dglab_modules
	modules/ble/OpossumBleController.cppm
	moc_OpossumBleController.inc
)
dglab_add_module_moc(
	dglab_modules
	modules/ble/PawPrintsBleController.cppm
	moc_PawPrintsBleController.inc
)
dglab_add_module_moc(
	dglab_modules
	modules/ble/CivetBleController.cppm
	moc_CivetBleController.inc
)
dglab_add_module_moc(
	dglab_modules
	modules/ble/BleDeviceManager.cppm
	moc_BleDeviceManager.inc
)
dglab_add_module_moc(
	dglab_modules
	modules/device/DeviceValueBridge.cppm
	moc_DeviceValueBridge.inc
)
dglab_add_module_moc(
	dglab_modules
	modules/net/DglabRelayServer.cppm
	moc_DglabRelayServer.inc
)
dglab_add_module_moc(
	dglab_modules
	modules/net/IpSelector.cppm
	moc_IpSelector.inc
)

# GMF 头集合约定检查（scripts/check_module_gmf.py）：构建 dglab_modules 前先跑，
# 违规会以非 0 退出并打印「哪个单元缺哪个头集合 / 哪个门面头混进了 GMF」。
# 规则说明见 docs/build.md 的「GMF 头集合规则」。
# 环检查的严格度：默认 ON（环已清零，回归即构建失败）。改用 OFF 只用于临时排查。
# 环的成因、清零判据与台账见 docs/architecture.md 的分类台账（阶段 12 条目）。
option(DGLAB_STRICT_MODULE_CYCLES
	"模块依赖图出现环时让 dglab_check_module_gmf 失败"
	ON
)

add_custom_target(dglab_check_module_gmf
	COMMAND ${Python_EXECUTABLE}
		${CMAKE_CURRENT_SOURCE_DIR}/scripts/check_module_gmf.py
	COMMAND ${CMAKE_COMMAND} -DPY=${Python_EXECUTABLE}
		-DSCRIPT=${CMAKE_CURRENT_SOURCE_DIR}/scripts/check_module_cycles.py
		-DSTRICT=${DGLAB_STRICT_MODULE_CYCLES} -P
		${CMAKE_CURRENT_SOURCE_DIR}/cmake/CheckModuleCycles.cmake
	WORKING_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}
	COMMENT "检查模块单元的 GMF 头集合约定，并报告模块依赖图的环"
	VERBATIM
)
add_dependencies(dglab_modules dglab_check_module_gmf)

# 宿主与各测试目标 import Dglab.Core，必须链接这份模块库
target_link_libraries(${PROJECT_NAME} PRIVATE dglab_modules)
# 宿主的 Ui 桥接头（include/ui/*.h）不迁入模块，但每个都含 import：它们若交给 AUTOMOC，
# 汇总出来的 _autogen/mocs_compilation.cpp 会间接引入 import，而 CMake 不扫描 AUTOGEN 产物，
# Ninja 下这条 TU 拿不到模块搜索路径（cl: error C2230）。这里与模块分区用同一套配方：
# moc -i 生成为构建目录里的 moc_<Name>.inc，由 src/ui/<Name>.cpp 末尾 #include 取 metaobject，
# 桥接头本身 SKIP_AUTOMOC。列表必须覆盖 include/ui 下每一个 Q_OBJECT 类
# （ModuleBannerImageProvider / QrImageProvider 是 QQuickImageProvider，没有 Q_OBJECT，不需要进）。
set(_dglab_ui_moc_names
	AppBridge
	DeviceController
	EventBridge
	HomeBridge
	LogBridge
	MarketBridge
	ModuleBridge
	NoticeBridge
	RuleGraphBridge
	ThemeManager
	TrayController
	UiConnector
	UpdateBridge
	WaveBridge
)
foreach(_dglab_ui_moc_name IN LISTS _dglab_ui_moc_names)
	dglab_add_module_moc(
		${PROJECT_NAME}
		include/ui/${_dglab_ui_moc_name}.h
		moc_${_dglab_ui_moc_name}.inc
	)
endforeach()

# 断言: include/ui 下每个写了 Q_OBJECT 的头都必须登记在上面，否则 AUTOMOC 会把它塞回 mocs_compilation.cpp，
# 而该汇总单元不被模块扫描，GCC/AppleClang 下会报 module not found
file(GLOB _dglab_ui_headers ${CMAKE_CURRENT_SOURCE_DIR}/include/ui/*.h)
foreach(_dglab_ui_header IN LISTS _dglab_ui_headers)
	file(READ ${_dglab_ui_header} _dglab_ui_text)
	if(_dglab_ui_text MATCHES "Q_OBJECT")
		get_filename_component(_dglab_ui_stem ${_dglab_ui_header} NAME_WE)
		if(NOT _dglab_ui_stem IN_LIST _dglab_ui_moc_names)
			message(FATAL_ERROR
				"include/ui/${_dglab_ui_stem}.h 含 Q_OBJECT 但未登记到自管 moc 列表，会重新触发 AUTOGEN import 问题"
			)
		endif()
	endif()
endforeach()

# 插件 SDK：宿主与插件共用的 C ABI 动态库
# 只导出 extern "C" 函数，不导出 C++ 类、不跨模块传 STL 容器，也不链接宿主内部实现
add_library(dglab_plugin_sdk SHARED
	src/plugin/PathFinder.cpp
	src/plugin/PythonRunner.cpp
)
target_compile_definitions(dglab_plugin_sdk PRIVATE DGLAB_SDK_BUILD)
target_include_directories(dglab_plugin_sdk
	PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include/plugin
)
# 只依赖 Qt::Core（PythonRunner 的 QProcess），不碰 GUI 与服务端模块
target_link_libraries(dglab_plugin_sdk PRIVATE Qt::Core)
if(WIN32)
	# 注册表查询来自 advapi32
	target_link_libraries(dglab_plugin_sdk PRIVATE advapi32)
endif()
# 默认可见性隐藏：只有带 DGLAB_SDK_EXPORT 的符号对外可见
set_target_properties(dglab_plugin_sdk
	PROPERTIES
		CXX_VISIBILITY_PRESET hidden
		VISIBILITY_INLINES_HIDDEN ON
)
# 宿主链接同一个 SDK
target_link_libraries(${PROJECT_NAME} PRIVATE dglab_plugin_sdk)
# 构建后与可执行文件同级，本地运行才找得到
add_custom_command(
	TARGET dglab_plugin_sdk
	POST_BUILD
	COMMAND ${CMAKE_COMMAND} -E copy_if_different "$<TARGET_FILE:dglab_plugin_sdk>"
		"$<TARGET_FILE_DIR:${PROJECT_NAME}>"
	COMMENT "Copying plugin SDK next to the application binary"
)
# 宿主与插件 SDK 同目录，用相对 RPATH 让安装后无需环境变量即可加载
if(APPLE)
	set_target_properties(${PROJECT_NAME} PROPERTIES INSTALL_RPATH "@loader_path")
elseif(UNIX)
	set_target_properties(${PROJECT_NAME} PROPERTIES INSTALL_RPATH "$ORIGIN")
endif()

# 插件
# 每个插件自带 plugins/<插件>/CMakeLists.txt，由这里统一扫描后加入；关闭时完全不进
# plugins/ 子目录，插件的 install 规则也就不存在，安装包里自然没有 plugins/
if(DGLAB_BUILD_PLUGINS)
	# CONFIGURE_DEPENDS：新增或删除插件目录后重新配置会自动跟进，不必改本文件
	file(GLOB _dglab_plugin_cmake_files
		CONFIGURE_DEPENDS
		"${CMAKE_CURRENT_SOURCE_DIR}/plugins/*/CMakeLists.txt"
	)
	foreach(_dglab_plugin_cmake IN LISTS _dglab_plugin_cmake_files)
		get_filename_component(_dglab_plugin_dir "${_dglab_plugin_cmake}" DIRECTORY)
		add_subdirectory("${_dglab_plugin_dir}")
	endforeach()
	if(NOT _dglab_plugin_cmake_files)
		message(WARNING
			"DGLAB_BUILD_PLUGINS=ON，但 plugins/ 下没有含 CMakeLists.txt 的插件目录"
		)
	endif()
endif()

# 单元测试
# 纯函数测试只链接 Qt::Core，不含 ModuleManager / AppConfig / WaveLibrary
# 由 option(DGLAB_BUILD_TESTS) 控制，默认 OFF：普通构建与发布构建都不编译测试目标
if(DGLAB_BUILD_TESTS)
	enable_testing()
	add_executable(event_engine_test
		tests/event_engine_test.cpp
	)
	# EventMath / EventConflict 已迁到模块 Dglab.Event：实现由 dglab_modules 提供
	target_link_libraries(event_engine_test
		PRIVATE
			Qt::Core
			dglab_modules
	)
	target_include_directories(event_engine_test
		PRIVATE
			${CMAKE_CURRENT_SOURCE_DIR}/include
			${CMAKE_CURRENT_SOURCE_DIR}/include/event
	)
	add_test(NAME event_engine_test COMMAND event_engine_test)

	# 规则图求值链路与启用级联（多图求值 + 依赖集合级联）：需要规则、模块、事件与配置层
	# 只用于测试，不进 PROJECT_SOURCES / 安装规则；全部用例在临时目录内构造，不触碰仓库 config/
	add_executable(rule_graph_eval_test
		tests/rule_graph_eval_test.cpp
		${RULE}
		${MODULE}
		${EVENT}
		${WAVE}
		${CORE_LOG}
	)
	target_link_libraries(rule_graph_eval_test
		PRIVATE
			Qt::Core
			Qt::Network
			Qt::Qml
			nlohmann_json
			miniz
	)
	target_link_libraries(rule_graph_eval_test PRIVATE dglab_modules)
	target_link_libraries(rule_graph_eval_test PRIVATE Qt::Concurrent)
	target_include_directories(rule_graph_eval_test
		PRIVATE
			${DGLAB_GENERATED_DIR}
			${CMAKE_CURRENT_SOURCE_DIR}/include
			${CMAKE_CURRENT_SOURCE_DIR}/include/core
			${CMAKE_CURRENT_SOURCE_DIR}/include/rule
			${CMAKE_CURRENT_SOURCE_DIR}/include/module
			${CMAKE_CURRENT_SOURCE_DIR}/include/event
			${CMAKE_CURRENT_SOURCE_DIR}/include/plugin
			${CMAKE_CURRENT_SOURCE_DIR}/include/wave
	)
	add_test(NAME rule_graph_eval_test COMMAND rule_graph_eval_test)

	# 事件引擎模块移除（插件卸载清理）：需要规则、模块、事件、波形与配置层
	# 只用于测试，不进 PROJECT_SOURCES / 安装规则；全部用例在临时目录内构造，不触碰仓库 config/
	add_executable(event_engine_module_test
		tests/event_engine_module_test.cpp
		${RULE}
		${MODULE}
		${EVENT}
		${WAVE}
		${CORE_LOG}
	)
	target_link_libraries(event_engine_module_test
		PRIVATE
			Qt::Core
			Qt::Network
			Qt::Qml
			nlohmann_json
			miniz
	)
	target_link_libraries(event_engine_module_test PRIVATE dglab_modules)
	target_link_libraries(event_engine_module_test PRIVATE Qt::Concurrent)
	target_include_directories(event_engine_module_test
		PRIVATE
			${DGLAB_GENERATED_DIR}
			${CMAKE_CURRENT_SOURCE_DIR}/include
			${CMAKE_CURRENT_SOURCE_DIR}/include/core
			${CMAKE_CURRENT_SOURCE_DIR}/include/rule
			${CMAKE_CURRENT_SOURCE_DIR}/include/module
			${CMAKE_CURRENT_SOURCE_DIR}/include/event
			${CMAKE_CURRENT_SOURCE_DIR}/include/plugin
			${CMAKE_CURRENT_SOURCE_DIR}/include/wave
	)
	add_test(NAME event_engine_module_test COMMAND event_engine_module_test)

	# 通道强度合并（事件输出与规则命令取较大值、按通道上限钳制、相同值不重复下发）：纯函数，只链接 Qt::Core
	add_executable(event_merge_test
		tests/event_merge_test.cpp
	)
	# EventMath 已迁到模块 Dglab.Event：实现由 dglab_modules 提供
	target_link_libraries(event_merge_test
		PRIVATE
			Qt::Core
			dglab_modules
	)
	target_include_directories(event_merge_test
		PRIVATE
			${CMAKE_CURRENT_SOURCE_DIR}/include
			${CMAKE_CURRENT_SOURCE_DIR}/include/event
	)
	add_test(NAME event_merge_test COMMAND event_merge_test)

	# 事件波形下发状态机（首次启动、连续触发不重启、播完恢复、被新波形替换、缺帧拒绝、通道关闭中止）：
	# 纯函数，只链接 Qt::Core
	add_executable(event_wave_test
		tests/event_wave_test.cpp
	)
	# EventMath 已迁到模块 Dglab.Event：实现由 dglab_modules 提供
	target_link_libraries(event_wave_test
		PRIVATE
			Qt::Core
			dglab_modules
	)
	target_include_directories(event_wave_test
		PRIVATE
			${CMAKE_CURRENT_SOURCE_DIR}/include
			${CMAKE_CURRENT_SOURCE_DIR}/include/event
	)
	add_test(NAME event_wave_test COMMAND event_wave_test)

	# 负鼠振动控制器指令构造（B0 布局与越界整通道弃用、郊狼 V3 帧转强度字节、B3 的 0xFF 语义、
	# B2 的 24 / 20 两种形态）：纯函数，只链接 Qt::Core
	add_executable(opossum_frames_test
		tests/opossum_frames_test.cpp
	)
	target_link_libraries(opossum_frames_test
		PRIVATE
			Qt::Core
			dglab_modules
	)
	target_include_directories(opossum_frames_test
		PRIVATE
			${CMAKE_CURRENT_SOURCE_DIR}/include
			${CMAKE_CURRENT_SOURCE_DIR}/include/ble
	)
	add_test(NAME opossum_frames_test COMMAND opossum_frames_test)

	# 多链路设备登记与默认设备评选（MAC 登记表增删、用户覆盖、同类型先连接者优先、
	# 断开一台不影响其它）：纯逻辑用例，用实现 IOutputDevice 的合成设备驱动，不连接真实蓝牙
	add_executable(device_link_test
		tests/device_link_test.cpp
		tests/StubOutputDevice.h
		include/ble/IOutputDevice.h
	)
	target_link_libraries(device_link_test
		PRIVATE
			Qt::Core
			dglab_modules
	)
	target_include_directories(device_link_test
		PRIVATE
			${CMAKE_CURRENT_SOURCE_DIR}/include
			${CMAKE_CURRENT_SOURCE_DIR}/include/ble
	)
	# StubOutputDevice 经门面头 include/ble/IOutputDevice.h（内含 import Dglab.Ble）取声明，
	# 交给 AUTOMOC 会让汇总单元带进 import（Ninja 下报 C2230）：改为自管 moc，
	# 元对象覆盖在测试 TU 末尾（见 cmake/Modules.cmake）
	dglab_add_module_moc(
		device_link_test
		tests/StubOutputDevice.h
		moc_StubOutputDevice.inc
	)
	add_test(NAME device_link_test COMMAND device_link_test)

	# 爪印无线按钮传感器 V1.1 输入侧（50 指令构造、51/5A/5B/5C/D0/F1 解析与 F1 的 /2 展示、数值钳制、
	# 内置事件声明进入 EventRuntime）：解析为纯函数，事件声明用例需要模块、事件、波形与配置层
	# 只用于测试，不进 PROJECT_SOURCES / 安装规则；全部用例在临时目录内构造，不触碰仓库 config/
	add_executable(paw_device_test
		tests/paw_device_test.cpp
		include/ble/IOutputDevice.h
		${RULE}
		${MODULE}
		${EVENT}
		${WAVE}
		${CORE_LOG}
	)
	target_link_libraries(paw_device_test
		PRIVATE
			Qt::Core
			Qt::Gui
			Qt::Network
			Qt::Qml
			Qt::Bluetooth
			nlohmann_json
			miniz
	)
	target_link_libraries(paw_device_test PRIVATE dglab_modules)
	target_link_libraries(paw_device_test PRIVATE Qt::Concurrent)
	target_include_directories(paw_device_test
		PRIVATE
			${DGLAB_GENERATED_DIR}
			${CMAKE_CURRENT_SOURCE_DIR}/include
			${CMAKE_CURRENT_SOURCE_DIR}/include/core
			${CMAKE_CURRENT_SOURCE_DIR}/include/rule
			${CMAKE_CURRENT_SOURCE_DIR}/include/module
			${CMAKE_CURRENT_SOURCE_DIR}/include/event
			${CMAKE_CURRENT_SOURCE_DIR}/include/plugin
			${CMAKE_CURRENT_SOURCE_DIR}/include/wave
			${CMAKE_CURRENT_SOURCE_DIR}/include/ble
			${CMAKE_CURRENT_SOURCE_DIR}/include/device
	)
	add_test(NAME paw_device_test COMMAND paw_device_test)

	# 灵猫边缘控制传感器 V1 输入侧（50 指令构造、D0 气压宽容解析、66 指令 13 / 14 两形态、
	# 气压换算与阈值抑制、数值钳制、内置事件声明进入 EventRuntime）：解析为纯函数，
	# 事件声明用例需要模块、事件、波形与配置层
	# 只用于测试，不进 PROJECT_SOURCES / 安装规则；全部用例在临时目录内构造，不触碰仓库 config/
	add_executable(civet_device_test
		tests/civet_device_test.cpp
		include/ble/IOutputDevice.h
		${RULE}
		${MODULE}
		${EVENT}
		${WAVE}
		${CORE_LOG}
	)
	target_link_libraries(civet_device_test
		PRIVATE
			Qt::Core
			Qt::Gui
			Qt::Network
			Qt::Qml
			Qt::Bluetooth
			nlohmann_json
			miniz
	)
	target_link_libraries(civet_device_test PRIVATE dglab_modules)
	target_link_libraries(civet_device_test PRIVATE Qt::Concurrent)
	target_include_directories(civet_device_test
		PRIVATE
			${DGLAB_GENERATED_DIR}
			${CMAKE_CURRENT_SOURCE_DIR}/include
			${CMAKE_CURRENT_SOURCE_DIR}/include/core
			${CMAKE_CURRENT_SOURCE_DIR}/include/rule
			${CMAKE_CURRENT_SOURCE_DIR}/include/module
			${CMAKE_CURRENT_SOURCE_DIR}/include/event
			${CMAKE_CURRENT_SOURCE_DIR}/include/plugin
			${CMAKE_CURRENT_SOURCE_DIR}/include/wave
			${CMAKE_CURRENT_SOURCE_DIR}/include/ble
			${CMAKE_CURRENT_SOURCE_DIR}/include/device
	)
	add_test(NAME civet_device_test COMMAND civet_device_test)

	# 输入设备多实例（爪印 / 灵猫按 MAC 实例化）：实例模块名生成与同后四位消歧、
	# 连接注册 / 断开注销（数值模块、内置事件声明与引擎运行期状态三者同步）、旧配置迁移
	# 只用于测试，不进 PROJECT_SOURCES / 安装规则；全部用例在临时目录内构造，不触碰仓库 config/
	add_executable(input_link_test
		tests/input_link_test.cpp
		include/ble/IOutputDevice.h
		${RULE}
		${MODULE}
		${EVENT}
		${WAVE}
		${CORE_LOG}
	)
	target_link_libraries(input_link_test
		PRIVATE
			Qt::Core
			Qt::Gui
			Qt::Network
			Qt::Qml
			Qt::Bluetooth
			nlohmann_json
			miniz
	)
	target_link_libraries(input_link_test PRIVATE dglab_modules)
	target_link_libraries(input_link_test PRIVATE Qt::Concurrent)
	target_include_directories(input_link_test
		PRIVATE
			${DGLAB_GENERATED_DIR}
			${CMAKE_CURRENT_SOURCE_DIR}/include
			${CMAKE_CURRENT_SOURCE_DIR}/include/core
			${CMAKE_CURRENT_SOURCE_DIR}/include/rule
			${CMAKE_CURRENT_SOURCE_DIR}/include/module
			${CMAKE_CURRENT_SOURCE_DIR}/include/event
			${CMAKE_CURRENT_SOURCE_DIR}/include/plugin
			${CMAKE_CURRENT_SOURCE_DIR}/include/wave
			${CMAKE_CURRENT_SOURCE_DIR}/include/ble
			${CMAKE_CURRENT_SOURCE_DIR}/include/device
	)
	add_test(NAME input_link_test COMMAND input_link_test)

	# 型号识别（名称命中型号表、名称未命中时按 MAC 记忆补齐型号、首帧反推含 0xD0 歧义）
	# 只调纯函数，不连接设备；不进 PROJECT_SOURCES / 安装规则，不触碰仓库 config/
	add_executable(model_recognition_test
		tests/model_recognition_test.cpp
		include/ble/IOutputDevice.h
		${RULE}
		${MODULE}
		${EVENT}
		${WAVE}
		${CORE_LOG}
	)
	target_link_libraries(model_recognition_test
		PRIVATE
			Qt::Core
			Qt::Gui
			Qt::Network
			Qt::Qml
			Qt::Bluetooth
			Qt::Concurrent
			nlohmann_json
			miniz
	)
	target_link_libraries(model_recognition_test PRIVATE dglab_modules)
	target_include_directories(model_recognition_test
		PRIVATE
			${DGLAB_GENERATED_DIR}
			${CMAKE_CURRENT_SOURCE_DIR}/include
			${CMAKE_CURRENT_SOURCE_DIR}/include/core
			${CMAKE_CURRENT_SOURCE_DIR}/include/rule
			${CMAKE_CURRENT_SOURCE_DIR}/include/module
			${CMAKE_CURRENT_SOURCE_DIR}/include/event
			${CMAKE_CURRENT_SOURCE_DIR}/include/plugin
			${CMAKE_CURRENT_SOURCE_DIR}/include/wave
			${CMAKE_CURRENT_SOURCE_DIR}/include/ble
			${CMAKE_CURRENT_SOURCE_DIR}/include/device
	)
	add_test(NAME model_recognition_test COMMAND model_recognition_test)

	# 波形库数据层（官方内置波形资源、V2/V3 双版本帧、存储 round-trip、旧格式兼容与非法帧拒绝）
	# 需要配置层（wave.path / app.wave.protocol）与 DGLABClient.qrc 内的官方波形资源；
	# 只用于测试，不进 PROJECT_SOURCES / 安装规则；全部用例在临时目录内构造，不触碰仓库 config/
	add_executable(wave_library_test
		tests/wave_library_test.cpp
		${WAVE}
		${RULE}
		${MODULE}
		${EVENT}
		${CORE_LOG}
		DGLABClient.qrc
	)
	target_link_libraries(wave_library_test
		PRIVATE
			Qt::Core
			Qt::Network
			Qt::Qml
			Qt::Concurrent
			nlohmann_json
			miniz
	)
	target_link_libraries(wave_library_test PRIVATE dglab_modules)
	target_include_directories(wave_library_test
		PRIVATE
			${DGLAB_GENERATED_DIR}
			${CMAKE_CURRENT_SOURCE_DIR}/include
			${CMAKE_CURRENT_SOURCE_DIR}/include/core
			${CMAKE_CURRENT_SOURCE_DIR}/include/rule
			${CMAKE_CURRENT_SOURCE_DIR}/include/module
			${CMAKE_CURRENT_SOURCE_DIR}/include/event
			${CMAKE_CURRENT_SOURCE_DIR}/include/plugin
			${CMAKE_CURRENT_SOURCE_DIR}/include/wave
	)
	add_test(NAME wave_library_test COMMAND wave_library_test)

	# 波形导入导出（JSON 单对象 / 数组、.pulse 单文件、名称冲突三选、逐条容错与缺帧标记）
	# 需要配置层（wave.path / app.wave.protocol）与 DGLABClient.qrc 内的官方波形资源；
	# 只用于测试，不进 PROJECT_SOURCES / 安装规则；全部用例在临时目录内构造，不触碰仓库 config/
	add_executable(wave_import_export_test
		tests/wave_import_export_test.cpp
		${WAVE}
		${RULE}
		${MODULE}
		${EVENT}
		${CORE_LOG}
		DGLABClient.qrc
	)
	target_link_libraries(wave_import_export_test
		PRIVATE
			Qt::Core
			Qt::Network
			Qt::Qml
			nlohmann_json
			miniz
	)
	target_link_libraries(wave_import_export_test PRIVATE dglab_modules)
	target_link_libraries(wave_import_export_test PRIVATE Qt::Concurrent)
	target_include_directories(wave_import_export_test
		PRIVATE
			${DGLAB_GENERATED_DIR}
			${CMAKE_CURRENT_SOURCE_DIR}/include
			${CMAKE_CURRENT_SOURCE_DIR}/include/core
			${CMAKE_CURRENT_SOURCE_DIR}/include/rule
			${CMAKE_CURRENT_SOURCE_DIR}/include/module
			${CMAKE_CURRENT_SOURCE_DIR}/include/event
			${CMAKE_CURRENT_SOURCE_DIR}/include/plugin
			${CMAKE_CURRENT_SOURCE_DIR}/include/wave
	)
	add_test(NAME wave_import_export_test COMMAND wave_import_export_test)

	# 波形 zip 批量互操作（多波形导出 zip 后重新导入、非 .pulse 与损坏条目、路径穿越、
	# 解压大小上限、store 与 deflate 两种压缩方式）：需要配置层、波形库与 DGLABClient.qrc 内的官方波形资源；
	# 只用于测试，不进 PROJECT_SOURCES / 安装规则；全部用例在临时目录内构造，不触碰仓库 config/
	add_executable(wave_zip_test
		tests/wave_zip_test.cpp
		${WAVE}
		${RULE}
		${MODULE}
		${EVENT}
		${CORE_LOG}
		DGLABClient.qrc
	)
	target_link_libraries(wave_zip_test
		PRIVATE
			Qt::Core
			Qt::Network
			Qt::Qml
			nlohmann_json
			miniz
	)
	target_link_libraries(wave_zip_test PRIVATE dglab_modules)
	target_link_libraries(wave_zip_test PRIVATE Qt::Concurrent)
	target_include_directories(wave_zip_test
		PRIVATE
			${DGLAB_GENERATED_DIR}
			${CMAKE_CURRENT_SOURCE_DIR}/include
			${CMAKE_CURRENT_SOURCE_DIR}/include/core
			${CMAKE_CURRENT_SOURCE_DIR}/include/rule
			${CMAKE_CURRENT_SOURCE_DIR}/include/module
			${CMAKE_CURRENT_SOURCE_DIR}/include/event
			${CMAKE_CURRENT_SOURCE_DIR}/include/plugin
			${CMAKE_CURRENT_SOURCE_DIR}/include/wave
	)
	add_test(NAME wave_zip_test COMMAND wave_zip_test)

	# 波形标签库（标签规范化、波形上的标签 round-trip、旧库无 tags 字段兼容、导入自动登记、
	# 内置标签不可删、删除自定义标签从使用中的波形移除、JSON 导出含 tags 且可再导入）
	# 需要配置层（wave.path）与 DGLABClient.qrc 内的官方波形资源；
	# 只用于测试，不进 PROJECT_SOURCES / 安装规则；全部用例在临时目录内构造，不触碰仓库 config/
	add_executable(wave_tag_test
		tests/wave_tag_test.cpp
		${WAVE}
		${RULE}
		${MODULE}
		${EVENT}
		${CORE_LOG}
		DGLABClient.qrc
	)
	target_link_libraries(wave_tag_test
		PRIVATE
			Qt::Core
			Qt::Network
			Qt::Qml
			nlohmann_json
			miniz
	)
	target_link_libraries(wave_tag_test PRIVATE dglab_modules)
	target_link_libraries(wave_tag_test PRIVATE Qt::Concurrent)
	target_include_directories(wave_tag_test
		PRIVATE
			${DGLAB_GENERATED_DIR}
			${CMAKE_CURRENT_SOURCE_DIR}/include
			${CMAKE_CURRENT_SOURCE_DIR}/include/core
			${CMAKE_CURRENT_SOURCE_DIR}/include/rule
			${CMAKE_CURRENT_SOURCE_DIR}/include/module
			${CMAKE_CURRENT_SOURCE_DIR}/include/event
			${CMAKE_CURRENT_SOURCE_DIR}/include/plugin
			${CMAKE_CURRENT_SOURCE_DIR}/include/wave
	)
	add_test(NAME wave_tag_test COMMAND wave_tag_test)

	# 配置热重读（外部改动经 reload 生效、load 保持幂等、保存不丢外部新增键、损坏 JSON 保留旧值、
	# 文件删除后重建、文件监听去抖与自身写盘抑制、AppConfig::reload_all 走同一条链路）
	# AppConfig::reload_all 依赖规则系统，故带上规则 / 模块 / 事件 / 波形层；
	# 只用于测试，不进 PROJECT_SOURCES / 安装规则；全部用例在临时目录内构造，不触碰仓库 config/
	add_executable(config_reload_test
		tests/config_reload_test.cpp
		${RULE}
		${MODULE}
		${EVENT}
		${WAVE}
		${CORE_LOG}
	)
	target_link_libraries(config_reload_test
		PRIVATE
			Qt::Core
			Qt::Network
			Qt::Qml
			nlohmann_json
			miniz
	)
	target_link_libraries(config_reload_test PRIVATE dglab_modules)
	target_link_libraries(config_reload_test PRIVATE Qt::Concurrent)
	target_include_directories(config_reload_test
		PRIVATE
			${DGLAB_GENERATED_DIR}
			${CMAKE_CURRENT_SOURCE_DIR}/include
			${CMAKE_CURRENT_SOURCE_DIR}/include/core
			${CMAKE_CURRENT_SOURCE_DIR}/include/rule
			${CMAKE_CURRENT_SOURCE_DIR}/include/module
			${CMAKE_CURRENT_SOURCE_DIR}/include/event
			${CMAKE_CURRENT_SOURCE_DIR}/include/plugin
			${CMAKE_CURRENT_SOURCE_DIR}/include/wave
	)
	add_test(NAME config_reload_test COMMAND config_reload_test)

	# 测试产物统一落在 ${CMAKE_BINARY_DIR}/tests，不与应用 / 插件共用输出目录：
	# Visual Studio / Xcode 这类多配置生成器会再追加配置子目录（tests/Release、tests/Debug），
	# 单配置生成器（Ninja / Makefile）直接用 tests/新增测试目标时请加进下面的列表
	set(DGLAB_TEST_TARGETS
		event_engine_test
		rule_graph_eval_test
		event_engine_module_test
		event_merge_test
		event_wave_test
		opossum_frames_test
		device_link_test
		paw_device_test
		civet_device_test
		model_recognition_test
		wave_library_test
		wave_import_export_test
		wave_zip_test
		wave_tag_test
		config_reload_test
	)

	# Windows 上测试程序不再与 windeployqt 部署过的输出目录同处一地，加载 Qt DLL 只能靠 PATH：
	# 从 Qt6::Core 的导入位置反推 Qt 的 bin 目录，写进每个测试的 ENVIRONMENT；其余平台靠
	# 构建树里的 rpath 找 Qt，不需要这一步
	if(WIN32)
		get_target_property(_dglab_qt_core_dll Qt6::Core IMPORTED_LOCATION_RELEASE)
		if(NOT _dglab_qt_core_dll)
			get_target_property(_dglab_qt_core_dll Qt6::Core IMPORTED_LOCATION)
		endif()
		if(_dglab_qt_core_dll)
			get_filename_component(_dglab_qt_bin "${_dglab_qt_core_dll}" DIRECTORY)
			set(DGLAB_TEST_ENVIRONMENT "PATH=${_dglab_qt_bin};$ENV{PATH}")
		endif()
	endif()

	# 测试名与目标名一一对应（add_test(NAME x COMMAND x)），才能按目标名批量设属性
	foreach(_dglab_test IN LISTS DGLAB_TEST_TARGETS)
		set_target_properties(${_dglab_test}
			PROPERTIES RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/tests"
		)
		if(DGLAB_TEST_ENVIRONMENT)
			set_tests_properties(${_dglab_test}
				PROPERTIES ENVIRONMENT "${DGLAB_TEST_ENVIRONMENT}"
			)
		endif()
	endforeach()
else()
	# 复用同一个构建目录时，上一次开启测试留下的 CTestTestfile.cmake 不会自动清掉：
	# 它还指向已被移除的测试程序，ctest 会逐个报 Not Run这里显式删除，让默认构建的
	# ctest 回到「No tests were found」
	file(REMOVE "${CMAKE_BINARY_DIR}/CTestTestfile.cmake")
endif()

# 安装规则（供 CPack 使用）
# Qt 的部署脚本把 Qt 运行时写进 CMAKE_INSTALL_BINDIR，并假定可执行文件也在那里；
# 因此 Windows 把可执行文件连同它运行所需的数据（config / python / assets 等）
# 一起装进 bin/部署脚本会在 exe 旁写 qt.conf，其中的 Prefix = .. 指回安装根，
# plugins / qml / translations 仍留在安装根Linux/macOS 的安装布局由
# linuxdeployqt / macdeployqt 决定，保持在安装根不动
if(WIN32)
	set(DGLAB_APP_DIR "${CMAKE_INSTALL_BINDIR}")
else()
	set(DGLAB_APP_DIR ".")
endif()

install(
	TARGETS ${PROJECT_NAME}
	RUNTIME DESTINATION ${DGLAB_APP_DIR}
	BUNDLE DESTINATION .
	LIBRARY DESTINATION ${DGLAB_APP_DIR}
)

# 插件 SDK 随应用分发：与可执行文件同级；macOS 放进 .app 内才会被 dmg/zip 打包
if(APPLE)
	install(
		TARGETS dglab_plugin_sdk
		LIBRARY DESTINATION "${PROJECT_NAME}.app/Contents/MacOS"
	)
else()
	install(
		TARGETS dglab_plugin_sdk
		RUNTIME DESTINATION ${DGLAB_APP_DIR}
		LIBRARY DESTINATION ${DGLAB_APP_DIR}
	)
endif()
install(
	DIRECTORY python/
	DESTINATION "${DGLAB_APP_DIR}/python"
	FILES_MATCHING PATTERN "*.py"
)
install(
	DIRECTORY config/
	DESTINATION "${DGLAB_APP_DIR}/config"
	FILES_MATCHING PATTERN "*.json"
)
if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/assets/")
	install(DIRECTORY assets/ DESTINATION "${DGLAB_APP_DIR}/assets")
endif()

# Qt 部署工具
if(WIN32)
	# 生成 CPack 兼容的 Qt 部署脚本QML 应用必须用 qml 变体：普通的
	# qt_generate_deploy_app_script 不做 QML 导入扫描，QtQuick.Controls 等
	# Qt 自带的 QML 模块不会被复制到安装目录，安装版加载界面会直接失败
	# 该脚本同时负责运行 windeployqt 部署 Qt 库与平台插件
	qt_generate_deploy_qml_app_script(
		TARGET
		${PROJECT_NAME}
		OUTPUT_SCRIPT
		deploy_script
		NO_UNSUPPORTED_PLATFORM_ERROR
	)
	install(SCRIPT ${deploy_script})
elseif(APPLE)
	# macdeployqt 在 CI 中手动执行
	message(STATUS "macOS: Qt deployment will be done by macdeployqt in CI")
else()
	message(STATUS "Linux: Qt deployment will be done by linuxdeployqt in CI")
endif()

# Python 运行时和第三方包安装
if(WIN32)
	# 复制 Python 核心 DLL
	set(PYTHON_DLL_NAMES
		"python3.dll"
		"python${Python_VERSION_MAJOR}${Python_VERSION_MINOR}.dll"
	)
	foreach(DLL_NAME ${PYTHON_DLL_NAMES})
		find_file(PYTHON_DLL_PATH
			NAMES
			"${DLL_NAME}"
			HINTS
			${Python_RUNTIME_LIBRARY_DIRS}
			"${Python_EXECUTABLE}/.."
			"${Python_EXECUTABLE}/../bin"
			DOC
			"Path to ${DLL_NAME}"
			REQUIRED
		)
		if(PYTHON_DLL_PATH)
			install(FILES "${PYTHON_DLL_PATH}" DESTINATION ${DGLAB_APP_DIR})
			message(STATUS "Found Python DLL: ${PYTHON_DLL_PATH}")
		else()
			message(WARNING "Could not find ${DLL_NAME}, Python subprocess may fail")
		endif()
	endforeach()

	# 处理 Python 标准库（打包为 zip，安装时动态创建）
	if(WIN32 AND Python_STDLIB)
		set(PYTHON_ZIP_NAME
			"python${Python_VERSION_MAJOR}${Python_VERSION_MINOR}.zip"
		)
		set(PYTHON_ZIP_PATH "${CMAKE_CURRENT_BINARY_DIR}/${PYTHON_ZIP_NAME}")

		# 若 zip 不存在，或是上次打包失败留下的 0 字节空文件，则重新打包
		set(_PYTHON_ZIP_NEED_CREATE TRUE)
		if(EXISTS "${PYTHON_ZIP_PATH}")
			file(SIZE "${PYTHON_ZIP_PATH}" _PYTHON_ZIP_SIZE)
			if(_PYTHON_ZIP_SIZE GREATER 0)
				set(_PYTHON_ZIP_NEED_CREATE FALSE)
				message(STATUS
					"Python standard library zip already exists, skipping creation: ${PYTHON_ZIP_PATH}"
				)
			else()
				message(STATUS
					"Python standard library zip exists but is empty, recreating..."
				)
			endif()
		endif()

		if(CMAKE_HOST_WIN32)
			# 创建 zip
			set(_ZIP_SCRIPT "${CMAKE_CURRENT_BINARY_DIR}/make_pyzip.py")
			file(WRITE "${_ZIP_SCRIPT}"
				"import os, sys, zipfile\n"
				"root = sys.argv[1]\n"
				"out = sys.argv[2]\n"
				"exclude_dirs = {'site-packages', '__pycache__', 'test'}\n"
				"exclude_ext = {'.pyc'}\n"
				"with zipfile.ZipFile(out, 'w', zipfile.ZIP_DEFLATED) as zf:\n"
				"    for dirpath, dirnames, filenames in os.walk(root):\n"
				"        # 跳过排除的目录\n"
				"        dirnames[:] = [d for d in dirnames if d not in exclude_dirs]\n"
				"        for f in filenames:\n"
				"            if any(f.endswith(ext) for ext in exclude_ext): continue\n"
				"            full = os.path.join(dirpath, f)\n"
				"            arcname = os.path.relpath(full, root)\n"
				"            zf.write(full, arcname)\n"
			)
			execute_process(
				COMMAND "${Python_EXECUTABLE}" "${_ZIP_SCRIPT}" "${PYTHON_STDLIB_CMAKE}"
					"${PYTHON_ZIP_PATH}"
				RESULT_VARIABLE _zip_result
				ERROR_VARIABLE _zip_error
			)
			if(NOT _zip_result EQUAL 0)
				message(FATAL_ERROR
					"Failed to create Python standard library zip: ${_zip_error}"
				)
			endif()
		else()
			# Linux/macOS 交叉打包 Windows 目标时使用 tar
			execute_process(
				COMMAND ${CMAKE_COMMAND} -E tar cf "${PYTHON_ZIP_PATH}" --format=zip -- .
				WORKING_DIRECTORY "${PYTHON_STDLIB_CMAKE}"
				RESULT_VARIABLE _zip_result
			)
			if(NOT _zip_result EQUAL 0)
				message(FATAL_ERROR "Failed to create Python standard library zip")
			endif()
		endif()

		# 安装生成的 zip 文件
		install(FILES "${PYTHON_ZIP_PATH}" DESTINATION ${DGLAB_APP_DIR})
	endif()

	# 复制 Python 二进制扩展模块（DLLs）
	get_filename_component(PYTHON_ROOT "${Python_EXECUTABLE}" DIRECTORY)
	set(PYTHON_DLLS_DIR "${PYTHON_ROOT}/DLLs")
	if(EXISTS "${PYTHON_DLLS_DIR}")
		install(DIRECTORY "${PYTHON_DLLS_DIR}/" DESTINATION "${DGLAB_APP_DIR}/DLLs")
		message(STATUS
			"Python DLLs directory will be installed to ${DGLAB_APP_DIR}/DLLs"
		)
	else()
		message(WARNING
			"Python DLLs directory not found, binary extensions may be missing"
		)
	endif()

elseif(APPLE)
	# macOS: 复制 libpython 动态库
	get_target_property(PYTHON_LIB_PATH Python::Python IMPORTED_LOCATION)
	if(PYTHON_LIB_PATH AND EXISTS "${PYTHON_LIB_PATH}")
		install(FILES "${PYTHON_LIB_PATH}" DESTINATION lib)
	else()
		message(WARNING "Could not find libpython.dylib, Python subprocess may fail")
	endif()
	if(Python_STDLIB)
		install(
			DIRECTORY "${Python_STDLIB}/"
			DESTINATION python/Lib
			FILES_MATCHING
				PATTERN "*.py"
				PATTERN "__pycache__"
				EXCLUDE PATTERN "test"
				EXCLUDE
		)
	endif()

else()
	# Linux: 复制 libpython.so
	get_target_property(PYTHON_LIB_PATH Python::Python IMPORTED_LOCATION)
	if(PYTHON_LIB_PATH AND EXISTS "${PYTHON_LIB_PATH}")
		install(FILES "${PYTHON_LIB_PATH}" DESTINATION lib)
	else()
		message(WARNING "Could not find libpython.so, Python subprocess may fail")
	endif()
	if(Python_STDLIB)
		install(
			DIRECTORY "${Python_STDLIB}/"
			DESTINATION python/Lib
			FILES_MATCHING
				PATTERN "*.py"
				PATTERN "__pycache__"
				EXCLUDE PATTERN "test"
				EXCLUDE
		)
	endif()
endif()

# 复制自定义 Python 脚本
install(
	DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}/python/
	DESTINATION "${DGLAB_APP_DIR}/python"
	FILES_MATCHING PATTERN "*.py"
)

# 安装第三方 Python 包（从 CI 传入的 _packages 目录）
set(
	PYTHON_PACKAGES_DIR
	""
	CACHE
		PATH
		"Directory containing Python packages to bundle"
)
if(PYTHON_PACKAGES_DIR AND EXISTS "${PYTHON_PACKAGES_DIR}")
	install(
		DIRECTORY "${PYTHON_PACKAGES_DIR}/"
		DESTINATION "${DGLAB_APP_DIR}/python/Lib/site-packages"
		PATTERN "__pycache__"
		EXCLUDE
	)
	message(STATUS "Third-party packages installed to python/Lib/site-packages/")
endif()

# CPack 打包配置
include(InstallRequiredSystemLibraries)

set(CPACK_PACKAGE_NAME "DG-LAB-Client")
set(CPACK_PACKAGE_VENDOR "CrimsonSeraph")
set(CPACK_PACKAGE_DESCRIPTION_SUMMARY
	"Qt-based client for DG-lab with Python scripting"
)
set(CPACK_PACKAGE_VERSION_MAJOR "${PROJECT_VERSION_MAJOR}")
set(CPACK_PACKAGE_VERSION_MINOR "${PROJECT_VERSION_MINOR}")
set(CPACK_PACKAGE_VERSION_PATCH "${PROJECT_VERSION_PATCH}")
set(CPACK_PACKAGE_VERSION "${PROJECT_VERSION}")
set(CPACK_PACKAGE_CONTACT "your-email@example.com")
set(CPACK_RESOURCE_FILE_LICENSE "${CMAKE_CURRENT_SOURCE_DIR}/LICENSE")

if(WIN32)
	set(CPACK_GENERATOR "NSIS;ZIP")

	# Windows NSIS 安装包视觉定制
	# 安装程序、卸载程序的图标
	set(CPACK_NSIS_MUI_ICON
		"${CMAKE_CURRENT_SOURCE_DIR}/assets/icon/dglab-client.ico"
	)
	set(CPACK_NSIS_MUI_UNIICON
		"${CMAKE_CURRENT_SOURCE_DIR}/assets/icon/dglab-client.ico"
	)
	set(CPACK_PACKAGE_ICON
		"${CMAKE_CURRENT_SOURCE_DIR}/assets/icon/dglab-client.ico"
	)

	# 安装向导左侧背景图（严格 164x314 像素，24位 BMP）
	set(CPACK_NSIS_MUI_WELCOMEFINISHPAGE_BITMAP
		"${CMAKE_CURRENT_SOURCE_DIR}/assets/nsis/welcome.bmp"
	)

	# 创建与删除桌面快捷方式
	# 本项目在 Windows 下可执行文件通过 DGLAB_APP_DIR (即 bin) 安装在 $INSTDIR/bin/ 目录
	set(CPACK_NSIS_CREATE_ICONS_EXTRA
		"CreateShortCut \\\"$DESKTOP\\\\DG-LAB Client.lnk\\\" \\\"$INSTDIR\\\\bin\\\\DG-LAB-Client.exe\\\""
	)
	set(CPACK_NSIS_DELETE_ICONS_EXTRA
		"Delete \\\"$DESKTOP\\\\DG-LAB Client.lnk\\\""
	)
elseif(APPLE)
	set(CPACK_GENERATOR "DragNDrop;TGZ")

	# macOS DMG 视觉定制
	set(CPACK_DMG_VOLUME_NAME "DG-LAB Client")
	set(CPACK_DMG_BACKGROUND_IMAGE
		"${CMAKE_CURRENT_SOURCE_DIR}/assets/dmg/background.png"
	)
	set(CPACK_DMG_DS_STORE_SETUP_SCRIPT
		"${CMAKE_CURRENT_SOURCE_DIR}/packaging/dmg_setup.applescript"
	)
else()
	set(CPACK_GENERATOR "DEB;RPM;TGZ")
	set(CPACK_RPM_PACKAGE_REQUIRES "libc.so.6, libstdc++.so.6")
	set(CPACK_DEBIAN_PACKAGE_DEPENDS "libc6 (>= 2.17), libstdc++6 (>= 5)")

	# Linux 桌面入口与多尺寸图标安装
	install(
		FILES "${CMAKE_CURRENT_SOURCE_DIR}/packaging/dg-lab-client.desktop"
		DESTINATION share/applications
	)

	# 遍历安装各尺寸图标到 hicolor 主题目录
	foreach(size 16 24 32 48 64 128 256 512 1024)
		if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/assets/icon/dglab-client-${size}.png")
			install(
				FILES "${CMAKE_CURRENT_SOURCE_DIR}/assets/icon/dglab-client-${size}.png"
				DESTINATION share/icons/hicolor/${size}x${size}/apps
				RENAME dg-lab-client.png
			)
		endif()
	endforeach()
endif()

set(CPACK_NSIS_DISPLAY_NAME "DG-LAB Client")
set(CPACK_NSIS_PACKAGE_NAME "DG-LAB Client")

dgl_install_plugins()

include(CPack)
