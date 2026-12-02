// Copyright (c) 2026 CrimsonSeraph(ltyy.leoyu@gmail.com)
// SPDX-License-Identifier: GPL-3.0-only

// BleDeviceManager 分区的接口单元，含同分区的 CoyoteBleController / CoyoteBleDevice 声明
// 实现单元见 src/ble/BleDeviceManager.cpp

module;

#include "ble/DglabBleHeaders.hpp"

export module Dglab.Ble:BleDeviceManager;

import :IOutputDevice;
// 接口里不出现控制器类型：watch_* 的参数是 QObject*，实现单元再 qobject_cast 还原
// CoyoteBleController / CoyoteBleDevice 的声明在本单元末尾，同分区不需要额外 import


// 链路登记与默认设备评选：扫描入口（CoyoteBleController）只负责发现设备与型号识别，
// BleDeviceManager 按 MAC 建立、登记与销毁驱动实例，并给出「当前已连接设备」快照
// 每台设备各自持有连接状态、电量、强度回执与波形进度，断开一台不影响其它台

/// @brief 设备类型的默认设备优先级（数值越小越优先）：郊狼 > 负鼠 > 其它
/// @param type 设备类型标识（coyote / opossum / unknown）
/// @return 优先级（0 郊狼 / 1 负鼠 / 2 其它）
export inline int device_type_priority(const QString& type) {
    if (type == QStringLiteral("coyote")) {
        return 0;
    }
    if (type == QStringLiteral("opossum")) {
        return 1;
    }
    return 2;
}

/// @brief 默认设备评选候选（地址、类型标识、连接序号）
export struct DefaultDeviceCandidate {
    QString address;                             ///< 设备 MAC
    QString type;                                ///< 类型标识（coyote / opossum / unknown）
    int order = std::numeric_limits<int>::max(); ///< 连接序号（越小越早，未登记按最大）
};

/// @brief 按「用户覆盖 → 郊狼 > 负鼠 > 其它 → 同类型先连接者」选出默认设备
/// @param candidates 在线候选（顺序无关）
/// @param configured 用户覆盖的设备 MAC（空串表示自动评选）
/// @return 候选下标；候选为空返回 -1，覆盖值不在候选内时回到自动评选
export inline int pick_default_device(const QList<DefaultDeviceCandidate>& candidates, const QString& configured) {
    if (candidates.isEmpty()) {
        return -1;
    }
    const QString target = configured.trimmed();
    if (!target.isEmpty()) {
        for (int index = 0; index < candidates.size(); ++index) {
            if (candidates.at(index).address.compare(target, Qt::CaseInsensitive) == 0) {
                return index;
            }
        }
    }
    int best = 0;
    for (int index = 1; index < candidates.size(); ++index) {
        const int priority = device_type_priority(candidates.at(index).type);
        const int best_priority = device_type_priority(candidates.at(best).type);
        if (priority < best_priority) {
            best = index;
        }
        else if (priority == best_priority && candidates.at(index).order < candidates.at(best).order) {
            best = index;
        }
    }
    return best;
}

// LinkRegistry - MAC → 链路实例登记表（按 MAC 去重、记录连接先后，断开一台只移除该 MAC）
export class LinkRegistry {
public:
    /// @brief MAC 归一（去空白、转大写；空串表示未识别）
    static QString normalize(const QString& mac) {
        return mac.trimmed().toUpper();
    }

    /// @brief 该 MAC 是否已登记
    bool contains(const QString& mac) const {
        return links_.contains(normalize(mac));
    }

    /// @brief 按 MAC 取设备（未登记返回 nullptr）
    IOutputDevice* find(const QString& mac) const {
        return links_.value(normalize(mac), nullptr);
    }

