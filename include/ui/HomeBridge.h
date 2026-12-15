// Copyright (c) 2026 CrimsonSeraph(ltyy.leoyu@gmail.com)
// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include <QObject>
#include <QString>
#include <QTimer>
#include <QVariantList>

class DeviceController;

// HomeBridge - 首页通道面板桥接（QML 上下文属性 home）
// 职责：汇总 A/B 通道的强度、上限、启用状态、模块摘要与规则摘要
class HomeBridge : public QObject {
    Q_OBJECT
    Q_PROPERTY(int strengthA READ strength_a NOTIFY dataChanged)
    Q_PROPERTY(int strengthB READ strength_b NOTIFY dataChanged)
    Q_PROPERTY(int limitA READ limit_a NOTIFY dataChanged)
    Q_PROPERTY(int limitB READ limit_b NOTIFY dataChanged)
    Q_PROPERTY(bool runningA READ running_a NOTIFY dataChanged)
    Q_PROPERTY(bool runningB READ running_b NOTIFY dataChanged)
    Q_PROPERTY(QVariantList modulesA READ modules_a NOTIFY dataChanged)
    Q_PROPERTY(QVariantList modulesB READ modules_b NOTIFY dataChanged)
    Q_PROPERTY(QVariantList rulesA READ rules_a NOTIFY dataChanged)
    Q_PROPERTY(QVariantList rulesB READ rules_b NOTIFY dataChanged)
    Q_PROPERTY(QString waveA READ wave_a NOTIFY dataChanged)
    Q_PROPERTY(QString waveB READ wave_b NOTIFY dataChanged)
    Q_PROPERTY(QString channelAState READ channel_a_state NOTIFY dataChanged)
    Q_PROPERTY(QString channelBState READ channel_b_state NOTIFY dataChanged)
    Q_PROPERTY(QVariantList outputDevices READ output_devices NOTIFY deviceChanged)
    Q_PROPERTY(QString defaultDevice READ default_device NOTIFY deviceChanged)
    Q_PROPERTY(int defaultDeviceIndex READ default_device_index NOTIFY deviceChanged)
    Q_PROPERTY(bool waveSendingA READ wave_sending_a NOTIFY waveStateChanged)
    Q_PROPERTY(int waveFrameA READ wave_frame_a NOTIFY waveStateChanged)
    Q_PROPERTY(int waveFramesA READ wave_frames_a NOTIFY waveStateChanged)
    Q_PROPERTY(bool waveSendingB READ wave_sending_b NOTIFY waveStateChanged)
    Q_PROPERTY(int waveFrameB READ wave_frame_b NOTIFY waveStateChanged)
    Q_PROPERTY(int waveFramesB READ wave_frames_b NOTIFY waveStateChanged)
    Q_PROPERTY(bool miniWindowLocked READ mini_window_locked NOTIFY miniWindowLockedChanged)
    Q_PROPERTY(qreal miniWindowOpacity READ mini_window_opacity NOTIFY miniWindowOpacityChanged)
    Q_PROPERTY(QString miniWindowSize READ mini_window_size NOTIFY miniWindowSizeChanged)
    Q_PROPERTY(QVariantList waveDisplayA READ wave_display_a NOTIFY waveDisplayChanged)
    Q_PROPERTY(QVariantList waveDisplayB READ wave_display_b NOTIFY waveDisplayChanged)
    Q_PROPERTY(int waveDisplayMaxA READ wave_display_max_a NOTIFY waveDisplayChanged)
    Q_PROPERTY(int waveDisplayMaxB READ wave_display_max_b NOTIFY waveDisplayChanged)

public:
    /// @brief 构造首页通道面板桥接
    /// @param device 设备控制器（不接管所有权，可为空）
    /// @param parent 父对象
    explicit HomeBridge(DeviceController* device, QObject* parent = nullptr);

    /// @brief 接入设备回传与模块/规则变化信号
    void initialize();

    /// @brief A 通道当前强度（有回执来源显示回执，否则显示通道驱动值）
    /// @return A 通道强度
    int strength_a() const;

    /// @brief B 通道当前强度（有回执来源显示回执，否则显示通道驱动值）
    /// @return B 通道强度
    int strength_b() const;

    /// @brief 通道 A 展示上限（全局通道配置的 min(limit, safety)）
    /// @return 上限值
    int limit_a() const;

    /// @brief 通道 B 展示上限（全局通道配置的 min(limit, safety)）
    /// @return 上限值
    int limit_b() const;

    /// @brief 在线输出设备列表（默认设备下拉的数据源）
    /// @return 每个设备一项（address / label / name / online）
    QVariantList output_devices() const;

    /// @brief 当前默认设备 MAC（无在线输出设备时为空串）
    /// @return 设备 MAC，无在线输出设备时为空串
    QString default_device() const;

    /// @brief 默认设备在在线输出设备列表中的下标（无默认设备时为 -1）
    /// @return 下标，无默认设备时为 -1
    int default_device_index() const;

    /// @brief A 通道是否已启用
    /// @return 已启用返回 true
    bool running_a() const;

