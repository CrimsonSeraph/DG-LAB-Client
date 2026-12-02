// Copyright (c) 2026 CrimsonSeraph(ltyy.leoyu@gmail.com)
// SPDX-License-Identifier: GPL-3.0-only

// BleDeviceManager 分区的实现单元（模块 Dglab.Ble）：与 modules/ble/BleDeviceManager.cppm 同属一个
// 分区，同时实现 BleDeviceManager、CoyoteBleController 与 CoyoteBleDevice（扫描入口与链路管理器互相
// 调用：拆成两个分区会成环，拆成两个实现单元也会因为各自 import 本分区而成环）。
// 模块声明之后不再出现 #include（末尾的 metaobject .inc 除外）。
module;

#include "ble/DglabBleHeaders.hpp"
#include "core/DglabCoreHeaders.hpp"
#include "core/DebugLog_macros.hpp"
// moc 生成的 metaobject 代码会 #include 这几个头：GMF 先包含，purview 里才是空操作
#include <QObject>
#include <QtCore/qmetatype.h>
#include <QtCore/qtmochelpers.h>
#include <QtCore/qxptype_traits.h>
#include <memory>
#include <QBluetoothDeviceInfo>
#include <QBluetoothDeviceDiscoveryAgent>
#include <QCoreApplication>
#include <QGuiApplication>
#include <QLowEnergyController>
#include <QLowEnergyService>
#include <QPermissions>
#include <QTimer>
#include <QVariantMap>
#include <algorithm>

module Dglab.Ble:BleDeviceManager;

// 分区单元对其它分区/模块没有隐式可见性（CoyoteBleController 的声明在本分区接口单元里）
import Dglab.Core;
import :BleDeviceManager;
import :IOutputDevice;
import :OpossumBleController;
// 接口里不点名的控制器（只需完整类型的构造/连接）在实现单元 import
import :PawPrintsBleController;
import :CivetBleController;

namespace {

    // 模块分区之间只传 QObject*（接口不依赖 :BleDeviceManager），这里做一次 qobject_cast 还原；
    // 传空时 qobject_cast 返回 nullptr，与原实现里的空指针分支完全等价。
    BleDeviceManager* manager_of(QObject* object) {
        return qobject_cast<BleDeviceManager*>(object);
    }

    // 郊狼 V3 蓝牙 UUID（16 位短 UUID，基址 0000xxxx-0000-1000-8000-00805f9b34fb）
    const QBluetoothUuid kCoyoteService(static_cast<quint16>(0x180C));
    const QBluetoothUuid kWriteCharacteristic(static_cast<quint16>(0x150A));
    const QBluetoothUuid kNotifyCharacteristic(static_cast<quint16>(0x150B));
    const QBluetoothUuid kBatteryService(static_cast<quint16>(0x180A));
    const QBluetoothUuid kBatteryCharacteristic(static_cast<quint16>(0x1500));

    const char* kSilentFrame = "0A0A0A0A00000000";

    // 蓝牙名前缀 → 型号，GATT 与郊狼 V3 相同的设备靠名字区分，未登记的型号一律不可连接
    struct ModelEntry {
        const char* prefix;  // 蓝牙名前缀
        const char* label;   // 型号显示名
        bool has_driver;     // 本版是否已实现驱动（可连接）
        bool verified;       // 驱动是否经实机验证（未验证按实验性展示）
        bool blocked;        // 登记为「暂不支持」：型号已识别但本版不可连接（如固件过旧）
        bool output;         // 是否具备输出能力（纯输入设备不参与默认设备评选）
        const char* type;    // 类型标识（默认设备优先级用）
        const char* hint;    // 型号特定的行内提示（空串表示按三态生成）
    };
    // 前缀按「先长后短」排列：47L120100（爪印 V1.0）必须先命中，否则会落到 47L120
    constexpr ModelEntry kModelTable[] = {
        {"47L120100", "爪印 V1.0", false, false, true, false, "pawprint",
            "需先升级固件（V1.0 不可连接，请在 DG-LAB 3.0 APP 更新配件固件）"},
        {"47L120", "爪印", true, false, false, false, "pawprint", ""},
        {"47L121", "郊狼 V3", true, true, false, true, "coyote", ""},
        {"47L124", "灵猫", true, false, false, false, "civet",
            "实验性驱动已实现，未经实机验证"},
        {"47L127", "负鼠", true, false, false, true, "opossum", ""},
    };

    // 驱动支持程度：实机验证过的驱动为已支持，驱动已实现但未验证或未实现均为实验性
    IOutputDevice::SupportState support_state_of(bool has_driver, bool verified) {
        return (has_driver && verified) ? IOutputDevice::SupportState::Supported
                                        : IOutputDevice::SupportState::Experimental;
    }

    // 型号表条目 → 识别结果
    CoyoteBleController::DeviceProfile profile_of_entry(const ModelEntry& entry) {
        CoyoteBleController::DeviceProfile profile;
        profile.model = QString::fromLatin1(entry.prefix);
        profile.label = QString::fromUtf8(entry.label);
        profile.supported = entry.has_driver;
        profile.output = entry.output;
        profile.type = QString::fromLatin1(entry.type);
        profile.state = entry.blocked ? IOutputDevice::SupportState::Unsupported
                                      : support_state_of(entry.has_driver, entry.verified);
        profile.hint = QString::fromUtf8(entry.hint);
        return profile;
    }

    // 型号标识 → 型号表条目（MAC 记忆与首帧反推共用；跳过登记为不可连接的型号）
    const ModelEntry* entry_of_type(const QString& type) {
        if (type.isEmpty()) {
            return nullptr;
        }
        for (const ModelEntry& entry : kModelTable) {
            if (entry.blocked) {
                continue;
            }
            if (type.compare(QString::fromLatin1(entry.type), Qt::CaseInsensitive) == 0) {
                return &entry;
            }
        }
        return nullptr;
    }

    // 驱动支持程度的界面文案
    QString support_text_of(IOutputDevice::SupportState state) {
        if (state == IOutputDevice::SupportState::Supported) {
            return QStringLiteral("已支持");
        }
        if (state == IOutputDevice::SupportState::Experimental) {
            return QStringLiteral("实验性");
        }
        return QStringLiteral("暂不支持");
    }

    const char* kConnectedSuffix = " · 已连接"; // 扫描列表里已连接设备的行内标记

} // namespace

CoyoteBleController::CoyoteBleController(QObject* parent)
    : QObject(parent) {
}

CoyoteBleController::~CoyoteBleController() {
    // 链路实例归 BleDeviceManager：本类析构只停扫描，不再断开其它设备
    if (discovery_ != nullptr) {
        discovery_->stop();
        discovery_ = nullptr;
    }
}

void CoyoteBleController::initialize() {
    status_ = QStringLiteral("未连接");
    emit statusChanged();
    LOG_MODULE("CoyoteBleController", "initialize", LOG_INFO, "蓝牙扫描入口已就绪");
}

void CoyoteBleController::attach_link_manager(QObject* manager) {
    manager_ = manager;
    BleDeviceManager* link_manager = manager_of(manager_);
    if (link_manager == nullptr) {
        return;
    }
    // 新链路的信号在这里接入：界面读到的默认设备快照随任何一台设备的变化刷新
    connect(link_manager, &BleDeviceManager::linkCreated, this, [this](IOutputDevice* device) {
        watch_link(device);
        refresh_device_rows();
        emit stateChanged();
        emit statusChanged();
        emit connectedLinksChanged();
    });
    // 状态文案由驱动各自维护，快照读取方必须跟着刷新，否则界面会停在上一句
    connect(link_manager, &BleDeviceManager::linkStatusChanged, this, [this](IOutputDevice*) {
        emit statusChanged();
    });
    connect(link_manager, &BleDeviceManager::linkDestroyed, this, [this](IOutputDevice*) {
        refresh_device_rows();
        emit stateChanged();
        emit statusChanged();
        emit connectedLinksChanged();
    });
    // 输入设备（爪印 / 灵猫）同样由链路管理器按 MAC 创建与销毁：连接计数、扫描行标记与状态文案都跟着刷新
    connect(link_manager, &BleDeviceManager::inputLinkCreated, this, [this](const InputLink*) {
        refresh_device_rows();
        emit stateChanged();
        emit statusChanged();
        emit connectedLinksChanged();
    });
    connect(link_manager, &BleDeviceManager::inputLinkDestroyed, this, [this](const InputLink*) {
        refresh_device_rows();
        emit stateChanged();
        emit statusChanged();
        emit connectedLinksChanged();
    });
    connect(link_manager, &BleDeviceManager::inputLinkStatusChanged, this, [this](const InputLink*) {
        refresh_device_rows();
        emit statusChanged();
        emit connectedLinksChanged();
    });
}

