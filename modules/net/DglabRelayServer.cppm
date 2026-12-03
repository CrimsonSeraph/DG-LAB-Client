// Copyright (c) 2026 CrimsonSeraph(ltyy.leoyu@gmail.com)
// SPDX-License-Identifier: GPL-3.0-only

// DglabRelayServer 分区的接口单元，只放声明；实现单元见 src/net/DglabRelayServer.cpp

module;

#include "net/DglabNetHeaders.hpp"

export module Dglab.Net:DglabRelayServer;

// DglabRelayServer - 应用内 DG-LAB WebSocket 中转服务（V3 / V4）
export class DglabRelayServer : public QObject {
    Q_OBJECT

public:
    /// @brief 构造中继服务（未启动状态）
    /// @param parent 父对象
    explicit DglabRelayServer(QObject* parent = nullptr);
    ~DglabRelayServer() override;

    /// @brief 启动 V3 / V4 监听（端口取自配置）
    /// @return 启动成功返回 true
    bool start();

    /// @brief 停止监听并断开全部连接
    void stop();
    /// @brief 是否正在监听
    /// @return 监听中返回 true
    bool running() const { return running_; }

    /// @brief 在线 WebSocket 客户端数（V3 控制端 + V4 被控方）
    /// @return 客户端数
    qsizetype client_count() const { return v3_connections_.size() + v4_connections_.size(); }

    /// @brief 终端 ID（V3 配对用）
    /// @return 终端 ID
    QString controller_id() const { return controller_id_; }
    /// @brief V3 控制端口
    /// @return 端口号
    int v3_port() const { return v3_port_; }
    /// @brief V4 被控端口
    /// @return 端口号
    int v4_port() const { return v4_port_; }
    /// @brief 是否有 V3 控制端已绑定
    /// @return 已绑定返回 true
    bool v3_paired() const;
    /// @brief 是否有 V4 被控方已接入
    /// @return 已接入返回 true
    bool v4_attached() const;
    /// @brief V3 配对链接
    /// @param ip 本机地址
    /// @return 配对链接
    QString v3_pairing_url(const QString& ip) const;

    /// @brief V4 配对链接（V4 端口仍在监听，但不进入二维码）
    /// @param ip 本机地址
    /// @return 配对链接
    QString v4_pairing_url(const QString& ip) const;

    /// @brief 二维码载荷：官网下载地址 + DGLAB-SOCKET 标签 + V3 服务地址与终端 ID
    /// @param ip 本机地址
    /// @return 二维码载荷
    QString pairing_url(const QString& ip) const;

    /// @brief 界面展示用的友好文本（裸 V3 服务地址，不含二维码前缀）
    /// @param ip 本机地址
    /// @return 展示文本
    QString pairing_url_display(const QString& ip) const;

    /// @brief 目标强度（mode: 0 减 / 1 增 / 2 设为；V3 语义）
    /// @param channel 通道（1=A，2=B）
    /// @param mode 指令类型（0 减 / 1 增 / 2 设为）
    /// @param value 目标强度值
    void send_strength(int channel, int mode, int value);

    /// @brief 清除通道波形队列
    /// @param channel 通道（1=A，2=B）
    void send_clear(int channel);

    /// @brief 发送波形（V3 帧列表 + 持续秒数）
    /// @param channel 通道（1=A，2=B）
    /// @param frames 波形帧序列
    /// @param duration_sec 持续秒数
    void send_pulse(int channel, const QStringList& frames, int duration_sec);

    /// @brief V4 已接入被控方的设备列表
    /// @return 设备列表
    QVariantList v4_devices() const;

signals:
    /// @brief 监听状态变化时发出
    void runningChanged();
    /// @brief 在线客户端数变化时发出
    void clientCountChanged();
    /// @brief 配对状态变化时发出
    void pairingChanged();
    /// @brief 强度回执上报
    /// @param aStrength A 通道强度
    /// @param bStrength B 通道强度
    /// @param aLimit A 通道上限
    /// @param bLimit B 通道上限
    void strengthFeedback(int aStrength, int bStrength, int aLimit, int bLimit);
    /// @brief 设备回执上报
    /// @param channel 通道（1=A，2=B）
    /// @param button 按键值
    void deviceFeedback(int channel, int button);
    /// @brief 状态提示
    /// @param message 提示文案
    void statusMessage(const QString& message);
    /// @brief 出错时发出
    /// @param message 错误文案
    void errorOccurred(const QString& message);
    /// @brief V4 设备列表变化时发出
    void devicesChanged();

private:
    struct V3Connection {
        QWebSocket* ws = nullptr;
        QString id;
        bool bound = false;
    };
    struct V4Device {
        QString slot_id;
        QString name;
        QString type;
    };
    struct V4Connection {
        QWebSocket* ws = nullptr;
        QString id;
        QList<V4Device> devices;
    };

    /// @brief 处理 V3 新连接
    void on_v3_connection();
    /// @brief 处理 V3 客户端消息
    /// @param ws 来源连接
    /// @param text 消息文本
    void on_v3_message(QWebSocket* ws, const QString& text);
    /// @brief 处理 V4 新连接
    void on_v4_connection();
    /// @brief 处理 V4 客户端消息
    /// @param ws 来源连接
    /// @param text 消息文本
    void on_v4_message(QWebSocket* ws, const QString& text);
    /// @brief 处理 V3 绑定请求
    /// @param ws 来源连接
    /// @param message 请求 JSON
    void handle_v3_bind(QWebSocket* ws, const QJsonObject& message);
    /// @brief 处理 V3 回执消息
    /// @param message 回执 JSON
    void handle_v3_feedback(const QJsonObject& message);
    /// @brief 处理 V4 事件消息
    /// @param data 事件 JSON
    void handle_v4_event(const QJsonObject& data);
    /// @brief 取已绑定的 V3 连接
    /// @return 连接；未绑定时为空
    QWebSocket* paired_v3_socket() const;
    /// @brief 取首个 V4 连接
    /// @return 连接；无连接时为空
    V4Connection* first_v4_connection();
    /// @brief 取首个 V4 连接（只读）
    /// @return 连接；无连接时为空
    const V4Connection* first_v4_connection() const;
    /// @brief 向 V3 客户端发送内层消息
    /// @param inner_message 内层消息文本
    void send_v3_msg(const QString& inner_message);
    /// @brief 向 V3 客户端下发一帧波形
    /// @param channel 通道（1=A，2=B）
    /// @param frames 波形帧序列
    void send_v3_pulse_frame(int channel, const QStringList& frames);
    /// @brief 向 V4 被控方发送请求
    /// @param method 方法名
    /// @param data 请求 JSON
    /// @return 成功返回 true
    bool send_v4_request(const QString& method, const QJsonObject& data);
    /// @brief 停止通道脉冲下发
    /// @param channel 通道（1=A，2=B）
    void stop_pulse(int channel);

    QWebSocketServer* v3_server_ = nullptr;
    QWebSocketServer* v4_server_ = nullptr;
    QList<V3Connection> v3_connections_;
    QList<V4Connection> v4_connections_;
    QString controller_id_;
    QString v3_target_id_;
    int v3_port_ = 9999;
    int v4_port_ = 9998;
    bool running_ = false;
    QTimer* heartbeat_timer_ = nullptr;
    std::unique_ptr<QTimer> pulse_timer_a_;
    std::unique_ptr<QTimer> pulse_timer_b_;
    QStringList pulse_frames_a_;
    QStringList pulse_frames_b_;
    int pulse_repeat_a_ = 0;
    int pulse_repeat_b_ = 0;
};