    /// @brief B 通道是否已启用
    /// @return 已启用返回 true
    bool running_b() const;

    /// @brief A 通道接入的模块摘要
    /// @return 模块摘要列表（模块标识与展示名）
    QVariantList modules_a() const;

    /// @brief B 通道接入的模块摘要
    /// @return 模块摘要列表（模块标识与展示名）
    QVariantList modules_b() const;

    /// @brief A 通道命中的规则摘要
    /// @return 规则摘要列表（规则名与启用状态）
    QVariantList rules_a() const;

    /// @brief B 通道命中的规则摘要
    /// @return 规则摘要列表（规则名与启用状态）
    QVariantList rules_b() const;

    /// @brief A 通道当前选用的波形名
    /// @return 波形名，未选用时为空串
    QString wave_a() const;

    /// @brief B 通道当前选用的波形名
    /// @return 波形名，未选用时为空串
    QString wave_b() const;

    /// @brief A 通道状态：idle / running / runningNoOutput
    /// @return 状态文本
    QString channel_a_state() const { return channel_state(QStringLiteral("A")); }

    /// @brief B 通道状态：idle / running / runningNoOutput
    /// @return 状态文本
    QString channel_b_state() const { return channel_state(QStringLiteral("B")); }

    /// @brief A 通道波形是否正在下发
    /// @return 正在下发返回 true
    bool wave_sending_a() const { return wave_sending_a_; }

    /// @brief A 通道当前下发帧序号（1 起，未下发时为 0）
    /// @return 帧序号
    int wave_frame_a() const { return wave_frame_a_; }

    /// @brief A 通道下发波形总帧数（未下发时为 0）
    /// @return 总帧数
    int wave_frames_a() const { return wave_frames_a_; }

    /// @brief B 通道波形是否正在下发
    /// @return 正在下发返回 true
    bool wave_sending_b() const { return wave_sending_b_; }

    /// @brief B 通道当前下发帧序号（1 起，未下发时为 0）
    /// @return 帧序号
    int wave_frame_b() const { return wave_frame_b_; }

    /// @brief B 通道下发波形总帧数（未下发时为 0）
    /// @return 总帧数
    int wave_frames_b() const { return wave_frames_b_; }

    /// @brief 迷你窗是否已锁定（锁定后不可拖动与调整尺寸）
    /// @return 已锁定返回 true
    bool mini_window_locked() const { return mini_window_locked_; }

    /// @brief 迷你窗上次保存的 X 位置，未保存过时为 0
    /// @return X 坐标
    int mini_window_x() const { return mini_window_x_; }

    /// @brief 迷你窗上次保存的 Y 位置，未保存过时为 0
    /// @return Y 坐标
    int mini_window_y() const { return mini_window_y_; }

    /// @brief 迷你窗上次保存的宽度，未保存过时为 0
    /// @return 宽度（像素）
    int mini_window_width() const { return mini_window_width_; }

    /// @brief 迷你窗上次保存的高度，未保存过时为 0
    /// @return 高度（像素）
    int mini_window_height() const { return mini_window_height_; }

    /// @brief 迷你窗透明度（0.3~1.0）
    /// @return 透明度（0.3~1.0）
    qreal mini_window_opacity() const { return mini_window_opacity_; }

    /// @brief 迷你窗大小档位（small / medium / large）
    /// @return 档位名
    QString mini_window_size() const { return mini_window_size_; }

    /// @brief A 通道波形显示序列（未启用为整条静态波形，启用后为实时窗口，强度 0 为横线）
    /// @return 显示用帧强度列表
    QVariantList wave_display_a() const { return wave_display_a_; }

    /// @brief B 通道波形显示序列
    /// @return 显示用帧强度列表
    QVariantList wave_display_b() const { return wave_display_b_; }

    /// @brief A 通道波形显示量程（未启用为 100，启用为通道上限）
    /// @return 量程
    int wave_display_max_a() const;

    /// @brief B 通道波形显示量程（未启用为 100，启用为通道上限）
    /// @return 量程
    int wave_display_max_b() const;

    /// @brief 保存迷你窗位置、尺寸、透明度与大小档位到 user.json 的 app.ui.mini_window
    /// @param x 窗口 X 坐标
    /// @param y 窗口 Y 坐标
    /// @param width 窗口宽度（像素）
    /// @param height 窗口高度（像素）
    void saveMiniWindowState(int x, int y, int width, int height);

    /// @brief 更新迷你窗透明度（只改内存，落盘由 UiConnector 合并）
    /// @param opacity 透明度（钳制到 0.3~1.0）
    void setMiniWindowOpacity(qreal opacity);

    /// @brief 更新迷你窗大小档位 small / medium / large（只改内存，落盘由 UiConnector 合并）
    /// @param size 档位名（small / medium / large）
    void setMiniWindowSize(const QString& size);

    /// @brief 切换通道启用状态（同步到规则引擎的通道启用变量）
    /// @param channel 通道（"A"/"B"）
    Q_INVOKABLE void toggleChannel(const QString& channel);