CoyoteBleController::DeviceProfile CoyoteBleController::identify(const QString& name) {
    return identify(name, QString());
}

CoyoteBleController::DeviceProfile CoyoteBleController::identify(const QString& name,
    const QString& remembered_model) {
    // 记忆优先于名称：操作系统会把广播名换成占位名，只有 MAC 记忆能还原型号语义
    const QString remembered = remembered_model.trimmed().toLower();
    if (const ModelEntry* entry = entry_of_type(remembered)) {
        return profile_of_entry(*entry);
    }
    // 名称命中型号表：用表里的型号、显示名与支持程度
    for (const ModelEntry& entry : kModelTable) {
        if (name.startsWith(QString::fromLatin1(entry.prefix))) {
            return profile_of_entry(entry);
        }
    }
    DeviceProfile profile;
    if (name.startsWith(QStringLiteral("47L1"))) {
        // 未登记的 47L1 前缀：型号段取前 6 位，标注不支持
        profile.model = name.left(6);
        profile.label = QStringLiteral("未登记型号");
        profile.hint = QStringLiteral("未登记的 DG-LAB 型号");
        return profile;
    }
    // 非 47L1 前缀（手机、耳机、手环等）：不是 DG-LAB 设备，一律不支持
    profile.label = QStringLiteral("未知设备");
    profile.hint = QStringLiteral("非 DG-LAB 设备");
    return profile;
}

QString CoyoteBleController::model_from_frame_head(quint8 head) {
    switch (head) {
    case 0xB1:
        return QStringLiteral("coyote");
    case 0xB3:
        return QStringLiteral("opossum");
    case 0x51:
    case 0x5A:
    case 0x5B:
    case 0x5C:
        return QStringLiteral("pawprint");
    default:
        break;
    }
    // 0xD0 在爪印与灵猫之间歧义，其余首字节无映射：都不猜
    return QString();
}

QString CoyoteBleController::remembered_model(const QString& mac) {
    const QString normalized = mac.trimmed().toUpper();
    if (normalized.isEmpty()) {
        return QString();
    }
    const std::string key = "app.devices." + normalized.toStdString() + ".model";
    const std::string stored = AppConfig::instance().get_value<std::string>(key, std::string());
    return QString::fromStdString(stored).trimmed().toLower();
}

void CoyoteBleController::remember_model(const QString& mac, const QString& model) {
    const QString normalized = mac.trimmed().toUpper();
    const QString value = model.trimmed().toLower();
    if (normalized.isEmpty() || value.isEmpty() || remembered_model(normalized) == value) {
        return;
    }
    auto& config = AppConfig::instance();
    const std::string key = "app.devices." + normalized.toStdString() + ".model";
    config.set_value_with_name<std::string>(key, value.toStdString(), "user");
    config.save_all();
    LOG_MODULE("CoyoteBleController", "remember_model", LOG_INFO,
        "记忆设备型号:" << normalized.toStdString() << " → " << value.toStdString());
}

bool CoyoteBleController::connected() const {
    return snapshot_output() != nullptr;
}

QString CoyoteBleController::device_name() const {
    const IOutputDevice* device = snapshot_output();
    if (device == nullptr) {
        return QString();
    }
    const QString label = device->device_label();
    return label.isEmpty() ? device->device_address() : label;
}

int CoyoteBleController::battery() const {
    const IOutputDevice* device = snapshot_output();
    return device == nullptr ? -1 : device->battery();
}

int CoyoteBleController::strength_a() const {
    const IOutputDevice* device = snapshot_output();
    return device == nullptr ? 0 : device->strength_a();
}

int CoyoteBleController::strength_b() const {
    const IOutputDevice* device = snapshot_output();
    return device == nullptr ? 0 : device->strength_b();
}

QString CoyoteBleController::device_address() const {
    const IOutputDevice* device = snapshot_output();
    return device == nullptr ? QString() : device->device_address();
}

QString CoyoteBleController::device_model() const {
    const IOutputDevice* device = snapshot_output();
    return device == nullptr ? QString() : device->device_model();
}

QString CoyoteBleController::status() const {
    if (const IOutputDevice* device = snapshot_output(); device != nullptr) {
        const QString text = manager_ == nullptr ? QString() : manager_of(manager_)->status_text(device->device_address());
        if (!text.isEmpty()) {
            return text;
        }
    }
    // 没有在线输出设备时退回任一台在线输入设备的状态文案（多台之间只取第一台连上的）
    if (manager_ != nullptr) {
        const QStringList addresses = manager_of(manager_)->input_link_addresses();
        for (const QString& address : addresses) {
            const InputLink* link = manager_of(manager_)->input_link_for(address);
            if (link != nullptr && link->connected && !link->status_text.isEmpty()) {
                return link->status_text;
            }
        }
    }
    return status_;
}

bool CoyoteBleController::screen_sync_available() const {
    const IOutputDevice* device = snapshot_output();
    if (device == nullptr || manager_ == nullptr) {
        return true;
    }
    return manager_of(manager_)->screen_sync_available(device->device_address());
}

bool CoyoteBleController::paw_connected() const {
    return manager_ != nullptr && input_connected_count_of(QStringLiteral("pawprint")) > 0;
}

bool CoyoteBleController::civet_connected() const {
    return manager_ != nullptr && input_connected_count_of(QStringLiteral("civet")) > 0;
}

QVariantList CoyoteBleController::connected_links() const {
    if (manager_ == nullptr) {
        return QVariantList();
    }
    // 输出链路在前（顺序即默认设备评选顺序），已连上的输入设备按 MAC 追加在后：
    // 「已连接设备」卡片与连接计数读同一份快照，两处 N 不会各说各话
    QVariantList links = manager_of(manager_)->connected_links();
    for (const QString& address : manager_of(manager_)->input_link_addresses()) {
        const InputLink* link = manager_of(manager_)->input_link_for(address);
        if (link == nullptr || !link->connected) {
            continue;
        }
        QVariantMap item;
        item.insert(QStringLiteral("address"), link->address);
        item.insert(QStringLiteral("label"), link->display_name);
        item.insert(QStringLiteral("model"), link->model);
        item.insert(QStringLiteral("type"), link->type);
        item.insert(QStringLiteral("battery"), link->battery);
        item.insert(QStringLiteral("order"), links.size() + 1);
        item.insert(QStringLiteral("moduleName"), link->module_name);
        links.append(item);
    }
    return links;
}

int CoyoteBleController::connected_link_count() const {
    if (manager_ == nullptr) {
        return 0;
    }
    // 口径：输出链路（郊狼 / 负鼠，逐台累加）+ 已连上的输入设备（爪印 / 灵猫），
    // 直接取 connected_links() 的长度，「已连接设备 ×N」与设备管理页的链路列表始终同源
    return static_cast<int>(connected_links().size());
}

void CoyoteBleController::startScan() {
    if (scanning_) return;

#if QT_VERSION >= QT_VERSION_CHECK(6, 5, 0)
    QBluetoothPermission permission;
    permission.setCommunicationModes(QBluetoothPermission::Access);

    qApp->requestPermission(permission, [this](const QPermission& perm) {
        if (perm.status() == Qt::PermissionStatus::Granted) {
            do_start_scan();
        }
        else {
            set_status(QStringLiteral("蓝牙权限被拒绝"));
        }
    });
    return;
#else
    do_start_scan();
#endif
}

