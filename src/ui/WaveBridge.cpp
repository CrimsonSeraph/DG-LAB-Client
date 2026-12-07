// Copyright (c) 2026 CrimsonSeraph(ltyy.leoyu@gmail.com)
// SPDX-License-Identifier: GPL-3.0-only

#include "wave/DglabWaveHeaders.hpp"

#include "DebugLog.h"
#include "DeviceController.h"
#include "WaveBridge.h"
#include "WaveLibrary.h"

#include <QDir>
#include <QStandardPaths>
#include <QVariantMap>

#include <algorithm>

import Dglab.Wave;

WaveBridge::WaveBridge(DeviceController* device, QObject* parent)
    : QObject(parent)
    , device_(device) {
    const std::string stored = AppConfig::instance().get_value<std::string>("app.wave.tagFilterMode", "or");
    filter_mode_ = (QString::fromStdString(stored).trimmed().toLower() == QStringLiteral("and"))
                       ? QStringLiteral("and")
                       : QStringLiteral("or");
    rebuild_filter();
}

void WaveBridge::initialize() {
    auto& library = WaveLibrary::instance();
    connect(&library, &WaveLibrary::library_changed, this, &WaveBridge::dataChanged);
    connect(&library, &WaveLibrary::current_changed, this, &WaveBridge::dataChanged);
    // 导出文案依赖库内容与通道当前波形：库变化时一并刷新
    connect(&library, &WaveLibrary::library_changed, this, &WaveBridge::exportChanged);
    connect(&library, &WaveLibrary::current_changed, this, &WaveBridge::exportChanged);
    // 标签库变化与波形内容变化都会影响标签选择器的勾选态与用量
    connect(&library, &WaveLibrary::tags_changed, this, &WaveBridge::tagsChanged);
    connect(&library, &WaveLibrary::library_changed, this, &WaveBridge::tagsChanged);
    beginCreate();
    connect(&WaveLibrary::instance(), &WaveLibrary::library_changed, this, [this]() {
        rebuild_filter();
        emit filterChanged();
    });
    connect(&WaveLibrary::instance(), &WaveLibrary::tags_changed, this, [this]() {
        rebuild_filter();
        emit filterChanged();
    });
    LOG_MODULE("WaveBridge", "initialize", LOG_INFO, "波形桥接初始化完成");
}

QVariantList WaveBridge::waves() const {
    QVariantList list;
    auto& library = WaveLibrary::instance();
    const QString active_protocol = library.protocol();
    for (const auto& name : library.names()) {
        const Wave* wave = library.get(name);
        if (wave == nullptr) {
            continue;
        }
        list.append(wave_entry(QString::fromStdString(name), *wave, active_protocol));
    }
    return list;
}

QString WaveBridge::current_a() const {
    return WaveLibrary::instance().current("A");
}

QString WaveBridge::current_b() const {
    return WaveLibrary::instance().current("B");
}

QVariantList WaveBridge::points_a() const {
    return points_from_frames(WaveLibrary::instance().frames_for("A"));
}

QVariantList WaveBridge::points_b() const {
    return points_from_frames(WaveLibrary::instance().frames_for("B"));
}

QVariantList WaveBridge::amplitude_a() const {
    return amplitudes_from_frames(WaveLibrary::instance().frames_for("A"));
}

QVariantList WaveBridge::amplitude_b() const {
    return amplitudes_from_frames(WaveLibrary::instance().frames_for("B"));
}

QVariantList WaveBridge::draft_sections() const {
    QVariantList list;
    for (int index = 0; index < static_cast<int>(draft_sections_.size()); ++index) {
        const WaveSection& section = draft_sections_[static_cast<size_t>(index)];
        QVariantMap item;
        item.insert(QStringLiteral("index"), index);
        item.insert(QStringLiteral("summary"), section_summary(section));
        item.insert(QStringLiteral("durationMs"), section.duration_ms);
        item.insert(QStringLiteral("freqStart"), section.freq_start);
        item.insert(QStringLiteral("freqEnd"), section.freq_end);
        item.insert(QStringLiteral("strengthStart"), section.strength_start);
        item.insert(QStringLiteral("strengthEnd"), section.strength_end);
        item.insert(QStringLiteral("selected"), index == selected_section_);
        list.append(item);
    }
    return list;
}

int WaveBridge::section_duration() const {
    const WaveSection* section = const_cast<WaveBridge*>(this)->selected_section();
    return section == nullptr ? 1000 : section->duration_ms;
}

int WaveBridge::section_freq_start() const {
    const WaveSection* section = const_cast<WaveBridge*>(this)->selected_section();
    return section == nullptr ? 50 : section->freq_start;
}

int WaveBridge::section_freq_end() const {
    const WaveSection* section = const_cast<WaveBridge*>(this)->selected_section();
    return section == nullptr ? 50 : section->freq_end;
}

int WaveBridge::section_strength_start() const {
    const WaveSection* section = const_cast<WaveBridge*>(this)->selected_section();
    return section == nullptr ? 50 : section->strength_start;
}

