// Copyright (c) 2026 CrimsonSeraph(ltyy.leoyu@gmail.com)
// SPDX-License-Identifier: GPL-3.0-only

// PawPrintsBleController 分区的接口单元，只放声明；实现单元见 src/ble/PawPrintsBleController.cpp

module;

#include "ble/DglabBleHeaders.hpp"

export module Dglab.Ble:PawPrintsBleController;

// 分区单元对其它分区没有隐式可见性，用到的要显式 import
import :IOutputDevice;
import :PawFrames;

// PawPrintsBleController - 爪印无线按钮传感器 V1.1 的输入侧蓝牙直连
export class PawPrintsBleController : public QObject {
    Q_OBJECT

public:
    static constexpr int kWriteRetryMs = 1500;  ///< 50 指令回执等待上限（收到 51 视为确认）
    static constexpr int kMaxWriteAttempts = 2; ///< 50 指令写入次数上限（首次 + 重试一次）

    /// @brief 构造爪印直连驱动（初始为未连接状态）
    /// @param parent 父对象
    explicit PawPrintsBleController(QObject* parent = nullptr);
    ~PawPrintsBleController() override;

    /// @brief 初始化（状态文案归零，不连接设备）
    void initialize();

    /// @brief 连接扫描到的爪印设备（由蓝牙扫描入口按 47L120 前缀转入）
    /// @param info 扫描结果（含地址与名称）
    void connect_device(const QBluetoothDeviceInfo& info);

    /// @brief 断开并清理链路状态
    void disconnect_device();

    /// @brief 是否已连接
    /// @return 已连接返回 true
    bool connected() const { return connected_; }
    /// @brief 已连接设备的蓝牙 MAC
    /// @return MAC；未连接时为空字符串
    QString device_address() const { return device_address_; }
    /// @brief 设备显示名
    /// @return 显示名；未连接时为空字符串
    QString device_label() const { return device_label_; }
    /// @brief 设备型号段
    /// @return 型号段；未连接时为空字符串
    QString device_model() const { return device_model_; }
    /// @brief 当前状态文案
    /// @return 状态文案
    QString status() const { return status_; }
    /// @brief 电量
    /// @return 电量百分比；未知为 -1
    int battery() const { return battery_; }
    /// @brief 指示灯颜色
    /// @return 颜色值
    int indicator_color() const { return indicator_color_; }
    /// @brief 配置指令已写入次数
    /// @return 次数
    int write_attempts() const { return write_attempts_; }
    /// @brief 配置指令是否已收到回执
    /// @return 已收到返回 true
    bool config_acknowledged() const { return config_acknowledged_; }

    /// @brief 最近一次 F1 自检上报的 XYZ 角度阈值（依次为下限/上限各 3 组，已按 /2 换算，仅展示）
    /// @return 阈值列表
    QVariantList angle_thresholds() const { return angle_thresholds_; }

private:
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
    /// @brief 配置指令写入超时处理
    void on_write_timeout();
    /// @brief 解析可用的写入与通知特征
    void ensure_characteristics();
    /// @brief 下发配置指令
    void write_config();
    /// @brief 处理设备上报的消息
    /// @param message 解析后的消息
    void handle_message(const paw_frames::Message& message);
    /// @brief 更新状态文案并广播
    /// @param text 新文案
    void set_status(const QString& text);

    QLowEnergyController* controller_ = nullptr;
    QLowEnergyService* primary_service_ = nullptr;
    std::unique_ptr<QTimer> write_timer_;
    QBluetoothUuid write_char_uuid_;
    QBluetoothUuid notify_char_uuid_;
    QLowEnergyCharacteristic write_characteristic_;
    QLowEnergyCharacteristic notify_characteristic_;
    QString device_address_;
    QString device_label_;
    QString device_model_;
    QVariantList angle_thresholds_;
    bool connected_ = false;           ///< 蓝牙链路已建立
    bool ready_ = false;               ///< 特征已就绪，可写入 50 指令
    bool config_acknowledged_ = false; ///< 50 指令是否已收到 51 回执
    bool config_warned_ = false;       ///< 50 指令未确认是否已记录日志
    int write_attempts_ = 0;           ///< 50 指令已写入次数
    int battery_ = -1;                 ///< 电量百分比（-1 未知）
    int indicator_color_ = 0;          ///< 设备回传的主指示灯颜色
    QString status_;

signals:
    /// @brief 连接状态变化时发出
    void stateChanged();
    /// @brief 状态文案变化时发出
    void statusChanged();
    /// @brief 电量变化时发出
    void batteryChanged();

    /// @brief 51 消息：指示灯颜色 / 设备类型 / 电量
    /// @param indicator_color 指示灯颜色
    /// @param device_type 设备类型
    /// @param battery 电量百分比
    void deviceInfoReceived(int indicator_color, int device_type, int battery);

    /// @brief 5A 消息：进入触发状态
    /// @param event_id 事件 ID
    /// @param param 触发参数
    void triggerStarted(int event_id, int param);

    /// @brief 5B 消息：取消触发状态
    /// @param event_id 事件 ID
    void triggerCancelled(int event_id);

    /// @brief 5C 消息：触发参数变化
    /// @param event_id 事件 ID
    /// @param param 触发参数
    void paramChanged(int event_id, int param);

    /// @brief D0 消息：按下状态 / 加速度 / XYZ 角度 / 外部电压
    /// @param pressed 是否按下
    /// @param accel 加速度值
    /// @param angle_x X 轴角度
    /// @param angle_y Y 轴角度
    /// @param angle_z Z 轴角度
    /// @param voltage 外部电压
    void physicalDataReceived(int pressed, int accel, int angle_x, int angle_y, int angle_z, int voltage);

    /// @brief F1 消息：自检角度阈值已更新
    void angleThresholdsChanged();

    /// @brief 出错时发出
    /// @param message 错误文案
    void errorOccurred(const QString& message);
};