void CoyoteBleController::connectDevice(const QString& address) {
    if (address.isEmpty()) {
        return;
    }
    QBluetoothDeviceInfo target = device_cache_.value(address);

    if (!target.isValid()) {
        set_status(QStringLiteral("设备信息已过期，请重新扫描"));
        return;
    }

    const DeviceProfile profile = identify(target.name(), remembered_model(address));
    if (profile.state == SupportState::Unsupported) {
        // 型号未登记、非 DG-LAB 设备或本版明确不支持（如固件过旧）：拒绝连接，避免写入语义不匹配的指令
        LOG_MODULE("CoyoteBleController", "connectDevice", LOG_WARN,
            "拒绝连接未支持型号:" << target.name().toStdString() << " 型号 " << profile.model.toStdString());
        const QString reason = profile.hint.isEmpty()
            ? QStringLiteral("暂不支持该设备（型号 %1）").arg(profile.model)
            : QStringLiteral("暂不支持该设备：%1").arg(profile.hint);
        set_status(reason);
        emit errorOccurred(reason);
        return;
    }
    if (profile.state == SupportState::Experimental && !profile.supported) {
        // 实验性型号且驱动未实现：行可点选，但明确告知而不是假装可用
        LOG_MODULE("CoyoteBleController", "connectDevice", LOG_WARN,
            "实验性型号驱动尚未实现:" << target.name().toStdString() << " 型号 " << profile.model.toStdString());
        set_status(QStringLiteral("%1 驱动尚未实现").arg(profile.label));
        emit errorOccurred(QStringLiteral("%1（型号 %2）驱动尚未实现，本版无法连接")
            .arg(profile.label, profile.model));
        return;
    }
    // 输入设备（爪印 / 灵猫）：与输出设备同一套登记思路，按 MAC 建实例，任意数量并存
    if (manager_ == nullptr) {
        LOG_MODULE("CoyoteBleController", "connectDevice", LOG_ERROR, "链路管理器未接入，拒绝连接");
        set_status(QStringLiteral("蓝牙链路管理器未接入"));
        emit errorOccurred(QStringLiteral("蓝牙链路管理器未接入，无法连接该设备"));
        return;
    }
    if (profile.type == QStringLiteral("pawprint") || profile.type == QStringLiteral("civet")) {
        BleLinkRequest input_request;
        input_request.type = profile.type;
        input_request.model = profile.model;
        input_request.label = profile.label;
        QString input_error;
        const InputLink* link = manager_of(manager_)->open_input_link(target, input_request, &input_error);
        if (link == nullptr) {
            set_status(input_error);
            emit errorOccurred(input_error);
            return;
        }
        // 输入设备同样写回型号记忆：扫描行下一次只靠 MAC 也能还原型号
        remember_model(address, profile.type);
        set_status(QStringLiteral("正在连接 %1…").arg(profile.label));
        return;
    }
    // 输出设备（郊狼 / 负鼠）：按 MAC 建实例，任意数量并存，不打断任何在用的链路
    if (const IOutputDevice* existing = manager_of(manager_)->link_for(address); existing != nullptr) {
        set_status(QStringLiteral("%1 已在连接中").arg(profile.label));
        return;
    }
    BleLinkRequest request;
    request.type = profile.type;
    request.model = profile.model;
    request.label = profile.label;
    QString error;
    if (manager_of(manager_)->open_link(target, request, &error) == nullptr) {
        set_status(error);
        emit errorOccurred(error);
        return;
    }
    // 首次成功识别出型号时写回记忆：名称命中与连接后首帧反推共用同一份记忆
    if (!profile.model.isEmpty()) {
        remember_model(address, profile.type);
    }
    set_status(QStringLiteral("正在连接 %1…").arg(profile.label));
}

void CoyoteBleController::disconnectDevice() {
    if (discovery_ != nullptr) {
        discovery_->stop();
        discovery_ = nullptr;
    }
    scanning_ = false;
    // 只断开当前链路：其它已连接的设备保持原状
    if (const IOutputDevice* device = snapshot_output(); device != nullptr && manager_ != nullptr) {
        const QString address = device->device_address();
        manager_of(manager_)->close_link(address);
    }
    else if (manager_ != nullptr) {
        // 没有输出设备时断开第一台在线输入设备（多台输入设备只断这一台）
        bool closed = false;
        for (const QString& address : manager_of(manager_)->input_link_addresses()) {
            const InputLink* link = manager_of(manager_)->input_link_for(address);
            if (link != nullptr && link->connected) {
                manager_of(manager_)->close_input_link(address);
                closed = true;
                break;
            }
        }
        if (!closed) {
            LOG_MODULE("CoyoteBleController", "disconnectDevice", LOG_DEBUG, "没有在线链路可断开");
        }
    }
    set_status(QStringLiteral("蓝牙已断开"));
    refresh_device_rows();
    emit stateChanged();
}

void CoyoteBleController::disconnectDeviceByAddress(const QString& address) {
    const QString target = address.trimmed();
    if (target.isEmpty()) {
        return;
    }
    // 只断开该 MAC 的链路：其它已连接设备的连接状态、电量与波形保持原状
    bool closed = false;
    if (manager_ != nullptr && manager_of(manager_)->link_for(target) != nullptr) {
        manager_of(manager_)->close_link(target);
        closed = true;
    }
    else if (manager_ != nullptr && manager_of(manager_)->input_link_for(target) != nullptr) {
        // 输入设备按 MAC 注销：数值模块、内置事件声明与运行期状态随之一起清掉
        manager_of(manager_)->close_input_link(target);
        closed = true;
    }
    set_status(closed ? QStringLiteral("已断开 %1").arg(target) : QStringLiteral("该设备未连接"));
    refresh_device_rows();
    emit stateChanged();
}

bool CoyoteBleController::has_link(const QString& address) const {
    return is_connected_address(address);
}

void CoyoteBleController::setStrength(int channel, int mode, int value) {
    if (IOutputDevice* device = snapshot_output(); device != nullptr) {
        device->set_strength(channel, mode, value);
    }
}

void CoyoteBleController::playWave(int channel, const QStringList& frames) {
    if (IOutputDevice* device = snapshot_output(); device != nullptr) {
        device->play_wave(channel, frames);
    }
}

void CoyoteBleController::stopWave(int channel) {
    if (IOutputDevice* device = snapshot_output(); device != nullptr) {
        device->stop_wave(channel);
    }
}

void CoyoteBleController::applyLimits(int limitA, int limitB, int freqBalance, int strengthBalance) {
    Q_UNUSED(freqBalance);
    Q_UNUSED(strengthBalance);
    // 软上限按设备下发：每台设备各自一份，互不覆盖
    if (manager_ == nullptr) {
        return;
    }
    for (const QString& address : manager_of(manager_)->link_addresses()) {
        IOutputDevice* device = manager_of(manager_)->link_for(address);
        if (device != nullptr && device->connected()) {
            device->apply_limits(limitA, limitB);
        }
    }
}

IOutputDevice* CoyoteBleController::snapshot_output() const {
    if (manager_ == nullptr) {
        return nullptr;
    }
    QList<IOutputDevice*> online;
    QList<DefaultDeviceCandidate> candidates;
    for (const QString& address : manager_of(manager_)->link_addresses()) {
        IOutputDevice* device = manager_of(manager_)->link_for(address);
        if (device == nullptr || !device->connected() || !device->output_capable()) {
            continue;
        }
        DefaultDeviceCandidate candidate;
        candidate.address = device->device_address();
        candidate.type = device->device_type();
        candidate.order = manager_of(manager_)->connection_order(address);
        online.append(device);
        candidates.append(candidate);
    }
    // 与 DeviceController 同一份评选实现：用户覆盖 → 郊狼 > 负鼠 → 同类型先连接者
    const QString configured = QString::fromStdString(AppConfig::instance().get_value<std::string>(
        "app.output.default_device", std::string()));
    const int index = pick_default_device(candidates, configured);
    return index < 0 ? nullptr : online.at(index);
}

bool CoyoteBleController::is_connected_address(const QString& address) const {
    if (manager_ == nullptr) {
        return false;
    }
    if (manager_of(manager_)->link_for(address) != nullptr) {
        return true;
    }
    // 输入设备按 MAC 登记：只有真正连上的那一行才标「已连接」，连接失败留下的空实例不标
    const InputLink* link = manager_of(manager_)->input_link_for(address);
    return link != nullptr && link->connected;
}

