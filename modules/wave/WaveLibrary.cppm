// Copyright (c) 2026 CrimsonSeraph(ltyy.leoyu@gmail.com)
// SPDX-License-Identifier: GPL-3.0-only

// WaveLibrary 分区的接口单元，只放声明；实现单元见 src/wave/WaveLibrary.cpp

module;

#include "wave/DglabWaveHeaders.hpp"

export module Dglab.Wave:WaveLibrary;

// 分区单元对其它分区/模块没有隐式可见性，用到的要显式 import
import :Wave;
import :TagCatalog;
import :TagRule;
import :WaveImportExport;

/// @brief 导入冲突处理策略：覆盖 / 重命名 / 跳过
export enum class WaveConflictPolicy {
    Overwrite, ///< 覆盖同名的用户波形（内置官方波形仍拒绝覆盖）
    Rename,    ///< 生成不重名的新名称后写入
    Skip       ///< 跳过该条
};

/// @brief 标签筛选波形规则：或 / 与
export enum class WaveTagMatchMode {
    OR,
    AND
};

/// @brief 导入解析结果：待写入条目、逐条跳过原因与名称冲突列表
export struct WaveImportPlan {
    std::vector<Wave> waves; ///< 解析成功的波形（来源一律按用户波形）
    QStringList skipped;     ///< 逐条跳过原因
    QStringList conflicts;   ///< 与库中重名的波形名
    QString error;           ///< 致命错误（文件不可读 / 扩展名不支持 / 文本解析失败）
};

/// @brief 导入写入结果
export struct WaveImportResult {
    int added = 0;        ///< 新增条数
    int overwritten = 0;  ///< 覆盖条数
    int renamed = 0;      ///< 重命名条数
    int skipped = 0;      ///< 跳过条数
    QStringList notes;    ///< 逐条说明（跳过原因 / 重命名结果 / 缺帧标记）
    QStringList warnings; ///< 提示里必须出现的原因（跳过与缺帧不可发送）

    /// @brief 汇总文案：导入 N 条：新增 / 覆盖 / 重命名 / 跳过，附跳过与缺帧原因
    /// @return 汇总文案
    QString summary() const;
};

/// @brief 标签分类：名称 + 是否内置分类 + 该分类下的标签
export struct WaveTagCategory {
    QString name;         ///< 分类名（内置分类名不可改）
    bool builtin = false; ///< 是否内置分类（名称与顺序固定，排在最前）
    QStringList tags;     ///< 该分类下的标签名（顺序即分类内展示顺序）
};

// WaveLibrary - 波形库（单例）
export class WaveLibrary : public QObject {
    Q_OBJECT

public:
    /// @brief 取单例实例
    /// @return 单例引用
    static WaveLibrary& instance();

    /// @brief 初始化：读取波形库与官方内置波形资源（用户库文件缺失时写入一次）
    void initialize();

    /// @brief 重新读取波形库与官方内置波形资源
    void reload();

    /// @brief 库中全部波形名
    /// @return 名称列表
    std::vector<std::string> names() const;

    /// @brief 按名称取波形
    /// @param name 波形名
    /// @return 波形指针；不存在时为 nullptr
    const Wave* get(const std::string& name) const;

    /// @brief 是否已有该波形
    /// @param name 波形名
    /// @return 存在返回 true
    bool has(const std::string& name) const;

    /// @brief 是否官方内置波形（只读：不可删除、不可改名、不可覆盖）
    /// @param name 波形名
    /// @return 官方内置返回 true
    bool is_official(const std::string& name) const;

    /// @brief 已加载的官方内置波形数量
    /// @return 数量
    int official_count() const;

    /// @brief 写入或新增波形
    /// @param wave 待保存波形
    /// @return 成功返回 true
    bool save(const Wave& wave);

    /// @brief 删除波形
    /// @param name 波形名
    /// @return 删除成功返回 true
    bool remove(const std::string& name);

    /// @brief 当前发送协议（"v2" / "v3"），读配置 app.wave.protocol，缺省 v3
    /// @return 协议标识
    QString protocol() const;

    /// @brief 写入发送协议（只接受 v2 / v3，其他取值忽略）
    /// @param protocol 协议标识（v2 / v3）
    void set_protocol(const QString& protocol);