    /// @brief 登记设备并分配连接序号（同一 MAC 已登记时返回原实例，序号不变）
    /// @param device 驱动实例（地址取自 device->device_address()）
    /// @return 登记后的实例；地址为空或实例为空时返回 nullptr
    IOutputDevice* add(IOutputDevice* device) {
        if (device == nullptr) {
            return nullptr;
        }
        const QString key = normalize(device->device_address());
        if (key.isEmpty()) {
            return nullptr;
        }
        if (IOutputDevice* existing = links_.value(key, nullptr); existing != nullptr) {
            return existing;
        }
        links_.insert(key, device);
        order_.insert(key, ++counter_);
        sequence_.append(key);
        return device;
    }

    /// @brief 移除该 MAC 的登记（只影响该 MAC，其它设备与序号保持原样）
    /// @param mac 设备 MAC
    /// @return 该 MAC 原本已登记返回 true
    bool remove(const QString& mac) {
        const QString key = normalize(mac);
        if (links_.remove(key) == 0) {
            return false;
        }
        order_.remove(key);
        sequence_.removeAll(key);
        return true;
    }

    /// @brief 已登记设备数量
    qsizetype count() const {
        return links_.size();
    }

    /// @brief 已登记设备列表（按连接先后）
    QList<IOutputDevice*> all() const {
        QList<IOutputDevice*> list;
        for (const QString& key : sequence_) {
            if (IOutputDevice* device = links_.value(key, nullptr); device != nullptr) {
                list.append(device);
            }
        }
        return list;
    }

    /// @brief 已登记设备的 MAC 列表（按连接先后）
    QStringList addresses() const {
        return sequence_;
    }

    /// @brief 连接序号（同类型多台时先连接者优先；未登记返回 INT_MAX）
    /// @param mac 设备 MAC
    int order_of(const QString& mac) const {
        return order_.value(normalize(mac), std::numeric_limits<int>::max());
    }

    /// @brief 已连接设备的只读快照（MAC / 型号 / 类型 / 电量 / 连接序号）
    QVariantList snapshot() const {
        QVariantList list;
        for (const QString& key : sequence_) {
            IOutputDevice* device = links_.value(key, nullptr);
            if (device == nullptr || !device->connected()) {
                continue;
            }
            QVariantMap item;
            item.insert(QStringLiteral("address"), key);
            item.insert(QStringLiteral("label"), device->device_label());
            item.insert(QStringLiteral("model"), device->device_model());
            item.insert(QStringLiteral("type"), device->device_type());
            item.insert(QStringLiteral("battery"), device->battery());
            item.insert(QStringLiteral("order"), order_.value(key, 0));
            list.append(item);
        }
        return list;
    }

    /// @brief 清空登记表（不销毁实例，实例生命周期归调用方）
    void clear() {
        links_.clear();
        order_.clear();
        sequence_.clear();
        counter_ = 0;
    }

private:
    QHash<QString, IOutputDevice*> links_; ///< MAC → 驱动实例
    QHash<QString, int> order_;            ///< MAC → 连接序号
    QStringList sequence_;                 ///< 登记顺序（按 MAC，用于「先连接者优先」）
    int counter_ = 0;                      ///< 连接序号发号器
};

/// @brief 链路请求（扫描入口按型号识别结果向管理器申请驱动实例）
export struct BleLinkRequest {
    QString type;  ///< 型号标识（coyote / opossum / pawprint / civet）
    QString model; ///< 型号段（如 47L121）
    QString label; ///< 型号显示名（如 郊狼 V3）
};

/// @brief 输入设备实例（爪印 / 灵猫）：驱动 + 实例数值模块名，以 MAC 为键登记
/// @note 指针由 BleDeviceManager 持有，inputLinkDestroyed 之后即失效，订阅方不得留存
export struct InputLink {
    QString address;           ///< 设备 MAC（归一为大写）
    QString type;              ///< 型号标识（pawprint / civet）
    QString model;             ///< 型号段（如 47L120）
    QString label;             ///< 型号显示名（如 爪印）
    QString module_name;       ///< 实例数值模块名（如 paw_430C，同时是内置事件声明的模块标识）
    QString display_name;      ///< 实例显示名（如 爪印 430C）
    QString status_text;       ///< 最近一次状态文案（驱动各自维护）
    int battery = -1;          ///< 电量百分比（-1 未知）
    bool connected = false;    ///< 驱动是否已连上设备
    QObject* driver = nullptr; ///< 驱动实例（PawPrintsBleController / CivetBleController）
};

