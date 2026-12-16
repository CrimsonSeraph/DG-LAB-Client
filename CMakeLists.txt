# Copyright (c) 2026 CrimsonSeraph(ltyy.leoyu@gmail.com)
# SPDX-License-Identifier: GPL-3.0-only

# 要求 CMake 最低版本 3.28
cmake_minimum_required(VERSION 3.28)
# 兼容 CMP0177 策略
if(POLICY CMP0177)
	cmake_policy(SET CMP0177 NEW)
endif()
# project() 的 VERSION 只接受字面量；版本号在下方从配置读取后注入
project(DG-LAB-Client LANGUAGES CXX)

# C++20 模块的编译器门槛（详见 docs/architecture.md 的「C++20 模块」一节）
# 模块分区、IFC 与 moc -i 的接线都要求：GCC >= 14 / Clang(含 AppleClang) >= 20 / MSVC >= 19.4。
if(CMAKE_CXX_COMPILER_ID STREQUAL "GNU")
	set(_dglab_mod_min 14)
	set(_dglab_mod_min_desc "GCC 14")
elseif(CMAKE_CXX_COMPILER_ID MATCHES "Clang")
	# AppleClang 有自己的版本口径（与上游 LLVM 版本号不同）
	set(_dglab_mod_min 20)
	set(_dglab_mod_min_desc "Clang/AppleClang 20")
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
			"见 docs/architecture.md 的「C++20 模块」一节（含各平台工具链版本与安装方式）。"
		)
	endif()
	if(CMAKE_CXX_COMPILER_ID STREQUAL "AppleClang")
		# CMake 的 C++20 模块扫描只认 Clang / GCC / MSVC 三个 ID，AppleClang 不在其中
		message(FATAL_ERROR
			"AppleClang 不支持 CMake 的 C++20 模块扫描（CMake 只认 Clang / GCC / MSVC 三个编译器 ID）。"
			"macOS 请改用 Homebrew 的 LLVM Clang：brew install llvm 后把 CC / CXX 指到 "
			"$(brew --prefix llvm)/bin/clang(++)。详见 docs/architecture.md 的「C++20 模块」一节。"
		)
	endif()
	if(CMAKE_CXX_COMPILER_ID STREQUAL "MSVC")
		# MSVC 的工具集版本要单独看：19.4 门槛对应 _MSC_VER >= 1940，实测 14.52 工具集（cl 19.52）可用
		if(MSVC_TOOLSET_VERSION AND MSVC_TOOLSET_VERSION LESS 144)
			message(FATAL_ERROR
				"C++20 模块需要 MSVC 工具集 14.4x 及以上，当前工具集 ${MSVC_TOOLSET_VERSION}（cl ${CMAKE_CXX_COMPILER_VERSION}）。参考 docs/architecture.md。"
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

# 引入 CMake 脚本
include(cmake/Modules.cmake)
include(cmake/Plugins.cmake)

# 设置 C++ 标准
set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
# 为 MSVC 显式指定 /utf-8
add_compile_options($<$<CXX_COMPILER_ID:MSVC>:/utf-8>)
# 打开 C++20 模块的依赖扫描：每个模块单元先编出 IFC，引用方再拿 IFC 编译。
# 因此 CMake 需 >= 3.28、编译器需 GCC >= 14 / Clang >= 20 / MSVC >= 19.4。
# 阶段 0 只打开开关（尚无 .cppm，产物不变），源码迁移见 docs/module-graph.json
set(CMAKE_CXX_SCAN_FOR_MODULES ON)

# 第三方 C 源码（third_party/miniz 为 C89 风格实现）需要启用 C 语言
enable_language(C)

# Qt 相关设置（自动处理 moc/rcc；已无 .ui 文件，不再需要 AUTOUIC）
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)

# 构建开关
# 单元测试默认不构建（OFF）
# 需要跑测试时显式传 -DDGLAB_BUILD_TESTS=ON
option(DGLAB_BUILD_TESTS "构建单元测试" OFF)