int CoyoteBleController::input_connected_count_of(const QString& type) const {
    if (manager_ == nullptr) {
        return 0;
    }
    int count = 0;
    for (const QString& address : manager_of(manager_)->input_link_addresses()) {
        const InputLink* link = manager_of(manager_)->input_link_for(address);
        if (link != nullptr && link->connected && link->type == type) {
            ++count;
        }
    }
    return count;
}

void CoyoteBleController::refresh_device_rows() {
    bool changed = false;
    for (int index = 0; index < devices_.size(); ++index) {
        QVariantMap item = devices_.at(index).toMap();
        const QString address = item.value(QStringLiteral("address")).toString();
        const bool connected = is_connected_address(address);
        if (item.value(QStringLiteral("connected")).toBool() == connected) {
            continue;
        }
        const QString base_name = item.value(QStringLiteral("baseName")).toString();
        item.insert(QStringLiteral("connected"), connected);
        item.insert(QStringLiteral("name"),
            connected ? base_name + QString::fromUtf8(kConnectedSuffix) : base_name);
        devices_[index] = item;
        changed = true;
    }
    if (changed) {
        emit devicesChanged();
    }
}

void CoyoteBleController::watch_link(IOutputDevice* device) {
    if (device == nullptr) {
        return;
    }
    connect(device, &IOutputDevice::outputStateChanged, this, [this]() {
        refresh_device_rows();
        emit stateChanged();
        emit statusChanged();
        emit batteryChanged();
        emit connectedLinksChanged();
    });
    connect(device, &IOutputDevice::outputStrengthChanged, this, [this]() {
        emit strengthChanged();
        emit batteryChanged();
    });
    connect(device, &IOutputDevice::outputWaveChanged, this, &CoyoteBleController::waveStateChanged);
}

void CoyoteBleController::on_device_discovered(const QBluetoothDeviceInfo& info) {
    if (!(info.coreConfigurations() & QBluetoothDeviceInfo::LowEnergyCoreConfiguration)) {
        return;
    }
    // 使用地址作为唯一标识去重：同一 MAC 只保留一行，已有实例时行上标「已连接」
    QString address = info.address().toString();
    if (device_cache_.contains(address)) {
        return;
    }

    // 缓存完整的 QBluetoothDeviceInfo
    device_cache_.insert(address, info);

    // 加入 UI 列表：行上带「已支持 / 实验性 / 暂不支持」三态标签
    QVariantMap item;
    QString displayName = info.name().isEmpty() ? QStringLiteral("未知设备(未知名称)") : info.name();
    const DeviceProfile profile = identify(info.name(), remembered_model(address));
    const bool connected = manager_ != nullptr && manager_of(manager_)->link_for(address) != nullptr;
    item.insert(QStringLiteral("baseName"), displayName);
    item.insert(QStringLiteral("name"),
        connected ? displayName + QString::fromUtf8(kConnectedSuffix) : displayName);
    item.insert(QStringLiteral("address"), address);
    item.insert(QStringLiteral("model"), profile.model);
    item.insert(QStringLiteral("type"), profile.type);
    item.insert(QStringLiteral("connected"), connected);
    item.insert(QStringLiteral("supported"), profile.supported);
    item.insert(QStringLiteral("support"), static_cast<int>(profile.state));
    item.insert(QStringLiteral("supportText"), support_text_of(profile.state));
    item.insert(QStringLiteral("connectable"), profile.state != SupportState::Unsupported);
    item.insert(QStringLiteral("output"), profile.output);
    // 行内提示：型号特定的提示优先（未登记 / 非 DG-LAB 设备 / 需升级固件），实验性型号另有统一文案
    const QString model_text = profile.model.isEmpty() ? QString() : QStringLiteral("型号 %1，").arg(profile.model);
    QString hint;
    if (!profile.hint.isEmpty()) {
        // 型号特定提示优先（如爪印 V1.0 需先升级固件）
        hint = profile.hint;
    }
    else if (profile.state == SupportState::Experimental) {
        hint = profile.supported ? QStringLiteral("%1实验性驱动已实现，未经实机验证")
                                       .arg(model_text)
                                 : QStringLiteral("暂不可连接（%1驱动尚未实现）").arg(model_text);
    }
    else if (profile.state == SupportState::Unsupported) {
        hint = QStringLiteral("不可连接（%1型号未登记）").arg(model_text);
    }
    item.insert(QStringLiteral("hint"), hint);
    devices_.append(item);
    emit devicesChanged();
}

void CoyoteBleController::on_scan_finished() {
    scanning_ = false;
    emit stateChanged();
    set_status(devices_.isEmpty() ? QStringLiteral("未发现设备") : QStringLiteral("扫描完成，请选择设备"));
}

void CoyoteBleController::set_status(const QString& text) {
    if (status_ == text) {
        return;
    }
    status_ = text;
    emit statusChanged();
}

void CoyoteBleController::do_start_scan() {
    if (scanning_) return;

    // 清理旧数据
    devices_.clear();
    device_cache_.clear();
    emit devicesChanged();

    // 创建发现代理
    discovery_ = new QBluetoothDeviceDiscoveryAgent(this);
    discovery_->setLowEnergyDiscoveryTimeout(15000);

    connect(discovery_, &QBluetoothDeviceDiscoveryAgent::deviceDiscovered,
        this, &CoyoteBleController::on_device_discovered);
    connect(discovery_, &QBluetoothDeviceDiscoveryAgent::finished,
        this, &CoyoteBleController::on_scan_finished);
    connect(discovery_, &QBluetoothDeviceDiscoveryAgent::errorOccurred, this,
        [this](QBluetoothDeviceDiscoveryAgent::Error error) {
            scanning_ = false;
            emit stateChanged();
            set_status(QStringLiteral("蓝牙扫描失败，错误码: %1").arg(static_cast<int>(error)));
            emit errorOccurred(QStringLiteral("蓝牙扫描失败，请检查权限和蓝牙开关"));
        });

    scanning_ = true;
    emit stateChanged();
    set_status(QStringLiteral("正在扫描附近的设备…"));
    discovery_->start(QBluetoothDeviceDiscoveryAgent::LowEnergyMethod);
}

CoyoteBleDevice::CoyoteBleDevice(QObject* parent)
    : IOutputDevice(parent)
    , write_char_uuid_(kWriteCharacteristic)
    , notify_char_uuid_(kNotifyCharacteristic) {
    // 接口信号转发既有信号：发射时机与次数不变，避免上层依赖具体实现
    connect(this, &CoyoteBleDevice::stateChanged, this, &IOutputDevice::outputStateChanged);
    connect(this, &CoyoteBleDevice::strengthChanged, this, &IOutputDevice::outputStrengthChanged);
    connect(this, &CoyoteBleDevice::waveStateChanged, this, &IOutputDevice::outputWaveChanged);
    tick_timer_ = std::make_unique<QTimer>(this);
    tick_timer_->setInterval(100);
    connect(tick_timer_.get(), &QTimer::timeout, this, [this]() {
        if (connected_ && ready_) {
            write_b0();
        }
    });
    battery_timer_ = std::make_unique<QTimer>(this);
    battery_timer_->setInterval(60000);
    connect(battery_timer_.get(), &QTimer::timeout, this, [this]() { read_battery(); });
}

CoyoteBleDevice::~CoyoteBleDevice() {
    disconnect_device();
}