    /// @brief 通道（"A"/"B"）当前波形名称（未选择返回空）
    /// @param channel 通道（A / B）
    /// @return 波形名；未选择时为空字符串
    QString current(const std::string& channel) const;

    /// @brief 设置通道当前波形
    /// @param channel 通道（A / B）
    /// @param name 波形名
    void set_current(const std::string& channel, const std::string& name);

    /// @brief 通道当前波形的 V3 帧（界面预览用）
    /// @param channel 通道（A / B）
    /// @return 帧列表
    QStringList frames_for(const std::string& channel) const;

    /// @brief 指定波形在指定协议下的帧；缺帧返回空，不回落另一版本
    /// @param name 波形名
    /// @param protocol 协议标识
    /// @return 帧列表；缺帧时为空
    QStringList frames_of(const std::string& name, const QString& protocol) const;

    /// @brief 指定波形的帧数
    /// @param name 波形名
    /// @return 帧数
    int frame_count(const std::string& name) const;

    /// @brief 指定波形的总时长
    /// @param name 波形名
    /// @return 总时长（毫秒）
    int duration_ms(const std::string& name) const;

    /// @brief 内置标签（代码表 TagCatalog，用户不可删除），前者界面锁定不可移除，后者可增删
    /// @return 标签列表
    QStringList builtin_tags() const;

    /// @brief 用户标签全集（各分类下的用户新增标签，按分类顺序展开）
    /// @return 标签列表
    QStringList custom_tags() const;

    /// @brief 全部可选标签：按分类顺序展开，再补上被波形引用但未入库的标签
    /// @return 标签列表
    QStringList all_tags() const;

    /// @brief 是否内置标签（来自代码表，与所在分类是否为内置分类无关）
    /// @param tag 标签
    /// @return 内置返回 true
    bool is_builtin_tag(const QString& tag) const;

    /// @brief 标签库里的统一写法；库中没有时返回规范化后的输入，非法（空 / 超长）返回空串
    /// @param tag 标签
    /// @return 标签库中的统一写法；非法为空字符串
    QString canonical_tag(const QString& tag) const;

    /// @brief 使用该标签的波形数量（大小写不敏感）
    /// @param tag 标签
    /// @return 波形数量
    int tag_usage(const QString& tag) const;

    /// @brief 有序分类列表：内置七类固定在前，自建分类按用户调整后的顺序排在其后
    /// @return 分类列表
    std::vector<WaveTagCategory> tag_categories() const;

    /// @brief 分类名（与 tag_categories 同序）
    /// @return 分类名列表
    QStringList category_names() const;

    /// @brief 指定分类下的标签（分类不存在返回空列表）
    /// @param category 分类名
    /// @return 标签列表
    QStringList tags_of_category(const QString& category) const;

    /// @brief 标签所属分类名（不在标签库中返回空串）
    /// @param tag 标签
    /// @return 分类名；不在标签库中返回空字符串
    QString category_of_tag(const QString& tag) const;

    /// @brief 内置分类数量（固定七类）
    /// @return 分类数量
    int builtin_category_count() const;

    /// @brief 某波形上的标签按分类顺序排好的显示顺序（未入库的标签排在末尾）
    /// @param wave_name 波形名
    /// @return 标签列表
    QStringList tags_in_display_order(const std::string& wave_name) const;

    /// @brief 该标签是否由内置表挂在该波形上（官方波形 + 内置标签表，界面锁定不可移除）
    /// @param wave_name 波形名
    /// @param tag 标签
    /// @return 由内置表挂载返回 true
    bool is_tag_builtin_mounted(const std::string& wave_name, const QString& tag) const;

    /// @brief 创建自建分类：追加在自建分类末尾；名称与任何现有分类重名则拒绝（大小写不敏感）
    /// @param error 失败原因
    /// @param name 分类名
    /// @return 创建成功返回 true
    bool create_category(const QString& name, QString* error = nullptr);

    /// @brief 自建分类改名（内置分类拒绝；新名字不得与任何现有分类重名）
    /// @param name 原分类名
    /// @param new_name 新分类名
    /// @param error 失败原因
    /// @return 改名成功返回 true
    bool rename_category(const QString& name, const QString& new_name, QString* error = nullptr);