# 插件默认不构建（OFF）
# 本地调试插件时显式传 -DDGLAB_BUILD_PLUGINS=ON
option(DGLAB_BUILD_PLUGINS "构建 plugins/ 下的插件" OFF)

# 插件安装开关：只控制安装阶段是否分发 plugins/，不控制插件是否构建
# 插件发布线依赖默认安装行为，默认保持 ON
option(DGLAB_INSTALL_PLUGINS "安装 plugins/ 下已构建的插件" ON)

# 第三方库导入
# 约定：只采用两种形态
#   - 单头文件       → INTERFACE 库（无编译单元，仅传播 include 与使用要求）
#   - 需要编译的源码 → STATIC target（独立编译单元，隔离编译选项与语言）
# 每个库均在配置期做文件存在性检查，缺失即终止，不带下载提示

# nlohmann/json（单头文件，MIT）
set(NLOHMANN_JSON_INCLUDE_DIR
	"${CMAKE_CURRENT_SOURCE_DIR}/third_party/nlohmann/include"
)
set(NLOHMANN_JSON_HEADER "${NLOHMANN_JSON_INCLUDE_DIR}/nlohmann/json.hpp")
if(NOT EXISTS "${NLOHMANN_JSON_HEADER}")
	message(FATAL_ERROR "第三方库文件缺失: ${NLOHMANN_JSON_HEADER}")
endif()
add_library(nlohmann_json INTERFACE)
target_include_directories(nlohmann_json
	INTERFACE "${NLOHMANN_JSON_INCLUDE_DIR}"
)

# glm（单头文件集合，MIT，以 git 子模块引入）
set(GLM_DIR "${CMAKE_CURRENT_SOURCE_DIR}/third_party/glm")
set(GLM_HEADER "${GLM_DIR}/glm/glm.hpp")
if(NOT EXISTS "${GLM_HEADER}")
	message(FATAL_ERROR
		"第三方库文件缺失: ${GLM_HEADER}\n"
		"glm 以 git 子模块形式引入，请先执行 git submodule update --init third_party/glm"
	)
endif()
add_library(glm INTERFACE)
target_include_directories(glm
	INTERFACE "${GLM_DIR}"
)

# UnityResolve（单头文件，MIT）
set(UNITY_RESOLVE_INCLUDE_DIR
	"${CMAKE_CURRENT_SOURCE_DIR}/third_party/UnityResolve"
)
set(UNITY_RESOLVE_HEADER "${UNITY_RESOLVE_INCLUDE_DIR}/UnityResolve.hpp")
if(NOT EXISTS "${UNITY_RESOLVE_HEADER}")
	message(FATAL_ERROR "第三方库文件缺失: ${UNITY_RESOLVE_HEADER}")
endif()
add_library(UnityResolve INTERFACE)
target_include_directories(UnityResolve
	INTERFACE "${UNITY_RESOLVE_INCLUDE_DIR}"
)
# UnityResolve（V3）硬依赖 glm 且要求 C++23
target_compile_features(UnityResolve INTERFACE cxx_std_23)
target_link_libraries(UnityResolve INTERFACE glm)
if(NOT WIN32)
	target_link_libraries(UnityResolve INTERFACE ${CMAKE_DL_LIBS})
endif()

# miniz（需编译，C89，MIT）
set(MINIZ_DIR "${CMAKE_CURRENT_SOURCE_DIR}/third_party/miniz")
set(MINIZ_SRC "${MINIZ_DIR}/miniz.c")
set(MINIZ_HDR "${MINIZ_DIR}/miniz.h")
if(NOT EXISTS "${MINIZ_SRC}" OR NOT EXISTS "${MINIZ_HDR}")
	message(FATAL_ERROR "第三方库文件缺失: ${MINIZ_SRC} 或 ${MINIZ_HDR}")
endif()
add_library(miniz STATIC ${MINIZ_SRC} ${MINIZ_HDR})
target_include_directories(miniz PUBLIC "${MINIZ_DIR}")
# 项目只用内存 zip API，关闭未使用的文件 I/O 路径
target_compile_definitions(miniz PRIVATE MINIZ_NO_STDIO)