void CoyoteBleDevice::connect_device(const QBluetoothDeviceInfo& info, const QString& model, const QString& label) {
    if (!info.isValid() || controller_ != nullptr) {
        return;
    }
    device_address_ = info.address().toString();
    device_name_ = info.name().isEmpty() ? QStringLiteral("郊狼设备") : info.name();
    device_model_ = model;
    device_label_ = label.isEmpty() ? device_name_ : label;
    device_type_ = QStringLiteral("coyote");
    device_output_capable_ = true;
    support_state_ = SupportState::Supported;

    // 用完整的扫描结果对象创建控制器
    controller_ = QLowEnergyController::createCentral(info, this);

    connect(controller_, &QLowEnergyController::connected, this, &CoyoteBleDevice::on_controller_connected);
    connect(controller_, &QLowEnergyController::disconnected, this, &CoyoteBleDevice::on_controller_disconnected);
    connect(controller_, &QLowEnergyController::serviceDiscovered, this, [](const QBluetoothUuid&) {});
    connect(controller_, &QLowEnergyController::discoveryFinished, this, [this]() {
        if (controller_ == nullptr) {
            return;
        }
        coyote_service_ = controller_->createServiceObject(kCoyoteService, this);
        if (coyote_service_ != nullptr) {
            connect(coyote_service_, &QLowEnergyService::stateChanged,
                this, &CoyoteBleDevice::on_service_state_changed);
            connect(coyote_service_, &QLowEnergyService::characteristicChanged,
                this, &CoyoteBleDevice::on_characteristic_changed);
            coyote_service_->discoverDetails();
            connect(coyote_service_, QOverload<QLowEnergyService::ServiceError>::of(&QLowEnergyService::errorOccurred),
                this, [this](QLowEnergyService::ServiceError error) {
                    LOG_MODULE("CoyoteBleDevice", "connect_device", LOG_ERROR, "服务错误:" << error);
                    set_status(QStringLiteral("蓝牙服务错误: %1").arg(error));
                });
            connect(coyote_service_, &QLowEnergyService::characteristicWritten,
                this, [](const QLowEnergyCharacteristic& c, const QByteArray& value) {
                    LOG_MODULE("CoyoteBleDevice", "connect_device", LOG_INFO,
                        "写入成功:" << c.uuid().toString().toStdString() << " " << value.toHex().toStdString());
                });
        }
        battery_service_ = controller_->createServiceObject(kBatteryService, this);
        if (battery_service_ != nullptr) {
            connect(battery_service_, &QLowEnergyService::stateChanged, this,
                [this](QLowEnergyService::ServiceState state) {
                    if (state == QLowEnergyService::RemoteServiceDiscovered) {
                        subscribe_battery();
                    }
                });
            connect(battery_service_, &QLowEnergyService::characteristicChanged, this,
                [this](const QLowEnergyCharacteristic& characteristic, const QByteArray& value) {
                    if (characteristic.uuid() == kBatteryCharacteristic) {
                        apply_battery_value(value);
                    }
                });
            // 主动读取的回包同样带电量：不接这个信号读回值会被丢弃
            connect(battery_service_, &QLowEnergyService::characteristicRead, this,
                [this](const QLowEnergyCharacteristic& characteristic, const QByteArray& value) {
                    if (characteristic.uuid() == kBatteryCharacteristic) {
                        apply_battery_value(value);
                    }
                });
            battery_service_->discoverDetails();
        }
    });
    connect(controller_, &QLowEnergyController::errorOccurred, this,
        [this](QLowEnergyController::Error) {
            set_status(QStringLiteral("蓝牙连接失败"));
        });

    set_status(QStringLiteral("正在连接 %1…").arg(display_name()));
    controller_->connectToDevice();
}

void CoyoteBleDevice::disconnect_device() {
    tick_timer_->stop();
    battery_timer_->stop();
    if (controller_ != nullptr) {
        controller_->disconnectFromDevice();
        controller_->deleteLater();
        controller_ = nullptr;
    }
    coyote_service_ = nullptr;
    battery_service_ = nullptr;
    for (auto& channel : {&channel_a_, &channel_b_}) {
        channel->frames.clear();
        channel->frame_index = 0;
    }
    connected_ = false;
    ready_ = false;
    strength_a_ = 0;
    strength_b_ = 0;
    battery_ = -1;
    // 设备标识随连接失效：离线设备不参与默认设备评选，配置键仍在下次连接后继续生效
    device_address_.clear();
    device_label_.clear();
    device_model_.clear();
    emit stateChanged();
    emit strengthChanged();
    emit batteryChanged();
    emit waveStateChanged();
    set_status(QStringLiteral("蓝牙已断开"));
}

bool CoyoteBleDevice::wave_sending(int channel) const {
    return !state_of(channel).frames.isEmpty();
}

int CoyoteBleDevice::wave_frame(int channel) const {
    const ChannelState& state = state_of(channel);
    if (state.frames.isEmpty()) {
        return 0;
    }
    // frame_index 指向下一帧，已下发的那一帧是它的前一格（1 起计数）
    // 收窄依据：取模结果必小于帧数，编辑器限制单通道帧数 600（时长 60000ms / 每帧 100ms），库文件超出该上限也仍远小于 INT_MAX；返回值上游是 QML 的 int 属性
    return static_cast<int>((state.frame_index + state.frames.size() - 1) % state.frames.size() + 1);
}

int CoyoteBleDevice::wave_frames(int channel) const {
    // 收窄依据：编辑器限制单通道帧数 600（时长 60000ms / 每帧 100ms），库文件超出该上限也仍远小于 INT_MAX；返回值上游是 QML 的 int 属性
    return static_cast<int>(state_of(channel).frames.size());
}

void CoyoteBleDevice::set_strength(int channel, int mode, int value) {
    ChannelState& state = (channel == 1) ? channel_a_ : channel_b_;
    if (mode == 3 || mode == 4) {
        // 连续增减：按次数转换为单次增减（沿用规则引擎的 0/1/2 语义）
        state.pending_mode = (mode == 3) ? 2 : 1;
        state.pending_value = 1;
        return;
    }
    if (mode == 0) {
        state.pending_mode = 2;
        state.pending_value = std::max(1, value);
    }
    else if (mode == 1) {
        state.pending_mode = 1;
        state.pending_value = std::max(1, value);
    }
    else {
        state.pending_mode = 3;
        state.pending_value = std::clamp(value, 0, 200);
        // 记录最后一条绝对强度：重连后按它重发，避免界面值与设备实际强度脱节
        if (channel == 1) {
            last_set_a_ = state.pending_value;
        }
        else {
            last_set_b_ = state.pending_value;
        }
    }
}

void CoyoteBleDevice::play_wave(int channel, const QStringList& frames) {
    ChannelState& state = (channel == 1) ? channel_a_ : channel_b_;
    state.frames = frames;
    state.frame_index = 0;
    emit waveStateChanged();
}

void CoyoteBleDevice::stop_wave(int channel) {
    ChannelState& state = (channel == 1) ? channel_a_ : channel_b_;
    state.frames.clear();
    state.frame_index = 0;
    emit waveStateChanged();
}

void CoyoteBleDevice::applyLimits(int limitA, int limitB, int freqBalance, int strengthBalance) {
    limit_a_ = std::clamp(limitA, 0, 200);
    limit_b_ = std::clamp(limitB, 0, 200);
    Q_UNUSED(freqBalance);
    Q_UNUSED(strengthBalance);
    write_bf();
}

QString CoyoteBleDevice::display_name() const {
    // 状态文案与界面的设备名同源：型号显示名优先，其次蓝牙名
    return device_label_.isEmpty() ? device_name_ : device_label_;
}

void CoyoteBleDevice::adopt_profile(const CoyoteBleController::DeviceProfile& profile) {
    if (profile.model.isEmpty() || !device_model_.isEmpty()) {
        return;
    }
    device_model_ = profile.model;
    device_label_ = profile.label;
    device_type_ = profile.type;
    device_output_capable_ = profile.output;
    support_state_ = profile.state;
    emit stateChanged();
}

void CoyoteBleDevice::on_controller_connected() {
    // 重连时旧控制器可能补发信号，只认当前控制器的事件
    if (sender() != controller_) {
        return;
    }
    connected_ = true;
    emit stateChanged();
    set_status(QStringLiteral("已连接 %1，正在发现服务…").arg(display_name()));
    for (auto& channel : {&channel_a_, &channel_b_}) {
        channel->frames.clear();
        channel->frame_index = 0;
        channel->pending_mode = 0;
        channel->waiting_ack = false;
    }
    if (controller_ != nullptr) {
        controller_->discoverServices();
    }
}

void CoyoteBleDevice::on_controller_disconnected() {
    // 重连时旧控制器可能补发信号，只认当前控制器的事件
    if (sender() != controller_) {
        return;
    }
    LOG_MODULE("CoyoteBleDevice", "on_controller_disconnected", LOG_INFO, "蓝牙连接已断开");
    connected_ = false;
    ready_ = false;
    strength_a_ = 0;
    strength_b_ = 0;
    battery_ = -1;
    tick_timer_->stop();
    battery_timer_->stop();
    for (auto& channel : {&channel_a_, &channel_b_}) {
        channel->frames.clear();
        channel->frame_index = 0;
    }
    emit stateChanged();
    emit strengthChanged();
    emit batteryChanged();
    emit waveStateChanged();
    set_status(QStringLiteral("蓝牙已断开"));
}

