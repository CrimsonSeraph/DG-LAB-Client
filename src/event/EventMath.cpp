// Copyright (c) 2026 CrimsonSeraph(ltyy.leoyu@gmail.com)
// SPDX-License-Identifier: GPL-3.0-only

// EventMath 分区的实现单元
// 模块声明之后不再出现 #include，项目头、Qt 头与标准库头全部留在 GMF，末尾的 metaobject .inc 除外

module;

#include "event/DglabEventHeaders.hpp"

#include <QString>

#include <algorithm>
#include <cstddef>
#include <vector>

module Dglab.Event;

// 主模块实现单元对分区没有隐式可见性：自己的分区与用到的兄弟分区都要显式 import
import :EventMath;
import :EventMapping;

/// @brief 强度值按通道上限与安全值夹取
/// @param value 原始强度
/// @param limit 通道上限
/// @param safety 通道安全值
/// @return 夹取后的强度
int clamp_strength(int value, int limit, int safety) {
    const int upper = std::max(0, std::min(limit, safety));
    if (value < 0) {
        return 0;
    }
    if (value > upper) {
        return upper;
    }
    return value;
}

double apply_merge(MergeRule rule, const std::vector<double>& values, const std::vector<double>& weights) {
    if (values.empty()) {
        return 0.0;
    }
    switch (rule) {
    case MergeRule::MULTIPLY: {
        double product = 1.0;
        for (const double value : values) {
            product *= value;
        }
        return product;
    }
    case MergeRule::MAX: {
        double result = values.front();
        for (const double value : values) {
            result = std::max(result, value);
        }
        return result;
    }
    case MergeRule::MIN: {
        double result = values.front();
        for (const double value : values) {
            result = std::min(result, value);
        }
        return result;
    }
    case MergeRule::WEIGHTED: {
        double weighted_sum = 0.0;
        double weight_sum = 0.0;
        for (std::size_t index = 0; index < values.size(); ++index) {
            const double weight = index < weights.size() ? weights[index] : 1.0;
            weighted_sum += weight * values[index];
            weight_sum += weight;
        }
        if (weight_sum == 0.0) {
            double sum = 0.0;
            for (const double value : values) {
                sum += value;
            }
            return sum / static_cast<double>(values.size());
        }
        return weighted_sum / weight_sum;
    }
    }
    return 0.0;
}

double normalize_value(int value, int min_value, int max_value) {
    if (max_value <= min_value) {
        return 0.0;
    }
    const double ratio = static_cast<double>(value - min_value) / static_cast<double>(max_value - min_value);
    if (ratio < 0.0) {
        return 0.0;
    }
    if (ratio > 1.0) {
        return 1.0;
    }
    return ratio;
}

/// @brief 波形帧的包络百分比
/// @param frame 波形帧数据
/// @return 包络百分比
int wave_envelope_percent(const QString& frame) {
    if (frame.size() < 16) {
        return 0;
    }
    const QString strength_text = frame.mid(8, 8);
    int sum = 0;
    for (int index = 0; index < 4; ++index) {
        bool ok = false;
        const int strength = strength_text.mid(index * 2, 2).toInt(&ok, 16);
        if (!ok) {
            return 0;
        }
        sum += strength;
    }
    return std::min(100, sum / 4);
}

double fold_event_value(EventDataType data_type, OptionMode mode, int value, int percent,
    int min_value, int max_value, int limit) {
    const double channel_limit = static_cast<double>(limit);
    if (channel_limit <= 0.0) {
        return 0.0;
    }
    if (mode == OptionMode::PERCENT) {
        const double ratio = std::clamp(static_cast<double>(percent) / 100.0, 0.0, 1.0);
        return ratio * channel_limit;
    }
    if (data_type == EventDataType::PERCENT) {
        const int lower = min_value;
        const int upper = max_value > lower ? max_value : limit;
        return normalize_value(value, lower, upper) * channel_limit;
    }
    // strength / wave：数值直接作强度（按通道上限夹取，不再按触发数值上下限折算）
    return std::clamp(static_cast<double>(value), 0.0, channel_limit);
}

int ChannelOutputState::final_value(int limit) const {
    return clamp_strength(std::max(rule_value, event_value), limit, limit);
}

bool ChannelOutputState::take_output(int limit, int& value) {
    const int merged = final_value(limit);
    if (merged == last_sent) {
        return false;
    }
    last_sent = merged;
    value = merged;
    return true;
}

void ChannelOutputState::reset_output() {
    last_sent = -1;
}

EventWaveAction advance_event_wave(EventWaveState& state, const QString& wave_name, int frame_count,
    bool output_ready, const QStringList& prior_frames, const int prior_seconds, const int frames_elapsed) {
    // 无输出目标：正在播放的事件波形中止
    if (!output_ready) {
        if (!state.active) {
            return EventWaveAction::NONE;
        }
        state = EventWaveState();
        return EventWaveAction::ABORT;
    }
    if (!state.active) {
        state.prior_active = false;
        state.prior_frames.clear();
        state.prior_seconds = 0;
        if (wave_name.isEmpty()) {
            return EventWaveAction::NONE;
        }
        if (frame_count <= 0) {
            return EventWaveAction::REFUSE;
        }
        state.active = true;
        state.wave_name = wave_name;
        state.remaining_frames = frame_count;
        state.prior_active = !prior_frames.isEmpty() && prior_seconds > 0;
        if (state.prior_active) {
            state.prior_frames = prior_frames;
            state.prior_seconds = prior_seconds;
        }
        return EventWaveAction::START;
    }
    // 正在播放：新波形替换旧波形，同名只续期，缺帧保持原状
    if (!wave_name.isEmpty()) {
        if (frame_count <= 0) {
            return EventWaveAction::REFUSE;
        }
        if (wave_name == state.wave_name) {
            if (frame_count > state.remaining_frames) {
                state.remaining_frames = frame_count;
            }
            return EventWaveAction::NONE;
        }
        state.wave_name = wave_name;
        state.remaining_frames = frame_count;
        return EventWaveAction::REPLACE;
    }
    state.remaining_frames -= std::max(frames_elapsed, 0);
    if (state.remaining_frames > 0) {
        return EventWaveAction::NONE;
    }
    state.active = false;
    state.wave_name.clear();
    state.remaining_frames = 0;
    return EventWaveAction::RESTORE;
}
