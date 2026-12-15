// Copyright (c) 2026 CrimsonSeraph(ltyy.leoyu@gmail.com)
// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include "ble/DglabBleHeaders.hpp"
#include "net/DglabNetHeaders.hpp"

#include "EventMath.h"
#include "device/DglabDevice.h"

#include <QDateTime>
#include <QElapsedTimer>
#include <QHash>
#include <QJsonObject>
#include <QList>
#include <QObject>
#include <QSet>
#include <QString>
#include <QStringList>
#include <QTimer>
#include <QVariantList>
#include <QVariantMap>

#include <map>
#include <string>
#include <utility>
#include <vector>

import Dglab.Ble;
import Dglab.Net;

class QrImageProvider;
class QQuickImageProvider;

// DeviceController - 设备控制桥接（QML 上下文属性 device）
class DeviceController : public QObject {
    Q_OBJECT
    Q_PROPERTY(bool connected READ connected NOTIFY connectedChanged)
    Q_PROPERTY(bool connecting READ connecting NOTIFY connectingChanged)
    Q_PROPERTY(QString ip READ ip NOTIFY endpointChanged)
    Q_PROPERTY(int port READ port NOTIFY endpointChanged)
    Q_PROPERTY(QString pairingUrl READ pairing_url NOTIFY qrUrlChanged)
    Q_PROPERTY(QString pairingUrlText READ pairing_url_text NOTIFY qrUrlChanged)
    Q_PROPERTY(QString qrImageUrl READ qr_image_url NOTIFY qrUrlChanged)
    Q_PROPERTY(bool v3Paired READ v3_paired NOTIFY pairingChanged)
    Q_PROPERTY(bool v4Attached READ v4_attached NOTIFY pairingChanged)
    Q_PROPERTY(QVariantList v4Devices READ v4_devices NOTIFY pairingChanged)
    Q_PROPERTY(int appClientCount READ app_client_count NOTIFY appClientCountChanged)
    Q_PROPERTY(QString lastError READ last_error NOTIFY lastErrorChanged)
    Q_PROPERTY(bool outputReady READ output_ready NOTIFY outputReadyChanged)
    Q_PROPERTY(int pairingStage READ pairing_stage NOTIFY pairingStageChanged)
    Q_PROPERTY(QObject* ipSelector READ ip_selector CONSTANT)
    Q_PROPERTY(QVariantList outputDevices READ output_devices NOTIFY outputDevicesChanged)
    Q_PROPERTY(QString defaultDevice READ default_device_address NOTIFY defaultDeviceChanged)
    Q_PROPERTY(int defaultDeviceIndex READ default_device_index NOTIFY defaultDeviceChanged)

public:
    /// @brief 构建设备控制器
    /// @param parent 父对象
    explicit DeviceController(QObject* parent = nullptr);
    /// @brief 析构：停止中转服务与波形定时器
    ~DeviceController() override;

    /// @brief 创建中转服务与二维码提供者（不自动启动监听）
    void initialize();

    /// @brief 绑定蓝牙输出设备（链路管理器按 MAC 动态注入，可多次调用接入多台；已连接时优先走蓝牙输出）
    /// @param output 输出设备接口，可为空
    void attach_output(IOutputDevice* output);

    /// @brief 解绑并移出一台蓝牙输出设备（该设备断开销毁时调用，其它设备保持登记）
    /// @param output 输出设备接口，可为空
    void detach_output(IOutputDevice* output);

    /// @brief 按 MAC 触发「此设备连接为实验性，功能未经完整验证」一次性提示
    /// @param mac 设备蓝牙 MAC（空串忽略）
    /// @note 纯输入设备（如爪印）不实现 IOutputDevice，经本入口复用输出设备同一套机制：
    ///       是否已提示记在 app.devices.<MAC>.experimental_notice_shown
    void notify_experimental_device(const QString& mac);

    /// @brief 中转服务是否已连接
    /// @return 已连接返回 true
    bool connected() const { return connected_; }

    /// @brief 是否正在启动中转服务
    /// @return 启动中返回 true
    bool connecting() const { return connecting_; }

    /// @brief 是否存在可用输出通道（中转服务已启动或蓝牙已连接）
    /// @return 任一输出通道可用返回 true
    bool output_available() const;

    /// @brief 通道展示上限（默认设备的 min(limit, safety)，钳制在 0~200）
    /// @param channel 通道（"A"/"B"）
    /// @return 上限值；通道非法时返回 0
    int channel_limit(const QString& channel) const;

