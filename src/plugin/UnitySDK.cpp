#ifndef UNITY_SDK_BUILD
#define UNITY_SDK_BUILD
#endif
#include "UnitySDK.h"
#include "SdkLog.h"

#include <algorithm>
#include <array>
#include <atomic>
#include <bit>
#include <chrono>
#include <concepts>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <functional>
#include <list>
#include <map>
#include <memory>
#include <mutex>
#include <new>
#include <optional>
#include <ranges>
#include <span>
#include <string>
#include <string_view>
#include <thread>
#include <type_traits>
#include <unordered_map>
#include <utility>
#include <variant>
#include <vector>

#include "UnityResolve.hpp"

namespace {

    // 上报消息缓冲：程序集名与类名来自调用方，先截断再交给宿主日志
    constexpr std::size_t kLogMessageCapacity = 256;

    // 单进程内只允许成功初始化一次
    std::atomic<bool> g_ready{false};      //> SDK 是否已成功初始化
    std::atomic<bool> g_auto_attach{true}; //> 是否自动附加线程

    // 句柄注册表：保存类对象的强引用，句柄为 UnityClass 原生指针
    std::mutex g_mutex;                                                                   //> 类注册表互斥锁
    std::unordered_map<unity::UnityClass*, std::shared_ptr<unity::UnityClass>> g_classes; //> 类原生指针到强引用的映射

    /// @brief 将类原生指针转换为 SDK 句柄。
    /// @param p 类原生指针
    /// @return SDK 句柄
    inline USdkClass to_handle(unity::UnityClass* p) {
        return reinterpret_cast<USdkClass>(p);
    }

    /// @brief 根据句柄取回类对象。
    /// @param h SDK 句柄
    /// @return 类对象；未注册或已卸载时返回空
    std::shared_ptr<unity::UnityClass> from_handle(USdkClass h) {
        if (!h) return nullptr;
        const auto key = reinterpret_cast<unity::UnityClass*>(h);
        std::lock_guard lock(g_mutex);
        const auto it = g_classes.find(key);
        return it == g_classes.end() ? nullptr : it->second;
    }

    /// @brief 注册类对象并返回稳定句柄。
    /// @param cls 类对象
    /// @return SDK 句柄
    USdkClass register_class(const std::shared_ptr<unity::UnityClass>& cls) {
        std::lock_guard lock(g_mutex);
        auto& slot = g_classes[cls.get()];
        if (!slot) slot = cls;
        return to_handle(cls.get());
    }

    /// @brief 清空类句柄注册表。
    void clear_classes() {
        std::lock_guard lock(g_mutex);
        g_classes.clear();
    }

    /// @brief 自动线程附加作用域。
    /// @note 依赖 UnityResolve details 接口，升级库时需复核。
    /// @note 按线程计数：本线程首次进入时 attach，退到 0 不 detach。
    ///       Mono 的 mono_thread_attach 对已附加线程是幂等的、不计数，作用域里 detach 会把 game 主线程摘掉；
    ///       分离只在 unity_sdk_detach() / unload() 里显式做。
    class AutoAttachScope {
    public:
        AutoAttachScope()
            : active_{g_auto_attach.load()} {
            if (!active_) return;
            if (depth() == 0 && !unity::details::thread_attach()) {
                active_ = false;
                return;
            }
            ++depth();
        }

        ~AutoAttachScope() {
            if (!active_) return;
            --depth();
        }

        AutoAttachScope(const AutoAttachScope&) = delete;
        AutoAttachScope& operator=(const AutoAttachScope&) = delete;

    private:
        /// @brief 当前线程的作用域深度。
        /// @return 深度引用
        static auto depth() -> int& {
            static thread_local int value = 0;
            return value;
        }

        bool active_; //> 是否启用自动附加
    };

