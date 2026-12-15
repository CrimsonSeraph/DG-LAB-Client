// Copyright (c) 2026 CrimsonSeraph(ltyy.leoyu@gmail.com)
// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include "PathFinder.h"
#include "UnitySDK.h"

// 扩展结果码
#define DGLAB_UNITY_BEPINEX_OK 1
// 当前平台或游戏后端不支持 BepInEx 5
#define DGLAB_UNITY_BEPINEX_UNSUPPORTED 0
// 参数无效
#define DGLAB_UNITY_BEPINEX_ERROR_ARG (-1)
// 文件读写失败
#define DGLAB_UNITY_BEPINEX_ERROR_IO (-2)
// 游戏目录未安装 BepInEx 5
#define DGLAB_UNITY_BEPINEX_ERROR_REQUIRE (-3)
// SDK 缺少通用桥接载荷
#define DGLAB_UNITY_BEPINEX_ERROR_PAYLOAD (-4)

// 平台
#define DGLAB_UNITY_PLATFORM_WINDOWS 1
#define DGLAB_UNITY_PLATFORM_MACOS 2
#define DGLAB_UNITY_PLATFORM_LINUX 3

// 后端
#define DGLAB_UNITY_BACKEND_MONO 1
#define DGLAB_UNITY_BACKEND_IL2CPP 2

// DglabUnityBepInExRead - 一条读取项：读字段或调用无参方法
// 实例来源二选一：
//   from_key 非空：用该键之前读到的对象指针作为实例（如 PR.EpCon → EpManager）
//   from_key 为空：取 instance_class（空则用 class_name）在场景中的第一个实例
typedef struct DglabUnityBepInExRead {
    // 上报键；为空或 type 为指针时只作内部中转
    const char* key;
    // 读取成员所在程序集（带不带 .dll 均可）
    const char* assembly;
    // 读取成员所在类（短名）
    const char* class_name;
    // 字段名或方法名
    const char* member;
    // 取实例的程序集（空 = 同 assembly）
    const char* instance_assembly;
    // 取实例的类（空 = 同 class_name）
    const char* instance_class;
    // 非空：用该键保存的对象指针作为实例
    const char* from_key;
    // 0 = 读字段，1 = 调用无参方法
    int kind;
    // 0 = int，1 = float，2 = bool，3 = 对象指针（不输出）
    int type;
} DglabUnityBepInExRead;

// DglabUnityBepInExDeploy - 部署请求
typedef struct DglabUnityBepInExDeploy {
    // 游戏目录（与可执行文件同级，含 BepInEx）
    const char* game_dir;
    // 插件 id（写入回传信封的 source）
    const char* plugin_id;
    // 宿主回环端口
    int port;
    // 采样周期毫秒，0 = 默认 250
    int interval_ms;
    // 读取项列表
    const DglabUnityBepInExRead* reads;
    // 读取项条数
    int read_count;
} DglabUnityBepInExDeploy;

extern "C" {

/// @brief 按平台与游戏后端判断 BepInEx 5 扩展是否可用
/// @details 适用表：Unity Mono Windows/macOS/Linux；Unity IL2CPP Windows/Linux；ARM 不支持
/// @param game_dir 游戏目录（UTF-8）
/// @param reason 不可用原因输出缓冲，可为空
/// @param reason_size 缓冲字节数
/// @return DGLAB_UNITY_BEPINEX_OK / DGLAB_UNITY_BEPINEX_UNSUPPORTED / DGLAB_UNITY_BEPINEX_ERROR_ARG
DGLAB_SDK_EXPORT int dglab_unity_bepinex_check(const char* game_dir, char* reason, int reason_size);

/// @brief 检查游戏目录是否已安装 BepInEx 5（当前平台的 loader 文件存在）
/// @param game_dir 游戏目录（UTF-8）
/// @return 1 已装 / 0 未装 / 负数为错误码
DGLAB_SDK_EXPORT int dglab_unity_bepinex_installed(const char* game_dir);

/// @brief 部署通用 BepInEx 5 桥接：适用性与 BepInEx 校验 → 复制载荷 → 写 bridge.json
/// @param request 部署请求
/// @param reason 失败原因输出缓冲，可为空
/// @param reason_size 缓冲字节数
/// @return DGLAB_UNITY_BEPINEX_OK 或错误码
DGLAB_SDK_EXPORT int dglab_unity_bepinex_deploy(const DglabUnityBepInExDeploy* request, char* reason, int reason_size);

/// @brief 移除已部署的通用桥接目录
/// @param game_dir 游戏目录（UTF-8）
/// @return DGLAB_UNITY_BEPINEX_OK 或错误码
DGLAB_SDK_EXPORT int dglab_unity_bepinex_remove(const char* game_dir);

} // extern "C"
