// Copyright (c) 2026 CrimsonSeraph(ltyy.leoyu@gmail.com)
// SPDX-License-Identifier: GPL-3.0-only

// IOutputDevice 分区的接口单元，只放声明；实现单元见 src/ble/IOutputDevice.cpp

module;

#include "ble/DglabBleHeaders.hpp"

export module Dglab.Ble:IOutputDevice;

// IOutputDevice - 输出设备抽象接口（通道下发的唯一依赖）
// 能力按郊狼 V3 已实现的部分定义：连接状态、电量、强度下发与回显、波形下发与进度
export class IOutputDevice : public QObject {
    Q_OBJECT

public:
    /// @brief 驱动支持程度（设备列表三态）
    enum class SupportState {
        Unsupported = 0,  ///< 暂不支持（型号未登记）
        Experimental = 1, ///< 实验性（型号已登记，驱动未实现）
        Supported = 2     ///< 已支持
    };
    Q_ENUM(SupportState)

    // 构造：只转发 QObject 父对象
    explicit IOutputDevice(QObject* parent = nullptr)
        : QObject(parent) {}

    ~IOutputDevice() override = default;

    // 设备是否已连接（就绪可下发）
    virtual bool connected() const = 0;

    // 设备电量百分比（-1 表示未知）
    virtual int battery() const = 0;

    // 设备回传的实际强度（A / B）
    virtual int strength_a() const = 0;
    virtual int strength_b() const = 0;

    /// @brief 设备唯一标识（蓝牙 MAC，未连接时为空）
    /// @return MAC；未连接时为空字符串
    virtual QString device_address() const { return QString(); }

    /// @brief 设备显示名（型号名，如「郊狼 V3」）
    /// @return 显示名；未连接时为空字符串
    virtual QString device_label() const { return QString(); }

    /// @brief 设备型号段（如 47L121）
    /// @return 型号段；未连接时为空字符串
    virtual QString device_model() const { return QString(); }

    /// @brief 设备类型标识（coyote / opossum / unknown，默认设备评选用）
    /// @return 类型标识
    virtual QString device_type() const {
        using namespace Qt::StringLiterals;
        return u"unknown"_s;
    }

    /// @brief 是否具备输出能力（纯输入设备返回 false，不参与默认设备评选）
    /// @return 具备返回 true
    virtual bool output_capable() const { return true; }

    /// @brief 驱动支持程度
    /// @return 三态支持程度
    virtual SupportState support_state() const { return SupportState::Unsupported; }

    /// @brief 通道是否正在下发波形
    /// @param channel 通道（1=A，2=B）
    virtual bool wave_sending(int channel) const = 0;

    /// @brief 当前下发到第几帧
    /// @param channel 通道（1=A，2=B）
    /// @return 帧序号（1 起，未下发时为 0）
    virtual int wave_frame(int channel) const = 0;

    /// @brief 正在下发的波形总帧数
    /// @param channel 通道（1=A，2=B）
    /// @return 总帧数（未下发时为 0）
    virtual int wave_frames(int channel) const = 0;

    /// @brief 强度指令
    /// @param channel 通道（1=A，2=B）
    /// @param mode 模式（0 减 / 1 增 / 2 设为）
    /// @param value 强度
    virtual void set_strength(int channel, int mode, int value) = 0;

    /// @brief 播放波形（循环播放直到 stop_wave 或替换）
    /// @param channel 通道（1=A，2=B）
    /// @param frames 波形帧（设备侧帧格式的 HEX 字符串）
    virtual void play_wave(int channel, const QStringList& frames) = 0;

    /// @brief 停止通道波形
    /// @param channel 通道（1=A，2=B）
    virtual void stop_wave(int channel) = 0;

    /// @brief 写入通道软上限
    /// @param limit_a A 通道软上限
    /// @param limit_b B 通道软上限
    virtual void apply_limits(int limit_a, int limit_b) = 0;

signals:
    /// @brief 连接状态变化
    void outputStateChanged();
    /// @brief 强度回执变化
    void outputStrengthChanged();
    /// @brief 波形状态与写入进度变化
    void outputWaveChanged();
};