int WaveBridge::section_strength_end() const {
    const WaveSection* section = const_cast<WaveBridge*>(this)->selected_section();
    return section == nullptr ? 50 : section->strength_end;
}

QVariantList WaveBridge::draft_points() const {
    return points_from_frames(draft_frames_v3_);
}

QString WaveBridge::draft_frames_text() const {
    return draft_frames_v3_.join(QStringLiteral("\n"));
}

bool WaveBridge::draft_dirty() const {
    return !has_saved_ || draft_fingerprint() != saved_fingerprint_;
}

QString WaveBridge::protocol() const {
    return WaveLibrary::instance().protocol();
}

bool WaveBridge::draft_sendable() const {
    const QString active_protocol = WaveLibrary::instance().protocol();
    const QStringList& frames = active_protocol == QStringLiteral("v2") ? draft_frames_v2_ : draft_frames_v3_;
    return !frames.isEmpty();
}

int WaveBridge::export_format_index() const {
    if (export_format_ == QStringLiteral("pulse")) {
        return 1;
    }
    return export_format_ == QStringLiteral("zip") ? 2 : 0;
}

int WaveBridge::export_scope_index() const {
    return export_scope_ == QStringLiteral("all") ? 1 : 0;
}

bool WaveBridge::export_allowed() const {
    if (export_format_ == QStringLiteral("pulse")) {
        // .pulse 一次只装一个波形：范围必须是当前波形且该通道已绑定波形
        return export_scope_ == QStringLiteral("current") && !target_wave_name().isEmpty();
    }
    if (export_format_ == QStringLiteral("zip")) {
        // zip 是多波形批量归档：范围必须是全部波形且库中有波形
        return export_scope_ == QStringLiteral("all") && !WaveLibrary::instance().names().empty();
    }
    if (export_scope_ == QStringLiteral("all")) {
        return !WaveLibrary::instance().names().empty();
    }
    return !target_wave_name().isEmpty();
}

QString WaveBridge::export_hint() const {
    const QString current = target_wave_name();
    if (export_format_ == QStringLiteral("pulse")) {
        if (export_scope_ == QStringLiteral("all")) {
            return QStringLiteral(
                "「全部波形」只能导出为 JSON：.pulse 一个文件只装一个波形，"
                "请改选「当前波形」逐条导出，或把格式改回 JSON。");
        }
        if (current.isEmpty()) {
            return QStringLiteral("目标通道 %1 还没有绑定波形，无法导出 .pulse。").arg(target_channel_);
        }
        return QStringLiteral("将把通道 %1 的《%2》导出为 .pulse，文件内容为该波形的 raw 原文。")
            .arg(target_channel_, current);
    }
    if (export_format_ == QStringLiteral("zip")) {
        if (export_scope_ != QStringLiteral("all")) {
            return QStringLiteral(
                "zip 是多波形批量归档：请把范围改为「全部波形」。单波形请用 .pulse，"
                "需要 V2 / V3 帧数据请用 JSON。");
        }
        const int count = static_cast<int>(WaveLibrary::instance().names().size());
        return QStringLiteral("将把波形库中全部 %1 个波形导出为一个 zip：每个波形一个 .pulse，"
                              "另附 index.json 名称清单（与官方 App 的 .pulse 互通）。")
            .arg(count);
    }
    if (export_scope_ == QStringLiteral("all")) {
        const int count = static_cast<int>(WaveLibrary::instance().names().size());
        return QStringLiteral("将把波形库中全部 %1 个波形导出为一个 JSON 数组（V2 与 V3 帧同时写出）。")
            .arg(count);
    }
    if (current.isEmpty()) {
        return QStringLiteral("目标通道 %1 还没有绑定波形，请先在波形库中指派一个。").arg(target_channel_);
    }
    return QStringLiteral("将把通道 %1 的《%2》导出为 JSON 数组（V2 与 V3 帧同时写出）。")
        .arg(target_channel_, current);
}

QString WaveBridge::export_suggested_path() const {
    const QString directory = export_directory();
    const QString suffix = export_suffix();
    QString base = target_wave_name();
    if (export_format_ != QStringLiteral("pulse") && export_scope_ == QStringLiteral("all")) {
        base = QStringLiteral("waves");
    }
    if (base.isEmpty()) {
        base = QStringLiteral("wave");
    }
    return directory + QStringLiteral("/") + base + QLatin1Char('.') + suffix;
}

int WaveBridge::conflict_count() const {
    return static_cast<int>(conflict_names_.size());
}

QVariantList WaveBridge::tag_library() const {
    QVariantList list;
    auto& library = WaveLibrary::instance();
    const Wave* target = tag_target_name_.isEmpty() ? nullptr : library.get(tag_target_name_.toStdString());
    for (const QString& tag : library.all_tags()) {
        QVariantMap item;
        item.insert(QStringLiteral("name"), tag);
        item.insert(QStringLiteral("builtin"), library.is_builtin_tag(tag));
        item.insert(QStringLiteral("usage"), library.tag_usage(tag));
        item.insert(QStringLiteral("checked"), target != nullptr && target->has_tag(tag));
        list.append(item);
    }
    return list;
}

