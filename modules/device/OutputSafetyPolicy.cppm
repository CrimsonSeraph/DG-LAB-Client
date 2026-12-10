// Copyright (c) 2026 CrimsonSeraph(ltyy.leoyu@gmail.com)
// SPDX-License-Identifier: GPL-3.0-only

// OutputSafetyPolicy 分区的接口单元，只放声明；实现单元见 src/device/OutputSafetyPolicy.cpp

module;

#include "device/DglabDeviceHeaders.hpp"

export module Dglab.Device:OutputSafetyPolicy;

/// @brief 输出下发安全策略：初次连接 / 断开重连从 0 斜坡到目标，
///        正常变化受 max_instant_delta 限制（超阈值先阶跃再斜坡）
///        按「端点 × 通道」独立维护状态；纯计算，不依赖 Qt 信号，只在主线程调用
export class OutputSafetyPolicy {
public:
    /// @brief 输出通道
    enum class Channel {
        A = 0, ///< 通道 A
        B = 1, ///< 通道 B
    };

    /// @brief 策略配置（由 DeviceController 从 app.channels.<A|B>.ramp.* 读取）
    struct Config {
        bool enabled = true;             ///< 关闭时直接返回目标值
        bool reconnect_from_zero = true; ///< 初次连接 / 重连从 0 开始斜坡
        bool limit_decrease = true;      ///< 下降也受 max_instant_delta 限制；false 时下降瞬时
        int max_instant_delta = 20;      ///< 单次瞬时变化上限
        int ramp_step = 1;               ///< 每个 tick 的斜坡步长
        int tick_ms = 50;                ///< 斜坡 tick 周期（毫秒）
    };

    /// @brief 单次计算结果
    struct Result {
        int value = 0;        ///< 本 tick 应下发的值
        bool changed = false; ///< 与上一次下发不同，需要真正发命令
        bool ramping = false; ///< 仍在斜坡中
    };

    OutputSafetyPolicy() = default;

    /// @brief 设置通道配置；非法值会被纠正
    /// @param channel 指定通道
    /// @param config 配置
    void set_config(Channel channel, const Config& config);

    /// @brief 当前指定通道的配置
    /// @param channel 指定通道
    /// @return 配置引用
    inline const Config& config(Channel channel) const { return configs_[static_cast<int>(channel)]; }

    /// @brief 端点连接 / 重连：该端点该通道 last_sent 归零，进入从 0 斜坡状态
    /// @param endpoint 端点标识（如 ble:AA:BB:CC:DD:EE:FF、ws:<clientId>）
    /// @param channel 通道
    /// @param now_ms 单调时钟毫秒
    void on_connected(const std::string& endpoint, Channel channel, std::int64_t now_ms);

    /// @brief 端点断开：删除该端点该通道状态
    /// @param endpoint 端点标识
    /// @param channel 通道
    void on_disconnected(const std::string& endpoint, Channel channel);

    /// @brief 清除 / 强制归零：last_sent 置 0 并退出斜坡，不删除连接标记
    /// @param endpoint 端点标识
    /// @param channel 通道
    void reset(const std::string& endpoint, Channel channel);

    /// @brief 推进一个 tick，返回应下发值
    /// @param endpoint 端点标识
    /// @param channel 通道
    /// @param target 目标值（调用方已完成 min(limit, safety) 钳制）
    /// @param now_ms 单调时钟毫秒
    /// @return 计算结果；changed 为 false 时调用方不必发命令
    Result next(const std::string& endpoint, Channel channel, int target, std::int64_t now_ms);

private:
    /// @brief 单端点单通道状态
    struct State {
        bool connected = false;        ///< 是否已登记连接
        int last_sent = 0;             ///< 上一次下发值
        int ramp_target = 0;           ///< 当前斜坡目标
        std::int64_t last_tick_ms = 0; ///< 上次推进时间
        enum class Mode {
            Idle,          ///< 空闲：下一次按阈值判定
            FromZeroRamp,  ///< 重连后从 0 斜坡
            ThresholdRamp, ///< 超阈值阶跃后的斜坡
        } mode = Mode::Idle;
    };

    /// @brief 获取指定通道配置的可变引用
    /// @param channel 指定通道
    /// @return 配置引用
    Config& config_ref(Channel channel);

    /// @brief 获取指定通道配置的只读引用
    /// @param channel 指定通道
    /// @return 配置常量引用
    const Config& config_ref(Channel channel) const;

    /// @brief 取或创建状态
    /// @param endpoint 端点标识
    /// @param channel 通道
    /// @return 状态引用
    State& state_for(const std::string& endpoint, Channel channel);


    std::array<Config, 2> configs_{};                     ///< 当前配置
    std::map<std::pair<std::string, int>, State> states_; ///< 端点 × 通道状态
};
