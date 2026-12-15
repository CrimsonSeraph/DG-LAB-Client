// Copyright (c) 2026 CrimsonSeraph(ltyy.leoyu@gmail.com)
// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include "Wave.h"
#include "WaveLibrary.h"

#include <QObject>
#include <QString>
#include <QStringList>
#include <QVariantList>

#include <vector>

class DeviceController;

/// @brief WaveBridge - 波形库与波形编辑器桥接（QML 上下文属性 waveBridge）
class WaveBridge : public QObject {
    Q_OBJECT
    Q_PROPERTY(QVariantList waves READ waves NOTIFY dataChanged)
    Q_PROPERTY(QString currentA READ current_a NOTIFY dataChanged)
    Q_PROPERTY(QString currentB READ current_b NOTIFY dataChanged)
    Q_PROPERTY(QVariantList pointsA READ points_a NOTIFY dataChanged)
    Q_PROPERTY(QVariantList pointsB READ points_b NOTIFY dataChanged)
    Q_PROPERTY(QVariantList amplitudeA READ amplitude_a NOTIFY dataChanged)
    Q_PROPERTY(QVariantList amplitudeB READ amplitude_b NOTIFY dataChanged)
    Q_PROPERTY(QString targetChannel READ target_channel NOTIFY dataChanged)
    Q_PROPERTY(QVariantList draftSections READ draft_sections NOTIFY draftChanged)
    Q_PROPERTY(int selectedSectionIndex READ selected_section_index NOTIFY draftChanged)
    Q_PROPERTY(int sectionDuration READ section_duration NOTIFY draftChanged)
    Q_PROPERTY(int sectionFreqStart READ section_freq_start NOTIFY draftChanged)
    Q_PROPERTY(int sectionFreqEnd READ section_freq_end NOTIFY draftChanged)
    Q_PROPERTY(int sectionStrengthStart READ section_strength_start NOTIFY draftChanged)
    Q_PROPERTY(int sectionStrengthEnd READ section_strength_end NOTIFY draftChanged)
    Q_PROPERTY(QString draftName READ draft_name NOTIFY draftChanged)
    Q_PROPERTY(QVariantList draftPoints READ draft_points NOTIFY draftChanged)
    Q_PROPERTY(QString draftFramesText READ draft_frames_text NOTIFY draftChanged)
    Q_PROPERTY(int draftFrameCount READ draft_frame_count NOTIFY draftChanged)
    Q_PROPERTY(int draftDurationMs READ draft_duration_ms NOTIFY draftChanged)
    Q_PROPERTY(QString lastError READ last_error NOTIFY draftChanged)
    Q_PROPERTY(bool draftDirty READ draft_dirty NOTIFY draftChanged)
    Q_PROPERTY(QString protocol READ protocol NOTIFY dataChanged)
    Q_PROPERTY(bool draftSendable READ draft_sendable NOTIFY draftChanged)
    Q_PROPERTY(int exportFormatIndex READ export_format_index NOTIFY exportChanged)
    Q_PROPERTY(int exportScopeIndex READ export_scope_index NOTIFY exportChanged)
    Q_PROPERTY(bool exportAllowed READ export_allowed NOTIFY exportChanged)
    Q_PROPERTY(QString exportHint READ export_hint NOTIFY exportChanged)
    Q_PROPERTY(QString exportSuggestedPath READ export_suggested_path NOTIFY exportChanged)
    Q_PROPERTY(int conflictCount READ conflict_count NOTIFY importChanged)
    Q_PROPERTY(QString conflictNamesText READ conflict_names_text NOTIFY importChanged)
    Q_PROPERTY(QString pendingRename READ pending_rename NOTIFY importChanged)
    Q_PROPERTY(QVariantList tagLibrary READ tag_library NOTIFY tagsChanged)
    Q_PROPERTY(QVariantList tagCategories READ tag_categories NOTIFY tagsChanged)
    Q_PROPERTY(QStringList builtinTags READ builtin_tags NOTIFY tagsChanged)
    Q_PROPERTY(QStringList customTags READ custom_tags NOTIFY tagsChanged)
    Q_PROPERTY(QString tagTargetName READ tag_target_name NOTIFY tagsChanged)
    Q_PROPERTY(int tagMaxLength READ tag_max_length NOTIFY tagsChanged)
    Q_PROPERTY(QStringList filterTags READ filter_tags NOTIFY filterChanged)
    Q_PROPERTY(QString filterMode READ filter_mode WRITE set_filter_mode NOTIFY filterChanged)
    Q_PROPERTY(QVariantList filteredWaves READ filtered_waves NOTIFY filterChanged)

public:
    /// @brief 构造波形桥接
    /// @param device 设备控制器（不接管所有权，可为空）
    /// @param parent 父对象
    explicit WaveBridge(DeviceController* device, QObject* parent = nullptr);