    /// @brief 设置通道目标强度（自动按上限钳制）
    /// @param channel 通道（"A"/"B"）
    /// @param value 目标强度（按上限钳制）
    Q_INVOKABLE void setChannelStrength(const QString& channel, int value);

    /// @brief 按增量调整通道强度
    /// @param channel 通道（"A"/"B"）
    /// @param delta 增量（可为负）
    Q_INVOKABLE void adjustChannelStrength(const QString& channel, int delta);

    /// @brief 请求选择通道波形（发出 channelWaveSelectRequested，由界面打开波形库对话框）
    /// @param channel 通道（"A"/"B"）
    Q_INVOKABLE void requestWaveSelect(const QString& channel);

    /// @brief 切换迷你窗锁定状态并持久化
    Q_INVOKABLE void toggleMiniWindowLock();

    /// @brief 按在线输出设备列表下标切换默认设备
    /// @param index 列表下标，越界时忽略
    Q_INVOKABLE void setDefaultDeviceIndex(int index);

private:
    /// @brief 通道编号（设备侧编号）
    /// @param channel 通道（"A"/"B"）
    /// @return 通道编号（1=A，2=B）
    int channel_index(const QString& channel) const;

    /// @brief 按通道展示上限钳制强度
    /// @param channel 通道（"A"/"B"）
    /// @param value 待钳制的强度
    /// @return 钳制到 0~min(上限, 200) 后的强度
    int clamp_strength(const QString& channel, int value) const;

    /// @brief 通道状态文本（界面三态展示）
    /// @param channel 通道（"A"/"B"）
    /// @return idle / running / runningNoOutput
    QString channel_state(const QString& channel) const;

    /// @brief 写入通道强度并广播
    /// @param channel 通道（"A"/"B"）
    /// @param value 目标强度（内部再钳制）
    void apply_strength(const QString& channel, int value);

    /// @brief 汇总通道接入的模块摘要
    /// @param channel 通道（"A"/"B"）
    /// @return 模块摘要列表
    QVariantList build_modules(const QString& channel) const;

    /// @brief 汇总通道命中的规则摘要
    /// @param channel 通道（"A"/"B"）
    /// @return 规则摘要列表
    QVariantList build_rules(const QString& channel) const;

    /// @brief 重新读取 A/B 波形下发状态并广播
    void refresh_wave_state();

    /// @brief 绑定波形逐帧强度均值（0~100）
    /// @param channel 通道（"A"/"B"）
    /// @return 帧强度列表
    QVariantList channel_wave_amplitudes(const QString& channel) const;

    /// @brief 组装通道当前波形显示序列（静态预览 / 实时窗口 / 横线）
    /// @param index 通道索引（0=A，1=B）
    /// @return 显示用帧强度列表
    QVariantList build_wave_display(int index) const;

    /// @brief 100 ms 相位推进：通道启用时按理论播放帧前进
    void advance_wave_phase();

    DeviceController* device_ = nullptr;
    QTimer wave_phase_timer_;                     ///< 波形理论相位计时器（100 ms，与波形帧同拍）
    qint64 wave_phase_[2] = {0, 0};               ///< 当前理论播放相位（帧，0=A，1=B）
    bool wave_phase_running_[2] = {false, false}; ///< 上次计时的通道启用状态
    QString wave_phase_name_[2];                  ///< 上次计时的绑定波形名
    QVariantList wave_phase_amplitude_[2];        ///< 上次计时的波形幅度（变化即相位归零）
    QVariantList wave_display_a_;
    QVariantList wave_display_b_;
    int strength_a_ = 0;
    int strength_b_ = 0;
    bool wave_sending_a_ = false; ///< A 通道是否正在下发波形
    int wave_frame_a_ = 0;        ///< A 通道当前下发帧序号
    int wave_frames_a_ = 0;       ///< A 通道下发波形总帧数
    bool wave_sending_b_ = false; ///< B 通道是否正在下发波形
    int wave_frame_b_ = 0;        ///< B 通道当前下发帧序号
    int wave_frames_b_ = 0;       ///< B 通道下发波形总帧数
    bool mini_window_locked_ = false;
    int mini_window_x_ = 0;
    int mini_window_y_ = 0;
    int mini_window_width_ = 0;
    int mini_window_height_ = 0;
    qreal mini_window_opacity_ = 1.0;
    QString mini_window_size_ = QStringLiteral("medium");
    bool mini_window_state_dirty_ = false;

signals:
    /// @brief 通道强度、启用状态、模块或规则摘要变化
    void dataChanged();

    /// @brief 波形下发状态或帧序号变化
    void waveStateChanged();

    /// @brief 迷你窗锁定状态变化
    void miniWindowLockedChanged();

    /// @brief 请求为通道选择波形
    /// @param channel 通道（"A"/"B"）
    void channelWaveSelectRequested(const QString& channel);

    /// @brief 输出设备列表或默认设备变化
    void deviceChanged();

    /// @brief 迷你窗透明度变化
    void miniWindowOpacityChanged();

    /// @brief 迷你窗大小档位变化
    void miniWindowSizeChanged();

    /// @brief 通道波形显示序列或量程变化
    void waveDisplayChanged();
};
