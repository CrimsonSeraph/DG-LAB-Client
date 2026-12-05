// Copyright (c) 2026 CrimsonSeraph(ltyy.leoyu@gmail.com)
// SPDX-License-Identifier: GPL-3.0-only

// BleDeviceManager 分区的接口单元，含同分区的 CoyoteBleController / CoyoteBleDevice 声明

module;

#include "ble/DglabBleHeaders.hpp"

export module Dglab.Ble:BleDeviceManager;

import :IOutputDevice;
// 接口里不出现控制器类型：watch_* 的参数是 QObject*，实现单元再 qobject_cast 还原


// 链路登记与默认设备评选：扫描入口（CoyoteBleController）只负责发现设备与型号识别

/// @brief 设备类型的默认设备优先级（数值越小越优先）：郊狼 > 负鼠 > 其它
/// @param type 设备类型标识（coyote / opossum / unknown）
/// @return 优先级（0 郊狼 / 1 负鼠 / 2 其它）
export inline int device_type_priority(const QString& type) {
    using namespace Qt::StringLiterals;
    if (type == u"coyote"_s) {
        return 0;
    }
    if (type == u"opossum"_s) {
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
    /// @param mac 设备 MAC
    /// @return 归一化后的 MAC
    static QString normalize(const QString& mac) {
        return mac.trimmed().toUpper();
    }

    /// @brief 该 MAC 是否已登记
    /// @param mac 设备 MAC
    /// @return 已登记返回 true
    bool contains(const QString& mac) const {
        return links_.contains(normalize(mac));
    }

    /// @brief 按 MAC 取设备（未登记返回 nullptr）
    /// @param mac 设备 MAC
    /// @return 设备实例；未登记时为 nullptr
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
    /// @return 设备数量
    qsizetype count() const {
        return links_.size();
    }

    /// @brief 已登记设备列表（按连接先后）
    /// @return 设备实例列表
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
    /// @return MAC 列表
    QStringList addresses() const {
        return sequence_;
    }

    /// @brief 连接序号（同类型多台时先连接者优先；未登记返回 INT_MAX）
    /// @param mac 设备 MAC
    /// @return 连接序号；未登记返回 INT_MAX
    int order_of(const QString& mac) const {
        return order_.value(normalize(mac), std::numeric_limits<int>::max());
    }

    /// @brief 已连接设备的只读快照（MAC / 型号 / 类型 / 电量 / 连接序号）
    /// @return 快照列表
    QVariantList snapshot() const {
        using namespace Qt::StringLiterals;
        QVariantList list;
        for (const QString& key : sequence_) {
            IOutputDevice* device = links_.value(key, nullptr);
            if (device == nullptr || !device->connected()) {
                continue;
            }
            QVariantMap item;
            item.insert(u"address"_s, key);
            item.insert(u"label"_s, device->device_label());
            item.insert(u"model"_s, device->device_model());
            item.insert(u"type"_s, device->device_type());
            item.insert(u"battery"_s, device->battery());
            item.insert(u"order"_s, order_.value(key, 0));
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
    /// @param mac 设备 MAC
    /// @return 后四位字符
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
    /// @param prefix 模块名前缀
    /// @param mac 设备 MAC
    /// @return 基础模块名
    static QString base_name(const QString& prefix, const QString& mac) {
        const QString suffix = mac_suffix(mac);
        return suffix.isEmpty() ? prefix : prefix + QLatin1Char('_') + suffix;
    }

    /// @brief 实例显示名：<型号显示名> <后四位>（如「爪印 430C」）
    /// @param label 型号显示名
    /// @param mac 设备 MAC
    /// @return 实例显示名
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
    /// @return 已分配的模块名数量
    qsizetype count() const { return names_.size(); }

private:
    QStringList names_; ///< 已分配的模块名（防同名后四位互相覆盖）
};

// BleDeviceManager - 输出设备链路管理器（扫描之外的链路生命周期唯一归属）
export class BleDeviceManager : public QObject {
    Q_OBJECT

public:
    /// @brief 构建链路登记表与状态文案缓存
    /// @param parent 父对象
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
    /// @return 链路实例；未登记时为 nullptr
    IOutputDevice* link_for(const QString& mac) const { return registry_.find(mac); }

    /// @brief 已登记链路数量
    /// @return 已登记链路数量
    qsizetype link_count() const { return registry_.count(); }

    /// @brief 已登记设备的 MAC 列表（按连接先后）
    /// @return MAC 列表
    QStringList link_addresses() const { return registry_.addresses(); }

    /// @brief 已连接设备的只读快照（MAC / 型号 / 电量 / 连接序号）
    /// @return 快照列表
    QVariantList connected_links() const { return registry_.snapshot(); }

    /// @brief 连接序号（同类型多台时先连接者优先；未登记返回 INT_MAX）
    /// @param mac 设备 MAC
    /// @return 连接序号；未登记返回 INT_MAX
    int connection_order(const QString& mac) const { return registry_.order_of(mac); }

    /// @brief 链路状态文案（驱动各自维护，按 MAC 取；未登记为空）
    /// @param mac 设备 MAC
    /// @return 状态文案；未登记为空串
    QString status_text(const QString& mac) const { return status_text_.value(LinkRegistry::normalize(mac)); }

    /// @brief 该链路屏幕强度同步是否可用（郊狼恒为 true，负鼠按驱动回执）
    /// @param mac 设备 MAC
    /// @return 可用返回 true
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
    /// @return 输入设备实例；未登记时为 nullptr
    InputLink* input_link_for(const QString& mac) const {
        return input_links_.value(LinkRegistry::normalize(mac), nullptr);
    }

    /// @brief 已登记输入设备的 MAC 列表（顺序不保证）
    /// @return MAC 列表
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
// 默认设备（用户覆盖 → 郊狼 > 负鼠 → 先连接者）的一份只读快照，多台设备不会互相覆盖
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
        QString type = QString::fromLatin1("coyote");   ///< 类型标识（默认设备评选用）
        SupportState state = SupportState::Unsupported; ///< 驱动支持程度（三态）
        QString hint;                                   ///< 型号特定的行内提示（空表示按三态生成）
    };

    /// @brief 蓝牙权限请求回调
    struct PermissionHandler {
        CoyoteBleController* controller;         ///< 发起请求的控制器
        void operator()(QPermission perm) const; ///< 权限请求结果回调
    };

    /// @brief 构建设备识别与扫描入口
    /// @param parent 父对象
    explicit CoyoteBleController(QObject* parent = nullptr);
    ~CoyoteBleController() override;

    /// @brief 初始化扫描代理与初始状态文案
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

    /// @brief 是否正在扫描设备
    /// @return 正在扫描返回 true
    bool scanning() const { return scanning_; }

    /// @brief 默认设备是否在线（多台时只看评选出的那一台）
    /// @return 在线返回 true
    bool connected() const;

    /// @brief 默认设备显示名（型号名优先，其次 MAC）
    /// @return 显示名；无默认设备时为空串
    QString device_name() const;

    /// @brief 默认设备电量
    /// @return 电量百分比；未知为 -1
    int battery() const;
    /// @brief 默认设备 A 通道强度
    /// @return 强度值；无默认设备时为 0
    int strength_a() const;
    /// @brief 默认设备 B 通道强度
    /// @return 强度值；无默认设备时为 0
    int strength_b() const;
    /// @brief 默认设备蓝牙 MAC
    /// @return MAC；无默认设备时为空串
    QString device_address() const;
    /// @brief 默认设备型号段
    /// @return 型号段；无默认设备时为空串
    QString device_model() const;

    /// @brief 界面状态文案（默认设备优先，其次已连接的输入设备，最后是扫描入口自身）
    /// @return 状态文案
    QString status() const;

    /// @brief 屏幕强度同步（B2）是否可用（默认设备为负鼠时按驱动回执，其它情况视为可用）
    /// @return 可用返回 true
    bool screen_sync_available() const;

    /// @brief 是否有任意一台爪印（纯输入设备）在线
    /// @return 有爪印在线返回 true
    bool paw_connected() const;

    /// @brief 是否有任意一台灵猫（纯输入设备）在线
    /// @return 有灵猫在线返回 true
    bool civet_connected() const;

    /// @brief 扫描到的设备行（供设备列表使用）
    /// @return 设备行列表
    QVariantList devices() const { return devices_; }

    /// @brief 当前已连接设备快照（MAC / 型号 / 电量 / 连接序号 / 实例模块名），供设备管理页与下层只读使用
    /// @note 输出链路在前（顺序即默认设备评选顺序），已连上的输入设备追加在后
    /// @return 快照列表
    QVariantList connected_links() const;

    /// @brief 当前已连接的蓝牙链路数（输出链路与输入设备各自累加，多台同时在线时逐台计入）
    /// @return 链路数
    int connected_link_count() const;

    /// @brief 开始扫描附近设备（已连接链路不受影响）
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
    /// @return 已有链路返回 true
    bool has_link(const QString& address) const;

    /// @brief 强度指令（channel: 1=A / 2=B；mode: 0 减 / 1 增 / 2 设为）下发给默认设备
    /// @param channel 通道（1=A，2=B）
    /// @param mode 指令类型（0 减 / 1 增 / 2 设为）
    /// @param value 目标强度值
    Q_INVOKABLE void setStrength(int channel, int mode, int value);

    /// @brief 播放波形（下发给默认设备，循环播放直到 stopWave 或替换）
    /// @param channel 通道（1=A，2=B）
    /// @param frames 波形帧序列
    Q_INVOKABLE void playWave(int channel, const QStringList& frames);

    /// @brief 停止通道波形（下发给默认设备）
    /// @param channel 通道（1=A，2=B）
    Q_INVOKABLE void stopWave(int channel);

    /// @brief 写入软上限与平衡参数（下发给默认设备）
    /// @param limitA A 通道软上限
    /// @param limitB B 通道软上限
    /// @param freqBalance 频率平衡参数
    /// @param strengthBalance 强度平衡参数
    Q_INVOKABLE void applyLimits(int limitA, int limitB, int freqBalance, int strengthBalance);

signals:
    /// @brief 默认设备或连接状态变化时发出
    void stateChanged();
    /// @brief 扫描列表变化时发出
    void devicesChanged();
    /// @brief 默认设备电量变化时发出
    void batteryChanged();
    /// @brief 通道强度变化时发出
    void strengthChanged();
    /// @brief 波形下发状态变化时发出
    void waveStateChanged();
    /// @brief 状态文案变化时发出
    void statusChanged();
    /// @brief 出错时发出
    /// @param message 错误文案
    void errorOccurred(const QString& message);

    /// @brief 屏幕强度同步（B2）不可用状态变化
    void screenSyncChanged();
    /// @brief 已连接链路快照变化时发出
    void connectedLinksChanged();

private:
    /// @brief 默认输出设备的只读快照（用户覆盖 → 郊狼 > 负鼠 → 先连接者），无在线输出设备时为空
    /// @return 输出设备快照；无在线输出设备时为空
    IOutputDevice* snapshot_output() const;

    /// @brief 该 MAC 是否已有实例在连接（输出链路实例或已连上的输入设备实例）
    /// @param address 设备 MAC
    /// @return 已有实例在连接返回 true
    bool is_connected_address(const QString& address) const;

    /// @brief 已连上的指定型号输入设备台数
    /// @param type 型号标识（pawprint / civet）
    /// @return 台数
    int input_connected_count_of(const QString& type) const;

    /// @brief 刷新扫描列表里的「已连接」标记与快照派生属性
    void refresh_device_rows();

    /// @brief 接入一台新链路的信号，按设备广播快照变化
    /// @param device 链路实例
    void watch_link(IOutputDevice* device);

    /// @brief 处理扫描发现的设备
    /// @param info 扫描结果
    void on_device_discovered(const QBluetoothDeviceInfo& info);
    /// @brief 扫描结束后的收尾
    void on_scan_finished();
    /// @brief 更新状态文案并广播
    /// @param text 新文案
    void set_status(const QString& text);
    /// @brief 实际启动一次扫描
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
export class CoyoteBleDevice : public IOutputDevice {
    Q_OBJECT

public:
    /// @brief 构造郊狼直连驱动（初始为未连接状态）
    /// @param parent 父对象
    explicit CoyoteBleDevice(QObject* parent = nullptr);
    ~CoyoteBleDevice() override;

    /// @brief 连接扫描到的郊狼设备（型号段与显示名由扫描入口识别后传入）
    /// @param info 扫描结果
    /// @param model 型号段（如 47L121）
    /// @param label 型号显示名（如 郊狼 V3）
    void connect_device(const QBluetoothDeviceInfo& info, const QString& model, const QString& label);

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
    /// @return MAC；未连接时为空串
    QString device_address() const override { return device_address_; }
    /// @brief 设备显示名
    /// @return 显示名；未连接时为空串
    QString device_label() const override { return device_label_; }
    /// @brief 设备型号段
    /// @return 型号段；未连接时为空串
    QString device_model() const override { return device_model_; }
    /// @brief 类型标识
    /// @return 类型标识
    QString device_type() const override { return device_type_; }
    /// @brief 是否具备输出能力
    /// @return 具备返回 true
    bool output_capable() const override { return device_output_capable_; }
    /// @brief 驱动支持程度
    /// @return 三态支持程度
    SupportState support_state() const override { return support_state_; }

    /// @brief 当前状态文案
    /// @return 状态文案
    QString status() const { return status_; }

    /// @brief 通道是否正在经蓝牙循环下发波形
    /// @param channel 通道（1=A，2=B）
    /// @return 正在下发返回 true
    bool wave_sending(int channel) const override;

    /// @brief 当前下发到第几帧（1 起，未下发时为 0）
    /// @param channel 通道（1=A，2=B）
    /// @return 当前帧序号；未下发时为 0
    int wave_frame(int channel) const override;

    /// @brief 正在下发的波形总帧数（未下发时为 0）
    /// @param channel 通道（1=A，2=B）
    /// @return 波形总帧数；未下发时为 0
    int wave_frames(int channel) const override;

    /// @brief 强度指令（channel: 1=A / 2=B；mode: 0 减 / 1 增 / 2 设为）
    /// @param channel 通道（1=A，2=B）
    /// @param mode 指令类型（0 减 / 1 增 / 2 设为）
    /// @param value 目标强度值
    void set_strength(int channel, int mode, int value) override;

    /// @brief 播放波形（循环播放直到 stop_wave 或替换）
    /// @param channel 通道（1=A，2=B）
    /// @param frames 波形帧序列
    void play_wave(int channel, const QStringList& frames) override;

    /// @brief 停止通道波形（输出静音帧）
    /// @param channel 通道（1=A，2=B）
    void stop_wave(int channel) override;

    /// @brief 写入软上限（频率/强度平衡参数固定 128，与连接就绪时一致）
    /// @param limit_a A 通道软上限
    /// @param limit_b B 通道软上限
    void apply_limits(int limit_a, int limit_b) override { applyLimits(limit_a, limit_b, 128, 128); }

    /// @brief 写入软上限与平衡参数（BF）
    /// @param limitA A 通道软上限
    /// @param limitB B 通道软上限
    /// @param freqBalance 频率平衡参数
    /// @param strengthBalance 强度平衡参数
    void applyLimits(int limitA, int limitB, int freqBalance, int strengthBalance);

signals:
    /// @brief 连接状态变化时发出
    void stateChanged();
    /// @brief 电量变化时发出
    void batteryChanged();
    /// @brief 强度变化时发出
    void strengthChanged();
    /// @brief 波形下发状态变化时发出
    void waveStateChanged();
    /// @brief 状态文案变化时发出
    void statusChanged();

private:
    /// @brief 状态文案用的设备名（型号显示名优先，其次蓝牙名）
    /// @return 设备名
    QString display_name() const;

    /// @brief 采纳识别到的型号信息
    /// @param profile 型号识别结果
    void adopt_profile(const CoyoteBleController::DeviceProfile& profile);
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
    /// @brief 下发强度帧（B0）
    void write_b0();
    /// @brief 下发软上限帧（BF）
    void write_bf();
    /// @brief 解析可用的写入与通知特征
    void ensure_characteristics();
    /// @brief 更新状态文案并广播
    /// @param text 新文案
    void set_status(const QString& text);
    /// @brief 组装强度帧（B0）
    /// @return 帧内容
    QByteArray build_b0();
    /// @brief 取指定帧的波形数据
    /// @param frames 波形帧序列
    /// @param index 帧序号
    /// @return 该帧数据
    QByteArray frame_for_channel(const QStringList& frames, int index) const;
    /// @brief 订阅电量通知
    void subscribe_battery();
    /// @brief 读取电量特征
    void read_battery();
    /// @brief 解析电量回执并更新
    /// @param value 电量原始数据
    void apply_battery_value(const QByteArray& value);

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
    /// @param channel 通道（1=A，其他按 B）
    /// @return 通道状态引用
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
    QString device_type_;                                  ///< 类型标识（coyote）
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