void CoyoteBleDevice::on_service_state_changed(QLowEnergyService::ServiceState state) {
    if (state == QLowEnergyService::RemoteServiceDiscovering) {
        return;
    }
    if (state != QLowEnergyService::RemoteServiceDiscovered) {
        return;
    }
    ensure_characteristics();
}

void CoyoteBleDevice::on_characteristic_changed(const QLowEnergyCharacteristic& characteristic,
    const QByteArray& value) {
    if (characteristic.uuid() == kBatteryCharacteristic) {
        if (!value.isEmpty()) {
            battery_ = static_cast<quint8>(value.at(0));
            emit batteryChanged();
        }
        return;
    }
    // 尚未识别出型号时按首帧反推：只认能唯一判定的首字节，已有记忆或名称命中时不覆盖
    if (device_model_.isEmpty() && !value.isEmpty()) {
        const quint8 head = static_cast<quint8>(value.at(0));
        const QString inferred = CoyoteBleController::model_from_frame_head(head);
        if (inferred.isEmpty()) {
            if (head == 0xD0 && !model_ambiguity_logged_) {
                model_ambiguity_logged_ = true;
                LOG_MODULE("CoyoteBleDevice", "on_characteristic_changed", LOG_DEBUG,
                    "无法据首帧判定型号: 首字节 D0 在爪印与灵猫之间歧义");
            }
        }
        else if (const QString remembered = CoyoteBleController::remembered_model(device_address_);
                 !remembered.isEmpty() && remembered != inferred) {
            if (!model_conflict_logged_) {
                model_conflict_logged_ = true;
                LOG_MODULE("CoyoteBleDevice", "on_characteristic_changed", LOG_WARN,
                    "首帧反推型号与记忆不一致，以记忆为准: 记忆 " << remembered.toStdString()
                                                                << " 首帧 " << inferred.toStdString());
            }
        }
        else {
            const CoyoteBleController::DeviceProfile inferred_profile =
                CoyoteBleController::identify(QString(), inferred);
            if (!inferred_profile.model.isEmpty()) {
                adopt_profile(inferred_profile);
                CoyoteBleController::remember_model(device_address_, inferred_profile.type);
                LOG_MODULE("CoyoteBleDevice", "on_characteristic_changed", LOG_INFO,
                    "按首帧反推型号: " << inferred_profile.type.toStdString() << " 型号段 "
                                       << inferred_profile.model.toStdString());
            }
        }
    }
    if (!value.isEmpty() && static_cast<quint8>(value.at(0)) == 0x53) {
        // 设备自报身份帧（0x53 + MAC）：只记一次，避免 100ms 级刷屏
        if (!identity_frame_logged_) {
            identity_frame_logged_ = true;
            LOG_MODULE("CoyoteBleDevice", "on_characteristic_changed", LOG_DEBUG,
                "设备身份帧:" << value.toHex().toStdString());
        }
        return;
    }
    if (value.size() >= 4 && static_cast<quint8>(value.at(0)) == 0xB1) {
        const int seq = static_cast<quint8>(value.at(1));
        strength_a_ = static_cast<quint8>(value.at(2));
        strength_b_ = static_cast<quint8>(value.at(3));
        if (channel_a_.waiting_ack && seq == channel_a_.pending_seq) {
            channel_a_.waiting_ack = false;
        }
        if (channel_b_.waiting_ack && seq == channel_b_.pending_seq) {
            channel_b_.waiting_ack = false;
        }
        emit strengthChanged();
    }
}

void CoyoteBleDevice::write_b0() {
    if (coyote_service_ == nullptr) {
        return;
    }
    const auto write_char = coyote_service_->characteristic(write_char_uuid_);
    if (!write_char.isValid()) {
        return;
    }

    const QByteArray data = build_b0();
    coyote_service_->writeCharacteristic(write_char, data, QLowEnergyService::WriteWithoutResponse);

    // 记录本 tick 使用的序号，等待 B1 回执后再接受下一次强度输入
    const int seq = (static_cast<quint8>(data.at(1)) >> 4) & 0x0F;
    if (seq != 0) {
        if (channel_a_.pending_mode != 0 && !channel_a_.waiting_ack) {
            channel_a_.waiting_ack = true;
            channel_a_.pending_seq = seq;
            channel_a_.pending_mode = 0;
        }
        if (channel_b_.pending_mode != 0 && !channel_b_.waiting_ack) {
            channel_b_.waiting_ack = true;
            channel_b_.pending_seq = seq;
            channel_b_.pending_mode = 0;
        }
    }

    if (!channel_a_.frames.isEmpty()) {
        channel_a_.frame_index = (channel_a_.frame_index + 1) % channel_a_.frames.size();
    }
    if (!channel_b_.frames.isEmpty()) {
        channel_b_.frame_index = (channel_b_.frame_index + 1) % channel_b_.frames.size();
    }
    if (!channel_a_.frames.isEmpty() || !channel_b_.frames.isEmpty()) {
        emit waveStateChanged();
    }
}

void CoyoteBleDevice::write_bf() {
    if (coyote_service_ == nullptr) {
        return;
    }
    const auto write_char = coyote_service_->characteristic(write_char_uuid_);
    if (!write_char.isValid()) {
        return;
    }
    QByteArray data;
    data.append(static_cast<char>(0xBF));
    data.append(static_cast<char>(limit_a_ & 0xFF));
    data.append(static_cast<char>(limit_b_ & 0xFF));
    data.append(static_cast<char>(128));
    data.append(static_cast<char>(128));
    data.append(static_cast<char>(128));
    data.append(static_cast<char>(128));
    coyote_service_->writeCharacteristic(write_char, data, QLowEnergyService::WriteWithResponse);
}

void CoyoteBleDevice::ensure_characteristics() {
    if (coyote_service_ == nullptr) {
        return;
    }
    const auto write_char = coyote_service_->characteristic(write_char_uuid_);
    const auto notify_char = coyote_service_->characteristic(notify_char_uuid_);

    LOG_MODULE("CoyoteBleDevice", "ensure_characteristics", LOG_DEBUG, "写特征是否有效:" << write_char.isValid());
    LOG_MODULE("CoyoteBleDevice", "ensure_characteristics", LOG_DEBUG, "通知特征是否有效:" << notify_char.isValid());

    if (!write_char.isValid() || !notify_char.isValid()) {
        set_status(QStringLiteral("未找到郊狼写入/通知特征"));
        return;
    }
    // 写入 CCCD 打开通知（0x0100 小端）
    const auto cccd = notify_char.descriptor(QBluetoothUuid::DescriptorType::ClientCharacteristicConfiguration);
    if (cccd.isValid()) {
        coyote_service_->writeDescriptor(cccd, QByteArray::fromHex("0100"));
    }

    ready_ = true;
    emit stateChanged();
    set_status(QStringLiteral("已连接 %1").arg(display_name()));
    applyLimits(limit_a_, limit_b_, 128, 128);
    // 重连后重发上次绝对强度：设备不会保留断连前的目标值
    if (last_set_a_ >= 0) {
        set_strength(1, 2, last_set_a_);
    }
    if (last_set_b_ >= 0) {
        set_strength(2, 2, last_set_b_);
    }
    tick_timer_->start();
}

void CoyoteBleDevice::set_status(const QString& text) {
    if (status_ == text) {
        return;
    }
    status_ = text;
    emit statusChanged();
}

