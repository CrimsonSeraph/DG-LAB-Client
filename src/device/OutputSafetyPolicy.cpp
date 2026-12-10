// Copyright (c) 2026 CrimsonSeraph(ltyy.leoyu@gmail.com)
// SPDX-License-Identifier: GPL-3.0-only

// OutputSafetyPolicy 分区的实现单元（模块 Dglab.Device）

module;

#include "core/DglabCoreHeaders.hpp"
#include "device/DglabDeviceHeaders.hpp"

#include "core/DebugLog_macros.hpp"

module Dglab.Device;

import Dglab.Core;
import :OutputSafetyPolicy;

namespace {

    /// @brief 取绝对值（避免依赖 std::abs 的重载）
    int abs_int(int value) { return value >= 0 ? value : -value; }

} // namespace

void OutputSafetyPolicy::set_config(Channel channel, const Config& config) {
    // 先归一化到局部副本，参与比较的入参与最终生效值保持一致
    Config next = config;
    if (next.tick_ms <= 0) next.tick_ms = 50;
    if (next.ramp_step <= 0) next.ramp_step = 1;
    if (next.max_instant_delta < 0) next.max_instant_delta = 0;

    Config& target = config_ref(channel);
    // 逐字段比较 Config 的全部数据成员；未变化则不记日志
    const bool changed = target.enabled != next.enabled
        || target.reconnect_from_zero != next.reconnect_from_zero || target.limit_decrease != next.limit_decrease
        || target.max_instant_delta != next.max_instant_delta || target.ramp_step != next.ramp_step
        || target.tick_ms != next.tick_ms;
    target = next;
    if (!changed) {
        return;
    }
    LOG_MODULE("OutputSafetyPolicy", "set_config", LOG_DEBUG,
        "下发安全策略配置已更新: 通道 " << (channel == Channel::A ? "A" : "B") << "，启用 "
                                        << (target.enabled ? "是" : "否") << "，tick " << target.tick_ms
                                        << "ms，ramp_step " << target.ramp_step << "，max_instant_delta "
                                        << target.max_instant_delta);
}

void OutputSafetyPolicy::on_connected(const std::string& endpoint, Channel channel, std::int64_t now_ms) {
    State& state = state_for(endpoint, channel);
    state.connected = true;
    state.last_sent = 0;
    state.ramp_target = 0;
    state.last_tick_ms = now_ms;
    state.mode = config_ref(channel).reconnect_from_zero ? State::Mode::FromZeroRamp : State::Mode::Idle;
    LOG_MODULE("OutputSafetyPolicy", "on_connected", LOG_INFO,
        "端点已连接，安全策略从零起算: " << endpoint << "，通道 " << (channel == Channel::A ? "A" : "B")
                                       << "，模式 " << (state.mode == State::Mode::FromZeroRamp ? "归零斜坡" : "空闲"));
}

void OutputSafetyPolicy::on_disconnected(const std::string& endpoint, Channel channel) {
    states_.erase(std::make_pair(endpoint, static_cast<int>(channel)));
    LOG_MODULE("OutputSafetyPolicy", "on_disconnected", LOG_INFO,
        "端点已断开，安全策略状态已清除: " << endpoint << "，通道 " << (channel == Channel::A ? "A" : "B"));
}

void OutputSafetyPolicy::reset(const std::string& endpoint, Channel channel) {
    State& state = state_for(endpoint, channel);
    state.last_sent = 0;
    state.ramp_target = 0;
    state.mode = State::Mode::Idle;
    LOG_MODULE("OutputSafetyPolicy", "reset", LOG_DEBUG,
        "安全策略已重置: " << endpoint << "，通道 " << (channel == Channel::A ? "A" : "B"));
}

