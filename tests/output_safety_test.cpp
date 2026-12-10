// Copyright (c) 2026 CrimsonSeraph(ltyy.leoyu@gmail.com)
// SPDX-License-Identifier: GPL-3.0-only

// OutputSafetyPolicy 的回归测试：重连归零、阈值内瞬时、阈值外阶跃 + 斜坡、
// 下降瞬时开关、多端点独立、ramp 中目标变化、reset、断开重连、零阈值、tick 累积
// 纯计算类，不依赖 AppConfig / ModuleManager / 临时目录

#include "device/DglabDeviceHeaders.hpp"

#include <cstdio>
#include <cstdlib>
#include <string>

import Dglab.Device;

namespace {

    int failures = 0; ///< 失败断言数

    /// @brief 记录一次断言失败
    /// @param case_name 用例名
    /// @param detail 失败详情
    /// @param line 源码行号
    void fail(const char* case_name, const char* detail, int line) {
        std::fprintf(stderr, "FAIL %s (line %d): %s\n", case_name, line, detail);
        ++failures;
    }

    /// @brief 整型断言：形参用 long long 与 %lld 直配
    /// @param case_name 用例名
    /// @param expected 期望值
    /// @param actual 实际值
    /// @param expr 被断言的表达式
    /// @param line 源码行号
    void check_int(const char* case_name, long long expected, long long actual, const char* expr, int line) {
        if (expected == actual) {
            return;
        }
        char detail[256] = {0};
        std::snprintf(detail, sizeof(detail), "%s expected %lld actual %lld", expr, expected, actual);
        fail(case_name, detail, line);
    }

    /// @brief 布尔断言
    /// @param case_name 用例名
    /// @param actual 实际值
    /// @param expr 被断言的表达式
    /// @param line 源码行号
    void check_true(const char* case_name, bool actual, const char* expr, int line) {
        if (actual) {
            return;
        }
        char detail[256] = {0};
        std::snprintf(detail, sizeof(detail), "%s expected true actual false", expr);
        fail(case_name, detail, line);
    }

    using Channel = OutputSafetyPolicy::Channel;

    /// @brief 默认策略配置（阈值 20、步长 1、tick 50ms、重连归零、下降受阈值限制）
    /// @return 配置
    OutputSafetyPolicy::Config make_config() {
        OutputSafetyPolicy::Config config;
        config.enabled = true;
        config.reconnect_from_zero = true;
        config.limit_decrease = true;
        config.max_instant_delta = 20;
        config.ramp_step = 1;
        config.tick_ms = 50;
        return config;
    }

} // namespace

#define CHECK_INT(case_name, expected, actual) check_int((case_name), (expected), (actual), #actual, __LINE__)
#define CHECK_TRUE(case_name, expr) check_true((case_name), (expr), #expr, __LINE__)