QByteArray CoyoteBleDevice::build_b0() {
    int a_mode = 0;
    int b_mode = 0;
    int a_value = 0;
    int b_value = 0;
    bool has_op = false;

    if (channel_a_.pending_mode != 0 && !channel_a_.waiting_ack) {
        a_mode = channel_a_.pending_mode;
        a_value = channel_a_.pending_value;
        has_op = true;
    }
    if (channel_b_.pending_mode != 0 && !channel_b_.waiting_ack) {
        b_mode = channel_b_.pending_mode;
        b_value = channel_b_.pending_value;
        has_op = true;
    }

    int seq = 0;
    if (has_op) {
        seq = ++sequence_;
        if (seq > 15) {
            sequence_ = 1;
            seq = 1;
        }
    }

    const QByteArray frame_a = frame_for_channel(channel_a_.frames, channel_a_.frame_index);
    const QByteArray frame_b = frame_for_channel(channel_b_.frames, channel_b_.frame_index);

    QByteArray data;
    data.append(static_cast<char>(0xB0));
    data.append(static_cast<char>(((seq & 0x0F) << 4) | ((a_mode & 0x03) << 2) | (b_mode & 0x03)));
    data.append(static_cast<char>(a_value & 0xFF));
    data.append(static_cast<char>(b_value & 0xFF));
    data.append(frame_a.mid(0, 4));
    data.append(frame_a.mid(4, 4));
    data.append(frame_b.mid(0, 4));
    data.append(frame_b.mid(4, 4));
    return data;
}

QByteArray CoyoteBleDevice::frame_for_channel(const QStringList& frames, int index) const {
    if (frames.isEmpty()) {
        return QByteArray::fromHex(kSilentFrame);
    }
    const QByteArray bytes = QByteArray::fromHex(frames.at(index % frames.size()).toLatin1());
    return bytes.size() == 8 ? bytes : QByteArray::fromHex(kSilentFrame);
}

void CoyoteBleDevice::subscribe_battery() {
    if (battery_service_ == nullptr) {
        return;
    }
    const auto characteristic = battery_service_->characteristic(kBatteryCharacteristic);
    if (!characteristic.isValid()) {
        LOG_MODULE("CoyoteBleDevice", "subscribe_battery", LOG_WARN, "未找到电量特征");
        return;
    }
    // 支持 Notify 时写入 CCCD 订阅电量变化，让电量能随时间刷新
    const auto cccd = characteristic.descriptor(QBluetoothUuid::DescriptorType::ClientCharacteristicConfiguration);
    if (cccd.isValid() && (characteristic.properties() & QLowEnergyCharacteristic::Notify)) {
        battery_service_->writeDescriptor(cccd, QByteArray::fromHex("0100"));
    }
    read_battery();
    battery_timer_->start();
}

void CoyoteBleDevice::read_battery() {
    if (battery_service_ == nullptr || !connected_) {
        return;
    }
    const auto characteristic = battery_service_->characteristic(kBatteryCharacteristic);
    if (!characteristic.isValid()) {
        return;
    }
    battery_service_->readCharacteristic(characteristic);
}

void CoyoteBleDevice::apply_battery_value(const QByteArray& value) {
    if (value.isEmpty()) {
        return;
    }
    const int percent = static_cast<quint8>(value.at(0));
    LOG_MODULE("CoyoteBleDevice", "apply_battery_value", LOG_INFO,
        "电量回传:" << value.toHex().toStdString() << " → " << percent << "%");
    if (percent == battery_) {
        return;
    }
    battery_ = percent;
    emit batteryChanged();
}

const CoyoteBleDevice::ChannelState& CoyoteBleDevice::state_of(int channel) const {
    return (channel == 1) ? channel_a_ : channel_b_;
}


BleDeviceManager::BleDeviceManager(QObject* parent)
    : QObject(parent) {
}

BleDeviceManager::~BleDeviceManager() {
    // 实例是本对象的子对象，由 QObject 析构统一回收；这里只清登记表，避免销毁期回调读到悬空项
    registry_.clear();
    status_text_.clear();
    screen_sync_.clear();
    // 输入设备实例的模块名与登记项归本类持有：destroyed 阶段不再发信号，直接释放
    qDeleteAll(input_links_);
    input_links_.clear();
}

IOutputDevice* BleDeviceManager::open_link(const QBluetoothDeviceInfo& info, const BleLinkRequest& request,
    QString* error) {
    if (error != nullptr) {
        error->clear();
    }
    const QString mac = LinkRegistry::normalize(info.address().toString());
    if (!info.isValid() || mac.isEmpty()) {
        if (error != nullptr) {
            *error = QStringLiteral("设备信息无效，请重新扫描");
        }
        return nullptr;
    }
    // 同一 MAC 已有实例：不新建，避免同一台设备被两份驱动同时写入
    if (IOutputDevice* existing = registry_.find(mac); existing != nullptr) {
        if (error != nullptr) {
            *error = QStringLiteral("该设备已在连接中");
        }
        return nullptr;
    }

    IOutputDevice* link = nullptr;
    if (request.type == QStringLiteral("coyote")) {
        auto* coyote = new CoyoteBleDevice(this);
        watch_link(coyote, mac);
        watch_coyote(coyote, mac);
        coyote->connect_device(info, request.model, request.label);
        link = coyote;
    }
    else if (request.type == QStringLiteral("opossum")) {
        auto* opossum = new OpossumBleController(this);
        opossum->initialize();
        watch_link(opossum, mac);
        watch_opossum(opossum, mac);
        opossum->connect_device(info);
        link = opossum;
    }
    else {
        // 型号未知或本版没有对应驱动：拒绝并说明原因，不假装可用
        LOG_MODULE("BleDeviceManager", "open_link", LOG_WARN,
            "拒绝连接无驱动的型号:" << request.type.toStdString() << " MAC " << mac.toStdString());
        if (error != nullptr) {
            *error = request.label.isEmpty()
                ? QStringLiteral("暂不支持该设备（无对应驱动）")
                : QStringLiteral("暂不支持该设备：%1 无对应驱动").arg(request.label);
        }
        return nullptr;
    }

    if (registry_.add(link) != link) {
        // 地址在连接开始时才写入，这里兜底：登记失败说明实例拿不到 MAC，直接销毁
        LOG_MODULE("BleDeviceManager", "open_link", LOG_ERROR, "链路实例登记失败，已销毁:" << mac.toStdString());
        link->deleteLater();
        if (error != nullptr) {
            *error = QStringLiteral("设备地址无效，无法登记链路");
        }
        return nullptr;
    }
    LOG_MODULE("BleDeviceManager", "open_link", LOG_INFO,
        "链路已登记:" << mac.toStdString() << " 型号 " << request.model.toStdString() << " 当前共 "
                      << registry_.count() << " 台");
    emit linkCreated(link);
    return link;
}

void BleDeviceManager::close_link(const QString& mac) {
    const QString key = LinkRegistry::normalize(mac);
    IOutputDevice* link = registry_.find(key);
    if (link == nullptr) {
        return;
    }
    registry_.remove(key);
    status_text_.remove(key);
    screen_sync_.remove(key);
    emit linkDestroyed(link);
    // 断开先于销毁：驱动析构也会走同一条断开路径，这里显式调用以先发一次状态变化
    if (auto* coyote = qobject_cast<CoyoteBleDevice*>(link); coyote != nullptr) {
        coyote->disconnect_device();
    }
    else if (auto* opossum = qobject_cast<OpossumBleController*>(link); opossum != nullptr) {
        opossum->disconnect_device();
    }
    link->deleteLater();
    LOG_MODULE("BleDeviceManager", "close_link", LOG_INFO,
        "链路已断开:" << key.toStdString() << " 其余 " << registry_.count() << " 台保持连接");
}

void BleDeviceManager::close_all() {
    const QStringList addresses = registry_.addresses();
    for (const QString& address : addresses) {
        close_link(address);
    }
    close_all_input_links();
}

