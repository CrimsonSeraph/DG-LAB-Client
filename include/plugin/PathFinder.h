// Copyright (c) 2026 CrimsonSeraph(ltyy.leoyu@gmail.com)
// SPDX-License-Identifier: GPL-3.0-only

#pragma once

// 插件 SDK 导出宏：Windows 区分导出与导入，其余平台用默认可见性
#ifndef DGLAB_SDK_EXPORT
#if defined(_WIN32)
#if defined(DGLAB_SDK_BUILD)
#define DGLAB_SDK_EXPORT __declspec(dllexport)
#else
#define DGLAB_SDK_EXPORT __declspec(dllimport)
#endif
#elif defined(__GNUC__) || defined(__clang__)
#define DGLAB_SDK_EXPORT __attribute__((visibility("default")))
#else
#define DGLAB_SDK_EXPORT
#endif
#endif

// SDK 的 ABI 版本（三段语义版本）：破坏性变更递增 major，新增接口递增 minor，修复递增 patch
#define DGLAB_SDK_VERSION "2.0.0"

// 查找函数的返回码：正数命中，0 未命中，负数表示失败
#define DGLAB_FIND_FOUND 1
#define DGLAB_FIND_NOT_FOUND 0
// 参数无效（空指针、空的查找线索）
#define DGLAB_SDK_ERROR_ARGUMENT (-1)
// 路径超出结果结构容量，已按容量截断写入
#define DGLAB_SDK_ERROR_TRUNCATED (-2)
// 命中了程序但缺少附加文件要求（原因见结果 detail）
#define DGLAB_SDK_ERROR_REQUIREMENT (-3)
// SDK 内部错误（已捕获异常，不会穿过 ABI）
#define DGLAB_SDK_ERROR_INTERNAL (-4)

// DglabRequiredFile - 一个必须存在的文件：没写适用条件时三平台都用 name，按平台写的名字覆盖 name；都没有表示该平台不要求
typedef struct DglabRequiredFile {
    // 通用文件名（未指定平台名时三平台都用它）
    const char* name;
    // Windows 平台文件名（NULL 或空串回落 name）
    const char* windows;
    // macOS 平台文件名（NULL 或空串回落 name）
    const char* macos;
    // Linux 平台文件名（NULL 或空串回落 name）
    const char* linux;
} DglabRequiredFile;

// DglabFileRequirement - 一条附加文件要求（如 BepInEx 5），文件须与程序同目录
typedef struct DglabFileRequirement {
    // 要求标识（如 bepinex5）
    const char* id;
    // 展示名（如 BepInEx 5）
    const char* label;
    // 必须存在的文件
    const DglabRequiredFile* files;
    // files 的条数
    int file_count;
} DglabFileRequirement;

// DglabFileRequirements - 附加文件要求集合
typedef struct DglabFileRequirements {
    // 要求列表
    const DglabFileRequirement* items;
    // 条数
    int item_count;
} DglabFileRequirements;

// DglabRequirementResult - 附加文件要求校验结果
typedef struct DglabRequirementResult {
    // 1 全部满足 / 0 有缺失
    int ok;
    // 缺失的要求 id（全部满足时为空串）
    char missing_id[64];
    // 缺失说明（含缺失文件名与目录）
    char detail[256];
    // 校验通过的当前平台文件绝对路径
    char path[1024];
} DglabRequirementResult;

// DglabFindResult - 查找结果
// 调用方分配结构，SDK 只写这些定长缓冲，缓冲永远是 UTF-8 且 NUL 结尾
typedef struct DglabFindResult {
    // 1 命中 / 0 未命中
    int found;
    // 命中的绝对路径，容量不足时截断
    char path[1024];
    // 命中来源：steam-registry / steam-known / steam-vdf / known-path / given-dir / given-file
    char source[64];
    // 附加文件要求缺失时的说明（未设置要求或已满足时为空串）
    char detail[256];
} DglabFindResult;

// DglabSearchProfile - 插件声明的查找线索
// 字符串一律 UTF-8；数组与字符串由调用方在查找期间保持有效
typedef struct DglabSearchProfile {
    // Steam 库 steamapps/common 下的目录名，NULL 或空串表示不查 Steam
    const char* steam_name;
    // 非 Steam 安装根下的常见目录名
    const char* const* dir_names;
    // dir_names 的条数
    int dir_count;
    // 可执行文件名（含扩展名），不区分大小写；用于校验目录或文件是否所需程序
    const char* const* exe_names;
    // exe_names 的条数
    int exe_count;
    // 1 = 先 Steam 后本地目录，0 = 先本地目录后 Steam
    int prefer_steam;
    // 附加文件要求（如 BepInEx 5）；命中程序后自动在程序同目录校验，NULL 表示不校验
    const DglabFileRequirements*
        requirements;
} DglabSearchProfile;

extern "C" {

/// @brief 返回 SDK 的 ABI 版本
/// @return 版本号字符串，等于编译期的 DGLAB_SDK_VERSION
DGLAB_SDK_EXPORT const char* dglab_sdk_version(void);

/// @brief 按插件声明的线索查找程序目录：Steam 目录名命中或安装根下常见目录名命中
/// @param profile 查找线索，至少给出 steam_name 或 dir_names 之一
/// @param out 调用方分配的查找结果，命中时填写 path 与 source
/// @return DGLAB_FIND_FOUND / DGLAB_FIND_NOT_FOUND / DGLAB_SDK_ERROR_*
DGLAB_SDK_EXPORT int dglab_find_program(const DglabSearchProfile* profile, DglabFindResult* out);

/// @brief 在指定目录内查找所需程序（用户选定目录后的自动查找）
/// @param root 起始目录（UTF-8）
/// @param profile 查找线索；给了 exe_names 时目录（含一级子目录）里必须有其一
/// @param out 调用方分配的查找结果
/// @return DGLAB_FIND_FOUND / DGLAB_FIND_NOT_FOUND / DGLAB_SDK_ERROR_*
DGLAB_SDK_EXPORT int dglab_find_program_in(const char* root, const DglabSearchProfile* profile, DglabFindResult* out);

/// @brief 校验用户选定的路径：文件按 exe_names 校验，目录按 dglab_find_program_in 规则查找
/// @param path 用户选定的文件或目录（UTF-8）
/// @param profile 查找线索
/// @param out 调用方分配的查找结果；文件命中时 path 为文件本身，目录命中时为找到的目录
/// @return DGLAB_FIND_FOUND / DGLAB_FIND_NOT_FOUND / DGLAB_SDK_ERROR_*
DGLAB_SDK_EXPORT int dglab_probe_program(const char* path, const DglabSearchProfile* profile, DglabFindResult* out);

/// @brief 校验目录是否满足附加文件要求（按当前平台取文件名，文件须在 dir 下）
/// @param dir 目录（UTF-8）
/// @param requirements 附加文件要求，NULL 或空集合表示全部满足
/// @param out 调用方分配的校验结果
/// @return DGLAB_FIND_FOUND（满足）/ DGLAB_FIND_NOT_FOUND（缺失）/ DGLAB_SDK_ERROR_*
DGLAB_SDK_EXPORT int dglab_check_requirements(const char* dir, const DglabFileRequirements* requirements,
    DglabRequirementResult* out);

/// @brief 内建 BepInEx 5 文件要求（Windows winhttp.dll / macOS libdoorstop.dylib / Linux libdoorstop.so）
/// @return 要求集合常量，生命周期与进程相同
DGLAB_SDK_EXPORT const DglabFileRequirements* dglab_bepinex5_requirements(void);

} // extern "C"