# qrcodegen（需编译，C++11，MIT）
set(QRCODEGEN_DIR "${CMAKE_CURRENT_SOURCE_DIR}/third_party/qrcodegen")
set(QRCODEGEN_SRC "${QRCODEGEN_DIR}/qrcodegen.cpp")
set(QRCODEGEN_HDR "${QRCODEGEN_DIR}/qrcodegen.hpp")
if(NOT EXISTS "${QRCODEGEN_SRC}" OR NOT EXISTS "${QRCODEGEN_HDR}")
	message(FATAL_ERROR "第三方库文件缺失: ${QRCODEGEN_SRC} 或 ${QRCODEGEN_HDR}")
endif()
add_library(qrcodegen STATIC ${QRCODEGEN_SRC} ${QRCODEGEN_HDR})
target_include_directories(qrcodegen PUBLIC "${QRCODEGEN_DIR}")
target_compile_features(qrcodegen PUBLIC cxx_std_11)

message(STATUS
	"第三方库已就绪：nlohmann_json / glm（git 子模块）/ UnityResolve（INTERFACE），miniz / qrcodegen（STATIC）"
)

# 第三方/常规模块：规则表达式求值（QJSEngine 求值不能进模块单元，见 include/rule/RuleExpression.hpp）
# 单独成库，让 dglab_modules 的消费者（app 与各测试目标）都能拿到该符号
add_library(rule_expression STATIC
	src/rule/RuleExpression.cpp
)
target_include_directories(rule_expression
	PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include
)
target_link_libraries(rule_expression PRIVATE Qt::Core Qt::Qml)

# 查找 Qt
# 项目使用的 Qt 模块清单：find_package 与 target_link_libraries 的取值来源。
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

find_package(QT NAMES Qt6 REQUIRED COMPONENTS Core)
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

# 日志系统
# 日志：DebugLog / LogExporter 已迁到模块 Dglab.Core（见下方 dglab_modules）
# 仅保留桥接头
set(CORE_LOG
	include/core/DglabCoreHeaders.hpp
	include/core/DebugLog_macros.hpp
	include/core/DebugLog.h
	include/core/AppConfig_macros.hpp
	include/core/LogExporter.h
)

# 更新系统
# 更新系统：UpdateManager 已迁到模块 Dglab.Core（见下方 dglab_modules）
# 只留门面头做源码分组；实现单元由 CXX_MODULES 文件集承载，不要再列进普通源列表
set(CORE_UPDATE
	include/core/UpdateManager.h
)

# 规则引擎（rule）
# 规则层：Rule / RuleGraph / RuleManager 已迁到模块 Dglab.Rule
# 只留门面头 RuleGraph.h（include/ui/RuleGraphBridge.h 仍在用）与 GMF 头集合
set(RULE
	# 源文件：RuleExpression.cpp 由 rule_expression 静态库提供（QJSEngine 求值不能进模块单元）
	# 头文件
	include/rule/DglabRuleHeaders.hpp
	include/rule/RuleExpression.hpp
	include/rule/RuleGraph.h
)

# 数值模块（module）
# 模块层：Module / PluginMeta / DataListener / ModuleManager 已迁到模块 Dglab.Module
# ModuleValue 是**永久桥接**：宿主侧由 dglab_module_value 提供并随 dglab_modules 链接，插件侧由 cmake/Plugins.cmake 单独编入
set(MODULE
	# 头文件
	include/module/DglabModuleHeaders.hpp
	include/module/ModuleValue.h
)

# 事件（event）：插件事件声明与用户映射
# 事件层：6 个分区已迁到模块 Dglab.Event
# 仅保留「仍由常规 TU 编译」的源与未搬进模块的头：
#   EventDefinition.cpp —— 根分区的类型定义仍留在头里（全局模块），函数实现由常规 TU 编译
#   EventRuleBridge.cpp —— 规则层取数桥，隔离含 import 的门面头，避免污染模块单元的 GMF
# 事件层：源与实现单元都已在模块里（Dglab.Event / Dglab.EventModel），这里只留头集合与门面头
set(EVENT
	# 头文件
	include/event/DglabEventHeaders.hpp
	include/event/DglabEventModelHeaders.hpp
	include/event/EventMath.h
)