InputLink* BleDeviceManager::open_input_link(const QBluetoothDeviceInfo& info, const BleLinkRequest& request,
    QString* error) {
    if (error != nullptr) {
        error->clear();
    }
    const QString mac = LinkRegistry::normalize(info.address().toString());
    if (!info.isValid() || mac.isEmpty()) {
        if (error != nullptr) {
            *error = QStringLiteral("设备信息无效，请重新扫描");
        }
        return nullptr;
    }
    const QString prefix = request.type == QStringLiteral("pawprint") ? QStringLiteral("paw")
        : request.type == QStringLiteral("civet")                      ? QStringLiteral("civet")
                                                                      : QString();
    if (prefix.isEmpty()) {
        LOG_MODULE("BleDeviceManager", "open_input_link", LOG_WARN,
            "拒绝创建无驱动的输入设备型号:" << request.type.toStdString() << " MAC " << mac.toStdString());
        if (error != nullptr) {
            *error = QStringLiteral("暂不支持该输入设备（无对应驱动）");
        }
        return nullptr;
    }
    if (const InputLink* existing = input_links_.value(mac, nullptr); existing != nullptr) {
        if (existing->connected) {
            if (error != nullptr) {
                *error = QStringLiteral("该设备已在连接中");
            }
            return nullptr;
        }
        // 上一次连接失败留下的空实例：先销毁再重建，避免半路实例占着模块名与状态
        LOG_MODULE("BleDeviceManager", "open_input_link", LOG_INFO,
            "输入设备存在上次未连上的实例，先销毁再重建:" << mac.toStdString());
        close_input_link(mac);
    }

    auto* link = new InputLink();
    link->address = mac;
    link->type = request.type;
    link->model = request.model;
    link->label = request.label;
    int ordinal = 1;
    link->module_name = input_names_.acquire(prefix, mac, &ordinal);
    link->display_name = InputModuleNames::display_name(request.label, mac);
    if (ordinal > 1) {
        // 不同设备的 MAC 后四位可能相同（同型号也常见）：追加序号消歧，避免两台互相覆盖
        LOG_MODULE("BleDeviceManager", "open_input_link", LOG_WARN,
            "输入设备模块名后四位冲突，已消歧为:" << link->module_name.toStdString() << " MAC "
                                                  << mac.toStdString());
    }

    if (request.type == QStringLiteral("pawprint")) {
        auto* paw = new PawPrintsBleController(this);
        connect(paw, &PawPrintsBleController::stateChanged, this, [this, mac]() { sync_input_link_state(mac); });
        connect(paw, &PawPrintsBleController::statusChanged, this, [this, mac]() { sync_input_link_status(mac); });
        paw->initialize();
        link->driver = paw;
    }
    else {
        auto* civet = new CivetBleController(this);
        connect(civet, &CivetBleController::stateChanged, this, [this, mac]() { sync_input_link_state(mac); });
        connect(civet, &CivetBleController::statusChanged, this, [this, mac]() { sync_input_link_status(mac); });
        civet->initialize();
        link->driver = civet;
    }

    input_links_.insert(mac, link);
    // 先广播实例（订阅方在此注册数值模块与内置事件声明），再发起连接，首帧数据不会丢
    emit inputLinkCreated(link);
    if (auto* paw = qobject_cast<PawPrintsBleController*>(link->driver); paw != nullptr) {
        paw->connect_device(info);
    }
    else if (auto* civet = qobject_cast<CivetBleController*>(link->driver); civet != nullptr) {
        civet->connect_device(info);
    }
    LOG_MODULE("BleDeviceManager", "open_input_link", LOG_INFO,
        "输入设备实例已登记:" << mac.toStdString() << " 型号 " << request.model.toStdString() << " 模块 "
                              << link->module_name.toStdString() << " 当前共 " << input_links_.size() << " 台");
    return link;
}

void BleDeviceManager::close_input_link(const QString& mac) {
    const QString key = LinkRegistry::normalize(mac);
    InputLink* link = input_links_.take(key);
    if (link == nullptr) {
        return;
    }
    // 顺序：先让订阅方注销数值模块与内置声明（此刻驱动仍活着），再断开并销毁驱动，最后释放实例
    emit inputLinkDestroyed(link);
    input_names_.release(link->module_name);
    if (auto* paw = qobject_cast<PawPrintsBleController*>(link->driver); paw != nullptr) {
        paw->disconnect_device();
    }
    else if (auto* civet = qobject_cast<CivetBleController*>(link->driver); civet != nullptr) {
        civet->disconnect_device();
    }
    if (link->driver != nullptr) {
        link->driver->deleteLater();
    }
    const QString module_name = link->module_name;
    delete link;
    LOG_MODULE("BleDeviceManager", "close_input_link", LOG_INFO,
        "输入设备实例已注销:" << key.toStdString() << " 模块 " << module_name.toStdString() << " 其余 "
                              << input_links_.size() << " 台保持连接");
}

void BleDeviceManager::close_all_input_links() {
    const QStringList addresses = input_links_.keys();
    for (const QString& address : addresses) {
        close_input_link(address);
    }
}

void BleDeviceManager::watch_link(IOutputDevice* device, const QString& mac) {
    if (device == nullptr) {
        return;
    }
    const QString key = LinkRegistry::normalize(mac);
    connect(device, &IOutputDevice::outputStateChanged, this, [this, device, key]() {
        if (device->connected() || !registry_.contains(key)) {
            return;
        }
        // 设备自行掉线（断电 / 超距）：注销并销毁该 MAC 的实例，其它设备保持连接
        LOG_MODULE("BleDeviceManager", "watch_link", LOG_INFO,
            "链路自行掉线，已注销:" << key.toStdString());
        close_link(key);
    });
}

void BleDeviceManager::watch_coyote(QObject* device, const QString& mac) {
    auto* coyote = qobject_cast<CoyoteBleDevice*>(device);
    if (coyote == nullptr) {
        return;
    }
    const QString key = LinkRegistry::normalize(mac);
    connect(coyote, &CoyoteBleDevice::statusChanged, this, [this, coyote, key]() {
        status_text_.insert(key, coyote->status());
        emit linkStatusChanged(coyote);
    });
    connect(coyote, &QObject::destroyed, this, [this, key]() {
        registry_.remove(key);
        status_text_.remove(key);
        screen_sync_.remove(key);
    });
}

void BleDeviceManager::watch_opossum(QObject* device, const QString& mac) {
    auto* opossum = qobject_cast<OpossumBleController*>(device);
    if (opossum == nullptr) {
        return;
    }
    const QString key = LinkRegistry::normalize(mac);
    connect(opossum, &OpossumBleController::statusChanged, this, [this, opossum, key]() {
        status_text_.insert(key, opossum->status());
        emit linkStatusChanged(opossum);
    });
    connect(opossum, &OpossumBleController::screenSyncChanged, this, [this, opossum, key]() {
        screen_sync_.insert(key, opossum->screen_sync_available());
    });
    connect(opossum, &QObject::destroyed, this, [this, key]() {
        registry_.remove(key);
        status_text_.remove(key);
        screen_sync_.remove(key);
    });
}

void BleDeviceManager::sync_input_link_state(const QString& mac) {
    const QString key = LinkRegistry::normalize(mac);
    InputLink* link = input_links_.value(key, nullptr);
    if (link == nullptr || link->driver == nullptr) {
        return;
    }
    bool connected = false;
    int battery = -1;
    QString status;
    if (auto* paw = qobject_cast<PawPrintsBleController*>(link->driver); paw != nullptr) {
        connected = paw->connected();
        battery = paw->battery();
        status = paw->status();
    }
    else if (auto* civet = qobject_cast<CivetBleController*>(link->driver); civet != nullptr) {
        connected = civet->connected();
        battery = civet->battery();
        status = civet->status();
    }
    const bool was_connected = link->connected;
    link->connected = connected;
    link->battery = battery;
    link->status_text = status;
    if (connected && !was_connected) {
        emit inputLinkConnected(link);
    }
    emit inputLinkStatusChanged(link);
    if (!connected && was_connected) {
        // 设备自行掉线（断电 / 超距）：注销并销毁该 MAC 的实例，其它设备保持连接
        LOG_MODULE("BleDeviceManager", "sync_input_link_state", LOG_INFO,
            "输入设备链路自行掉线，已注销:" << key.toStdString());
        close_input_link(key);
    }
}

void BleDeviceManager::sync_input_link_status(const QString& mac) {
    const QString key = LinkRegistry::normalize(mac);
    InputLink* link = input_links_.value(key, nullptr);
    if (link == nullptr || link->driver == nullptr) {
        return;
    }
    if (auto* paw = qobject_cast<PawPrintsBleController*>(link->driver); paw != nullptr) {
        link->status_text = paw->status();
        link->battery = paw->battery();
    }
    else if (auto* civet = qobject_cast<CivetBleController*>(link->driver); civet != nullptr) {
        link->status_text = civet->status();
        link->battery = civet->battery();
    }
    emit inputLinkStatusChanged(link);
}

// moc -i 的原始输出：元对象定义（moc 不认识模块，由构建期 dglab_add_module_moc 生成）
#include "moc_BleDeviceManager.inc"