QVariantList WaveBridge::tag_categories() const {
    auto& library = WaveLibrary::instance();
    const Wave* target = tag_target_name_.isEmpty() ? nullptr : library.get(tag_target_name_.toStdString());
    QVariantList result;
    for (const WaveTagCategory& category : library.tag_categories()) {
        QVariantList tags;
        for (const QString& tag : category.tags) {
            QVariantMap item;
            item.insert(QStringLiteral("name"), tag);
            item.insert(QStringLiteral("builtin"), library.is_builtin_tag(tag));
            item.insert(QStringLiteral("usage"), library.tag_usage(tag));
            item.insert(QStringLiteral("checked"), target != nullptr && target->has_tag(tag));
            // 内置表挂在官方波形上的标签在界面上锁定，只能查看
            item.insert(QStringLiteral("locked"),
                target != nullptr && library.is_tag_builtin_mounted(tag_target_name_.toStdString(), tag));
            tags.append(item);
        }
        QVariantMap entry;
        entry.insert(QStringLiteral("name"), category.name);
        entry.insert(QStringLiteral("builtin"), category.builtin);
        entry.insert(QStringLiteral("tags"), tags);
        result.append(entry);
    }
    return result;
}

QStringList WaveBridge::builtin_tags() const {
    return WaveLibrary::instance().builtin_tags();
}

QStringList WaveBridge::custom_tags() const {
    return WaveLibrary::instance().custom_tags();
}

int WaveBridge::tag_max_length() const {
    return Wave::TAG_MAX_LENGTH;
}

QStringList WaveBridge::filter_tags() const {
    return filter_tags_;
}

QString WaveBridge::filter_mode() const {
    return filter_mode_;
}

void WaveBridge::set_filter_mode(const QString& mode) {
    const QString normalized = mode.trimmed().toLower();
    if (normalized != QStringLiteral("or") && normalized != QStringLiteral("and")) {
        return;
    }
    if (normalized == filter_mode_) {
        return;
    }
    filter_mode_ = normalized;
    AppConfig::instance().set_value("app.wave.tagFilterMode", filter_mode_.toStdString());
    rebuild_filter();
    emit filterChanged();
}

QVariantList WaveBridge::filtered_waves() const {
    return filtered_cache_;
}

void WaveBridge::setProtocol(const QString& protocol) {
    WaveLibrary::instance().set_protocol(protocol);
    last_error_.clear();
    emit dataChanged();
    emit draftChanged();
}

void WaveBridge::setTargetChannel(const QString& channel) {
    if (channel != QStringLiteral("A") && channel != QStringLiteral("B")) {
        return;
    }
    target_channel_ = channel;
    emit dataChanged();
}

void WaveBridge::assignWave(const QString& name) {
    if (name.isEmpty()) {
        return;
    }
    WaveLibrary::instance().set_current(target_channel_.toStdString(), name.toStdString());
    LOG_MODULE("WaveBridge", "assignWave", LOG_INFO,
        "通道 " + target_channel_.toStdString() + " 已指派波形: " + name.toStdString());
    emit dataChanged();
}

void WaveBridge::clearWave(const QString& channel) {
    if (channel != QStringLiteral("A") && channel != QStringLiteral("B")) {
        return;
    }
    if (WaveLibrary::instance().current(channel.toStdString()).isEmpty()) {
        return;
    }
    WaveLibrary::instance().set_current(channel.toStdString(), std::string());
    LOG_MODULE("WaveBridge", "clearWave", LOG_INFO,
        "通道 " + channel.toStdString() + " 已解除波形指派");
    emit dataChanged();
}

QVariantList WaveBridge::wavePoints(const QString& name) const {
    if (name.isEmpty()) {
        return QVariantList();
    }
    const Wave* wave = WaveLibrary::instance().get(name.toStdString());
    if (wave == nullptr) {
        return QVariantList();
    }
    // points_from_frames 按 V3 的 4×25ms 子单元解析，与 pointsA / pointsB 同源
    return points_from_frames(wave->frames_v3);
}

void WaveBridge::deleteWave(const QString& name) {
    if (name.isEmpty()) {
        return;
    }
    if (WaveLibrary::instance().is_official(name.toStdString())) {
        last_error_ = QStringLiteral("「%1」是内置官方波形，不可删除").arg(name);
        LOG_MODULE("WaveBridge", "deleteWave", LOG_WARN, last_error_.toStdString());
        emit draftChanged();
        return;
    }
    WaveLibrary::instance().remove(name.toStdString());
    emit dataChanged();
}

