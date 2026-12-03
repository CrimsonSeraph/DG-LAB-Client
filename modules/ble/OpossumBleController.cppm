// Copyright (c) 2026 CrimsonSeraph(ltyy.leoyu@gmail.com)
// SPDX-License-Identifier: GPL-3.0-only

// OpossumBleController 分区的接口单元，只放声明；实现单元见 src/ble/OpossumBleController.cpp

module;

#include "ble/DglabBleHeaders.hpp"

export module Dglab.Ble:OpossumBleController;

// 分区单元对其它分区没有隐式可见性，用到的要显式 import
import :IOutputDevice;
import :OpossumFrames;

// OpossumBleController - 负鼠振动控制器 V1 蓝牙直连（实现 IOutputDevice）
export class OpossumBleController : public IOutputDevice {
    Q_OBJECT

public:
    /// @brief 构造负鼠直连驱动（初始为未连接状态）
    /// @param parent 父对象
    explicit OpossumBleController(QObject* parent = nullptr);
    ~OpossumBleController() override;

    /// @brief 置为未连接状态并广播，标记驱动就绪
    void initialize();

    /// @brief 连接扫描到的负鼠设备（由蓝牙扫描入口按 47L127 前缀转入）
    /// @param info 扫描结果（含地址与名称）
    void connect_device(const QBluetoothDeviceInfo& info);

    /// @brief 断开当前设备并复位状态
    void disconnect_device();
    /// @brief 是否已连接
    /// @return 已连接返回 true
    bool connected() const override { return connected_; }
    /// @brief 电量
    /// @return 电量百分比；未知为 -1
    int battery() const override { return battery_; }
    /// @brief A 通道最近强度
    /// @return 强度值
    int strength_a() const override { return strength_a_; }
    /// @brief B 通道最近强度
    /// @return 强度值
    int strength_b() const override { return strength_b_; }
    /// @brief 已连接设备的蓝牙 MAC
    /// @return MAC；未连接时为空字符串
    QString device_address() const override { return device_address_; }
    /// @brief 设备显示名
    /// @return 显示名；未连接时为空字符串
    QString device_label() const override { return device_label_; }
    /// @brief 设备型号段
    /// @return 型号段；未连接时为空字符串
    QString device_model() const override { return device_model_; }
    /// @brief 类型标识
    /// @return 类型标识（opossum）
    QString device_type() const override {
        using namespace Qt::StringLiterals;
        return u"opossum"_s;
    }
    /// @brief 是否具备输出能力
    /// @return 具备返回 true
    bool output_capable() const override { return true; }
    /// @brief 驱动支持程度
    /// @return 三态支持程度（实验性）
    SupportState support_state() const override { return SupportState::Experimental; }

    /// @brief 屏幕强度同步（B2）是否可用，写失败后置 false 且不影响 B0 / B3
    /// @return 可用返回 true
    bool screen_sync_available() const { return screen_sync_available_; }

    /// @brief 当前状态文案
    /// @return 状态文案
    QString status() const { return status_; }

    /// @brief 通道是否正在下发波形
    /// @param channel 通道（1=A，2=B）
    /// @return 正在下发返回 true
    bool wave_sending(int channel) const override;
    /// @brief 当前下发到第几帧
    /// @param channel 通道（1=A，2=B）
    /// @return 当前帧序号；未下发时为 0
    int wave_frame(int channel) const override;
    /// @brief 正在下发的波形总帧数
    /// @param channel 通道（1=A，2=B）
    /// @return 波形总帧数；未下发时为 0
    int wave_frames(int channel) const override;
    /// @brief 强度指令（下发给该设备）
    /// @param channel 通道（1=A，2=B）
    /// @param mode 指令类型（0 减 / 1 增 / 2 设为）
    /// @param value 目标强度值
    void set_strength(int channel, int mode, int value) override;
    /// @brief 播放波形（循环播放直到 stop_wave 或替换）
    /// @param channel 通道（1=A，2=B）
    /// @param frames 波形帧序列
    void play_wave(int channel, const QStringList& frames) override;
    /// @brief 停止通道波形
    /// @param channel 通道（1=A，2=B）
    void stop_wave(int channel) override;
    /// @brief 写入通道软上限
    /// @param limit_a A 通道软上限
    /// @param limit_b B 通道软上限
    void apply_limits(int limit_a, int limit_b) override;

private:
    /// @brief 单通道波形播放状态
    struct ChannelState {
        QStringList frames;  ///< 郊狼 V3 八字节帧（下发前取强度重打包）
        int frame_index = 0; ///< 下一帧下标
    };