    /// @brief 接入设备与波形库变化信号
    void initialize();

    /// @brief 波形库条目（含来源、标签与时长）
    /// @return 每个波形一项的变体列表
    QVariantList waves() const;

    /// @brief A 通道当前绑定的波形名
    /// @return 波形名，未绑定为空串
    QString current_a() const;

    /// @brief B 通道当前绑定的波形名
    /// @return 波形名，未绑定为空串
    QString current_b() const;

    /// @brief A 通道当前绑定波形的预览点
    /// @return 点集（t / freq / strength）
    QVariantList points_a() const;

    /// @brief B 通道当前绑定波形的预览点
    /// @return 点集（t / freq / strength）
    QVariantList points_b() const;

    /// @brief 通道 A 当前绑定波形的逐帧强度均值（每帧 4 个强度字节取均值，0~100）
    /// @return 逐帧强度均值列表（0~100）
    QVariantList amplitude_a() const;

    /// @brief 通道 B 当前绑定波形的逐帧强度均值（每帧 4 个强度字节取均值，0~100）
    /// @return 逐帧强度均值列表（0~100）
    QVariantList amplitude_b() const;

    /// @brief 选择与指派的目标通道
    /// @return 通道（"A"/"B"）
    QString target_channel() const { return target_channel_; }

    /// @brief 草稿的段落列表
    /// @return 每个段落一项（时长、频率与强度起止）
    QVariantList draft_sections() const;

    /// @brief 当前选中的段落下标
    /// @return 下标，未选中时为 -1
    int selected_section_index() const { return selected_section_; }

    /// @brief 选中段落的时长
    /// @return 时长（毫秒，100 的整数倍）；未选中时为默认值
    int section_duration() const;

    /// @brief 选中段落的起始频率
    /// @return 频率（10~240）
    int section_freq_start() const;

    /// @brief 选中段落的结束频率
    /// @return 频率（10~240）
    int section_freq_end() const;

    /// @brief 选中段落的起始强度
    /// @return 强度（0~100）
    int section_strength_start() const;

    /// @brief 选中段落的结束强度
    /// @return 强度（0~100）
    int section_strength_end() const;

    /// @brief 草稿名称
    /// @return 名称文本
    QString draft_name() const { return draft_name_; }

    /// @brief 草稿的预览点集
    /// @return 点集（t / freq / strength）
    QVariantList draft_points() const;

    /// @brief 草稿的 V3 帧文本
    /// @return 帧文本，每行一个 8 字节 HEX
    QString draft_frames_text() const;

    /// @brief 草稿帧数
    /// @return 帧数
    int draft_frame_count() const { return static_cast<int>(draft_frames_v3_.size()); }

    /// @brief 草稿时长
    /// @return 时长（毫秒）
    int draft_duration_ms() const { return static_cast<int>(draft_frames_v3_.size()) * 100; }

    /// @brief 最近一次保存/发送失败的原因（成功后清空）
    /// @return 错误原因，成功后为空串
    QString last_error() const { return last_error_; }