void WaveBridge::sendWave(const QString& name, const QString& channel) {
    const Wave* wave = WaveLibrary::instance().get(name.toStdString());
    if (wave == nullptr || device_ == nullptr) {
        return;
    }
    QString error;
    const QStringList frames = library_frames_for_send(*wave, error);
    if (frames.isEmpty()) {
        last_error_ = error;
        LOG_MODULE("WaveBridge", "sendWave", LOG_WARN, error.toStdString());
        emit draftChanged();
        return;
    }
    const int channel_index = (channel == QStringLiteral("B")) ? 2 : 1;
    const int seconds = std::max(1, (static_cast<int>(frames.size()) * 100 + 999) / 1000);
    device_->sendWave(channel_index, frames, seconds);
    WaveLibrary::instance().set_current(channel.toStdString(), name.toStdString());
    last_error_.clear();
    LOG_MODULE("WaveBridge", "sendWave", LOG_INFO, "已发送波形: " + name.toStdString());
    emit dataChanged();
    emit draftChanged();
}

void WaveBridge::beginCreate() {
    WaveSection section;
    draft_sections_ = {section};
    selected_section_ = 0;
    draft_name_ = QStringLiteral("新波形");
    // 新草稿还没落库：保留「未保存」语义，并清掉上一份草稿遗留的错误
    has_saved_ = false;
    saved_fingerprint_.clear();
    last_error_.clear();
    regenerate_frames();
    emit draftChanged();
}

void WaveBridge::addSection() {
    WaveSection section;
    if (!draft_sections_.empty() && selected_section_ >= 0) {
        const WaveSection& last = draft_sections_[static_cast<size_t>(selected_section_)];
        section = last;
        section.freq_start = last.freq_end;
        section.strength_start = last.strength_end;
        section.freq_end = last.freq_end;
        section.strength_end = last.strength_end;
    }
    draft_sections_.push_back(section);
    selected_section_ = static_cast<int>(draft_sections_.size()) - 1;
    regenerate_frames();
    emit draftChanged();
}

void WaveBridge::removeSelectedSection() {
    if (selected_section_ < 0 || selected_section_ >= static_cast<int>(draft_sections_.size())) {
        return;
    }
    if (draft_sections_.size() <= 1) {
        return;
    }
    draft_sections_.erase(draft_sections_.begin() + selected_section_);
    selected_section_ = std::min(selected_section_, static_cast<int>(draft_sections_.size()) - 1);
    regenerate_frames();
    emit draftChanged();
}

void WaveBridge::selectSection(int index) {
    if (index < 0 || index >= static_cast<int>(draft_sections_.size())) {
        return;
    }
    selected_section_ = index;
    emit draftChanged();
}

void WaveBridge::applySectionEdits(int duration, int freqStart, int freqEnd, int strengthStart,
    int strengthEnd) {
    WaveSection* section = selected_section();
    if (section == nullptr) {
        return;
    }
    section->duration_ms = std::clamp(duration, 100, 60000);
    section->freq_start = std::clamp(freqStart, 10, 240);
    section->freq_end = std::clamp(freqEnd, 10, 240);
    section->strength_start = std::clamp(strengthStart, 0, 100);
    section->strength_end = std::clamp(strengthEnd, 0, 100);
    regenerate_frames();
    emit draftChanged();
}

void WaveBridge::applyRawFrames(const QString& text) {
    QStringList frames;
    const QStringList lines = text.split(QRegularExpression(QStringLiteral("[\\s,;]+")), Qt::SkipEmptyParts);
    for (const auto& line : lines) {
        const QString frame = line.trimmed().toUpper();
        if (frame.size() == 16 && QRegularExpression(QStringLiteral("^[0-9A-F]{16}$")).match(frame).hasMatch()) {
            frames.append(frame);
        }
    }
    if (frames.isEmpty()) {
        return;
    }
    draft_sections_.clear();
    selected_section_ = -1;
    draft_frames_v2_.clear();
    draft_frames_v3_ = frames;
    emit draftChanged();
}

bool WaveBridge::saveDraft(const QString& name) {
    if (name.isEmpty()) {
        last_error_ = QStringLiteral("波形名称为空，请填写名称后再保存");
        emit draftChanged();
        return false;
    }
    if (WaveLibrary::instance().is_official(name.toStdString())) {
        last_error_ = QStringLiteral("「%1」是内置官方波形，不可覆盖，请换一个名称").arg(name);
        emit draftChanged();
        return false;
    }
    if (draft_frames_v3_.isEmpty() && draft_frames_v2_.isEmpty()) {
        last_error_ = QStringLiteral("当前草稿没有可保存的波形帧");
        emit draftChanged();
        return false;
    }
    Wave wave;
    wave.name = name.toStdString();
    wave.source = WaveSource::User;
    wave.sections = draft_sections_;
    wave.frames_v2 = draft_frames_v2_;
    wave.frames_v3 = draft_frames_v3_;
    // 覆盖已有波形时保留它的标签：编辑器不编辑标签
    if (const Wave* existing = WaveLibrary::instance().get(name.toStdString())) {
        wave.tags = existing->tags;
    }
    draft_name_ = name;
    const bool ok = WaveLibrary::instance().save(wave);
    if (ok) {
        last_error_.clear();
        has_saved_ = true;
        saved_fingerprint_ = draft_fingerprint();
    }
    else {
        last_error_ = QStringLiteral("写入波形库失败：") + name;
    }
    emit draftChanged();
    return ok;
}