    /// @brief 调整自建分类顺序
    /// @param name 分类名
    /// @param target_index 完整分类列表里的目标下标（不得落到内置分类之前）
    /// @param error 失败原因（内置分类、越界到内置区段、分类不存在）
    /// @return 移动成功返回 true
    bool move_category(const QString& name, int target_index, QString* error = nullptr);

    /// @brief 删除自建分类：其下标签一并从标签库与所有波形（含官方波形叠加段）上移除
    /// @param name 分类名
    /// @param error 失败原因（内置分类拒绝）
    /// @return 删除成功返回 true
    bool remove_category(const QString& name, QString* error = nullptr);

    /// @brief 在指定分类下新建标签（标签名全库唯一，大小写不敏感）
    /// @param category 目标分类名
    /// @param tag 标签名
    /// @param error 失败原因（分类不存在 / 名字非法 / 已属于别的分类）
    /// @return 创建成功返回 true
    bool create_tag(const QString& category, const QString& tag, QString* error = nullptr);

    /// @brief 在「用户自定义」分类下新建标签（导入登记与勾选新建的统一入口）
    /// @param tag 标签
    /// @param error 错误信息输出
    /// @return 创建成功返回 true
    bool create_user_tag(const QString& tag, QString* error = nullptr);

    /// @brief 删除标签，并从使用中的波形上一并移除（内置标签拒绝）
    /// @param tag 标签
    /// @param error 错误信息输出
    /// @return 从波形上移除该标签的波形数；拒绝或不存在返回 -1，原因写 error
    int remove_tag(const QString& tag, QString* error = nullptr);

    /// @brief 给指定波形加标签（官方波形的用户叠加标签存进 tags.json，帧与名称仍只读）
    /// @param wave_name 波形名
    /// @param tag 标签名（大小写不敏感匹配库里已有写法）
    /// @param error 失败原因
    /// @return 添加成功返回 true
    bool attach_tag(const std::string& wave_name, const QString& tag, QString* error = nullptr);

    /// @brief 从指定波形上移除标签（不动标签库；内置表挂上的标签拒绝，官方波形改写叠加段）
    /// @param wave_name 波形名
    /// @param tag 标签名
    /// @param error 失败原因
    /// @return 移除成功返回 true
    bool detach_tag(const std::string& wave_name, const QString& tag, QString* error = nullptr);

    /// @brief 批量自动登记标签（导入用）：只写标签库里没有的名字，登记进「用户自定义」分类
    /// @param tags 标签列表
    /// @return 新登记的标签数
    int register_tags(const QStringList& tags);

    /// @brief 注入内置标签（仅测试用）：追加到指定内置分类，验证内置标签不可删与不落盘
    /// @param category 内置分类名
    /// @param tags 标签列表
    void add_builtin_tags_for_test(const QString& category, const QStringList& tags);

    /// @brief 注入官方波形的内置标签（仅测试用）：按内置表的同一条路径自动挂载
    /// @param wave_name 波形名
    /// @param tags 标签列表
    void add_builtin_wave_tags_for_test(const std::string& wave_name, const QStringList& tags);

    /// @brief 按模式命中标签的波形名（保持库内顺序）
    /// @param tags 标签列表
    /// @param mode 模式（OR 或 AND）
    /// @return 波形名列表
    std::vector<std::string> filtered_wave_names(
        const QStringList& tags, WaveTagMatchMode mode) const;

    /// @brief 解析导入文件（按扩展名分派 .json / .pulse），只解析不写入
    /// @param path 导入文件路径
    /// @return 导入计划
    WaveImportPlan plan_import(const QString& path) const;

    /// @brief 按冲突策略把解析结果写入波形库
    /// @param plan plan_import 的结果
    /// @param policy 冲突处理策略
    /// @param rename_to 重命名策略下的指定名称（仅单条导入时生效，空串则按序号自动生成）
    WaveImportResult apply_import(const WaveImportPlan& plan, WaveConflictPolicy policy,
        const QString& rename_to = QString());