    /// @brief 控制器连接就绪后的处理
    void on_controller_connected();
    /// @brief 控制器断开后的处理
    void on_controller_disconnected();
    /// @brief 服务发现状态变化的处理
    /// @param state 服务状态
    void on_service_state_changed(QLowEnergyService::ServiceState state);
    /// @brief 通知特征值变化的处理
    /// @param characteristic 发生变化的特征
    /// @param value 特征新值
    void on_characteristic_changed(const QLowEnergyCharacteristic& characteristic, const QByteArray& value);
    /// @brief 写入完成的处理
    /// @param characteristic 写入的特征
    /// @param value 写入的值
    void on_write_completed(const QLowEnergyCharacteristic& characteristic, const QByteArray& value);
    /// @brief 服务错误处理
    /// @param error 错误码
    void on_service_error(int error);
    /// @brief B2 指令回执超时处理
    void on_b2_ack_timeout();
    /// @brief 解析可用的写入与通知特征
    void ensure_characteristics();
    /// @brief 下发强度帧（B0）
    void write_b0();
    /// @brief 下发 B3 指令（A/B 通道强度）
    /// @param channel_a A 通道强度（负数表示不改）
    /// @param channel_b B 通道强度（负数表示不改）
    void write_b3(int channel_a, int channel_b);
    /// @brief 下发 B2 指令（屏幕强度同步）
    void write_b2();
    /// @brief 标记屏幕强度同步不可用
    void fail_b2();
    /// @brief 订阅电量通知
    void subscribe_battery();
    /// @brief 读取电量特征
    void read_battery();
    /// @brief 解析电量回执并更新
    /// @param value 电量原始数据
    void apply_battery_value(const QByteArray& value);
    /// @brief 更新状态文案并广播
    /// @param text 新文案
    void set_status(const QString& text);

    /// @brief 取通道 4 字节波形数据（无帧或帧非法时返回全 0，并累计非法帧数）
    /// @param channel 通道（1=A，2=B）
    /// @return 4 字节波形数据
    QByteArray channel_wave_bytes(int channel);

    /// @brief 取通道播放状态（channel: 1=A，其它按 B）
    /// @param channel 通道（1=A，其他按 B）
    /// @return 通道状态引用
    const ChannelState& state_of(int channel) const;

    /// @brief 取通道波形帧表（channel: 1=A，其它按 B）
    /// @param channel 通道（1=A，其他按 B）
    /// @return 通道状态引用
    ChannelState& mutable_state_of(int channel);

    /// @brief 强度命令的目标值（相对增减按设备回传值折算）
    /// @param is_a 是否 A 通道
    /// @param mode 指令类型（0 减 / 1 增 / 2 设为）
    /// @param value 指令值
    /// @return 目标强度值
    int target_strength(bool is_a, int mode, int value) const;

    QLowEnergyController* controller_ = nullptr;
    QLowEnergyService* primary_service_ = nullptr;
    QLowEnergyService* battery_service_ = nullptr;
    std::unique_ptr<QTimer> tick_timer_;
    std::unique_ptr<QTimer> battery_timer_;
    std::unique_ptr<QTimer> b2_ack_timer_;
    QBluetoothUuid write_char_uuid_;
    QBluetoothUuid notify_char_uuid_;
    QString device_address_;
    QString device_label_;
    QString device_model_;
    bool connected_ = false;            ///< 蓝牙链路已建立
    bool ready_ = false;                ///< 特征已就绪，可写入
    int battery_ = -1;                  ///< 电量百分比（-1 未知）
    int strength_a_ = 0;                ///< 设备回传的 A 通道强度
    int strength_b_ = 0;                ///< 设备回传的 B 通道强度
    int limit_a_ = 200;                 ///< A 通道软上限
    int limit_b_ = 200;                 ///< B 通道软上限
    int last_set_a_ = -1;               ///< 最近一次下发的 A 通道强度（重连后重发）
    int last_set_b_ = -1;               ///< 最近一次下发的 B 通道强度
    int invalid_frame_count_ = 0;       ///< 非法波形帧累计数
    bool screen_sync_available_ = true; ///< B2 屏幕同步是否可用
    bool b2_short_form_ = false;        ///< B2 是否已回退到 20 字节形态
    bool b2_pending_ack_ = false;       ///< 是否在等 B2 写入回执
    bool screen_sync_warned_ = false;   ///< 屏幕同步不可用是否已记录日志
    bool button_data_logged_ = false;   ///< 按键数据未接入是否已记录日志
    QString status_;
    ChannelState channel_a_;
    ChannelState channel_b_;

signals:
    /// @brief 连接状态变化时发出
    void stateChanged();
    /// @brief 强度变化时发出
    void strengthChanged();
    /// @brief 电量变化时发出
    void batteryChanged();
    /// @brief 屏幕强度同步可用性变化时发出
    void screenSyncChanged();
    /// @brief 状态文案变化时发出
    void statusChanged();
};