void WaveBridge::sendDraft(const QString& channel) {
    const QString channel_label = (channel == QStringLiteral("B")) ? QStringLiteral("B") : QStringLiteral("A");
    if (device_ == nullptr) {
        last_error_ = QStringLiteral("设备未就绪，波形未发送");
        emit draftChanged();
        return;
    }
    QString error;
    const QStringList frames = draft_frames_for_send(error);
    if (frames.isEmpty()) {
        last_error_ = error;
        LOG_MODULE("WaveBridge", "sendDraft", LOG_WARN, error.toStdString());
        emit draftChanged();
        return;
    }
    const int channel_index = (channel_label == QStringLiteral("B")) ? 2 : 1;
    const int seconds = std::max(1, (static_cast<int>(frames.size()) * 100 + 999) / 1000);
    device_->sendWave(channel_index, frames, seconds);
    last_error_.clear();
    LOG_MODULE("WaveBridge", "sendDraft", LOG_INFO, "已发送草稿波形");
    emit draftChanged();
    emit draftSent(channel_label, seconds);
}

void WaveBridge::loadIntoEditor(const QString& name) {
    const Wave* wave = WaveLibrary::instance().get(name.toStdString());
    if (wave == nullptr) {
        return;
    }
    draft_name_ = name;
    draft_sections_ = wave->sections;
    draft_frames_v2_ = wave->frames_v2;
    draft_frames_v3_ = wave->frames_v3;
    selected_section_ = draft_sections_.empty() ? -1 : 0;
    // 载入的正是库中内容：草稿与已保存内容一致
    has_saved_ = true;
    saved_fingerprint_ = draft_fingerprint();
    last_error_.clear();
    emit draftChanged();
}

void WaveBridge::setExportFormat(int index) {
    QString format = QStringLiteral("json");
    if (index == 1) {
        format = QStringLiteral("pulse");
    }
    else if (index == 2) {
        format = QStringLiteral("zip");
    }
    if (format == export_format_) {
        return;
    }
    export_format_ = format;
    emit exportChanged();
}

void WaveBridge::setExportScope(int index) {
    const QString scope = (index == 1) ? QStringLiteral("all") : QStringLiteral("current");
    if (scope == export_scope_) {
        return;
    }
    export_scope_ = scope;
    emit exportChanged();
}

void WaveBridge::exportToFile(const QString& path) {
    auto& library = WaveLibrary::instance();
    QString target = path.trimmed();
    if (target.isEmpty()) {
        emit operationFailed(QStringLiteral("未选择导出文件"));
        return;
    }
    // 保存对话框可能补上别的波形扩展名（如按格式切换前的 .json）：先去掉已知后缀再补目标后缀
    const QString suffix = export_suffix();
    for (const QString& known : {QStringLiteral("json"), QStringLiteral("pulse"), QStringLiteral("zip")}) {
        if (target.endsWith(QLatin1Char('.') + known, Qt::CaseInsensitive)) {
            target.chop(known.size() + 1);
            break;
        }
    }
    target += QLatin1Char('.') + suffix;

    QString error;
    QStringList notes;
    bool ok = false;
    if (export_format_ == QStringLiteral("pulse")) {
        const QString name = target_wave_name();
        if (name.isEmpty()) {
            emit operationFailed(QStringLiteral("目标通道没有绑定波形，未导出"));
            return;
        }
        ok = library.export_pulse(target, name.toStdString(), error);
    }
    else if (export_format_ == QStringLiteral("zip")) {
        std::vector<std::string> names;
        if (export_scope_ == QStringLiteral("all")) {
            names = library.names();
        }
        else {
            const QString name = target_wave_name();
            if (name.isEmpty()) {
                emit operationFailed(QStringLiteral("目标通道没有绑定波形，未导出"));
                return;
            }
            names.push_back(name.toStdString());
        }
        ok = library.export_zip(target, names, error, notes);
    }
    else {
        std::vector<std::string> names;
        if (export_scope_ == QStringLiteral("all")) {
            names = library.names();
        }
        else {
            const QString name = target_wave_name();
            if (name.isEmpty()) {
                emit operationFailed(QStringLiteral("目标通道没有绑定波形，未导出"));
                return;
            }
            names.push_back(name.toStdString());
        }
        ok = library.export_json(target, names, error, notes);
    }
    if (!ok) {
        emit operationFailed(error);
        return;
    }
    QString summary = QStringLiteral("已导出 %1").arg(target);
    if (!notes.isEmpty()) {
        summary += QStringLiteral("（%1）").arg(notes.join(QStringLiteral("；")));
    }
    emit exportFinished(summary);
}