    /// @brief 生成与库中不重名的候选名称（重名时依次追加递增序号）
    /// @param name 候选名称
    /// @return 不重名的名称
    std::string suggest_name(const std::string& name) const;

    /// @brief 导出指定波形为 JSON 文件；names 为空表示导出全部波形
    bool export_json(const QString& path, const std::vector<std::string>& names, QString& error,
        QStringList& notes) const;

    /// @brief 导出单个波形为 .pulse 文件（内容为 raw 原文）
    /// @param path 导出文件路径
    /// @param name 波形名
    /// @param error 错误信息输出
    /// @return 导出成功返回 true
    bool export_pulse(const QString& path, const std::string& name, QString& error) const;

    /// @brief 导出多个波形为 zip：每个波形一个 <波形名>.pulse，另附 index.json 名称清单
    /// @param path 归档文件路径
    /// @param names 待导出的波形名；为空表示导出库中全部波形
    /// @param error 失败原因
    /// @param notes 逐条说明（raw 为空而未写入 zip 的波形）
    bool export_zip(const QString& path, const std::vector<std::string>& names, QString& error,
        QStringList& notes) const;

signals:
    /// @brief 波形库变化时发出
    void library_changed();

    /// @brief 通道当前波形变化时发出
    void current_changed();

    /// @brief 标签库变化时发出
    void tags_changed();

private:
    WaveLibrary() = default;

    /// @brief 官方内置波形资源路径（qrc）
    /// @return 资源路径
    static std::string official_resource_path();

    /// @brief 载入波形库与标签库
    void load();

    /// @brief 载入官方内置波形
    void load_official();

    /// @brief 按内置表、规则给所有波形挂上标签
    void apply_builtin_tags();

    /// @brief 按内置表、规则给所有波形挂上标签（只处理指定名称）
    /// @param wave_name 指定波形名称
    void apply_builtin_tags_to(const std::string& wave_name);

    /// @brief 应用官方波形的标签叠加数据（tags.json 的 official_wave_tags 段，资源重建后调用）
    void load_official_tags();

    /// @brief 写回波形库与标签库
    void persist() const;

    /// @brief 波形库文件路径
    /// @return 文件路径
    std::string file_path() const;

    /// @brief 标签库文件路径（config/waves/tags.json）
    /// @return 文件路径
    std::string tags_file_path() const;

    /// @brief 读取标签库：version 1 的扁平标签整体迁入「用户自定义」分类，文件缺失或损坏按空库处理
    void load_tags();

    /// @brief 写入标签库（version 2：只写自建分类、内置分类下的用户标签与官方波形叠加标签）
    void persist_tags() const;

    /// @brief 从代码表重建分类（内置七类在前、内置标签在内），已存在的用户标签按原顺序保留
    void rebuild_categories();

    /// @brief 按分类顺序合并（分类名 → 标签）分组：内置分类名并入其用户标签，其余建成自建分类
    /// @param groups 分类分组（分类名 → 标签）
    void merge_category_groups(const std::vector<std::pair<QString, QStringList>>& groups);

    /// @brief 标签所在分类的下标（大小写不敏感），不在标签库中返回 -1
    /// @param tag 标签
    /// @return 分类下标；不在标签库中返回 -1
    int category_index_of_tag(const QString& tag) const;

    /// @brief 该波形按内置表（官方语义标签 + 测试注入）与 TagRule 规则应挂上的标签
    /// @param wave_name 波形名
    /// @return 标签列表
    QStringList builtin_tags_of_wave(const std::string& wave_name) const;

    std::map<std::string, Wave> waves_;
    std::vector<WaveTagCategory> categories_;                    ///< 分类与标签（内置七类在前，自建分类在后）
    std::map<QString, QStringList> builtin_extra_tags_;          ///< 仅测试：注入到内置分类的内置标签
    std::map<std::string, QStringList> builtin_extra_wave_tags_; ///< 仅测试：注入到官方波形的内置标签
    bool tags_need_migrate_ = false;                             ///< 标签库读成 version 1，加载完成后按 version 2 重写一次
    std::string dir_;
    std::string current_a_;
    std::string current_b_;
    bool initialized_ = false;
};