# 蓝牙（ble）：扫描入口（CoyoteBleController）、郊狼 V3 / 负鼠 V1 输出驱动、
# 爪印 V1.1 与灵猫 V1 输入侧直连，以及按 MAC 登记输出驱动的链路管理器（BleDeviceManager）
# 蓝牙层：8 个分区已迁到模块 Dglab.Ble
# 只留 GMF 头集合与门面头 IOutputDevice.h（tests/StubOutputDevice.h 仍在用）
set(BLE
	# 头文件
	include/ble/DglabBleHeaders.hpp
	include/ble/IOutputDevice.h
)

# 设备数值桥（device）：输入类设备的通知 → 数值模块（爪印 → paw，灵猫 → civet）
# 设备数值桥已迁到模块 Dglab.Device，只留 GMF 头集合。
set(DEVICE
	# 头文件
	include/device/DglabDevice.h
	include/device/DglabDeviceHeaders.hpp
)

# 网络（net）：应用内中转服务
# 中转服务与网卡选择器已迁到模块 Dglab.Net，只留 GMF 头集合
set(NET
	# 头文件
	include/net/DglabNetHeaders.hpp
)

# 波形（wave）
# 波形层：5 个分区已迁到模块 Dglab.Wave
# 只留 GMF 头集合与两个门面头（include/ui/WaveBridge.h 等未迁移代码仍在用）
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
	include/plugin/PluginExport.h
	include/plugin/SdkLog.h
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

	# style/ 下全部是 QML 单例（设计令牌）：QT_QML_SINGLETON_TYPE 是逐文件属性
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
		src/ui/qml/dialogs/PluginPathsDialog.qml
		src/ui/qml/components/AppIcon.qml
		src/ui/qml/components/PluginPathField.qml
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
# 在构建后调用 windeployqt 部署到可执行文件目录（已部署则跳过）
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
if(APPLE)
	set(DGLAB_POST_BUILD_RES_DIR
		"$<TARGET_BUNDLE_DIR:${PROJECT_NAME}>/Contents/Resources"
	)
else()
	set(DGLAB_POST_BUILD_RES_DIR
		"$<TARGET_FILE_DIR:${PROJECT_NAME}>"
	)
endif()

add_custom_command(
	TARGET ${PROJECT_NAME}
	POST_BUILD
	COMMAND ${CMAKE_COMMAND} -E copy_directory "${CMAKE_CURRENT_SOURCE_DIR}/config"
		"${DGLAB_POST_BUILD_RES_DIR}/config"
	COMMENT "Copying configuration files to output directory"
)
add_custom_command(
	TARGET ${PROJECT_NAME}
	POST_BUILD
	COMMAND ${CMAKE_COMMAND} -E copy_directory "${CMAKE_CURRENT_SOURCE_DIR}/python"
		"${DGLAB_POST_BUILD_RES_DIR}/python"
	COMMENT "Copying Python scripts to output directory"
)
if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/assets/")
	add_custom_command(
		TARGET ${PROJECT_NAME}
		POST_BUILD
		COMMAND ${CMAKE_COMMAND} -E copy_directory
			"${CMAKE_CURRENT_SOURCE_DIR}/assets" "${DGLAB_POST_BUILD_RES_DIR}/assets"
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
		UnityResolve
		miniz
		qrcodegen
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
		${CMAKE_CURRENT_SOURCE_DIR}/include/ui
)

# ModuleValue 是常驻桥接（非模块 TU）：单独成库，随 dglab_modules 传给宿主与测试
add_library(dglab_module_value STATIC
	src/module/ModuleValue.cpp
)
target_include_directories(dglab_module_value
	PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/include/module
)

# C++20 模块库：全部模块的单元
add_library(dglab_modules STATIC)