void WaveBridge::importFromFile(const QString& path) {
    auto& library = WaveLibrary::instance();
    const WaveImportPlan plan = library.plan_import(path);
    if (!plan.error.isEmpty()) {
        emit operationFailed(plan.error);
        return;
    }
    if (plan.waves.empty()) {
        // 全部条目都解析失败：直接把逐条原因汇总回去
        WaveImportResult result;
        result.notes = plan.skipped;
        result.skipped = static_cast<int>(plan.skipped.size());
        emit importFinished(result.summary(), false);
        return;
    }

    pending_import_ = plan;
    has_pending_import_ = true;
    conflict_names_ = plan.conflicts;
    pending_rename_ = QString::fromStdString(library.suggest_name(plan.waves.front().name));
    emit importChanged();
    if (!plan.conflicts.isEmpty()) {
        emit importConflictRequested(static_cast<int>(plan.conflicts.size()));
        return;
    }
    apply_pending_import(QStringLiteral("skip"), QString());
}

void WaveBridge::resolveConflict(const QString& action, const QString& renameTo) {
    if (!has_pending_import_) {
        return;
    }
    apply_pending_import(action, renameTo);
}

void WaveBridge::cancelPendingImport() {
    if (!has_pending_import_) {
        return;
    }
    pending_import_ = WaveImportPlan();
    has_pending_import_ = false;
    conflict_names_.clear();
    pending_rename_.clear();
    emit importChanged();
    LOG_MODULE("WaveBridge", "cancelPendingImport", LOG_INFO, "已取消待写入的导入波形");
}

void WaveBridge::beginTagEdit(const QString& name) {
    tag_target_name_ = name.trimmed();
    emit tagsChanged();
}

void WaveBridge::endTagEdit() {
    if (tag_target_name_.isEmpty()) {
        return;
    }
    tag_target_name_.clear();
    emit tagsChanged();
}

void WaveBridge::toggleTag(const QString& tag) {
    auto& library = WaveLibrary::instance();
    if (tag_target_name_.isEmpty() || tag.trimmed().isEmpty()) {
        return;
    }
    const Wave* wave = library.get(tag_target_name_.toStdString());
    if (wave == nullptr) {
        emit operationFailed(QStringLiteral("波形《%1》不在波形库中").arg(tag_target_name_));
        return;
    }
    if (wave->has_tag(tag)) {
        // 内置表挂在官方波形上的标签界面锁定，数据层同样拒绝移除
        if (library.is_tag_builtin_mounted(tag_target_name_.toStdString(), tag)) {
            emit operationFailed(QStringLiteral("「%1」由内置标签表挂在波形《%2》上，不可移除")
                    .arg(library.canonical_tag(tag), tag_target_name_));
            return;
        }
        QString error;
        if (!library.detach_tag(tag_target_name_.toStdString(), tag, &error)) {
            emit operationFailed(error);
            return;
        }
        LOG_MODULE("WaveBridge", "toggleTag", LOG_INFO,
            "波形已移除标签: " + tag_target_name_.toStdString() + " / " + tag.toStdString());
        return;
    }
    QString error;
    // 勾选时自动登记进标签库：库里没有的名字登记进「用户自定义」分类，已有名字沿用库里的分类与写法
    if (library.category_of_tag(tag).isEmpty() && !library.create_user_tag(tag, &error)) {
        emit operationFailed(error);
        return;
    }
    if (!library.attach_tag(tag_target_name_.toStdString(), tag, &error)) {
        emit operationFailed(error);
    }
}

bool WaveBridge::createTag(const QString& tag) {
    return createTagInCategory(QString(), tag);
}

bool WaveBridge::createTagInCategory(const QString& category, const QString& tag) {
    auto& library = WaveLibrary::instance();
    const QString trimmed = tag.trimmed();
    // 空标签名直接忽略
    if (trimmed.isEmpty()) {
        return false;
    }
    if (trimmed.size() > Wave::TAG_MAX_LENGTH) {
        emit operationFailed(QStringLiteral("标签名最长 %1 个字符，已拒绝：%2")
                .arg(Wave::TAG_MAX_LENGTH)
                .arg(trimmed));
        return false;
    }
    QString error;
    // 分类名为空表示「用户自定义」分类：新建标签的默认落点
    const bool created = category.trimmed().isEmpty() ? library.create_user_tag(trimmed, &error)
                                                      : library.create_tag(category, trimmed, &error);
    if (!created) {
        emit operationFailed(error);
        return false;
    }
    // 大小写不同视为同一个标签：沿用标签库里的写法
    const QString canonical = library.canonical_tag(trimmed);
    if (tag_target_name_.isEmpty()) {
        return true;
    }
    const Wave* wave = library.get(tag_target_name_.toStdString());
    if (wave != nullptr && !wave->has_tag(canonical) && !library.attach_tag(tag_target_name_.toStdString(), canonical, &error)) {
        emit operationFailed(error);
    }
    LOG_MODULE("WaveBridge", "createTagInCategory", LOG_INFO,
        "已新建标签: " + canonical.toStdString() + " / " + category.toStdString());
    return true;
}