    /// @brief 通道当前驱动值（规则与事件取较大值、按通道上限钳制，无输出目标时同样有值）
    /// @param channel 通道（"A"/"B"）
    /// @return 驱动值；通道非法时返回 0
    int channel_drive_value(const QString& channel) const;

    /// @brief 是否存在权威强度回执来源（蓝牙直连或已接入的 APP 中转）
    /// @return 有回执来源返回 true
    bool has_strength_feedback() const;

    /// @brief 关闭通道：清零合并状态并立即向该通道当前端点下发强度 0（跳过下降斜坡）
    /// @param channel 通道（"A"/"B"）
    void stop_channel(const QString& channel);

    /// @brief 读取指定设备的通道上下限（设备特有值 → 全局通道值 → 内置默认的唯一实现）
    /// @param mac 设备 MAC（空串表示只看全局通道配置）
    /// @param channel 通道（"A"/"B"）
    /// @return 通道配置（未钳制，钳制在 channel_limit 内完成）
    EventChannelConfig limits_for(const QString& mac, const QString& channel) const;

    /// @brief 读取指定设备的通道上下限与「设备特有值是否已落盘」（设备管理页按设备编辑用）
    /// @param mac 设备 MAC（空串表示只读通道回退值）
    /// @param channel 通道（"A"/"B"）
    /// @return limit / safety / effective（min(limit, safety) 钳制到 0~200）与 device_limit / device_safety 来源标记
    Q_INVOKABLE QVariantMap limitsFor(const QString& mac, const QString& channel) const;

    /// @brief 按设备写入通道上限或安全上限（写入 app.devices.<MAC>.{limit,safety}_{a,b} 并触发刷新）
    /// @param mac 设备 MAC
    /// @param channel 通道（"A"/"B"）
    /// @param kind 类型（limit 上限 / safety 安全上限）
    /// @param value 写入值（钳制到 0~200）
    /// @return 是否写入（MAC、通道或类型非法时返回 false）
    Q_INVOKABLE bool setDeviceLimit(const QString& mac, const QString& channel, const QString& kind, int value);

    /// @brief 当前默认设备 MAC（用户覆盖优先，否则按自动评选），无在线输出设备时为空串
    /// @return 设备 MAC，无在线输出设备时为空串
    QString default_device_address() const;

    /// @brief 默认设备在在线输出设备列表中的下标（无默认设备时为 -1）
    /// @return 下标，无默认设备时为 -1
    int default_device_index() const;

    /// @brief 在线输出设备列表（含地址、名称、型号、类型与驱动支持程度）
    /// @return 每个设备一项（address / label / name / online 等）
    QVariantList output_devices() const;

    /// @brief 通道输出设备目标列表：在线输出设备 + 已记忆设备（离线项名称带「离线」）
    /// @return 列表项含 address / label / name / online；与设备管理页上下限下拉同一数据源
    Q_INVOKABLE QVariantList outputDeviceTargets() const;

    /// @brief 按目标设备下发通道强度（规则图通道节点的输出入口）
    /// @param target_device 目标设备 MAC（空串表示跟随默认设备）
    /// @param channel 通道（"A"/"B"）
    /// @param value 强度（按该设备的通道上下限钳制）
    /// @return 实际下发到的设备 MAC；目标设备离线 / 不存在 / 无默认设备时返回空串，记一条 WARN 且不下发
    QString send_device_strength(const QString& target_device, const QString& channel, int value);

    /// @brief 波形是否正在经蓝牙下发
    /// @param channel 通道（"A"/"B"）
    /// @return 正在下发返回 true
    bool wave_sending(const QString& channel) const;

    /// @brief 正在下发的帧序号（1 起，未下发时为 0）
    /// @param channel 通道（"A"/"B"）
    /// @return 帧序号
    int wave_frame(const QString& channel) const;

    /// @brief 正在下发的波形总帧数（未下发时为 0）
    /// @param channel 通道（"A"/"B"）
    /// @return 总帧数
    int wave_frames(const QString& channel) const;

    /// @brief 局域网地址选择器（QML 侧经 device.ipSelector 读取候选网卡与黑/白名单）
    /// @return 选择器对象指针，initialize 之后非空
    QObject* ip_selector() const;

    /// @brief 中转服务监听的局域网地址
    /// @return 地址文本
    QString ip() const { return ip_; }