    /// @brief 草稿与已保存内容是否不一致（从未保存过的草稿视为不一致）
    /// @return 不一致返回 true
    bool draft_dirty() const;

    /// @brief 当前发送协议（"v2" / "v3"，读配置 app.wave.protocol）
    /// @return 协议（"v2" / "v3"）
    QString protocol() const;

    /// @brief 当前协议下草稿是否具备可发送的帧
    /// @return 可发送返回 true
    bool draft_sendable() const;

    /// @brief 导出格式下标（0 = JSON，1 = .pulse，2 = zip）
    /// @return 格式下标
    int export_format_index() const;

    /// @brief 导出范围下标（0 = 目标通道当前波形，1 = 全部波形）
    /// @return 范围下标
    int export_scope_index() const;

    /// @brief 当前导出选择是否可执行（.pulse 只能导出单个波形，zip 只能导出全部波形）
    /// @return 可导出返回 true
    bool export_allowed() const;

    /// @brief 导出对话框的说明文案（含不可导出原因）
    /// @return 说明文案（含不可导出原因）
    QString export_hint() const;

    /// @brief 导出文件的建议路径（保存对话框的默认文件名）
    /// @return 文件绝对路径
    QString export_suggested_path() const;

    /// @brief 待处理导入的名称冲突条数
    /// @return 冲突条数
    int conflict_count() const;

    /// @brief 与波形库重名的待导入波形名（顿号分隔，供冲突弹窗展示）
    /// @return 顿号分隔的波形名
    QString conflict_names_text() const { return conflict_names_.join(QStringLiteral("、")); }

    /// @brief 重命名冲突时的建议名称
    /// @return 建议名称，无冲突时为空串
    QString pending_rename() const { return pending_rename_; }

    /// @brief 标签选择器条目：{ name, builtin, usage, checked }（checked 针对当前编辑目标波形）
    /// @return 标签条目列表
    QVariantList tag_library() const;

    /// @brief 分类化标签库：每项 { name, builtin, tags }，tags 每项
    /// @return 分类条目列表
    QVariantList tag_categories() const;

    /// @brief 内置标签（代码常量，不可删除）
    /// @return 内置标签列表
    QStringList builtin_tags() const;

    /// @brief 自定义标签（config/waves/tags.json）
    /// @return 自定义标签列表
    QStringList custom_tags() const;

    /// @brief 当前编辑标签的波形名（未打开标签选择器时为空）
    /// @return 波形名，未编辑标签时为空串
    QString tag_target_name() const { return tag_target_name_; }

    /// @brief 标签名长度上限
    /// @return 字符数上限
    int tag_max_length() const;

    /// @brief 获取筛选标签
    /// @return 筛选标签
    QStringList filter_tags() const;

    /// @brief 获取筛选模式
    /// @return 筛选模式
    QString filter_mode() const;

    /// @brief 修改筛选模式
    /// @param mode 目标模式
    void set_filter_mode(const QString& mode);

    /// @brief 按一定模式基于标签筛选后的波形组
    /// @return 波形组结果
    QVariantList filtered_waves() const;

    /// @brief 写入发送协议（只接受 v2 / v3）
    /// @param protocol 协议标识（"v2" / "v3"）
    Q_INVOKABLE void setProtocol(const QString& protocol);

    /// @brief 设置选择/指派目标通道（"A"/"B"）
    /// @param channel 通道（"A"/"B"）
    Q_INVOKABLE void setTargetChannel(const QString& channel);

    /// @brief 将库中波形指派给目标通道
    /// @param name 波形名
    Q_INVOKABLE void assignWave(const QString& name);

    /// @brief 解除指定通道的波形指派（只解除指派，不删除波形库条目）
    /// @param channel 通道（"A"/"B"）
    Q_INVOKABLE void clearWave(const QString& channel);