int WaveBridge::tagUsage(const QString& tag) {
    return WaveLibrary::instance().tag_usage(tag);
}

void WaveBridge::removeTag(const QString& tag) {
    QString error;
    const int detached = WaveLibrary::instance().remove_tag(tag, &error);
    if (detached < 0) {
        emit operationFailed(error);
        return;
    }
    LOG_MODULE("WaveBridge", "removeTag", LOG_INFO,
        "已删除标签: " + tag.toStdString() + "（从 " + std::to_string(detached) + " 个波形上移除）");
}

bool WaveBridge::createTagCategory(const QString& name) {
    QString error;
    if (!WaveLibrary::instance().create_category(name, &error)) {
        emit operationFailed(error);
        return false;
    }
    return true;
}

bool WaveBridge::renameTagCategory(const QString& name, const QString& newName) {
    QString error;
    if (!WaveLibrary::instance().rename_category(name, newName, &error)) {
        emit operationFailed(error);
        return false;
    }
    return true;
}

bool WaveBridge::moveTagCategory(const QString& name, int targetIndex) {
    QString error;
    if (!WaveLibrary::instance().move_category(name, targetIndex, &error)) {
        emit operationFailed(error);
        return false;
    }
    return true;
}

bool WaveBridge::removeTagCategory(const QString& name) {
    QString error;
    if (!WaveLibrary::instance().remove_category(name, &error)) {
        emit operationFailed(error);
        return false;
    }
    return true;
}

void WaveBridge::toggle_filter_tag(const QString& tag) {
    const QString canonical = WaveLibrary::instance().canonical_tag(tag);
    if (canonical.isEmpty()) {
        return;
    }
    const int index = filter_tags_.indexOf(canonical, 0, Qt::CaseInsensitive);
    if (index >= 0) {
        filter_tags_.removeAt(index);
    }
    else {
        filter_tags_.append(canonical);
    }
    rebuild_filter();
    emit filterChanged();
}

void WaveBridge::clear_filter_tags() {
    if (filter_tags_.isEmpty()) {
        return;
    }
    filter_tags_.clear();
    rebuild_filter();
    emit filterChanged();
}

QVariantList WaveBridge::points_from_frames(const QStringList& frames) const {
    QVariantList points;
    for (int frame_index = 0; frame_index < frames.size(); ++frame_index) {
        const QString& frame = frames.at(frame_index);
        if (frame.size() < 16) {
            continue;
        }
        for (int unit = 0; unit < 4; ++unit) {
            bool ok_freq = false;
            bool ok_strength = false;
            const int freq = frame.mid(unit * 2, 2).toInt(&ok_freq, 16);
            const int strength = frame.mid(8 + unit * 2, 2).toInt(&ok_strength, 16);
            if (!ok_freq || !ok_strength) {
                continue;
            }
            QVariantMap point;
            point.insert(QStringLiteral("t"), frame_index * 100 + unit * 25);
            point.insert(QStringLiteral("freq"), freq);
            point.insert(QStringLiteral("strength"), strength);
            points.append(point);
        }
    }
    return points;
}

QVariantList WaveBridge::amplitudes_from_frames(const QStringList& frames) const {
    QVariantList amplitudes;
    for (const QString& frame : frames) {
        if (frame.size() < 16) {
            continue;
        }
        int total = 0;
        int count = 0;
        for (int unit = 0; unit < 4; ++unit) {
            bool ok = false;
            const int strength = frame.mid(8 + unit * 2, 2).toInt(&ok, 16);
            if (!ok) {
                continue;
            }
            total += strength;
            ++count;
        }
        if (count > 0) {
            amplitudes.append(total / count);
        }
    }
    return amplitudes;
}

QStringList WaveBridge::library_frames_for_send(const Wave& wave, QString& error) const {
    const QString active_protocol = WaveLibrary::instance().protocol();
    const QStringList frames = wave.frames_of(active_protocol);
    if (frames.isEmpty()) {
        error = QStringLiteral("波形《%1》缺少 %2 帧，未发送")
                    .arg(QString::fromStdString(wave.name), active_protocol.toUpper());
    }
    return frames;
}

QStringList WaveBridge::draft_frames_for_send(QString& error) const {
    const QString active_protocol = WaveLibrary::instance().protocol();
    const QStringList& frames = active_protocol == QStringLiteral("v2") ? draft_frames_v2_ : draft_frames_v3_;
    if (frames.isEmpty()) {
        error = QStringLiteral("当前发送协议为 %1，草稿缺少 %1 帧，未发送")
                    .arg(active_protocol.toUpper());
    }
    return frames;
}

void WaveBridge::regenerate_frames() {
    if (draft_sections_.empty()) {
        return;
    }
    // 段落只生成 V3 帧，V2 帧置空由发送前按协议校验
    draft_frames_v2_.clear();
    draft_frames_v3_ = Wave::generate_frames(draft_sections_);
}

