#pragma once

#ifdef _WIN32
#ifdef UNITY_SDK_BUILD
#define USDK_EXPORT __declspec(dllexport)
#else
#define USDK_EXPORT __declspec(dllimport)
#endif
#else
#define USDK_EXPORT __attribute__((visibility("default")))
#endif

#define USDK_VERSION 1

// 不透明类句柄，调用方不解释其内部指针
typedef struct USdkClassImpl* USdkClass;

/// @brief 后端类型，决定初始化时传入的引擎模块
typedef enum USdkBackend {
    USDK_MONO = 0,   // mono.dll
    USDK_IL2CPP = 1, // GameAssembly.dll
} USdkBackend;

/// @brief 字段/返回值类型，用于统一 read/invoke 的读写形态
typedef enum USdkType {
    USDK_VOID = 0,  // 仅用于 invoke 的返回值，表示无返回值
    USDK_INT = 1,   // int32
    USDK_FLOAT = 2, // float
    USDK_BOOL = 3,  // bool，以 0/1 写入
    USDK_PTR = 4,   // 对象引用，可原样传给后续 read/invoke
} USdkType;

/// @brief 定长 POD 值容器，覆盖 int/float/bool/ptr 四种基本形态
typedef struct USdkValue {
    int i;   // USDK_INT 时有效
    float f; // USDK_FLOAT 时有效
    int b;   // USDK_BOOL 时有效，0 或 1
    void* p; // USDK_PTR 时有效
} USdkValue;

/// @brief 对象列表，由 SDK 分配 items，调用方用 unity_sdk_free_objects 释放
typedef struct USdkObjects {
    void** items;
    int count;
} USdkObjects;

// 返回码：正数表示成功/找到，0 表示未找到/空，负数表示错误
#define USDK_OK 1             // 操作成功
#define USDK_EMPTY 0          // 未找到（类/对象/字段不存在）
#define USDK_ERR_ARG (-1)     // 参数无效（空指针、非法枚举值等）
#define USDK_ERR_INIT (-2)    // SDK 尚未初始化
#define USDK_ERR_BACKEND (-3) // 后端类型无效

extern "C" {

/// @brief 获取 SDK 的 ABI 版本号
/// @return 版本号，等于编译期的 USDK_VERSION
USDK_EXPORT int unity_sdk_version(void);

/// @brief 初始化 SDK，绑定目标进程的引擎模块与后端类型
/// @param engine_module 引擎模块句柄（IL2CPP 传 GameAssembly.dll 的 HMODULE，Mono 传 mono.dll 的 HMODULE）
/// @param backend 后端类型，USDK_MONO 或 USDK_IL2CPP
/// @param auto_attach 1 = read/invoke 内部按线程自动附加 GC 线程，线程首次进入时附加、退出所有读写后才分离；0 = 由调用方显式调用 unity_sdk_attach/detach 管理
/// @return USDK_OK 成功，USDK_ERR_ARG 参数无效，USDK_ERR_BACKEND 后端类型非法
USDK_EXPORT int unity_sdk_init(void* engine_module, USdkBackend backend, int auto_attach);

/// @brief 关闭 SDK，释放内部状态。初始化后只应在进程退出或彻底停止使用时调用
USDK_EXPORT void unity_sdk_shutdown(void);

/// @brief 显式将当前线程附加到 C# GC。仅在 auto_attach = 0 时需要手动调用
/// @return USDK_OK 成功，USDK_ERR_INIT 尚未初始化
USDK_EXPORT int unity_sdk_attach(void);

/// @brief 显式将当前线程从 C# GC 分离。仅在 auto_attach = 0 时需要手动调用
USDK_EXPORT void unity_sdk_detach(void);

/// @brief 按程序集名和类全名解析类，返回不透明句柄供后续 read/invoke/find_objects 使用
/// @param assembly 程序集文件名，如 "Assembly-CSharp.dll"
/// @param cls 类的完整名称（含命名空间），如 "nel.PRNoel"
/// @param out 输出类句柄。调用方负责保存，SDK 内部不管理其生命周期
/// @return USDK_OK 成功，USDK_EMPTY 未找到，USDK_ERR_INIT/USDK_ERR_ARG 错误
USDK_EXPORT int unity_sdk_find_class(const char* assembly, const char* cls, USdkClass* out);

/// @brief 读取实例字段的值。静态字段传 obj = NULL
/// @param cls 由 unity_sdk_find_class 获取的类句柄
/// @param obj 实例指针。静态字段传 NULL
/// @param field 字段名
/// @param type 期望的字段类型，USDK_PTR 用于逐级下钻
/// @param out 输出值容器。调用方按 type 读取对应字段
/// @return USDK_OK 成功，USDK_EMPTY 字段不存在，USDK_ERR_ARG/INIT 错误
USDK_EXPORT int unity_sdk_read(USdkClass cls, void* obj, const char* field,
    USdkType type, USdkValue* out);

/// @brief 调用实例方法。当前实现覆盖 0 参数和 1 个 int 参数两种最常见重载
/// @param cls 类句柄
/// @param obj 实例指针。静态方法传 NULL
/// @param method 方法名
/// @param ret 返回值类型，USDK_VOID 表示无返回值
/// @param args 参数数组，可为 NULL
/// @param argc 参数个数，当前支持 0 或 1
/// @param out 返回值容器，ret 为 USDK_VOID 时可为 NULL
/// @return USDK_OK 成功，USDK_EMPTY 方法不存在，USDK_ERR_ARG/INIT 错误
USDK_EXPORT int unity_sdk_invoke(USdkClass cls, void* obj, const char* method,
    USdkType ret, const USdkValue* args, int argc,
    USdkValue* out);

/// @brief 查找场景中指定类型的所有活动实例（内部使用 FindObjectsByType）
/// @param cls 类句柄
/// @param out 输出对象列表。items 由 SDK 分配，调用方用 unity_sdk_free_objects 释放
/// @return USDK_OK 找到至少一个，USDK_EMPTY 未找到，USDK_ERR_ARG/INIT 错误
USDK_EXPORT int unity_sdk_find_objects(USdkClass cls, USdkObjects* out);

/// @brief 释放 unity_sdk_find_objects 分配的 items 数组，并将列表清零
/// @param list 由 unity_sdk_find_objects 填充的列表
USDK_EXPORT void unity_sdk_free_objects(USdkObjects* list);

} // extern "C"