    /// @brief 中转服务监听端口
    /// @return 端口号
    int port() const { return port_; }

    /// @brief 二维码载荷（官方格式，含前缀与 DGLAB-SOCKET 标签）
    /// @return 载荷文本
    QString pairing_url() const { return pairing_url_; }

    /// @brief 界面展示的友好配对地址
    /// @return 裸 V3 服务地址文本
    QString pairing_url_text() const { return pairing_url_text_; }

    /// @brief 配对二维码图像源
    /// @return 可直接赋给 Image.source 的 image:// 串
    QString qr_image_url() const;

    /// @brief 是否有 V3 客户端已配对
    /// @return 已配对返回 true
    bool v3_paired() const;

    /// @brief 是否有 V4 客户端已接入
    /// @return 已接入返回 true
    bool v4_attached() const;

    /// @brief APP 在线客户端数（镜像中转服务上已建立的 WebSocket 连接数）
    /// @return 已建立的 WebSocket 连接数
    int app_client_count() const;

    /// @brief 已接入的 V4 客户端设备
    /// @return 每个客户端一项的变体列表
    QVariantList v4_devices() const;

    /// @brief 最近一次错误文案（所有 errorOccurred 出口同步写入）
    /// @return 错误文案，无错误时为空串
    QString last_error() const { return last_error_; }

    /// @brief 输出可用性（镜像 output_available()，供 QML 绑定）
    /// @return 可用返回 true
    bool output_ready() const { return output_available(); }

    /// @brief 配对阶段（0=未启动 / 1=等待扫码 / 2=已配对）
    /// @return 阶段值（0 未启动 / 1 等待扫码 / 2 已配对）
    int pairing_stage() const;

    /// @brief 二维码图像提供者（由 main 注册到 QML 引擎）
    /// @return 提供者指针，initialize 之后非空
    QQuickImageProvider* qr_image_provider() const;

    /// @brief 更新并持久化局域网地址与端口
    /// @param ip 局域网地址
    /// @param port 监听端口
    Q_INVOKABLE void setEndpoint(const QString& ip, int port);

    /// @brief 启动内置中转服务（界面上的"连接"）
    Q_INVOKABLE void connectDevice();

    /// @brief 停止内置中转服务（界面上的"断开"）
    Q_INVOKABLE void disconnectDevice();

    /// @brief 强度指令（channel: 1=A / 2=B；mode: 0 减 / 1 增 / 2 设为）
    /// @param channel 通道（1=A，2=B）
    /// @param mode 模式（0 减 / 1 增 / 2 设为）
    /// @param value 强度
    /// @note mode=2 记为规则命令最近值，与事件输出取较大值后按通道上限钳制下发；其余模式直接下发
    Q_INVOKABLE void sendStrength(int channel, int mode, int value);

    /// @brief 波形指令（V3 帧列表 + 持续秒数）
    /// @param channel 通道（1=A，2=B）
    /// @param pulses V3 帧列表
    /// @param seconds 持续秒数
    Q_INVOKABLE void sendWave(int channel, const QStringList& pulses, int seconds);

    /// @brief 清除指定通道波形队列
    /// @param channel 通道（1=A，2=B）
    Q_INVOKABLE void clearQueue(int channel);

    /// @brief 可选输出目标（本版只有 coyote，新增设备在此登记）
    /// @return 目标标识列表
    Q_INVOKABLE QStringList outputTargets() const;

    /// @brief 通道当前输出目标（app.output.<A|B>.target，缺省 coyote）
    /// @param channel 通道（"A"/"B"）
    /// @return 目标标识（缺省 coyote）
    Q_INVOKABLE QString outputTarget(const QString& channel) const;

    /// @brief 切换通道输出目标：停止旧目标波形、落盘、按当前强度重发
    /// @param channel 通道（"A"/"B"）
    /// @param target 目标标识（须在 outputTargets() 内）
    Q_INVOKABLE void setOutputTarget(const QString& channel, const QString& target);

    /// @brief 写入默认设备覆盖值（app.output.default_device），空串表示回到自动评选
    /// @param mac 设备 MAC
    void setDefaultDevice(const QString& mac);

    /// @brief 按在线输出设备列表下标切换默认设备（界面下拉入口）
    /// @param index 列表下标，越界时忽略
    Q_INVOKABLE void setDefaultDeviceByIndex(int index);

    /// @brief 发送规则引擎产生的命令
    /// @param cmd 规则命令对象
    void send_command(const QJsonObject& cmd);