// InputModuleNames - 输入设备实例模块名分配表（同型号按 MAC 后四位取名，后四位重复时追加序号）
export class InputModuleNames {
public:
    /// @brief MAC 后四位（去掉分隔符，取末尾 4 个十六进制字符并转大写；不足 4 位按实际长度）
    static QString mac_suffix(const QString& mac) {
        QString compact;
        for (const QChar ch : mac) {
            if (ch.isLetterOrNumber()) {
                compact.append(ch.toUpper());
            }
        }
        return compact.right(4);
    }

    /// @brief 不带冲突处理的基础模块名：<prefix>_<后四位>（MAC 无可用字符时退回 prefix）
    static QString base_name(const QString& prefix, const QString& mac) {
        const QString suffix = mac_suffix(mac);
        return suffix.isEmpty() ? prefix : prefix + QLatin1Char('_') + suffix;
    }

    /// @brief 实例显示名：<型号显示名> <后四位>（如「爪印 430C」）
    static QString display_name(const QString& label, const QString& mac) {
        const QString suffix = mac_suffix(mac);
        if (suffix.isEmpty()) {
            return label;
        }
        return label.isEmpty() ? suffix : label + QLatin1Char(' ') + suffix;
    }

    /// @brief 分配唯一模块名（同后四位冲突时依次追加 _2、_3…）
    /// @param prefix 型号前缀（paw / civet）
    /// @param mac 设备 MAC
    /// @param ordinal 输出：本次分配用的序号（1 表示未冲突；调用方据此记录消歧日志）
    /// @return 已占用的模块名
    QString acquire(const QString& prefix, const QString& mac, int* ordinal = nullptr) {
        const QString base = base_name(prefix, mac);
        QString name = base;
        int sequence = 1;
        while (names_.contains(name)) {
            ++sequence;
            name = base + QLatin1Char('_') + QString::number(sequence);
        }
        names_.append(name);
        if (ordinal != nullptr) {
            *ordinal = sequence;
        }
        return name;
    }

    /// @brief 释放该模块名（断开时调用，名字可被后续实例复用）
    /// @param module_name 已分配的模块名
    void release(const QString& module_name) {
        names_.removeAll(module_name);
    }

    /// @brief 当前已分配的模块名数量
    qsizetype count() const { return names_.size(); }

private:
    QStringList names_; ///< 已分配的模块名（防同名后四位互相覆盖）
};

// BleDeviceManager - 输出设备链路管理器（扫描之外的链路生命周期唯一归属）
// 职责：按识别出的型号 new 出对应驱动（郊狼 / 负鼠），以 MAC 为键登记；断开时销毁并注销
// 没有任何互斥：多台设备可同时在线，各自的连接状态与电量互不覆盖
export class BleDeviceManager : public QObject {
    Q_OBJECT

public:
    explicit BleDeviceManager(QObject* parent = nullptr);
    ~BleDeviceManager() override;

    /// @brief 按型号为扫描到的设备建立链路实例并开始连接（型号未知或无驱动时拒绝）
    /// @param info 扫描结果（含地址与名称）
    /// @param request 型号识别结果
    /// @param error 输出：拒绝原因（成功时清空；可为空）
    /// @return 新建并登记的驱动实例；该 MAC 已登记或型号无驱动时返回 nullptr
    IOutputDevice* open_link(const QBluetoothDeviceInfo& info, const BleLinkRequest& request, QString* error = nullptr);

    /// @brief 断开并销毁指定 MAC 的链路实例（其它设备不受影响）
    /// @param mac 设备 MAC
    void close_link(const QString& mac);

    /// @brief 断开并销毁全部链路实例（应用退出）
    void close_all();

    /// @brief 按 MAC 取已登记链路（未登记时为空）
    /// @param mac 设备 MAC
    IOutputDevice* link_for(const QString& mac) const { return registry_.find(mac); }