# 为 dglab_modules 目标全局禁用该警告
if(CMAKE_CXX_COMPILER_ID MATCHES "Clang")
	target_compile_options(dglab_modules
		PRIVATE -Wno-include-angled-in-module-purview
	)
endif()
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
	modules/core/AppPaths.cppm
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
	modules/device/OutputSafetyPolicy.cppm
	modules/net/Dglab.Net.cppm
	modules/net/DglabRelayServer.cppm
	modules/net/IpSelector.cppm
)

# dglab 模块实现单元
target_sources(dglab_modules
	PRIVATE
		src/core/AppConfig.cpp
		src/core/AppPaths.cpp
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
		src/device/OutputSafetyPolicy.cpp
		src/net/DglabRelayServer.cpp
		src/net/IpSelector.cpp
)
# dglab 模块实现单元
target_link_libraries(dglab_modules
	PUBLIC
		Qt::Core
		Qt::Network
		Qt::Bluetooth
		Qt::WebSockets
		nlohmann_json
		UnityResolve
		miniz
		dglab_module_value
)
target_link_libraries(dglab_modules
	PRIVATE
		Qt::Concurrent
		Qt::Qml
		Qt::Gui
		rule_expression
)
target_include_directories(dglab_modules
	PUBLIC
		${CMAKE_CURRENT_SOURCE_DIR}/include
		${DGLAB_GENERATED_DIR}
		${CMAKE_CURRENT_SOURCE_DIR}/include/module
		${CMAKE_CURRENT_SOURCE_DIR}/include/plugin
		${CMAKE_CURRENT_SOURCE_DIR}/third_party/miniz
		${CMAKE_CURRENT_BINARY_DIR}
)
# 首个 Q_OBJECT 分区：元对象由 moc -i 生成为构建目录里的 moc_UpdateManager.inc，
# 再由 src/core/UpdateManager.cpp 末尾 #include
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

# GMF 头集合约定检查（scripts/check_module_gmf.py）
# 规则说明见 docs/architecture.md 的「C++20 模块」一节（GMF 头集合规则）。
# 环检查的严格度：默认 ON（环已清零，回归即构建失败）。改用 OFF 只用于临时排查。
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

# 断言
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
add_library(dglab_plugin_sdk SHARED
	src/plugin/PathFinder.cpp
	src/plugin/PluginVersion.cpp
	src/plugin/PythonRunner.cpp
	src/plugin/SdkLog.cpp
	src/plugin/UnitySDK.cpp
	src/plugin/UnitySDKBepInEx5.cpp
)
target_compile_definitions(dglab_plugin_sdk
	PRIVATE
		DGLAB_SDK_BUILD
		UNITY_SDK_BUILD
)
target_include_directories(dglab_plugin_sdk
	PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include/plugin
)

target_link_libraries(dglab_plugin_sdk
	PRIVATE
		Qt::Core
		UnityResolve
		nlohmann_json
)
# UnitySDK.BepInEx5 扩展依赖：插件链接它即可获得 BepInEx 5 桥接（自动带核心 SDK）
add_library(dglab_sdk_unity_bepinex5 INTERFACE)
target_link_libraries(dglab_sdk_unity_bepinex5 INTERFACE dglab_plugin_sdk)

# 扩展的通用游戏内读取端（链接 UnitySDK，不依赖 Qt）
add_library(dglab_unity_reader SHARED
	src/plugin/unity_bepinex5/UnityGenericReader.cpp
	src/plugin/UnitySDK.cpp
	src/plugin/SdkLog.cpp
)
target_compile_definitions(dglab_unity_reader
	PRIVATE
		DGLAB_SDK_BUILD
		UNITY_SDK_BUILD
)
target_include_directories(dglab_unity_reader
	PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/include/plugin
)
target_link_libraries(dglab_unity_reader PRIVATE UnityResolve nlohmann_json)
if(WIN32)
	target_link_libraries(dglab_unity_reader PRIVATE ws2_32)
else()
	target_link_libraries(dglab_unity_reader PRIVATE dl)