    /// @brief 事件输出入口：记录事件最近强度，与规则命令合并后按需下发
    /// @param channel 通道（"A"/"B"）
    /// @param value 事件输出强度
    void set_event_output(const QString& channel, int value);

    /// @brief 事件波形入口：本帧该通道要播放的事件波形（每帧调用一次，同时推进播放计时）
    /// @param channel 通道（"A"/"B"）
    /// @param wave_name 事件波形名，空串表示本帧无事件波形
    void apply_event_wave(const QString& channel, const QString& wave_name);

private:
    /// @brief 规则侧波形状态（事件波形播放期间只登记不下发）
    struct RuleWaveState {
        QStringList frames;    ///< 波形帧
        int seconds = 0;       ///< 播放时长（秒）
        qint64 started_ms = 0; ///< 开始播放时刻（0 表示尚未开始）
    };

    /// @brief 解析当前使用的局域网地址（手动选中优先，其次按名单自动选择，最后回退环回）
    /// @return 选中的局域网地址
    QString detect_lan_ip() const;

    /// @brief 重算二维码载荷与展示文本并刷新二维码图像
    void update_pairing_url();

    /// @brief 默认输出设备是否在线（蓝牙链路是否可作为输出通道）
    /// @return 可用作输出通道返回 true
    bool ble_ready() const;

    /// @brief 在线且具备输出能力的设备列表（注入的蓝牙设备中已连接者）
    /// @return 已连接的注入设备列表
    QList<IOutputDevice*> online_outputs() const;

    /// @brief 按「用户覆盖 → 郊狼 > 负鼠 > 其它 → 先连接优先」选出默认输出设备
    /// @return 设备指针，无可用设备时为空
    IOutputDevice* default_output() const;

    /// @brief 设备连接顺序序号（同一类型多台时先连接的优先；未登记返回 INT_MAX）
    /// @param device 设备实例（以实例为键，断开销毁后序号随实例一起移除）
    /// @return 连接序号，未登记返回 INT_MAX
    int connection_order(const IOutputDevice* device) const;

    /// @brief 实验性设备首次连接成功时提示一次（记录到 app.devices.<MAC>.experimental_notice_shown）
    /// @param device 刚连上的输出设备
    void notify_experimental_device(IOutputDevice* device);

    /// @brief 上下限配置变化时广播（订阅配置变更后按新值刷新界面与下发）
    void refresh_limits();

    /// @brief 通道当前可用的输出设备
    /// @param index 通道索引（0=A，1=B）
    /// @return 目标设备指针；目标未接入或链路未就绪时返回空
    IOutputDevice* active_output(int index) const;

    /// @brief 是否存在可达的输出目标（蓝牙已连接、V3 已配对或 V4 已接入）
    /// @return 可达返回 true
    bool output_target_ready() const;

    /// @brief 记录规则命令的绝对强度并触发通道合并
    /// @param index 通道索引（0=A，1=B）
    /// @param value 规则命令强度
    void apply_rule_strength(int index, int value);

    /// @brief 合并规则与事件强度、按通道上限钳制并按需下发
    /// @param index 通道索引（0=A，1=B）
    void update_channel_output(int index);

    /// @brief 通道驱动值变化时广播 signal（值不变不发）
    void notify_channel_drive();

    /// @brief 把强度写入输出链路（蓝牙优先，否则内置中转服务）
    /// @param channel 通道（1=A，2=B）
    /// @param mode 模式（0 减 / 1 增 / 2 设为）
    /// @param value 强度
    void dispatch_strength(int channel, int mode, int value);

    /// @brief 记录错误文案并广播（所有错误出口统一经此）
    /// @param message 错误文案
    void report_error(const QString& message);

    /// @brief 输出可用性与配对阶段变化后广播派生属性
    void notify_output_state();

    /// @brief 按当前生效链路广播一次强度回执（蓝牙在线取蓝牙，否则取中转记录值）
    void emit_authoritative_strength();

    /// @brief 事件波形状态机的一帧推进（解析帧、下发、恢复）
    /// @param index 通道索引（0=A，1=B）
    /// @param wave_name 本帧要播放的事件波形名（空串表示本帧无事件波形）
    void tick_event_wave(int index, const QString& wave_name);

    /// @brief 按发送协议解析事件波形帧（缺帧返回空）
    /// @param wave_name 事件波形名
    /// @return 帧列表，缺帧时为空
    QStringList event_wave_frames(const QString& wave_name) const;