    /// @brief 已登记链路数量
    qsizetype link_count() const { return registry_.count(); }

    /// @brief 已登记设备的 MAC 列表（按连接先后）
    QStringList link_addresses() const { return registry_.addresses(); }

    /// @brief 已连接设备的只读快照（MAC / 型号 / 电量 / 连接序号）
    QVariantList connected_links() const { return registry_.snapshot(); }

    /// @brief 连接序号（同类型多台时先连接者优先；未登记返回 INT_MAX）
    /// @param mac 设备 MAC
    int connection_order(const QString& mac) const { return registry_.order_of(mac); }

    /// @brief 链路状态文案（驱动各自维护，按 MAC 取；未登记为空）
    /// @param mac 设备 MAC
    QString status_text(const QString& mac) const { return status_text_.value(LinkRegistry::normalize(mac)); }

    /// @brief 该链路屏幕强度同步是否可用（郊狼恒为 true，负鼠按驱动回执）
    /// @param mac 设备 MAC
    bool screen_sync_available(const QString& mac) const {
        return screen_sync_.value(LinkRegistry::normalize(mac), true);
    }

    /// @brief 按型号为输入设备（爪印 / 灵猫）建立实例并按 MAC 登记（同型号可多台并存）
    /// @param info 扫描结果（含地址与名称）
    /// @param request 型号识别结果（type 为 pawprint / civet）
    /// @param error 输出：拒绝原因（成功时清空；可为空）
    /// @return 新建并登记的输入设备实例；该 MAC 已连接或型号无驱动时返回 nullptr
    InputLink* open_input_link(const QBluetoothDeviceInfo& info, const BleLinkRequest& request,
        QString* error = nullptr);

    /// @brief 断开并销毁指定 MAC 的输入设备实例（注销数值模块与内置声明由订阅方在 inputLinkDestroyed 里完成）
    /// @param mac 设备 MAC
    void close_input_link(const QString& mac);

    /// @brief 断开并销毁全部输入设备实例（应用退出）
    void close_all_input_links();

    /// @brief 按 MAC 取已登记的输入设备实例（未登记时为空）
    /// @param mac 设备 MAC
    InputLink* input_link_for(const QString& mac) const {
        return input_links_.value(LinkRegistry::normalize(mac), nullptr);
    }

    /// @brief 已登记输入设备的 MAC 列表（顺序不保证）
    QStringList input_link_addresses() const { return input_links_.keys(); }

signals:
    /// @brief 新建并登记了一台设备的链路实例（订阅方在此接入设备信号）
    /// @param device 新实例
    void linkCreated(IOutputDevice* device);

    /// @brief 一台设备的链路实例已注销（随后销毁）
    /// @param device 即将销毁的实例
    void linkDestroyed(IOutputDevice* device);

    /// @brief 一台设备的状态文案发生变化（快照读取方据此刷新状态）
    /// @param device 状态变化的实例
    void linkStatusChanged(IOutputDevice* device);

    /// @brief 新建并登记了一台输入设备实例（订阅方在此解析模块名并注册数值桥接）
    /// @param link 新实例
    void inputLinkCreated(InputLink* link);

    /// @brief 一台输入设备实例已注销（订阅方在此注销数值模块与内置事件声明，随后实例销毁）
    /// @param link 即将销毁的实例
    void inputLinkDestroyed(InputLink* link);

    /// @brief 输入设备首次连上（实验性提示等一次性动作在此触发）
    /// @param link 状态变化的实例
    void inputLinkConnected(InputLink* link);

    /// @brief 输入设备状态文案或电量变化（快照读取方据此刷新状态）
    /// @param link 状态变化的实例
    void inputLinkStatusChanged(InputLink* link);

private:
    /// @brief 订阅链路的掉线清理（设备自行断开时注销并销毁该 MAC 的实例）
    /// @param device 驱动实例
    /// @param mac 设备 MAC
    void watch_link(IOutputDevice* device, const QString& mac);

