// Copyright (c) 2026 CrimsonSeraph(ltyy.leoyu@gmail.com)
// SPDX-License-Identifier: GPL-3.0-only

// OutputSafetyPolicy 分区的实现单元（模块 Dglab.Device）

module;

#include "device/DglabDeviceHeaders.hpp"

module Dglab.Device;

import :OutputSafetyPolicy;

namespace {

    /// @brief 取绝对值（避免依赖 std::abs 的重载）
    int abs_int(int value) { return value >= 0 ? value : -value; }

} // namespace

void OutputSafetyPolicy::set_config(Channel channel, const Config& config) {
    Config& target = config_ref(channel);
    target = config;
    if (target.tick_ms <= 0) target.tick_ms = 50;
    if (target.ramp_step <= 0) target.ramp_step = 1;
    if (target.max_instant_delta < 0) target.max_instant_delta = 0;
}

void OutputSafetyPolicy::on_connected(const std::string& endpoint, Channel channel, std::int64_t now_ms) {
    State& state = state_for(endpoint, channel);
    state.connected = true;
    state.last_sent = 0;
    state.ramp_target = 0;
    state.last_tick_ms = now_ms;
    state.mode = config_ref(channel).reconnect_from_zero ? State::Mode::FromZeroRamp : State::Mode::Idle;
}

void OutputSafetyPolicy::on_disconnected(const std::string& endpoint, Channel channel) {
    states_.erase(std::make_pair(endpoint, static_cast<int>(channel)));
}

void OutputSafetyPolicy::reset(const std::string& endpoint, Channel channel) {
    State& state = state_for(endpoint, channel);
    state.last_sent = 0;
    state.ramp_target = 0;
    state.mode = State::Mode::Idle;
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