    /// @brief 下发事件波形并进入播放状态（蓝牙优先，否则内置中转按帧数折算秒数）
    /// @param index 通道索引（0=A，1=B）
    /// @param wave_name 事件波形名
    /// @param frames 波形帧
    void start_event_wave(int index, const QString& wave_name, const QStringList& frames);

    /// @brief 结束事件波形并恢复接管前的规则波形
    /// @param index 通道索引（0=A，1=B）
    void restore_event_wave(int index);

    /// @brief 中止事件波形并清空该通道的波形状态（通道关闭 / 设备断开）
    /// @param index 通道索引（0=A，1=B）
    void abort_event_wave(int index);

    /// @brief 规则侧波形剩余时长
    /// @param index 通道索引（0=A，1=B）
    /// @return 剩余秒数；未开始（事件波形期间暂存）返回完整时长，已结束返回 0
    int rule_wave_remaining(int index) const;

    /// @brief 波形停止定时器
    /// @param index 通道索引（0=A，1=B）
    /// @return 定时器指针，未创建时为空
    QTimer* wave_stop_timer(int index) const;

    /// @brief 取走该通道自上次调用以来设备写入的波形帧数
    /// @param index 通道索引（0=A，1=B）
    /// @return 写入帧数；无蓝牙回执时按每帧一次返回 1
    int take_event_wave_writes(int index);

    // 端点
    /// @brief 设备地址对应的端点标识
    /// @param address 设备地址（蓝牙 MAC）
    /// @return "ble:" + 归一化 MAC
    std::string endpoint_for_address(const QString& address) const;

    /// @brief 通道当前应下发的端点标识
    /// @param index 通道索引（0=A，1=B）
    /// @return 端点标识；该通道没有可用目标时为空
    std::string endpoint_for_channel(int index) const;

    /// @brief 端点连接：该端点各通道归零，重新从 0 斜坡
    /// @param endpoint 已连接的端点标识
    void on_endpoint_connected(const std::string& endpoint);

    /// @brief 端点断开：删除该端点各通道的策略状态
    /// @param endpoint 已断开的端点标识
    void on_endpoint_disconnected(const std::string& endpoint);

    /// @brief 当前在线端点列表
    /// @return 端点标识列表（蓝牙在线设备 + 有客户端的中转）
    std::vector<std::string> active_endpoints() const;

    // 安全策略
    /// @brief 重新加载安全策略配置（app.channels.<A|B>.ramp.*）
    void reload_safety_config();

    /// @brief 推进一个 tick：算出各端点的应下发值并下发
    void tick_output_safety();

    /// @brief 把通道目标路由到指定端点，并摘掉该通道的其它端点
    /// @param index 通道索引（0=A，1=B）
    /// @param endpoint 目标端点标识；为空时只摘除其它端点、不设新目标
    /// @param target 目标值，同时写入通道级目标缓存
    void route_channel_target(int index, const std::string& endpoint, int target);

    /// @brief 按端点标识下发一次强度
    /// @param endpoint 端点标识
    /// @param channel 通道号（1=A，2=B）
    /// @param value 强度值
    void dispatch_channel_value(const std::string& endpoint, int channel, int value);