/// @brief 测试程序入口
/// @return 成功时返回 0
int main() {
    // enabled=false：直接返回目标值，不做任何限幅
    {
        OutputSafetyPolicy policy;
        OutputSafetyPolicy::Config config = make_config();
        config.enabled = false;
        policy.set_config(Channel::A, config);
        policy.on_connected("ep", Channel::A, 0);
        const auto result = policy.next("ep", Channel::A, 50, 0);
        CHECK_INT("disabled-value", 50, result.value);
        CHECK_TRUE("disabled-changed", result.changed);
        CHECK_TRUE("disabled-not-ramping", !result.ramping);
    }

    // 重连后从 0 逐步爬升：首 tick 下发 0，之后每个 tick +1
    {
        OutputSafetyPolicy policy;
        policy.set_config(Channel::A, make_config());
        policy.on_connected("ep", Channel::A, 0);
        auto result = policy.next("ep", Channel::A, 10, 0);
        CHECK_INT("reconnect-first-value", 0, result.value);
        CHECK_TRUE("reconnect-first-changed", result.changed);
        CHECK_TRUE("reconnect-first-ramping", result.ramping);
        result = policy.next("ep", Channel::A, 10, 50);
        CHECK_INT("reconnect-step-1", 1, result.value);
        result = policy.next("ep", Channel::A, 10, 100);
        CHECK_INT("reconnect-step-2", 2, result.value);
    }

    // 重连后目标仍为 0：不进入斜坡，也不判 changed
    {
        OutputSafetyPolicy policy;
        policy.set_config(Channel::A, make_config());
        policy.on_connected("ep", Channel::A, 0);
        const auto result = policy.next("ep", Channel::A, 0, 0);
        CHECK_INT("reconnect-zero-value", 0, result.value);
        CHECK_TRUE("reconnect-zero-not-changed", !result.changed);
        CHECK_TRUE("reconnect-zero-not-ramping", !result.ramping);
    }

    // 阈值内瞬时：10 → 10，差值 10 <= 20
    {
        OutputSafetyPolicy policy;
        policy.set_config(Channel::A, make_config());
        policy.on_connected("ep", Channel::A, 0);
        policy.reset("ep", Channel::A);
        const auto result = policy.next("ep", Channel::A, 10, 0);
        CHECK_INT("threshold-instant-value", 10, result.value);
        CHECK_TRUE("threshold-instant-changed", result.changed);
        CHECK_TRUE("threshold-instant-not-ramping", !result.ramping);
    }

    // 阈值外阶跃 + 斜坡：10 → 50，先到 30，再每 tick +1
    {
        OutputSafetyPolicy policy;
        policy.set_config(Channel::A, make_config());
        policy.on_connected("ep", Channel::A, 0);
        policy.reset("ep", Channel::A);
        policy.next("ep", Channel::A, 10, 0); // 瞬时到 10
        auto result = policy.next("ep", Channel::A, 50, 50);
        CHECK_INT("threshold-jump-value", 30, result.value);
        CHECK_TRUE("threshold-jump-changed", result.changed);
        CHECK_TRUE("threshold-jump-ramping", result.ramping);
        result = policy.next("ep", Channel::A, 50, 100);
        CHECK_INT("threshold-ramp-step", 31, result.value);
    }

    // 下降超过阈值：先降 20 再斜坡
    {
        OutputSafetyPolicy policy;
        OutputSafetyPolicy::Config config = make_config();
        config.max_instant_delta = 100;
        policy.set_config(Channel::A, config);
        policy.on_connected("ep", Channel::A, 0);
        policy.reset("ep", Channel::A);
        CHECK_INT("setup-50", 50, policy.next("ep", Channel::A, 50, 0).value);
        config.max_instant_delta = 20;
        policy.set_config(Channel::A, config);
        const auto result = policy.next("ep", Channel::A, 10, 50);
        CHECK_INT("decrease-jump-value", 30, result.value);
        CHECK_TRUE("decrease-jump-ramping", result.ramping);
    }

    // limit_decrease=false：下降瞬时，不受阈值限制
    {
        OutputSafetyPolicy policy;
        OutputSafetyPolicy::Config config = make_config();
        config.max_instant_delta = 100;
        policy.set_config(Channel::A, config);
        policy.on_connected("ep", Channel::A, 0);
        policy.reset("ep", Channel::A);
        policy.next("ep", Channel::A, 50, 0);
        config.max_instant_delta = 20;
        config.limit_decrease = false;
        policy.set_config(Channel::A, config);
        const auto result = policy.next("ep", Channel::A, 10, 50);
        CHECK_INT("decrease-instant-value", 10, result.value);
        CHECK_TRUE("decrease-instant-not-ramping", !result.ramping);
    }

    // 多端点独立：ep1 在阈值内瞬时，ep2 在阈值外斜坡
    {
        OutputSafetyPolicy policy;
        policy.set_config(Channel::A, make_config());
        policy.on_connected("ep1", Channel::A, 0);
        policy.on_connected("ep2", Channel::A, 0);
        policy.reset("ep1", Channel::A);
        policy.reset("ep2", Channel::A);
        const auto r1 = policy.next("ep1", Channel::A, 10, 0);
        const auto r2 = policy.next("ep2", Channel::A, 50, 0);
        CHECK_INT("multi-ep1-value", 10, r1.value);
        CHECK_INT("multi-ep2-value", 20, r2.value);
        CHECK_TRUE("multi-ep1-not-ramping", !r1.ramping);
        CHECK_TRUE("multi-ep2-ramping", r2.ramping);
    }

    // ramp 中目标变化且新差值回到阈值内：瞬时收口
    {
        OutputSafetyPolicy policy;
        policy.set_config(Channel::A, make_config());
        policy.on_connected("ep", Channel::A, 0);
        policy.reset("ep", Channel::A);
        policy.next("ep", Channel::A, 10, 0);                       // 10
        policy.next("ep", Channel::A, 50, 50);                      // 30，ramp 目标 50
        const auto result = policy.next("ep", Channel::A, 40, 100); // 40 - 30 = 10 <= 20
        CHECK_INT("ramp-target-in-range-value", 40, result.value);
        CHECK_TRUE("ramp-target-in-range-not-ramping", !result.ramping);
    }

    // reset 后 last_sent 归零，下一次按阈值判定
    {
        OutputSafetyPolicy policy;
        policy.set_config(Channel::A, make_config());
        policy.on_connected("ep", Channel::A, 0);
        policy.reset("ep", Channel::A);
        policy.next("ep", Channel::A, 10, 0); // 10
        policy.reset("ep", Channel::A);
        const auto result = policy.next("ep", Channel::A, 10, 50); // 0 → 10，阈值内
        CHECK_INT("reset-value", 10, result.value);
    }

    // on_disconnected 后重连：状态删除，下次 next 按新连接从 0 开始
    {
        OutputSafetyPolicy policy;
        policy.set_config(Channel::A, make_config());
        policy.on_connected("ep", Channel::A, 0);
        policy.reset("ep", Channel::A);
        policy.next("ep", Channel::A, 10, 0);
        policy.on_disconnected("ep", Channel::A);
        const auto result = policy.next("ep", Channel::A, 50, 0);
        CHECK_INT("disconnected-reconnect-value", 0, result.value);
        CHECK_TRUE("disconnected-reconnect-ramping", result.ramping);
    }

    // max_instant_delta=0：任何变化都不阶跃，全部走斜坡
    {
        OutputSafetyPolicy policy;
        OutputSafetyPolicy::Config config = make_config();
        config.max_instant_delta = 0;
        policy.set_config(Channel::A, config);
        policy.on_connected("ep", Channel::A, 0);
        policy.reset("ep", Channel::A);
        const auto result = policy.next("ep", Channel::A, 50, 0);
        CHECK_INT("zero-delta-value", 0, result.value);
        CHECK_TRUE("zero-delta-ramping", result.ramping);
    }

    // tick 累积：elapsed = 3 * tick_ms 时一次推进 3 步
    {
        OutputSafetyPolicy policy;
        policy.set_config(Channel::A, make_config());
        policy.on_connected("ep", Channel::A, 0);
        policy.reset("ep", Channel::A);
        policy.next("ep", Channel::A, 50, 0);                       // 阶跃到 20
        const auto result = policy.next("ep", Channel::A, 50, 150); // 20 + 3 = 23
        CHECK_INT("tick-accumulate-value", 23, result.value);
    }

    // 未显式 on_connected 的端点：按新连接处理，不会从旧值突跳
    {
        OutputSafetyPolicy policy;
        policy.set_config(Channel::A, make_config());
        const auto result = policy.next("new-ep", Channel::A, 50, 0);
        CHECK_INT("auto-connect-value", 0, result.value);
        CHECK_TRUE("auto-connect-ramping", result.ramping);
    }

    // 非法配置纠正：tick_ms<=0 → 50，ramp_step<=0 → 1，max_instant_delta<0 → 0
    {
        OutputSafetyPolicy policy;
        OutputSafetyPolicy::Config config = make_config();
        config.tick_ms = 0;
        config.ramp_step = 0;
        config.max_instant_delta = -5;
        policy.set_config(Channel::A, config);
        CHECK_INT("config-tick-ms", 50, policy.config(Channel::A).tick_ms);
        CHECK_INT("config-ramp-step", 1, policy.config(Channel::A).ramp_step);
        CHECK_INT("config-max-delta", 0, policy.config(Channel::A).max_instant_delta);
    }

    if (failures == 0) {
        std::printf("output_safety_test: 全部用例通过\n");
        return EXIT_SUCCESS;
    }
    std::printf("output_safety_test: %d 处断言失败\n", failures);
    return EXIT_FAILURE;
}