endif()
set_target_properties(dglab_unity_reader PROPERTIES PREFIX "")
# 通用载荷与 SDK 同级：<sdk 目录>/sdk/unity-bepinex5/
add_custom_command(
	TARGET dglab_unity_reader
	POST_BUILD
	COMMAND ${CMAKE_COMMAND} -E make_directory
		"$<TARGET_FILE_DIR:dglab_plugin_sdk>/sdk/unity-bepinex5"
	COMMAND ${CMAKE_COMMAND} -E copy_if_different
		"$<TARGET_FILE:dglab_unity_reader>"
		"$<TARGET_FILE_DIR:dglab_plugin_sdk>/sdk/unity-bepinex5"
	COMMENT "Copying generic Unity BepInEx5 payload next to the SDK"
)
if(WIN32)
	target_link_libraries(dglab_plugin_sdk PRIVATE advapi32)
endif()
# 默认可见性隐藏
set_target_properties(dglab_plugin_sdk
	PROPERTIES
		CXX_VISIBILITY_PRESET hidden
		VISIBILITY_INLINES_HIDDEN ON
)
# 宿主链接同一个 SDK
target_link_libraries(${PROJECT_NAME} PRIVATE dglab_plugin_sdk)
# ModuleManager 的 SDK 版本门禁直接调用 SDK 导出的版本判定：dglab_modules 的消费者（主程序与单元测试）
# 需一并链接 dglab_plugin_sdk，否则测试目标报 __imp_dglab_version_compatible 未解析
target_link_libraries(dglab_modules PUBLIC dglab_plugin_sdk)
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
# 每个插件自带 plugins/<插件>/CMakeLists.txt，由这里统一扫描后加入
if(DGLAB_BUILD_PLUGINS)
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
# 由 option(DGLAB_BUILD_TESTS) 控制，默认 OFF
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

	# 规则图求值链路与启用级联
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

	# 事件引擎模块移除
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

	# 通道强度合并
	add_executable(event_merge_test
		tests/event_merge_test.cpp
	)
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

	# 事件波形下发状态机
	add_executable(event_wave_test
		tests/event_wave_test.cpp
	)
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

	# 负鼠振动控制器指令构造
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

	# 输出下发安全策略
	add_executable(output_safety_test
		tests/output_safety_test.cpp
	)
	target_link_libraries(output_safety_test
		PRIVATE
			Qt::Core
			dglab_modules
	)
	target_include_directories(output_safety_test
		PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/include
	)
	add_test(NAME output_safety_test COMMAND output_safety_test)

	# 多链路设备登记与默认设备评选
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

	# 自管 moc
	# 元对象覆盖在测试 TU 末尾（见 cmake/Modules.cmake）
	dglab_add_module_moc(
		device_link_test
		tests/StubOutputDevice.h
		moc_StubOutputDevice.inc
	)
	add_test(NAME device_link_test COMMAND device_link_test)

	# 爪印无线按钮传感器 V1.1 输入侧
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

	# 灵猫边缘控制传感器 V1 输入侧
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

	# 输入设备多实例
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

	# 型号识别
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

	# 波形库数据层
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

	# 波形导入导出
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

	# 波形 zip 批量互操作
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

	# 波形标签库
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

	# 配置热重读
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

	# 测试产物统一落在 ${CMAKE_BINARY_DIR}/tests，不与应用 / 插件共用输出目录
	set(DGLAB_TEST_TARGETS
		event_engine_test
		rule_graph_eval_test
		event_engine_module_test
		event_merge_test
		event_wave_test
		opossum_frames_test
		output_safety_test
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

	if(WIN32)
		get_target_property(_dglab_qt_core_dll Qt6::Core IMPORTED_LOCATION_RELEASE)
		if(NOT _dglab_qt_core_dll)
			get_target_property(_dglab_qt_core_dll Qt6::Core IMPORTED_LOCATION)
		endif()
		if(_dglab_qt_core_dll)
			get_filename_component(_dglab_qt_bin "${_dglab_qt_core_dll}" DIRECTORY)
			set(DGLAB_TEST_ENVIRONMENT
				"PATH=$<TARGET_FILE_DIR:dglab_plugin_sdk>;${_dglab_qt_bin};$ENV{PATH}"
			)
		endif()
	endif()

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
	file(REMOVE "${CMAKE_BINARY_DIR}/CTestTestfile.cmake")
endif()

# 安装规则
if(WIN32)
	set(DGLAB_APP_DIR "${CMAKE_INSTALL_BINDIR}")
else()
	set(DGLAB_APP_DIR ".")
endif()

# macOS bundle 内资源目录：Contents/Resources
if(APPLE)
	set(DGLAB_RESOURCES_DIR "${PROJECT_NAME}.app/Contents/Resources")
else()
	set(DGLAB_RESOURCES_DIR "${DGLAB_APP_DIR}")
endif()

install(
	FILES packaging/top.crimsonseraph.dglab-client.metainfo.xml
	DESTINATION ${CMAKE_INSTALL_DATAROOTDIR}/metainfo
)

install(
	TARGETS ${PROJECT_NAME}
	RUNTIME DESTINATION ${DGLAB_APP_DIR}
	BUNDLE DESTINATION .
	LIBRARY DESTINATION ${DGLAB_APP_DIR}
)

# 插件 SDK 随应用分发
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
	FILES "$<TARGET_FILE:dglab_unity_reader>"
	DESTINATION "${DGLAB_APP_DIR}/sdk/unity-bepinex5"
)
# 通用 BepInEx 5 插件 shim 由 dotnet 独立构建；产物在 build 树载荷目录时随安装包分发
install(
	FILES "$<TARGET_FILE_DIR:dglab_plugin_sdk>/sdk/unity-bepinex5/DglabUnityBridge.dll"
	DESTINATION "${DGLAB_APP_DIR}/sdk/unity-bepinex5"
	OPTIONAL
)
install(
	DIRECTORY python/
	DESTINATION "${DGLAB_RESOURCES_DIR}/python"
	FILES_MATCHING PATTERN "*.py"
)
install(
	DIRECTORY config/
	DESTINATION "${DGLAB_RESOURCES_DIR}/config"
	FILES_MATCHING PATTERN "*.json"
)
if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/assets/")
	install(DIRECTORY assets/ DESTINATION "${DGLAB_RESOURCES_DIR}/assets")