    DglabRelayServer* relay_ = nullptr;
    QrImageProvider* qr_provider_ = nullptr;
    QList<IOutputDevice*> outputs_;      ///< 注入的蓝牙输出设备（郊狼 / 负鼠可同时接入；设备销毁时自动移出）
    QTimer* ble_wave_timer_a_ = nullptr; ///< A 通道蓝牙波形停止定时器
    QTimer* ble_wave_timer_b_ = nullptr; ///< B 通道蓝牙波形停止定时器
    IpSelector* ip_selector_ = nullptr;  ///< 局域网地址选择器（黑/白名单与手动选中地址）
    QString ip_ = QStringLiteral("127.0.0.1");
    int port_ = 9999;
    QString pairing_url_;      ///< 二维码载荷（官方格式，含前缀与 DGLAB-SOCKET 标签）
    QString pairing_url_text_; ///< 界面展示的友好文本（裸 V3 服务地址）
    int qr_revision_ = 0;
    bool connected_ = false;
    bool connecting_ = false;
    QString last_error_;                                 ///< 最近一次错误文案
    int relay_strength_a_ = 0;                           ///< 中转回执记录的 A 通道强度（蓝牙离线时作为展示来源）
    int relay_strength_b_ = 0;                           ///< 中转回执记录的 B 通道强度
    int relay_limit_a_ = 0;                              ///< 中转回执记录的 A 通道上限
    int relay_limit_b_ = 0;                              ///< 中转回执记录的 B 通道上限
    int cached_limit_a_ = -1;                            ///< 上次广播的 A 通道上限
    int cached_limit_b_ = -1;                            ///< 上次广播的 B 通道上限
    bool reload_pending_ = false;                        ///< 是否有一次已排队的配置重载待执行（合并连续 all 派发）
    QHash<const IOutputDevice*, int> connection_order_;  ///< 设备实例 → 连接顺序序号
    int connection_seq_ = 0;                             ///< 连接顺序发号器
    const IOutputDevice* last_default_output_ = nullptr; ///< 上次评选出的默认设备（用于判定链路切换）
    bool strength_from_ble_ = false;                     ///< 当前强度回执来源是否为蓝牙直连
    ChannelOutputState channel_output_[2];               ///< A/B 通道输出合并状态（0=A，1=B）
    EventWaveState event_wave_[2];                       ///< A/B 通道事件波形播放状态（0=A，1=B）
    RuleWaveState rule_wave_[2];                         ///< A/B 通道规则侧波形状态（0=A，1=B）
    QString last_refused_wave_[2];                       ///< 最近一次缺帧拒绝的波形名（0=A，1=B，避免重复提示）
    int event_wave_writes_[2] = {0, 0};                  ///< 蓝牙 B0 写入计数（0=A，1=B，事件波形播完的判据）
    OutputSafetyPolicy safety_;
    QTimer safety_timer_;
    QElapsedTimer safety_clock_;
    std::map<std::pair<std::string, int>, int> last_target_;     ///< 端点×通道 → 合并钳制后的目标
    std::map<std::pair<std::string, int>, int> last_dispatched_; ///< 已下发值
    int channel_target_[2] = {0, 0};                             ///< 通道级目标缓存
    int last_channel_drive_[2] = {0, 0};                         ///< 上次广播的通道驱动值（0=A，1=B，去重用）
    QSet<IOutputDevice*> connected_outputs_;                     ///< 已登记端点的蓝牙设备
    QHash<IOutputDevice*, std::string> endpoint_of_;             ///< 设备 → endpoint 字符串
    bool ws_endpoint_active_ = false;                            ///< ws 聚合端点是否在线

signals:
    /// @brief 中转服务连接状态变化
    void connectedChanged();

    /// @brief 启动中转服务的连接中状态变化
    void connectingChanged();

    /// @brief 局域网地址或端口变化
    void endpointChanged();

    /// @brief 二维码载荷或展示文本变化
    void qrUrlChanged();

    /// @brief 配对状态或已接入设备列表变化
    void pairingChanged();

    /// @brief APP 在线客户端数变化
    void appClientCountChanged();

    /// @brief 强度回执
    /// @param aStrength A 通道强度
    /// @param bStrength B 通道强度
    /// @param aLimit A 通道上限
    /// @param bLimit B 通道上限
    void strengthFeedback(int aStrength, int bStrength, int aLimit, int bLimit);

    /// @brief 波形下发状态或帧序号变化
    void waveOutputChanged();

    /// @brief 设备按键回执
    /// @param channel 通道（1=A，2=B）
    /// @param button 按键编号
    void deviceFeedback(int channel, int button);

    /// @brief 发生错误
    /// @param message 错误文案
    void errorOccurred(const QString& message);

    /// @brief 状态提示
    /// @param message 提示内容
    void statusMessage(const QString& message);

    /// @brief 最近一次错误文案变化
    void lastErrorChanged();

    /// @brief 输出可用性变化
    void outputReadyChanged();

    /// @brief 配对阶段变化
    void pairingStageChanged();

    /// @brief 默认设备或在线输出设备列表变化
    void defaultDeviceChanged();

    /// @brief 在线输出设备列表变化
    void outputDevicesChanged();

    /// @brief 通道上下限配置变化
    void limitsChanged();

    /// @brief 通道驱动值变化（规则 / 事件 / 通道上限变化）
    /// @param aValue A 通道驱动值
    /// @param bValue B 通道驱动值
    void channelDriveChanged(int aValue, int bValue);

    /// @brief 实验性设备首次连接成功的一次性提示文案
    /// @param message 提示文案
    void experimentalDeviceNotice(const QString& message);
};
