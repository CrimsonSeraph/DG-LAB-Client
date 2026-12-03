// Copyright (c) 2026 CrimsonSeraph(ltyy.leoyu@gmail.com)
// SPDX-License-Identifier: GPL-3.0-only

// Wave 分区的接口单元，只放声明；实现单元见 src/wave/Wave.cpp

module;

#include "wave/DglabWaveHeaders.hpp"

export module Dglab.Wave:Wave;

export {
    // 波形数据模型：raw 为设计层原始串，frames_v2 / frames_v3 为同一条波形在两代协议下的帧序列
    // V2 帧为偶数长度 HEX，V3 帧固定 8 字节（16 个十六进制字符），每帧代表 100ms

    /// @brief 波形段落：在时长内对频率与强度做线性渐变（起止关键帧）
    struct WaveSection {
        int duration_ms = 1000;  ///< 段落时长（100ms 的整数倍）
        int freq_start = 50;     ///< 起始频率（10~240）
        int freq_end = 50;       ///< 结束频率（10~240）
        int strength_start = 50; ///< 起始强度（0~100）
        int strength_end = 50;   ///< 结束强度（0~100）
    };

    /// @brief 波形来源：官方内置资源 / 用户波形库
    enum class WaveSource {
        Official, ///< 只读内置波形（assets/waves/official_waves.json）
        User      ///< 用户保存的波形
    };

    /// @brief 波形：名称 + 来源 + 原始串 + 段落（可选，用于再编辑）+ V2 / V3 帧序列（权威数据）
    struct Wave {
        std::string name;
        WaveSource source = WaveSource::User;
        std::string raw; ///< 设计层原始串（Dungeonlab+pulse: 开头），可为空
        std::vector<WaveSection> sections;
        QStringList frames_v2; ///< V2 HEX 帧（偶数长度，帧长不固定）
        QStringList frames_v3; ///< V3 8 字节 HEX 帧
        QStringList tags;      ///< 标签（按名字引用标签库，大小写不敏感去重、已 trim）

        /// @brief 是否官方内置波形（不可删除、不可改名、不可覆盖）
        /// @return 官方内置返回 true
        bool is_official() const { return source == WaveSource::Official; }

        /// @brief 是否同时具备 V2 与 V3 帧
        /// @return 两种协议都有返回 true
        bool has_both_protocols() const { return !frames_v2.isEmpty() && !frames_v3.isEmpty(); }

        /// @brief 标签名长度上限（字符数）；超长的标签被拒绝
        static constexpr int TAG_MAX_LENGTH = 32;

        /// @brief 是否已含该标签（大小写不敏感）
        /// @param tag 待查标签
        /// @return 已含返回 true
        bool has_tag(const QString& tag) const;

        /// @brief 帧数（优先取 V3，仅缺 V3 时取 V2）
        /// @return 帧数
        int frame_count() const;

        /// @brief 总时长（毫秒），每帧 100ms
        /// @return 总时长（毫秒）
        int duration_ms() const;

        /// @brief 指定协议（"v2" / "v3"）的帧；协议非法时按 V3
        /// @param protocol 协议标识（v2 / v3）
        /// @return 帧列表
        const QStringList& frames_of(const QString& protocol) const;

        /// @brief 由段落序列生成 V3 帧
        /// @param sections 段落序列
        /// @return V3 帧列表
        static QStringList generate_frames(const std::vector<WaveSection>& sections);

        /// @brief 规范化 HEX 帧：去空白与分隔符、去 0x 前缀、统一转大写；不合规返回空串
        /// @param text 原始帧文本
        /// @param byte_count 期望字节数（V3 传 8；V2 传 0 表示任意偶数长度）
        /// @return 规范化后的帧，不合规返回空串
        static QString normalize_hex_frame(const QString& text, int byte_count);

        /// @brief 单个标签规范化：去首尾空白；空串或超过 TAG_MAX_LENGTH 返回空串
        /// @param tag 待规范化标签
        /// @return 规范化后的标签；非法为空字符串
        static QString normalize_tag(const QString& tag);

        /// @brief 标签列表规范化：逐条规范化、丢弃非法项、按大小写不敏感去重（保留首次出现的写法）
        /// @param tags 标签列表
        /// @return 规范化后的标签列表
        static QStringList normalize_tags(const QStringList& tags);

        /// @brief 波形来源转 JSON 字符串
        /// @param source 波形来源
        /// @return JSON 字符串
        static const char* source_name(WaveSource source);

        /// @brief JSON 字符串转波形来源（未知取值按用户波形）
        /// @param name 来源的 JSON 字符串
        /// @return 波形来源
        static WaveSource source_from_name(const std::string& name);

        /// @brief 段落与帧互转的 JSON
        /// @return JSON 对象
        nlohmann::json to_json() const;

        /// @brief 由 JSON 构造波形
        /// @param name 波形名
        /// @param json 波形 JSON
        /// @return 波形对象
        static Wave from_json(const std::string& name, const nlohmann::json& json);
    };
}
