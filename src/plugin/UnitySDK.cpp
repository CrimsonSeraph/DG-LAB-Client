#define UNITY_SDK_BUILD
#include "UnitySDK.h"

// 平台宏必须在 include UnityResolve.hpp 之前定义
#ifndef WINDOWS_MODE
#define WINDOWS_MODE 1
#endif
#include "UnityResolve.hpp"

#include <cstring>
#include <new>

namespace {

    bool g_ready = false;
    bool g_auto_attach = true;

    // 在 UnityResolve::Class* 与不透明句柄之间做无开销转换
    inline USdkClass to_handle(UnityResolve::Class* p) {
        return reinterpret_cast<USdkClass>(p);
    }
    inline UnityResolve::Class* from_handle(USdkClass h) {
        return reinterpret_cast<UnityResolve::Class*>(h);
    }

    // 按 type 读字段，所有分支写入 USdkValue
    int read_field(UnityResolve::Class* pClass, void* obj,
        const char* name, USdkType type, USdkValue* out) {
        if (!pClass || !name || !out) return USDK_ERR_ARG;

        switch (type) {
        case USDK_INT:
            out->i = pClass->GetValue<int>(obj, name);
            return USDK_OK;
        case USDK_FLOAT:
            out->f = pClass->GetValue<float>(obj, name);
            return USDK_OK;
        case USDK_BOOL:
            out->b = pClass->GetValue<bool>(obj, name) ? 1 : 0;
            return USDK_OK;
        case USDK_PTR:
            out->p = pClass->GetValue<void*>(obj, name);
            return USDK_OK;
        default:
            return USDK_ERR_ARG;
        }
    }

} // namespace

extern "C" {

int unity_sdk_version(void) { return USDK_VERSION; }

int unity_sdk_init(void* engine_module, USdkBackend backend, int auto_attach) {
    if (!engine_module) return USDK_ERR_ARG;
    if (backend != USDK_MONO && backend != USDK_IL2CPP) return USDK_ERR_BACKEND;

    auto mode = (backend == USDK_MONO) ? UnityResolve::Mode::Mono
                                       : UnityResolve::Mode::Il2Cpp;
    UnityResolve::Init(engine_module, mode);
    g_ready = true;
    g_auto_attach = (auto_attach != 0);
    return USDK_OK;
}

void unity_sdk_shutdown(void) {
    g_ready = false;
    // UnityResolve 没有公开的 shutdown API，置位即可
}

int unity_sdk_attach(void) {
    if (!g_ready) return USDK_ERR_INIT;
    UnityResolve::ThreadAttach();
    return USDK_OK;
}

void unity_sdk_detach(void) {
    if (g_ready) UnityResolve::ThreadDetach();
}

int unity_sdk_find_class(const char* assembly_name, const char* class_name, USdkClass* out) {
    if (!g_ready) return USDK_ERR_INIT;
    if (!assembly_name || !class_name || !out) return USDK_ERR_ARG;

    auto assembly = UnityResolve::Get(assembly_name);
    if (!assembly) return USDK_EMPTY;

    auto pClass = assembly->Get(class_name);
    if (!pClass) return USDK_EMPTY;

    *out = to_handle(pClass);
    return USDK_OK;
}

int unity_sdk_read(USdkClass cls, void* obj, const char* field,
    USdkType type, USdkValue* out) {
    if (!g_ready) return USDK_ERR_INIT;
    if (g_auto_attach) UnityResolve::ThreadAttach();
    int rc = read_field(from_handle(cls), obj, field, type, out);
    if (g_auto_attach) UnityResolve::ThreadDetach();
    return rc;
}

int unity_sdk_invoke(USdkClass cls, void* obj, const char* method,
    USdkType ret, const USdkValue* args, int argc,
    USdkValue* out) {
    if (!g_ready) return USDK_ERR_INIT;
    if (!cls || !method) return USDK_ERR_ARG;

    auto pClass = from_handle(cls);
    if (!pClass) return USDK_ERR_ARG;

    // 最新版 UnityResolve 要求先获取 Method 对象再 Invoke
    auto pMethod = pClass->Get<UnityResolve::Method>(method);
    if (!pMethod) return USDK_EMPTY;

    if (g_auto_attach) UnityResolve::ThreadAttach();

    int rc = USDK_OK;
    switch (ret) {
    case USDK_VOID:
        if (argc == 0)
            pMethod->Invoke<void>();
        else if (argc == 1)
            pMethod->Invoke<void>(args[0].i);
        else
            rc = USDK_ERR_ARG;
        break;
    case USDK_INT:
        if (argc == 0)
            out->i = pMethod->Invoke<int>();
        else if (argc == 1)
            out->i = pMethod->Invoke<int>(args[0].i);
        else
            rc = USDK_ERR_ARG;
        break;
    case USDK_FLOAT:
        if (argc == 0)
            out->f = pMethod->Invoke<float>();
        else
            rc = USDK_ERR_ARG;
        break;
    case USDK_BOOL:
        if (argc == 0)
            out->b = pMethod->Invoke<bool>() ? 1 : 0;
        else
            rc = USDK_ERR_ARG;
        break;
    default:
        rc = USDK_ERR_ARG;
    }

    if (g_auto_attach) UnityResolve::ThreadDetach();
    return rc;
}

int unity_sdk_find_objects(USdkClass cls, USdkObjects* out) {
    if (!g_ready) return USDK_ERR_INIT;
    if (!cls || !out) return USDK_ERR_ARG;

    auto pClass = from_handle(cls);
    if (!pClass) return USDK_ERR_ARG;

    // 最新版使用 FindObjectsByType 替代已废弃的 FindObjectsOfType
    auto list = pClass->FindObjectsByType<void*>();
    if (list.empty()) {
        out->items = nullptr;
        out->count = 0;
        return USDK_EMPTY;
    }

    out->count = static_cast<int>(list.size());
    out->items = new (std::nothrow) void*[out->count];
    if (!out->items) {
        out->count = 0;
        return USDK_ERR_ARG;
    }
    for (int i = 0; i < out->count; ++i) {
        out->items[i] = list[i];
    }
    return USDK_OK;
}

void unity_sdk_free_objects(USdkObjects* list) {
    if (!list) return;
    delete[] list->items;
    list->items = nullptr;
    list->count = 0;
}

} // extern "C"