    /// @brief 读取字段值。
    /// @param klass 类对象
    /// @param obj 实例指针；静态字段可为空
    /// @param name 字段名
    /// @param type 值类型
    /// @param out 输出值
    /// @return USDK_OK 或错误码
    /// @note 非静态字段按 obj + offset 读取，静态字段走 unity::field_static_get。
    int read_field(const std::shared_ptr<unity::UnityClass>& klass, void* obj,
        const char* name, USdkType type, USdkValue* out) {
        switch (type) {
        case USDK_INT:
        case USDK_FLOAT:
        case USDK_BOOL:
        case USDK_PTR:
            break;
        default:
            return USDK_ERR_ARG;
        }

        const auto found = (*klass)[unity::util::TypeIdentity<unity::UnityField>{}, name];
        if (!found.has_value() || found->expired()) return USDK_EMPTY;

        const auto field = found->lock();
        if (!field) return USDK_EMPTY;

        if (field->is_static()) {
            switch (type) {
            case USDK_INT: {
                int value{};
                if (!unity::field_static_get(*field, &value)) return USDK_EMPTY;
                out->i = value;
                return USDK_OK;
            }
            case USDK_FLOAT: {
                float value{};
                if (!unity::field_static_get(*field, &value)) return USDK_EMPTY;
                out->f = value;
                return USDK_OK;
            }
            case USDK_BOOL: {
                std::uint8_t value{};
                if (!unity::field_static_get(*field, &value)) return USDK_EMPTY;
                out->b = value != 0 ? 1 : 0;
                return USDK_OK;
            }
            default: {
                void* value{};
                if (!unity::field_static_get(*field, &value)) return USDK_EMPTY;
                out->p = value;
                return USDK_OK;
            }
            }
        }

        const auto anchor = reinterpret_cast<std::uintptr_t>(obj);
        if (anchor == 0) return USDK_ERR_ARG;
        const auto address = anchor + field->offset();

        switch (type) {
        case USDK_INT:
            out->i = *reinterpret_cast<const int*>(address);
            return USDK_OK;
        case USDK_FLOAT:
            out->f = *reinterpret_cast<const float*>(address);
            return USDK_OK;
        case USDK_BOOL:
            out->b = *reinterpret_cast<const std::uint8_t*>(address) != 0 ? 1 : 0;
            return USDK_OK;
        default:
            out->p = *reinterpret_cast<void* const*>(address);
            return USDK_OK;
        }
    }

    /// @brief 写入 int 返回值。
    inline void store_value(USdkValue& out, int value) { out.i = value; }

    /// @brief 写入 float 返回值。
    inline void store_value(USdkValue& out, float value) { out.f = value; }

    /// @brief 写入 bool 返回值。
    inline void store_value(USdkValue& out, bool value) { out.b = value ? 1 : 0; }

    /// @brief 调用方法并写入返回值。
    /// @param method 方法对象
    /// @param obj 实例指针；静态方法可为空
    /// @param arg 单个 int 参数值
    /// @param argc 参数个数，仅支持 0 或 1
    /// @param out 返回值输出；void 返回值可为空
    /// @return USDK_OK
    /// @note 非静态方法会将 obj 作为 this 传入。
    template<typename Return>
    int call_method(unity::UnityMethod& method, void* obj, int arg, int argc, USdkValue* out) {
        const bool pass_this = !method.is_static();
        if constexpr (std::is_void_v<Return>) {
            if (argc == 0) {
                if (pass_this)
                    method.invoke<Return>(obj);
                else
                    method.invoke<Return>();
            }
            else {
                if (pass_this)
                    method.invoke<Return>(obj, arg);
                else
                    method.invoke<Return>(arg);
            }
        }
        else {
            Return value{};
            if (argc == 0) {
                if (pass_this)
                    value = method.invoke<Return>(obj);
                else
                    value = method.invoke<Return>();
            }
            else {
                if (pass_this)
                    value = method.invoke<Return>(obj, arg);
                else
                    value = method.invoke<Return>(arg);
            }
            if (out) store_value(*out, value);
        }
        return USDK_OK;
    }

    /// @brief 检查 FindObjectsOfType(System.Type) 是否可解析。
    /// @return 可解析返回 true
    /// @note 解析失败时不可调用库内查找接口。
    bool has_find_objects_of_type() {
        const auto klass = unity::find_class("UnityEngine.CoreModule.dll", "Object");
        if (!klass.has_value() || klass->expired()) return false;

        const auto class_ptr = (*klass).lock();
        if (!class_ptr) return false;

        const auto found = (*class_ptr)[unity::util::TypeIdentity<unity::UnityMethod>{},
            "FindObjectsOfType", {"System.Type"}];
        return found.has_value() && !found->expired();
    }

} // namespace