QString WaveBridge::target_wave_name() const {
    const QString name = WaveLibrary::instance().current(target_channel_.toStdString());
    // 通道记录里可能是已删除（或已移除的占位）波形名：只有库中存在的才算当前波形
    if (name.isEmpty() || WaveLibrary::instance().get(name.toStdString()) == nullptr) {
        return QString();
    }
    return name;
}

QString WaveBridge::export_suffix() const {
    if (export_format_ == QStringLiteral("pulse")) {
        return QStringLiteral("pulse");
    }
    return export_format_ == QStringLiteral("zip") ? QStringLiteral("zip") : QStringLiteral("json");
}

QString WaveBridge::export_directory() {
    QString directory = QStandardPaths::writableLocation(QStandardPaths::DocumentsLocation);
    if (directory.isEmpty()) {
        directory = QDir::homePath();
    }
    return directory;
}

void WaveBridge::apply_pending_import(const QString& action, const QString& rename_to) {
    WaveConflictPolicy policy = WaveConflictPolicy::Skip;
    if (action == QStringLiteral("overwrite")) {
        policy = WaveConflictPolicy::Overwrite;
    }
    else if (action == QStringLiteral("rename")) {
        policy = WaveConflictPolicy::Rename;
    }
    const WaveImportResult result = WaveLibrary::instance().apply_import(pending_import_, policy, rename_to);
    pending_import_ = WaveImportPlan();
    has_pending_import_ = false;
    conflict_names_.clear();
    pending_rename_.clear();
    emit importChanged();
    emit importFinished(result.summary(), result.skipped == 0);
}

QString WaveBridge::draft_fingerprint() const {
    QString fingerprint = draft_name_;
    for (const auto& section : draft_sections_) {
        fingerprint += QStringLiteral("|%1,%2,%3,%4,%5")
                           .arg(section.duration_ms)
                           .arg(section.freq_start)
                           .arg(section.freq_end)
                           .arg(section.strength_start)
                           .arg(section.strength_end);
    }
    fingerprint += QLatin1Char('#');
    fingerprint += draft_frames_v2_.join(QLatin1Char(','));
    fingerprint += QLatin1Char('#');
    fingerprint += draft_frames_v3_.join(QLatin1Char(','));
    return fingerprint;
}

QString WaveBridge::section_summary(const WaveSection& section) const {
    return QStringLiteral("%1ms  %2->%3Hz  %4->%5")
        .arg(section.duration_ms)
        .arg(section.freq_start)
        .arg(section.freq_end)
        .arg(section.strength_start)
        .arg(section.strength_end);
}

WaveSection* WaveBridge::selected_section() {
    if (selected_section_ < 0 || selected_section_ >= static_cast<int>(draft_sections_.size())) {
        return nullptr;
    }
    return &draft_sections_[static_cast<size_t>(selected_section_)];
}

QVariantMap WaveBridge::wave_entry(const QString& name,
    const Wave& wave,
    const QString& active_protocol) {
    QVariantMap item;
    item.insert(QStringLiteral("name"), name);
    item.insert(QStringLiteral("source"), QString::fromLatin1(Wave::source_name(wave.source)));
    item.insert(QStringLiteral("official"), wave.is_official());
    item.insert(QStringLiteral("frameCount"), wave.frame_count());
    item.insert(QStringLiteral("frameCountV2"), static_cast<int>(wave.frames_v2.size()));
    item.insert(QStringLiteral("frameCountV3"), static_cast<int>(wave.frames_v3.size()));
    item.insert(QStringLiteral("durationMs"), wave.duration_ms());
    // 当前协议缺帧时列表项不可发送
    item.insert(QStringLiteral("sendable"), !wave.frames_of(active_protocol).isEmpty());
    item.insert(QStringLiteral("tags"), wave.tags);
    return item;
}

void WaveBridge::rebuild_filter() {
    WaveLibrary& library = WaveLibrary::instance();

    // 剔除库里已不存在的标签
    const QStringList known = library.all_tags();
    QStringList kept;
    for (const QString& tag : filter_tags_) {
        const QString canonical = library.canonical_tag(tag);
        if (canonical.isEmpty() || !known.contains(canonical, Qt::CaseInsensitive)) {
            continue;
        }
        if (!kept.contains(canonical, Qt::CaseInsensitive)) {
            kept.append(canonical);
        }
    }
    filter_tags_ = kept;

    const auto names = library.filtered_wave_names(filter_tags_,
        filter_mode_ == QStringLiteral("and") ? WaveTagMatchMode::AND : WaveTagMatchMode::OR);

    const QString active_protocol = library.protocol();
    QVariantList result;
    result.reserve(static_cast<int>(names.size()));
    for (const std::string& name : names) {
        const Wave* wave = library.get(name);
        if (wave != nullptr) {
            result.append(wave_entry(QString::fromStdString(name), *wave, active_protocol));
        }
    }
    filtered_cache_ = result;
}

// moc -i 的原始输出：元对象定义
#include "moc_WaveBridge.inc"
