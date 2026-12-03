// Copyright (c) 2026 CrimsonSeraph(ltyy.leoyu@gmail.com)
// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include <QColor>
#include <QList>
#include <QObject>
#include <QString>
#include <QVariantList>

// ThemeManager - 主题令牌提供者（QML 单例 Theme）
// 颜色只在 C++ 定义、QML 只引用令牌；预设配色与 WCAG 对比度校正见 docs/theme.md
class ThemeManager : public QObject {
    Q_OBJECT
    Q_PROPERTY(QString themeName READ theme_name NOTIFY themeChanged)
    Q_PROPERTY(QString displayName READ display_name NOTIFY themeChanged)
    Q_PROPERTY(bool custom READ is_custom NOTIFY themeChanged)
    Q_PROPERTY(bool dark READ is_dark NOTIFY themeChanged)
    Q_PROPERTY(QColor primary READ primary NOTIFY themeChanged)
    Q_PROPERTY(QColor secondary READ secondary NOTIFY themeChanged)
    Q_PROPERTY(QColor windowBg READ window_bg NOTIFY themeChanged)
    Q_PROPERTY(QColor surface READ surface NOTIFY themeChanged)
    Q_PROPERTY(QColor surfaceAlt READ surface_alt NOTIFY themeChanged)
    Q_PROPERTY(QColor surfaceSubtle READ surface_subtle NOTIFY themeChanged)
    Q_PROPERTY(QColor border READ border NOTIFY themeChanged)
    Q_PROPERTY(QColor divider READ divider NOTIFY themeChanged)
    Q_PROPERTY(QColor textPrimary READ text_primary NOTIFY themeChanged)
    Q_PROPERTY(QColor textSecondary READ text_secondary NOTIFY themeChanged)
    Q_PROPERTY(QColor textMuted READ text_muted NOTIFY themeChanged)
    Q_PROPERTY(QColor accent READ accent NOTIFY themeChanged)
    Q_PROPERTY(QColor accentText READ accent_text NOTIFY themeChanged)
    Q_PROPERTY(QColor hover READ hover NOTIFY themeChanged)
    Q_PROPERTY(QColor pressed READ pressed NOTIFY themeChanged)
    Q_PROPERTY(QColor selectionBg READ selection_bg NOTIFY themeChanged)
    Q_PROPERTY(QColor selectionText READ selection_text NOTIFY themeChanged)
    Q_PROPERTY(QColor success READ success NOTIFY themeChanged)
    Q_PROPERTY(QColor warning READ warning NOTIFY themeChanged)
    Q_PROPERTY(QColor danger READ danger NOTIFY themeChanged)
    Q_PROPERTY(QColor focusRing READ focus_ring NOTIFY themeChanged)
    Q_PROPERTY(QColor textDisabled READ text_disabled NOTIFY themeChanged)
    Q_PROPERTY(QColor surfaceDisabled READ surface_disabled NOTIFY themeChanged)
    Q_PROPERTY(QColor borderDisabled READ border_disabled NOTIFY themeChanged)
    Q_PROPERTY(QColor surfacePressed READ surface_pressed NOTIFY themeChanged)
    Q_PROPERTY(QColor transparentFill READ transparent_fill NOTIFY themeChanged)
    Q_PROPERTY(QColor dangerText READ danger_text NOTIFY themeChanged)
    Q_PROPERTY(QColor dangerHover READ danger_hover NOTIFY themeChanged)
    Q_PROPERTY(QColor dangerPressed READ danger_pressed NOTIFY themeChanged)
    Q_PROPERTY(QColor dangerOnAlt READ danger_on_alt NOTIFY themeChanged)
    Q_PROPERTY(QColor warningOnAlt READ warning_on_alt NOTIFY themeChanged)
    Q_PROPERTY(QColor successOnAlt READ success_on_alt NOTIFY themeChanged)
    Q_PROPERTY(QVariantList presets READ presets CONSTANT)

public:
    /// @brief 构造主题管理器
    /// @param parent 父对象
    explicit ThemeManager(QObject* parent = nullptr);

    /// @brief 从配置读取当前主题并计算令牌（需在 AppConfig 初始化后调用）
    void initialize();