    /// @brief 指定波形的逐子单元预览点（t / freq / strength，按 V3 帧解析）
    /// @param name 波形名
    /// @return 点集；名字为空或波形不存在时为空
    Q_INVOKABLE QVariantList wavePoints(const QString& name) const;

    /// @brief 删除库中波形（内置官方波形不可删除）
    /// @param name 波形名
    Q_INVOKABLE void deleteWave(const QString& name);

    /// @brief 发送库中波形到指定通道
    /// @param name 波形名
    /// @param channel 通道（"A"/"B"）
    Q_INVOKABLE void sendWave(const QString& name, const QString& channel);

    // 编辑器草稿
    /// @brief 以空白草稿进入新建状态
    Q_INVOKABLE void beginCreate();

    /// @brief 在草稿末尾追加一个段落
    Q_INVOKABLE void addSection();

    /// @brief 删除选中的段落
    Q_INVOKABLE void removeSelectedSection();

    /// @brief 选中段落
    /// @param index 段落下标（-1 取消选中）
    Q_INVOKABLE void selectSection(int index);

    /// @brief 将编辑器中的段落参数写入当前选中段落并重新生成帧
    /// @param duration 时长（毫秒，100 的整数倍）
    /// @param freqStart 起始频率（10~240）
    /// @param freqEnd 结束频率（10~240）
    /// @param strengthStart 起始强度（0~100）
    /// @param strengthEnd 结束强度（0~100）
    Q_INVOKABLE void applySectionEdits(int duration, int freqStart, int freqEnd, int strengthStart, int strengthEnd);

    /// @brief 用原始 V3 帧文本替换草稿（每行一个 8 字节 HEX）
    /// @param text 帧文本（每行一个 8 字节 HEX）
    Q_INVOKABLE void applyRawFrames(const QString& text);

    /// @brief 保存草稿到波形库
    /// @param name 波形名
    /// @return 保存成功返回 true
    Q_INVOKABLE bool saveDraft(const QString& name);

    /// @brief 发送当前草稿到指定通道
    /// @param channel 通道（"A"/"B"）
    Q_INVOKABLE void sendDraft(const QString& channel);

    /// @brief 从库中波形载入编辑器（复用其段落与 V2/V3 帧）
    /// @param name 波形名
    Q_INVOKABLE void loadIntoEditor(const QString& name);

    // 导入导出
    /// @brief 设置导出格式（0 = JSON，1 = .pulse，2 = zip）
    /// @param index 格式下标
    Q_INVOKABLE void setExportFormat(int index);

    /// @brief 设置导出范围（0 = 目标通道当前波形，1 = 全部波形）
    /// @param index 范围下标
    Q_INVOKABLE void setExportScope(int index);

    /// @brief 按当前格式与范围把波形写入指定文件
    /// @param path 目标文件路径
    Q_INVOKABLE void exportToFile(const QString& path);

    /// @brief 解析导入文件；有重名时发 importConflictRequested，无重名时直接写入
    /// @param path 导入文件路径
    Q_INVOKABLE void importFromFile(const QString& path);

    /// @brief 按冲突策略写入待导入条目
    /// @param action overwrite / rename / skip
    /// @param renameTo 重命名策略下的指定名称（空串按序号自动生成）
    Q_INVOKABLE void resolveConflict(const QString& action, const QString& renameTo = QString());

    /// @brief 放弃待导入条目（关闭冲突弹窗时调用）
    Q_INVOKABLE void cancelPendingImport();

    // 波形标签
    /// @brief 进入指定波形的标签编辑（标签选择器按它给出勾选态）
    /// @param name 波形名
    Q_INVOKABLE void beginTagEdit(const QString& name);

    /// @brief 结束标签编辑（关闭标签选择器时清空目标）
    Q_INVOKABLE void endTagEdit();

    /// @brief 勾选 / 取消当前目标波形上的标签（勾选时自动登记进标签库）
    /// @param tag 标签名
    Q_INVOKABLE void toggleTag(const QString& tag);