    /// @brief 订阅郊狼实例的状态文案信号
    /// @param device 郊狼实例（CoyoteBleDevice，按 QObject 传入以避免接口依赖控制器分区）
    /// @param mac 设备 MAC
    void watch_coyote(QObject* device, const QString& mac);

    /// @brief 订阅负鼠实例的状态文案与屏幕同步信号
    /// @param device 负鼠实例（OpossumBleController，按 QObject 传入）
    /// @param mac 设备 MAC
    void watch_opossum(QObject* device, const QString& mac);

    /// @brief 订阅输入设备实例的状态变化（掉线时注销并销毁该 MAC 的实例）
    /// @param mac 设备 MAC
    void sync_input_link_state(const QString& mac);

    /// @brief 刷新输入设备实例的状态文案与电量并广播
    /// @param mac 设备 MAC
    void sync_input_link_status(const QString& mac);

    LinkRegistry registry_;                  ///< MAC 登记表（输出设备）
    QHash<QString, QString> status_text_;    ///< MAC → 最近一次状态文案
    QHash<QString, bool> screen_sync_;       ///< MAC → 屏幕强度同步是否可用
    QHash<QString, InputLink*> input_links_; ///< MAC → 输入设备实例（爪印 / 灵猫）
    InputModuleNames input_names_;           ///< 输入设备实例模块名分配表
};

// CoyoteBleController - 蓝牙扫描入口与默认设备的只读快照（QML 上下文属性 ble）
// 扫描是唯一入口：按 MAC 去重、按「MAC 记忆 → 蓝牙名」识别型号，再交给 BleDeviceManager 建实例
// 本类不持有设备状态：连接状态、电量、强度与波形都按设备从链路取，界面读到的是
// 默认设备（用户覆盖 → 郊狼 > 负鼠 → 先连接者）的一份只读快照，多台设备不会互相覆盖
// 输入设备（爪印 / 灵猫）同样按 MAC 由 BleDeviceManager 按需实例化，本类只做入口与只读快照
export class CoyoteBleController : public QObject {
    Q_OBJECT
    Q_PROPERTY(bool scanning READ scanning NOTIFY stateChanged)
    Q_PROPERTY(bool connected READ connected NOTIFY stateChanged)
    Q_PROPERTY(QString deviceName READ device_name NOTIFY stateChanged)
    Q_PROPERTY(int battery READ battery NOTIFY batteryChanged)
    Q_PROPERTY(int strengthA READ strength_a NOTIFY strengthChanged)
    Q_PROPERTY(int strengthB READ strength_b NOTIFY strengthChanged)
    Q_PROPERTY(bool screenSyncAvailable READ screen_sync_available NOTIFY stateChanged)
    Q_PROPERTY(bool pawConnected READ paw_connected NOTIFY stateChanged)
    Q_PROPERTY(QVariantList devices READ devices NOTIFY devicesChanged)
    Q_PROPERTY(QVariantList connectedLinks READ connected_links NOTIFY connectedLinksChanged)
    Q_PROPERTY(int connectedLinkCount READ connected_link_count NOTIFY connectedLinksChanged)
    Q_PROPERTY(QString status READ status NOTIFY statusChanged)
    Q_PROPERTY(QString deviceAddress READ device_address NOTIFY stateChanged)
    Q_PROPERTY(QString deviceModel READ device_model NOTIFY stateChanged)

public:
    using SupportState = IOutputDevice::SupportState;

    /// @brief 蓝牙名前缀识别结果（47L1xxxx 的型号段）
    struct DeviceProfile {
        QString model;                                  ///< 型号段（如 47L127）
        QString label;                                  ///< 型号显示名（如 负鼠）
        bool supported = false;                         ///< 本版是否可连接（驱动已实现，含实验性驱动）
        bool output = true;                             ///< 是否具备输出能力（纯输入设备不参与默认设备评选）
        QString type = QStringLiteral("unknown");       ///< 类型标识（默认设备评选用）
        SupportState state = SupportState::Unsupported; ///< 驱动支持程度（三态）
        QString hint;                                   ///< 型号特定的行内提示（空表示按三态生成）
    };