OutputSafetyPolicy::Result OutputSafetyPolicy::next(const std::string& endpoint, Channel channel,
    int target, std::int64_t now_ms) {
    if (target < 0) {
        target = 0;
    }
    if (!config_ref(channel).enabled) {
        return {target, true, false};
    }

    State& state = state_for(endpoint, channel);
    if (!state.connected) {
        // 未显式登记连接的端点按新连接处理，保证不会从旧值突跳
        state.connected = true;
        state.last_sent = 0;
        state.ramp_target = 0;
        state.last_tick_ms = now_ms;
        state.mode = config_ref(channel).reconnect_from_zero ? State::Mode::FromZeroRamp : State::Mode::Idle;
    }

    // 重连后首次拿到非零目标：强制下发 0，随后按 tick 爬升
    if (state.mode == State::Mode::FromZeroRamp && state.ramp_target == 0 && target != 0) {
        state.ramp_target = target;
        state.last_tick_ms = now_ms;
        return {state.last_sent, true, true};
    }
    if (state.mode == State::Mode::FromZeroRamp && target == 0) {
        state.mode = State::Mode::Idle;
        state.last_sent = 0;
        return {0, false, false};
    }

    if (state.mode == State::Mode::Idle) {
        if (target == state.last_sent) {
            return {state.last_sent, false, false};
        }
        const int delta = target - state.last_sent;
        const int abs_delta = abs_int(delta);
        // 阈值内瞬时；下降且 limit_decrease=false 也瞬时
        if (abs_delta <= config_ref(channel).max_instant_delta || (delta < 0 && !config_ref(channel).limit_decrease)) {
            state.last_sent = target;
            return {target, true, false};
        }
        // 超阈值：先阶跃一个 max_instant_delta，再进入斜坡
        state.last_sent += (delta > 0 ? 1 : -1) * config_ref(channel).max_instant_delta;
        state.mode = State::Mode::ThresholdRamp;
        state.ramp_target = target;
        state.last_tick_ms = now_ms;
        return {state.last_sent, true, true};
    }

    // 斜坡中（FromZeroRamp / ThresholdRamp）
    if (target != state.ramp_target) {
        state.ramp_target = target;
        // ThresholdRamp 中目标变化且新差值回到阈值内，可瞬时收口
        if (state.mode == State::Mode::ThresholdRamp) {
            const int delta = target - state.last_sent;
            if (abs_int(delta) <= config_ref(channel).max_instant_delta || (delta < 0 && !config_ref(channel).limit_decrease)) {
                state.last_sent = target;
                state.mode = State::Mode::Idle;
                return {target, true, false};
            }
        }
        // FromZeroRamp 继续按斜坡靠近新目标，不重新归零
    }

    const std::int64_t elapsed = now_ms - state.last_tick_ms;
    if (elapsed < config_ref(channel).tick_ms) {
        return {state.last_sent, false, true};
    }
    const int steps = static_cast<int>(elapsed / config_ref(channel).tick_ms);
    const int remaining = state.ramp_target - state.last_sent;
    const int abs_remaining = abs_int(remaining);
    const int step_amount = steps * config_ref(channel).ramp_step;
    if (abs_remaining <= step_amount) {
        state.last_sent = state.ramp_target;
        state.mode = State::Mode::Idle;
        state.last_tick_ms = now_ms;
        return {state.last_sent, true, false};
    }
    state.last_sent += (remaining > 0 ? 1 : -1) * step_amount;
    state.last_tick_ms += static_cast<std::int64_t>(steps) * config_ref(channel).tick_ms;
    return {state.last_sent, true, true};
}

OutputSafetyPolicy::Config& OutputSafetyPolicy::config_ref(Channel channel) {
    return configs_[static_cast<int>(channel)];
}
const OutputSafetyPolicy::Config& OutputSafetyPolicy::config_ref(Channel channel) const {
    return configs_[static_cast<int>(channel)];
}

OutputSafetyPolicy::State& OutputSafetyPolicy::state_for(const std::string& endpoint, Channel channel) {
    return states_[std::make_pair(endpoint, static_cast<int>(channel))];
}