    /// @brief 新建标签并勾选到当前目标波形（大小写不同即沿用库里的写法；超长拒绝）
    /// @param tag 标签名
    /// @return 新建并勾选成功返回 true
    Q_INVOKABLE bool createTag(const QString& tag);

    /// @brief 在指定分类下新建标签并勾选到当前目标波形（分类名为空表示「用户自定义」分类）
    /// @param category 分类名（空串表示「用户自定义」分类）
    /// @param tag 标签名
    /// @return 成功返回 true
    Q_INVOKABLE bool createTagInCategory(const QString& category, const QString& tag);

    /// @brief 使用该标签的波形数量（删除确认用）
    /// @param tag 标签名
    /// @return 使用该标签的波形数量
    Q_INVOKABLE int tagUsage(const QString& tag);

    /// @brief 删除标签，并把该标签从使用中的波形上一并移除（内置标签拒绝）
    /// @param tag 标签名
    Q_INVOKABLE void removeTag(const QString& tag);

    /// @brief 新建自建分类（与现有分类重名则拒绝）
    /// @param name 分类名
    /// @return 成功返回 true
    Q_INVOKABLE bool createTagCategory(const QString& name);

    /// @brief 自建分类改名（内置分类拒绝；重名拒绝）
    /// @param name 原分类名
    /// @param newName 新分类名
    /// @return 成功返回 true
    Q_INVOKABLE bool renameTagCategory(const QString& name, const QString& newName);

    /// @brief 调整自建分类顺序（目标下标不得落到内置分类之前）
    /// @param name 分类名
    /// @param targetIndex 目标下标
    /// @return 成功返回 true
    Q_INVOKABLE bool moveTagCategory(const QString& name, int targetIndex);

    /// @brief 删除自建分类（其下标签一并删除并从波形上移除）
    /// @param name 分类名
    /// @return 成功返回 true
    Q_INVOKABLE bool removeTagCategory(const QString& name);

    /// @brief 切换一个筛选标签（不存在则加入，存在则移除）
    /// @param tag 标签名
    Q_INVOKABLE void toggle_filter_tag(const QString& tag);

    /// @brief 清空全部筛选标签
    Q_INVOKABLE void clear_filter_tags();

    /// @brief 由 V3 帧生成逐帧强度均值
    /// @param frames V3 帧列表
    /// @return 逐帧均值列表（0~100）
    static QVariantList amplitudes_from_frames(const QStringList& frames);

private:
    /// @brief 导出默认目录（文档目录，缺失时回退到用户主目录）
    /// @return 目录绝对路径
    static QString export_directory();

    /// @brief 构造单个波形在 QML 条目里的 QVariantMap（与 waves() 完全一致）
    /// @param name 波形名（来自 WaveLibrary::names()）
    /// @param wave 波形
    /// @param active_protocol 当前协议，用于判断 sendable
    /// @return 条目变体
    static QVariantMap wave_entry(const QString& name,
        const Wave& wave,
        const QString& active_protocol);

    /// @brief 由 V3 帧生成预览点集
    /// @param frames V3 帧列表
    /// @return 点集（t / freq / strength）
    QVariantList points_from_frames(const QStringList& frames) const;

    /// @brief 按当前协议取库中波形的待发送帧；缺帧时写入错误原因并返回空
    /// @param wave 库中波形
    /// @param error 缺帧时写入的错误原因
    /// @return 待发送帧列表，缺帧时为空
    QStringList library_frames_for_send(const Wave& wave, QString& error) const;

    /// @brief 按当前协议取草稿的待发送帧；缺帧时写入错误原因并返回空
    /// @param error 缺帧时写入的错误原因
    /// @return 待发送帧列表，缺帧时为空
    QStringList draft_frames_for_send(QString& error) const;

    /// @brief 由段落重新生成草稿 V3 帧
    void regenerate_frames();

    /// @brief 目标通道当前绑定的波形名（导出「当前波形」用）
    /// @return 波形名，未绑定为空串
    QString target_wave_name() const;