    explicit CoyoteBleController(QObject* parent = nullptr);
    ~CoyoteBleController() override;

    void initialize();

    /// @brief 注入链路管理器：扫描入口向它申请驱动实例（不接管其生命周期）
    /// @param manager 链路管理器，可为空
    void attach_link_manager(QObject* manager);

    /// @brief 按蓝牙名前缀识别设备型号
    /// @param name 蓝牙名
    /// @return 识别结果；未登记的 47L1 前缀与非 47L1 前缀都返回不支持
    static DeviceProfile identify(const QString& name);

    /// @brief 按型号识别设备：MAC 记忆的型号优先，其次蓝牙名前缀
    /// @param name 蓝牙名
    /// @param remembered_model 该 MAC 记忆的型号标识（coyote / pawprint / civet / opossum，空串表示无记忆）
    /// @return 识别结果；记忆命中优先于名称，两者都未命中时未登记的 47L1 与非 47L1 前缀均返回不支持
    static DeviceProfile identify(const QString& name, const QString& remembered_model);

    /// @brief 按连接后通知帧的首字节反推型号
    /// @param head 通知帧首字节
    /// @return 型号标识；0xD0（爪印与灵猫歧义）与无映射的首字节返回空串
    static QString model_from_frame_head(quint8 head);

    /// @brief 读取该 MAC 记忆的型号标识（app.devices.<MAC>.model）
    /// @param mac 设备 MAC
    /// @return 型号标识；无记忆返回空串
    static QString remembered_model(const QString& mac);

    /// @brief 记忆该 MAC 的型号标识，与已存值不同才写盘
    /// @param mac 设备 MAC
    /// @param model 型号标识
    static void remember_model(const QString& mac, const QString& model);

    bool scanning() const { return scanning_; }
    /// @brief 默认设备是否在线（多台时只看评选出的那一台）
    bool connected() const;
    /// @brief 默认设备显示名（型号名优先，其次 MAC）
    QString device_name() const;
    int battery() const;
    int strength_a() const;
    int strength_b() const;
    QString device_address() const;
    QString device_model() const;
    /// @brief 界面状态文案（默认设备优先，其次已连接的输入设备，最后是扫描入口自身）
    QString status() const;
    /// @brief 屏幕强度同步（B2）是否可用（默认设备为负鼠时按驱动回执，其它情况视为可用）
    bool screen_sync_available() const;
    /// @brief 是否有任意一台爪印（纯输入设备）在线
    bool paw_connected() const;
    /// @brief 是否有任意一台灵猫（纯输入设备）在线
    bool civet_connected() const;
    QVariantList devices() const { return devices_; }
    /// @brief 当前已连接设备快照（MAC / 型号 / 电量 / 连接序号 / 实例模块名），供设备管理页与下层只读使用
    /// @note 输出链路在前（顺序即默认设备评选顺序），已连上的输入设备追加在后
    QVariantList connected_links() const;
    /// @brief 当前已连接的蓝牙链路数（输出链路与输入设备各自累加，多台同时在线时逐台计入）
    int connected_link_count() const;

    Q_INVOKABLE void startScan();
    /// @brief 连接指定 MAC 的设备（按型号向链路管理器申请实例；型号无驱动时拒绝并给原因）
    /// @param address 设备蓝牙 MAC
    Q_INVOKABLE void connectDevice(const QString& address);
    /// @brief 断开当前链路（默认输出设备；没有输出设备时断开输入设备）
    Q_INVOKABLE void disconnectDevice();
    /// @brief 按 MAC 断开链路（其它设备不受影响，未连接时只刷新状态文案）
    /// @param address 设备蓝牙 MAC
    Q_INVOKABLE void disconnectDeviceByAddress(const QString& address);

    /// @brief 该 MAC 当前是否已有链路（输出链路实例或已连上的输入设备实例）
    /// @param address 设备蓝牙 MAC
    bool has_link(const QString& address) const;