    /// @brief 当前主题标识
    /// @return 主题标识（预设英文名或 custom）
    QString theme_name() const { return mode_; }
    /// @brief 当前主题显示名
    /// @return 显示名文本
    QString display_name() const { return display_; }
    /// @brief 当前主题是否为自定义主/副色
    /// @return 自定义主题返回 true
    bool is_custom() const { return custom_; }
    /// @brief 当前主题是否为深色
    /// @return 深色主题返回 true
    bool is_dark() const { return dark_; }
    /// @brief 主色令牌
    /// @return 主色
    QColor primary() const { return primary_; }
    /// @brief 副色令牌
    /// @return 副色
    QColor secondary() const { return secondary_; }
    /// @brief 窗口底色令牌
    /// @return 窗口底色
    QColor window_bg() const { return window_bg_; }
    /// @brief 内容面板底色令牌
    /// @return 面板底色
    QColor surface() const { return surface_; }
    /// @brief 次级面板底色令牌
    /// @return 次级面板底色
    QColor surface_alt() const { return surface_alt_; }
    /// @brief 弱化面板底色令牌
    /// @return 弱化面板底色
    QColor surface_subtle() const { return surface_subtle_; }
    /// @brief 边框色令牌
    /// @return 边框色
    QColor border() const { return border_; }
    /// @brief 分隔线令牌
    /// @return 分隔线色
    QColor divider() const { return divider_; }
    /// @brief 主要文字令牌
    /// @return 主要文字色
    QColor text_primary() const { return text_primary_; }
    /// @brief 次要文字令牌
    /// @return 次要文字色
    QColor text_secondary() const { return text_secondary_; }
    /// @brief 弱化文字令牌
    /// @return 弱化文字色
    QColor text_muted() const { return text_muted_; }
    /// @brief 强调色令牌
    /// @return 强调色
    QColor accent() const { return accent_; }
    /// @brief 强调底之上的文字令牌
    /// @return 强调底上的文字色
    QColor accent_text() const { return accent_text_; }
    /// @brief 悬停态叠加色令牌
    /// @return 悬停态颜色
    QColor hover() const { return hover_; }
    /// @brief 按下态叠加色令牌
    /// @return 按下态颜色
    QColor pressed() const { return pressed_; }
    /// @brief 选中项底色令牌
    /// @return 选中项底色
    QColor selection_bg() const { return selection_bg_; }
    /// @brief 选中项文字令牌
    /// @return 选中项文字色
    QColor selection_text() const { return selection_text_; }
    /// @brief 成功状态色令牌
    /// @return 成功色
    QColor success() const { return success_; }
    /// @brief 警告状态色令牌
    /// @return 警告色
    QColor warning() const { return warning_; }
    /// @brief 危险状态色令牌
    /// @return 危险色
    QColor danger() const { return danger_; }
    /// @brief 键盘焦点描边令牌
    /// @return 焦点描边色
    QColor focus_ring() const { return focus_ring_; }
    /// @brief 禁用态文字令牌
    /// @return 禁用态文字色
    QColor text_disabled() const { return text_disabled_; }
    /// @brief 禁用态面板底色令牌
    /// @return 禁用态面板底色
    QColor surface_disabled() const { return surface_disabled_; }
    /// @brief 禁用态边框令牌
    /// @return 禁用态边框色
    QColor border_disabled() const { return border_disabled_; }
    /// @brief 按下态面板底色令牌
    /// @return 按下态面板底色
    QColor surface_pressed() const { return surface_pressed_; }
    /// @brief 全透明填充令牌（占位与间隔）
    /// @return 全透明色
    QColor transparent_fill() const { return transparent_fill_; }
    /// @brief 危险色文字令牌
    /// @return 危险色文字
    QColor danger_text() const { return danger_text_; }
    /// @brief 危险按钮悬停态令牌
    /// @return 悬停态危险色
    QColor danger_hover() const { return danger_hover_; }
    /// @brief 危险按钮按下态令牌
    /// @return 按下态危险色
    QColor danger_pressed() const { return danger_pressed_; }
    /// @brief 次级面板上的危险色令牌
    /// @return 校正对比度后的危险色
    QColor danger_on_alt() const { return danger_on_alt_; }
    /// @brief 次级面板上的警告色令牌
    /// @return 校正对比度后的警告色
    QColor warning_on_alt() const { return warning_on_alt_; }
    /// @brief 次级面板上的成功色令牌
    /// @return 校正对比度后的成功色
    QColor success_on_alt() const { return success_on_alt_; }
    /// @brief 可选预设主题列表
    /// @return 每个预设一项（mode / name / primary / secondary / dark）
    QVariantList presets() const;

    /// @brief 应用预设主题（mode 为预设英文名，如 "light"/"night"）
    /// @param mode 预设英文名
    Q_INVOKABLE void applyPreset(const QString& mode);

    /// @brief 应用自定义主/副色（写入 app.ui.custom.*，主题名记为 custom）
    /// @param primary 主色
    /// @param secondary 副色
    Q_INVOKABLE void applyCustom(const QColor& primary, const QColor& secondary);

signals:
    /// @brief 主题标识或任一颜色令牌变化
    void themeChanged();

private:
    struct Preset {
        QString mode;
        QString name;
        QColor primary;
        QColor secondary;
        bool dark;
    };

    /// @brief 构造内置预设主题列表
    void build_presets();
    /// @brief 按主题标识查找预设
    /// @param mode 预设英文名
    /// @return 预设指针，未命中返回空
    const Preset* find_preset(const QString& mode) const;
    /// @brief 按当前主题或自定义主/副色重算全部颜色令牌
    void recompute();
    /// @brief 把主题选择写入配置
    /// @param mode 主题标识
    /// @param primary 主色（仅自定义主题使用）
    /// @param secondary 副色（仅自定义主题使用）
    void persist(const QString& mode, const QColor& primary, const QColor& secondary);

    QList<Preset> preset_list_;
    QString mode_ = "classic";
    QString display_ = "浅色模式";
    bool custom_ = false;
    bool dark_ = false;
    QColor primary_;
    QColor secondary_;
    QColor window_bg_;
    QColor surface_;
    QColor surface_alt_;
    QColor surface_subtle_;
    QColor border_;
    QColor divider_;
    QColor text_primary_;
    QColor text_secondary_;
    QColor text_muted_;
    QColor accent_;
    QColor accent_text_;
    QColor hover_;
    QColor pressed_;
    QColor selection_bg_;
    QColor selection_text_;
    QColor success_ = QColor(0x2E, 0x7D, 0x5B);
    QColor warning_ = QColor(0xB7, 0x79, 0x1F);
    QColor danger_ = QColor(0xC0, 0x39, 0x2B);
    QColor focus_ring_;
    QColor text_disabled_;
    QColor surface_disabled_;
    QColor border_disabled_;
    QColor surface_pressed_;
    QColor transparent_fill_ = QColor(Qt::transparent);
    QColor danger_text_;
    QColor danger_hover_;
    QColor danger_pressed_;
    QColor danger_on_alt_;
    QColor warning_on_alt_;
    QColor success_on_alt_;
};
