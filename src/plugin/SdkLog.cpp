// Copyright (c) 2026 CrimsonSeraph(ltyy.leoyu@gmail.com)
// SPDX-License-Identifier: GPL-3.0-only

#include "SdkLog.h"

#include <cstddef>
#include <cstdio>
#include <mutex>

namespace {

    // 单条消息的硬上限：转发前统一截断，绝不把无界内容丢给宿主日志
    constexpr std::size_t kMaxMessageBytes = 1024;

    // SDK 诊断回调状态
    struct CallbackState {
        std::mutex mutex;                        //> 保护下面两个字段
        DglabSdkLogCallback callback = nullptr;  //> 宿主注册的回调
        void* user = nullptr;                    //> 宿主注册的上下文指针
    };

    /// @brief 取全局唯一的状态
    /// @return 状态引用
    /// @note 故意用不会析构的堆对象：进程退出期的静态析构顺序不确定，
    ///       若 SDK 诊断晚于静态析构到达，销毁过的 mutex 会直接崩在宿主里。
    CallbackState& callback_state() {
        static CallbackState* state = new CallbackState();
        return *state;
    }

} // namespace

extern "C" {

void dglab_sdk_set_log_callback(DglabSdkLogCallback callback, void* user) {
    try {
        CallbackState& state = callback_state();
        std::lock_guard<std::mutex> lock(state.mutex);
        state.user = user;
        state.callback = callback;
    }
    catch (...) {
        // 注册失败保持原状态，异常不允许抛回调用方
    }
}

} // extern "C"

namespace dglab_sdk_internal {

    void report_log(int level, const char* function, const char* message) noexcept {
        try {
            CallbackState& state = callback_state();
            DglabSdkLogCallback callback = nullptr;
            void* user = nullptr;
            {
                // 只在取快照时持锁：回调内部再注册或再上报都不会自锁
                std::lock_guard<std::mutex> lock(state.mutex);
                callback = state.callback;
                user = state.user;
            }
            if (callback == nullptr) return;

            // 定长缓冲截断，栈上分配，回调里不会出现大对象
            char bounded[kMaxMessageBytes];
            std::snprintf(bounded, sizeof(bounded), "%s", message != nullptr ? message : "");
            callback(level, function != nullptr ? function : "", bounded, user);
        }
        catch (...) {
            // SDK 诊断是尽力而为：回调抛出的异常也在这里吞掉，不得穿过 ABI
        }
    }

} // namespace dglab_sdk_internal
