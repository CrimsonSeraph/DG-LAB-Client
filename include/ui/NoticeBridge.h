// Copyright (c) 2026 CrimsonSeraph(ltyy.leoyu@gmail.com)
// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include <QObject>
#include <QString>

// NoticeBridge - 版本注意事项桥接
//
// 载体是随 Qt 资源打包的 assets/notices.json（运行期路径 :/notices/assets/notices.json）：
//   { "schemaVersion": 1, "notices": [ { "id", "level", "title", "body": [...] }, ... ] }
// 结构只增不改：未知字段一律忽略；「没有内容」按关键字段判定（notices 为空数组，或条目缺
// level / title / body 之一或为空），不是按文件大小。
// 已读记忆写在 config/user.json 的 app.notice_acknowledged（值是已确认的 notice id）：
// 换一个新 id 会再次提示；同一条只提示一次。
class NoticeBridge : public QObject {
    Q_OBJECT
    Q_PROPERTY(bool has_notice READ has_notice NOTIFY notice_changed) // 是否有待提示的注意事项
    Q_PROPERTY(QString title READ title NOTIFY notice_changed)        // 标题
    Q_PROPERTY(QString body_text READ body_text NOTIFY notice_changed) // 正文（逐行拼成一段）
    Q_PROPERTY(QString level READ level NOTIFY notice_changed)        // 等级（warn / info / error，未知值按 info 处理）

public:
    /// @brief 构造并读取注意事项资源
    /// @param parent 父对象
    explicit NoticeBridge(QObject* parent = nullptr);

    /// @brief 是否有待提示的注意事项（无内容或已读时为 false）
    /// @return 有待提示返回 true
    bool has_notice() const;

    /// @brief 获取标题
    /// @return 标题文本（无内容时为空）
    QString title() const;

    /// @brief 获取正文
    /// @return 正文文本，逐行用换行拼接（无内容时为空）
    QString body_text() const;

    /// @brief 获取等级
    /// @return "warn" / "info" / "error"（无内容时为空）
    QString level() const;

    /// @brief 延迟发出一次展示请求：主窗口显示之后再弹，避免启动瞬间抢焦点
    /// @note 只在确有待提示内容时才发信号；已确认或已读则不弹
    void schedule_show();

    /// @brief 用户确认：把当前 notice id 写入 user.json 并关闭提示
    /// @note 由 UiConnector 在按钮点击时调用；QML 不直接连信号
    void confirm();

signals:
    /// @brief 待提示内容发生变化（加载完成、或确认后清空）
    void notice_changed();

    /// @brief 请求弹出提示对话框（UiConnector 接过来按 objectName 打开）
    void notice_requested();

private:
    /// @brief 读取资源并选出第一条未读的注意事项；任何异常都退化为「没有注意事项」
    void load();

    QString id_;        ///< 当前待提示的 notice id（未读时为空）
    QString title_;     ///< 标题
    QString body_text_; ///< 正文（逐行拼接）
    QString level_;     ///< 等级
};