    /// @brief 强度指令（channel: 1=A / 2=B；mode: 0 减 / 1 增 / 2 设为）下发给默认设备
    Q_INVOKABLE void setStrength(int channel, int mode, int value);
    /// @brief 播放波形（下发给默认设备，循环播放直到 stopWave 或替换）
    Q_INVOKABLE void playWave(int channel, const QStringList& frames);
    /// @brief 停止通道波形（下发给默认设备）
    Q_INVOKABLE void stopWave(int channel);
    /// @brief 写入软上限与平衡参数（下发给默认设备）
    Q_INVOKABLE void applyLimits(int limitA, int limitB, int freqBalance, int strengthBalance);

signals:
    void stateChanged();
    void devicesChanged();
    void batteryChanged();
    void strengthChanged();
    void waveStateChanged();
    void statusChanged();
    void errorOccurred(const QString& message);
    /// @brief 屏幕强度同步（B2）不可用状态变化
    void screenSyncChanged();
    void connectedLinksChanged();

private:
    /// @brief 默认输出设备的只读快照（用户覆盖 → 郊狼 > 负鼠 → 先连接者），无在线输出设备时为空
    IOutputDevice* snapshot_output() const;
    /// @brief 该 MAC 是否已有实例在连接（输出链路实例或已连上的输入设备实例）
    /// @param address 设备 MAC
    bool is_connected_address(const QString& address) const;
    /// @brief 已连上的指定型号输入设备台数
    /// @param type 型号标识（pawprint / civet）
    int input_connected_count_of(const QString& type) const;
    /// @brief 刷新扫描列表里的「已连接」标记与快照派生属性
    void refresh_device_rows();
    /// @brief 接入一台新链路的信号，按设备广播快照变化
    void watch_link(IOutputDevice* device);
    void on_device_discovered(const QBluetoothDeviceInfo& info);
    void on_scan_finished();
    void set_status(const QString& text);
    void do_start_scan();

    QObject* manager_ = nullptr; ///< 链路管理器（BleDeviceManager；生命周期归 main，输入设备的实例也由它按 MAC 创建与销毁）
    QBluetoothDeviceDiscoveryAgent* discovery_ = nullptr;
    QVariantList devices_;
    QHash<QString, QBluetoothDeviceInfo> device_cache_;
    QString device_name_; ///< 最近一次连接请求的设备名（状态文案用）
    QString status_;      ///< 扫描入口自身的状态文案（无默认设备时展示）
    bool scanning_ = false;
};

// CoyoteBleDevice - 郊狼 V3 蓝牙直连驱动（每台设备一个实例，按 MAC 登记在 BleDeviceManager）
// GATT 服务与 B0 / BF / B1 指令格式见 include/README.md 的「关键协议与约定」
// 连接状态、电量、强度回执与通道波形进度都是本实例自己的状态，多台互不覆盖
export class CoyoteBleDevice : public IOutputDevice {
    Q_OBJECT

public:
    explicit CoyoteBleDevice(QObject* parent = nullptr);
    ~CoyoteBleDevice() override;

    /// @brief 连接扫描到的郊狼设备（型号段与显示名由扫描入口识别后传入）
    /// @param info 扫描结果
    /// @param model 型号段（如 47L121）
    /// @param label 型号显示名（如 郊狼 V3）
    void connect_device(const QBluetoothDeviceInfo& info, const QString& model, const QString& label);
    void disconnect_device();

    bool connected() const override { return connected_; }
    int battery() const override { return battery_; }
    int strength_a() const override { return strength_a_; }
    int strength_b() const override { return strength_b_; }
    QString device_address() const override { return device_address_; }
    QString device_label() const override { return device_label_; }
    QString device_model() const override { return device_model_; }
    QString device_type() const override { return device_type_; }
    bool output_capable() const override { return device_output_capable_; }
    SupportState support_state() const override { return support_state_; }
    /// @brief 当前状态文案
    QString status() const { return status_; }