    /// @brief 当前导出格式对应的文件后缀（json / pulse / zip）
    /// @return 文件后缀（json / pulse / zip）
    QString export_suffix() const;

    /// @brief 写入待导入计划并汇总结果（无冲突与冲突解决后共用）
    /// @param action 冲突策略（overwrite / rename / skip）
    /// @param rename_to 重命名策略下的指定名称（空串按序号自动生成）
    void apply_pending_import(const QString& action, const QString& rename_to);

    /// @brief 草稿内容指纹：用于比较草稿是否偏离已保存内容
    /// @return 指纹串
    QString draft_fingerprint() const;

    /// @brief 段落摘要（时长、频率与强度起止）
    /// @param section 段落
    /// @return 摘要文本
    QString section_summary(const WaveSection& section) const;

    /// @brief 当前选中段落
    /// @return 段落指针，未选中或下标越界返回空
    WaveSection* selected_section();

    /// @brief 重建筛选
    void rebuild_filter();

    DeviceController* device_ = nullptr;
    QString target_channel_ = QStringLiteral("A");
    std::vector<WaveSection> draft_sections_;
    QStringList draft_frames_v2_; ///< 草稿 V2 帧（来自库中波形，段落生成不产出）
    QStringList draft_frames_v3_; ///< 草稿 V3 帧
    int selected_section_ = -1;
    QString draft_name_ = QStringLiteral("新波形");
    QString last_error_;
    QString saved_fingerprint_;                        ///< 上次保存（或载入）时的草稿指纹
    bool has_saved_ = false;                           ///< 草稿是否对应过库中内容
    QString export_format_ = QStringLiteral("json");   ///< 导出格式：json / pulse / zip
    QString export_scope_ = QStringLiteral("current"); ///< 导出范围：current / all
    WaveImportPlan pending_import_;                    ///< 待写入波形库的导入计划
    bool has_pending_import_ = false;                  ///< 是否存在待处理的导入
    QStringList conflict_names_;                       ///< 待导入条目里与库重名的名称
    QString pending_rename_;                           ///< 重命名冲突时的建议名称
    QString tag_target_name_;                          ///< 当前离线标签选择器对应的波形名
    QStringList filter_tags_;                          ///< 当前选中的筛选标签（已规范化）
    QString filter_mode_ = QStringLiteral("or");       ///< 筛选模式：or / and（持久化到 app.wave.tagFilterMode）
    QVariantList filtered_cache_;                      ///< 筛选结果缓存

signals:
    /// @brief 波形库、通道指派或发送协议变化
    void dataChanged();

    /// @brief 草稿内容、选中段落或错误信息变化
    void draftChanged();

    /// @brief 草稿发送成功（channel 为 A/B，seconds 为波形时长）
    /// @param channel 通道（"A"/"B"）
    /// @param seconds 波形时长（秒）
    void draftSent(const QString& channel, int seconds);

    /// @brief 导入遇到名称冲突（count 为冲突条数）
    /// @param count 冲突条数
    void importConflictRequested(int count);

    /// @brief 导入完成（summary 为「导入 N 条…」汇总文案，clean 表示没有跳过任何条目）
    /// @param summary 汇总文案
    /// @param clean 没有跳过任何条目时为 true
    void importFinished(const QString& summary, bool clean);

    /// @brief 导出完成（summary 含完整路径）
    /// @param summary 含完整路径的汇总文案
    void exportFinished(const QString& summary);

    /// @brief 导入导出失败（message 为失败原因）
    /// @param message 失败原因
    void operationFailed(const QString& message);

    /// @brief 待导入状态变化（冲突列表与建议名称）
    void importChanged();

    /// @brief 导出选择变化（格式 / 范围 / 可用性与建议路径）
    void exportChanged();

    /// @brief 标签库 / 标签选择器状态变化
    void tagsChanged();

    /// @brief 筛选标签、模式、波形变化时
    void filterChanged();
};