extern "C" {

int unity_sdk_version(void) { return USDK_VERSION; }

int unity_sdk_init(void* engine_module, USdkBackend backend, int auto_attach) {
    if (!engine_module) {
        dglab_sdk_internal::report_log(DGLAB_SDK_LOG_WARN, "unity_sdk_init", "引擎模块句柄为空");
        return USDK_ERR_ARG;
    }
    if (backend != USDK_MONO && backend != USDK_IL2CPP) {
        dglab_sdk_internal::report_log(DGLAB_SDK_LOG_WARN, "unity_sdk_init", "后端类型无效");
        return USDK_ERR_BACKEND;
    }

    // 重置状态并清理旧句柄
    g_ready.store(false);
    clear_classes();

    try {
        unity::set_params(backend == USDK_MONO ? unity::UnityMode::MONO : unity::UnityMode::IL2CPP,
            engine_module);
        // 装载全部程序集
        if (!unity::update()) {
            dglab_sdk_internal::report_log(DGLAB_SDK_LOG_ERROR, "unity_sdk_init", "程序集加载失败");
            return USDK_ERR_INIT;
        }
    }
    catch (...) {
        dglab_sdk_internal::report_log(DGLAB_SDK_LOG_ERROR, "unity_sdk_init", "初始化时抛出异常");
        return USDK_ERR_INIT;
    }

    g_auto_attach.store(auto_attach != 0);
    g_ready.store(true);
    dglab_sdk_internal::report_log(DGLAB_SDK_LOG_INFO, "unity_sdk_init",
        backend == USDK_MONO ? "初始化成功 backend=mono" : "初始化成功 backend=il2cpp");
    return USDK_OK;
}

void unity_sdk_shutdown(void) {
    const bool was_ready = g_ready.exchange(false);
    clear_classes();
    if (!was_ready) return;

    try {
        unity::unload();
    }
    catch (...) {
        dglab_sdk_internal::report_log(DGLAB_SDK_LOG_ERROR, "unity_sdk_shutdown", "卸载时抛出异常（已忽略）");
    }
    dglab_sdk_internal::report_log(DGLAB_SDK_LOG_INFO, "unity_sdk_shutdown", "卸载完成");
}

int unity_sdk_attach(void) {
    if (!g_ready.load()) {
        dglab_sdk_internal::report_log(DGLAB_SDK_LOG_WARN, "unity_sdk_attach", "SDK 未初始化，无法附加线程");
        return USDK_ERR_INIT;
    }

    try {
        if (!unity::details::thread_attach()) {
            dglab_sdk_internal::report_log(DGLAB_SDK_LOG_ERROR, "unity_sdk_attach", "线程附加失败");
            return USDK_ERR_INIT;
        }
        dglab_sdk_internal::report_log(DGLAB_SDK_LOG_DEBUG, "unity_sdk_attach", "线程附加成功");
        return USDK_OK;
    }
    catch (...) {
        dglab_sdk_internal::report_log(DGLAB_SDK_LOG_ERROR, "unity_sdk_attach", "附加线程时抛出异常");
        return USDK_ERR_INIT;
    }
}

void unity_sdk_detach(void) {
    if (!g_ready.load()) return;

    try {
        unity::details::thread_detach();
        dglab_sdk_internal::report_log(DGLAB_SDK_LOG_DEBUG, "unity_sdk_detach", "线程解附加完成");
    }
    catch (...) {
        dglab_sdk_internal::report_log(DGLAB_SDK_LOG_ERROR, "unity_sdk_detach", "解附加线程时抛出异常");
    }
}

int unity_sdk_find_class(const char* assembly_name, const char* class_name, USdkClass* out) {
    if (!g_ready.load()) {
        dglab_sdk_internal::report_log(DGLAB_SDK_LOG_WARN, "unity_sdk_find_class", "SDK 未初始化");
        return USDK_ERR_INIT;
    }
    if (!assembly_name || !class_name || !out) {
        dglab_sdk_internal::report_log(DGLAB_SDK_LOG_WARN, "unity_sdk_find_class", "参数无效");
        return USDK_ERR_ARG;
    }

    try {
        const auto found = unity::find_class(assembly_name, class_name);
        if (!found.has_value() || found->expired()) {
            char message[kLogMessageCapacity];
            std::snprintf(message, sizeof(message), "未找到类 %s / %s", assembly_name, class_name);
            dglab_sdk_internal::report_log(DGLAB_SDK_LOG_WARN, "unity_sdk_find_class", message);
            return USDK_EMPTY;
        }

        const auto klass = found->lock();
        if (!klass) {
            dglab_sdk_internal::report_log(DGLAB_SDK_LOG_WARN, "unity_sdk_find_class", "类对象已失效");
            return USDK_EMPTY;
        }

        *out = register_class(klass);
        char message[kLogMessageCapacity];
        std::snprintf(message, sizeof(message), "命中类 %s / %s", assembly_name, class_name);
        dglab_sdk_internal::report_log(DGLAB_SDK_LOG_DEBUG, "unity_sdk_find_class", message);
        return USDK_OK;
    }
    catch (...) {
        dglab_sdk_internal::report_log(DGLAB_SDK_LOG_ERROR, "unity_sdk_find_class", "查找类时抛出异常");
        return USDK_ERR_ARG;
    }
}

int unity_sdk_read(USdkClass cls, void* obj, const char* field,
    USdkType type, USdkValue* out) {
    if (!g_ready.load()) return USDK_ERR_INIT;
    if (!cls || !field || !out) return USDK_ERR_ARG;

    try {
        const auto klass = from_handle(cls);
        if (!klass) return USDK_ERR_ARG;

        const AutoAttachScope attach;
        return read_field(klass, obj, field, type, out);
    }
    catch (...) {
        return USDK_ERR_ARG;
    }
}

int unity_sdk_invoke(USdkClass cls, void* obj, const char* method,
    USdkType ret, const USdkValue* args, int argc,
    USdkValue* out) {
    if (!g_ready.load()) return USDK_ERR_INIT;
    if (!cls || !method) return USDK_ERR_ARG;
    if (argc < 0 || argc > 1) return USDK_ERR_ARG;
    if (argc == 1 && !args) return USDK_ERR_ARG;
    if (ret != USDK_VOID && !out) return USDK_ERR_ARG;

    try {
        const auto klass = from_handle(cls);
        if (!klass) return USDK_ERR_ARG;

        // 按名称匹配首个重载
        const auto found = (*klass)[unity::util::TypeIdentity<unity::UnityMethod>{}, method, {}];
        if (!found.has_value() || found->expired()) return USDK_EMPTY;

        const auto target = found->lock();
        if (!target) return USDK_EMPTY;
        if (!target->is_static() && !obj) return USDK_ERR_ARG;

        const AutoAttachScope attach;
        const int arg = argc == 1 ? args[0].i : 0;
        switch (ret) {
        case USDK_VOID:
            return call_method<void>(*target, obj, arg, argc, out);
        case USDK_INT:
            return call_method<int>(*target, obj, arg, argc, out);
        case USDK_FLOAT:
            return call_method<float>(*target, obj, arg, argc, out);
        case USDK_BOOL:
            return call_method<bool>(*target, obj, arg, argc, out);
        default:
            return USDK_ERR_ARG;
        }
    }
    catch (...) {
        return USDK_ERR_ARG;
    }
}

int unity_sdk_find_objects(USdkClass cls, USdkObjects* out) {
    if (!g_ready.load()) {
        dglab_sdk_internal::report_log(DGLAB_SDK_LOG_WARN, "unity_sdk_find_objects", "SDK 未初始化");
        return USDK_ERR_INIT;
    }
    if (!cls || !out) {
        dglab_sdk_internal::report_log(DGLAB_SDK_LOG_WARN, "unity_sdk_find_objects", "参数无效");
        return USDK_ERR_ARG;
    }

    out->items = nullptr;
    out->count = 0;

    try {
        const auto klass = from_handle(cls);
        if (!klass) {
            dglab_sdk_internal::report_log(DGLAB_SDK_LOG_WARN, "unity_sdk_find_objects", "类句柄无效或已卸载");
            return USDK_ERR_ARG;
        }

        const auto type = klass->type().lock();
        if (!type) {
            dglab_sdk_internal::report_log(DGLAB_SDK_LOG_WARN, "unity_sdk_find_objects", "类类型已失效");
            return USDK_EMPTY;
        }

        auto* type_ptr = type->type();
        if (!type_ptr) {
            dglab_sdk_internal::report_log(DGLAB_SDK_LOG_WARN, "unity_sdk_find_objects", "类型指针为空");
            return USDK_EMPTY;
        }
        if (!has_find_objects_of_type()) {
            dglab_sdk_internal::report_log(DGLAB_SDK_LOG_WARN, "unity_sdk_find_objects",
                "无法解析 FindObjectsOfType(System.Type)");
            return USDK_EMPTY;
        }

        const AutoAttachScope attach;
        const auto objects = unity::api::engine::Object::find_objects_of_type<unity::api::engine::Object>(type_ptr);
        if (objects.empty()) {
            dglab_sdk_internal::report_log(DGLAB_SDK_LOG_DEBUG, "unity_sdk_find_objects", "未找到对象实例");
            return USDK_EMPTY;
        }

        out->items = new (std::nothrow) void*[objects.size()];
        if (!out->items) {
            dglab_sdk_internal::report_log(DGLAB_SDK_LOG_ERROR, "unity_sdk_find_objects", "对象列表分配失败");
            return USDK_ERR_ARG;
        }

        for (std::size_t i = 0; i < objects.size(); ++i) {
            out->items[i] = objects[i];
        }
        out->count = static_cast<int>(objects.size());
        char message[kLogMessageCapacity];
        std::snprintf(message, sizeof(message), "找到 %d 个对象实例", out->count);
        dglab_sdk_internal::report_log(DGLAB_SDK_LOG_DEBUG, "unity_sdk_find_objects", message);
        return USDK_OK;
    }
    catch (...) {
        delete[] out->items;
        out->items = nullptr;
        out->count = 0;
        dglab_sdk_internal::report_log(DGLAB_SDK_LOG_ERROR, "unity_sdk_find_objects", "查找对象时抛出异常");
        return USDK_ERR_ARG;
    }
}

void unity_sdk_free_objects(USdkObjects* list) {
    if (!list) return;
    delete[] list->items;
    list->items = nullptr;
    list->count = 0;
}

} // extern "C"
