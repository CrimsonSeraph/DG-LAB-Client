// Copyright (c) 2026 CrimsonSeraph(ltyy.leoyu@gmail.com)
// SPDX-License-Identifier: GPL-3.0-only

// CivetBleController 分区的接口单元，只放声明；实现单元见 src/ble/CivetBleController.cpp

module;

#include "ble/DglabBleHeaders.hpp"

export module Dglab.Ble:CivetBleController;

// 分区单元对其它分区没有隐式可见性，用到的要显式 import
import :IOutputDevice;
import :CivetFrames;

// CivetBleController - 灵猫边缘控制传感器 V1 的输入侧蓝牙直连
// 设备需连按 5 次开机键才可被搜到，蓝牙名 47L124000
export class CivetBleController : public QObject {
    Q_OBJECT

public:
    static constexpr int kReportWaitMs = 1500;    ///< 50 / 66 指令的生效等待上限（50 以首帧 D0 为回执）
    static constexpr int kMaxCommandAttempts = 2; ///< 50 / 66 指令写入次数上限（首次 + 回退一次）

    /// @brief 构造灵猫直连驱动（初始为未连接状态）
    /// @param parent 父对象
    explicit CivetBleController(QObject* parent = nullptr);
    ~CivetBleController() override;

    /// @brief 初始化（状态文案归零，不连接设备）
    void initialize();

    /// @brief 连接扫描到的灵猫设备（由蓝牙扫描入口按 47L124 前缀转入）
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

    /// @brief 最近一帧气压原始值（单位 0.01 kPa）
    /// @return 气压原始值
    int pressure() const { return pressure_raw_; }

    /// @brief 因长度不足被丢弃的 D0 帧数
    /// @return 帧数
    int dropped_reports() const { return dropped_reports_; }

    /// @brief 50 指令是否已收到气压上报（首帧 D0 视为生效）
    /// @return 已收到气压上报返回 true
    bool report_acknowledged() const { return report_acknowledged_; }

    /// @brief 最近一次 66 指令的形态长度（13 / 14，0 表示未发送过）
    /// @return 形态长度；未发送过时为 0
    int command66_size() const { return command66_size_; }

    /// @brief 50 指令已写入次数
    /// @return 写入次数
    int report_attempts() const { return report_attempts_; }

    /// @brief 写 66 指令重置气压读值（不改屏幕方向），13 字节失败回退 14 字节
    Q_INVOKABLE void resetPressureZero();

signals:
    /// @brief 连接状态变化时发出
    void stateChanged();
    /// @brief 状态文案变化时发出
    void statusChanged();

    /// @brief D0 气压消息：气压原始值（单位 0.01 kPa）
    /// @param pressure_raw 气压原始值（单位 0.01 kPa）
    void pressureReceived(int pressure_raw);

    /// @brief 电量特征：0~100 的百分比
    /// @param percent 电量百分比（0~100）
    void batteryReceived(int percent);

    /// @brief 出错时发出
    /// @param message 错误文案
    void errorOccurred(const QString& message);

private:
    QLowEnergyController* controller_ = nullptr;      ///< 当前蓝牙链路
    QLowEnergyService* primary_service_ = nullptr;    ///< 0x180C 服务
    QLowEnergyService* battery_service_ = nullptr;    ///< 0x180A 电量服务
    std::unique_ptr<QTimer> write_timer_;             ///< 50 指令生效等待
    std::unique_ptr<QTimer> command66_timer_;         ///< 66 指令写入等待
    QBluetoothUuid write_char_uuid_;                  ///< 写特征 UUID（0x150A）
    QBluetoothUuid notify_char_uuid_;                 ///< 通知特征 UUID（0x150B）
    QBluetoothUuid battery_char_uuid_;                ///< 电量特征 UUID（0x1500）
    QLowEnergyCharacteristic write_characteristic_;   ///< 写特征
    QLowEnergyCharacteristic notify_characteristic_;  ///< 通知特征
    QLowEnergyCharacteristic battery_characteristic_; ///< 电量特征
    QString device_address_;                          ///< 已连接设备 MAC
    QString device_label_;                            ///< 设备显示名
    QString device_model_;                            ///< 设备型号段（47L124）
    bool connected_ = false;                          ///< 蓝牙链路已建立
    bool ready_ = false;                              ///< 写特征已就绪，可写 50 指令
    bool report_acknowledged_ = false;                ///< 是否已收到首帧 D0
    bool report_warned_ = false;                      ///< 50 指令未生效是否已记录日志
    bool drop_warned_ = false;                        ///< 长度不足丢帧是否已记录日志
    bool command66_pending_ = false;                  ///< 66 指令是否在等待写入回执
    int report_attempts_ = 0;                         ///< 50 指令已写入次数
    int command66_attempts_ = 0;                      ///< 66 指令已写入次数
    int command66_size_ = 0;                          ///< 最近一次 66 指令的形态长度
    int battery_ = -1;                                ///< 电量百分比（-1 未知）
    int pressure_raw_ = 0;                            ///< 最近一帧气压原始值（0.01 kPa）
    int dropped_reports_ = 0;                         ///< 因长度不足丢弃的 D0 帧数
    QString status_;                                  ///< 状态文案

    /// @brief 控制器连接就绪后的处理
    void on_controller_connected();
    /// @brief 控制器断开后的处理
    void on_controller_disconnected();
    /// @brief 服务发现完成后的处理
    void on_services_discovered();
    /// @brief 服务发现状态变化的处理
    /// @param state 服务状态
    void on_service_state_changed(QLowEnergyService::ServiceState state);
    /// @brief 电量服务状态变化的处理
    /// @param state 服务状态
    void on_battery_service_state_changed(QLowEnergyService::ServiceState state);
    /// @brief 通知特征值变化的处理
    /// @param characteristic 发生变化的特征
    /// @param value 特征新值
    void on_characteristic_changed(const QLowEnergyCharacteristic& characteristic, const QByteArray& value);
    void on_battery_characteristic_changed(const QLowEnergyCharacteristic& characteristic,
        const QByteArray& value);
    /// @brief 特征读取完成的处理
    /// @param characteristic 被读取的特征
    /// @param value 读取到的值
    void on_characteristic_read(const QLowEnergyCharacteristic& characteristic, const QByteArray& value);
    /// @brief 写入完成的处理
    /// @param characteristic 写入的特征
    /// @param value 写入的值
    void on_write_completed(const QLowEnergyCharacteristic& characteristic, const QByteArray& value);
    /// @brief 服务错误处理
    /// @param error 错误码
    void on_service_error(int error);
    /// @brief 上报指令写入超时处理
    void on_report_timeout();
    /// @brief 配置指令回执超时处理
    void on_command66_timeout();
    /// @brief 解析可用的写入与通知特征
    void ensure_characteristics();
    /// @brief 下发气压上报指令
    void write_report_command();
    /// @brief 下发配置指令（66）
    void write_command66();
    /// @brief 解析气压上报数据
    /// @param data 上报原始数据
    void handle_report(const QByteArray& data);
    /// @brief 解析电量数据并更新
    /// @param value 电量原始数据
    void apply_battery(const QByteArray& value);
    /// @brief 更新状态文案并广播
    /// @param text 新文案
    void set_status(const QString& text);
};