    /// @brief 通道是否正在经蓝牙循环下发波形
    bool wave_sending(int channel) const override;
    /// @brief 当前下发到第几帧（1 起，未下发时为 0）
    int wave_frame(int channel) const override;
    /// @brief 正在下发的波形总帧数（未下发时为 0）
    int wave_frames(int channel) const override;
    /// @brief 强度指令（channel: 1=A / 2=B；mode: 0 减 / 1 增 / 2 设为）
    void set_strength(int channel, int mode, int value) override;
    /// @brief 播放波形（循环播放直到 stop_wave 或替换）
    void play_wave(int channel, const QStringList& frames) override;
    /// @brief 停止通道波形（输出静音帧）
    void stop_wave(int channel) override;
    /// @brief 写入软上限（频率/强度平衡参数固定 128，与连接就绪时一致）
    void apply_limits(int limit_a, int limit_b) override { applyLimits(limit_a, limit_b, 128, 128); }
    /// @brief 写入软上限与平衡参数（BF）
    void applyLimits(int limitA, int limitB, int freqBalance, int strengthBalance);

signals:
    void stateChanged();
    void batteryChanged();
    void strengthChanged();
    void waveStateChanged();
    void statusChanged();

private:
    /// @brief 状态文案用的设备名（型号显示名优先，其次蓝牙名）
    QString display_name() const;
    void adopt_profile(const CoyoteBleController::DeviceProfile& profile);
    void on_controller_connected();
    void on_controller_disconnected();
    void on_service_state_changed(QLowEnergyService::ServiceState state);
    void on_characteristic_changed(const QLowEnergyCharacteristic& characteristic, const QByteArray& value);
    void write_b0();
    void write_bf();
    void ensure_characteristics();
    void set_status(const QString& text);
    QByteArray build_b0();
    QByteArray frame_for_channel(const QStringList& frames, int index) const;
    void subscribe_battery();
    void read_battery();
    void apply_battery_value(const QByteArray& value); // 解析电量特征值并广播

    /// @brief 单通道波形与强度回执状态（每台设备各自一份）
    struct ChannelState {
        QStringList frames;
        int frame_index = 0;
        int pending_mode = 0; ///< 0 无 / 1 增加 / 2 减少 / 3 设为
        int pending_value = 0;
        bool waiting_ack = false;
        int pending_seq = 0;
    };

    /// @brief 取通道状态（channel: 1=A，其它按 B）
    const ChannelState& state_of(int channel) const;

    QLowEnergyController* controller_ = nullptr;
    QLowEnergyService* coyote_service_ = nullptr;
    QLowEnergyService* battery_service_ = nullptr;
    std::unique_ptr<QTimer> tick_timer_;
    std::unique_ptr<QTimer> battery_timer_;
    QBluetoothUuid write_char_uuid_;
    QBluetoothUuid notify_char_uuid_;
    QString device_name_;                                  ///< 蓝牙名（状态文案用）
    QString device_address_;                               ///< 已连接设备的蓝牙 MAC（默认设备配置键）
    QString device_label_;                                 ///< 设备显示名（型号名）
    QString device_model_;                                 ///< 设备型号段（如 47L121）
    QString device_type_ = QStringLiteral("coyote");       ///< 类型标识（coyote）
    bool device_output_capable_ = true;                    ///< 已连接设备是否具备输出能力
    SupportState support_state_ = SupportState::Supported; ///< 已连接设备的驱动支持程度
    bool connected_ = false;
    bool ready_ = false;
    int battery_ = -1;
    int strength_a_ = 0;
    int strength_b_ = 0;
    int limit_a_ = 200;
    int limit_b_ = 200;
    int sequence_ = 0;
    int last_set_a_ = -1;                 ///< 最近一条绝对强度（A），-1 表示未下发过
    int last_set_b_ = -1;                 ///< 最近一条绝对强度（B），-1 表示未下发过
    bool identity_frame_logged_ = false;  ///< 设备身份帧是否已记录
    bool model_ambiguity_logged_ = false; ///< 首帧型号歧义是否已记录
    bool model_conflict_logged_ = false;  ///< 首帧反推与记忆冲突是否已记录
    QString status_;
    ChannelState channel_a_;
    ChannelState channel_b_;
    bool is_discovering_battery_ = false;
};