endif()

# Qt 部署工具
if(WIN32)
	# 生成 CPack 兼容的 Qt 部署脚本QML 应用必须用 qml 变体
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
		# dylib 放 Contents/Frameworks，避免 Resources 下出现 Mach-O
		install(
			FILES "${PYTHON_LIB_PATH}"
			DESTINATION "${PROJECT_NAME}.app/Contents/Frameworks"
		)
	endif()
	if(Python_STDLIB)
		install(
			DIRECTORY "${Python_STDLIB}/"
			DESTINATION "${DGLAB_RESOURCES_DIR}/python/Lib"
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
	DESTINATION "${DGLAB_RESOURCES_DIR}/python"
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
		DESTINATION "${DGLAB_RESOURCES_DIR}/python/Lib/site-packages"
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
	set(CPACK_PACKAGE_FILE_NAME "DG-LAB-Client-${APP_VERSION}-win64-setup")
	# ZIP 单独去掉 setup 后缀
	set(CPACK_ARCHIVE_FILE_NAME "DG-LAB-Client-${APP_VERSION}-win64")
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
	set(CPACK_PACKAGE_FILE_NAME "DG-LAB-Client-${APP_VERSION}-macos-arm64")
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
	set(CPACK_PACKAGE_FILE_NAME "DG-LAB-Client-${APP_VERSION}-Linux")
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

# 安装阶段收尾：剪除 Qt Test 运行时、断言测试可执行文件未进入安装前缀、断言插件 SDK 已安装
# 必须排在所有 install 规则之后（Windows 下 windeployqt 的部署脚本也在它之前执行）
install(SCRIPT "${CMAKE_CURRENT_SOURCE_DIR}/cmake/prune_test_artifacts.cmake")
