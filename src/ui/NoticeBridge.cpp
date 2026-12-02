// Copyright (c) 2026 CrimsonSeraph(ltyy.leoyu@gmail.com)
// SPDX-License-Identifier: GPL-3.0-only

#include "core/DglabCoreHeaders.hpp"

#include "DebugLog.h"
#include "NoticeBridge.h"

#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QStringList>
#include <QTimer>

import Dglab.Core;

namespace {

    // 注意事项资源：与 DGLABClient.qrc 的 prefix="/notices" + file "assets/notices.json" 对应
    constexpr const char* kNoticeResource = ":/notices/assets/notices.json";
    // 已读记忆：user.json 的 app.notice_acknowledged（值是已确认的 notice id）
    constexpr const char* kAcknowledgedKey = "app.notice_acknowledged";
    // 主窗口显示之后再弹，避免启动瞬间抢焦点
    constexpr int kShowDelayMs = 1200;

    // 从条目里取一个非空字符串字段
    bool read_non_empty_string(const QJsonObject& entry, const char* key, QString& out) {
        const QJsonValue value = entry.value(QLatin1String(key));
        if (!value.isString()) {
            return false;
        }
        out = value.toString();
        return !out.isEmpty();
    }
} // namespace

NoticeBridge::NoticeBridge(QObject* parent)
    : QObject(parent) {
    load();
}

bool NoticeBridge::has_notice() const {
    return !id_.isEmpty();
}

QString NoticeBridge::title() const {
    return title_;
}

QString NoticeBridge::body_text() const {
    return body_text_;
}

QString NoticeBridge::level() const {
    return level_;
}

void NoticeBridge::schedule_show() {
    if (!has_notice()) {
        LOG_MODULE("NoticeBridge", "schedule_show", LOG_DEBUG, "没有待提示的注意事项，跳过弹窗");
        return;
    }
    LOG_MODULE("NoticeBridge", "schedule_show", LOG_INFO,
        "启动提示：待确认注意事项 " << id_.toStdString() << "（level=" << level_.toStdString() << "）");
    QTimer::singleShot(kShowDelayMs, this, &NoticeBridge::notice_requested);
}

void NoticeBridge::confirm() {
    if (id_.isEmpty()) {
        return;
    }
    // 写进 user.json：同一条 id 下次启动不再提示，换新 id 会再次提示
    auto& config = AppConfig::instance();
    config.set_value_with_name<std::string>(kAcknowledgedKey, id_.toStdString(), "user");
    config.save_all();
    LOG_MODULE("NoticeBridge", "confirm", LOG_INFO, "注意事项已确认: " << id_.toStdString());

    id_.clear();
    title_.clear();
    body_text_.clear();
    level_.clear();
    emit notice_changed();
}

void NoticeBridge::load() {
    id_.clear();
    title_.clear();
    body_text_.clear();
    level_.clear();

    QFile file(QString::fromLatin1(kNoticeResource));
    if (!file.open(QIODevice::ReadOnly)) {
        // 资源缺失不算启动错误：记一条 WARN，当作没有注意事项
        LOG_MODULE("NoticeBridge", "load", LOG_WARN,
            "注意事项资源缺失或无法读取: " << kNoticeResource);
        return;
    }
    QJsonParseError error{};
    const QJsonDocument document = QJsonDocument::fromJson(file.readAll(), &error);
    file.close();
    if (error.error != QJsonParseError::NoError || !document.isObject()) {
        LOG_MODULE("NoticeBridge", "load", LOG_WARN,
            "注意事项 JSON 无法解析，按没有注意事项处理: " << error.errorString().toStdString());
        return;
    }

    const QJsonValue notices_value = document.object().value(QStringLiteral("notices"));
    if (!notices_value.isArray()) {
        // notices 缺失或类型不对：同样按「没有内容」处理（未知/新结构不该炸启动）
        if (!notices_value.isUndefined()) {
            LOG_MODULE("NoticeBridge", "load", LOG_WARN, "注意事项 notices 字段不是数组，按没有注意事项处理");
        }
        return;
    }
    const QJsonArray notices = notices_value.toArray();
    if (notices.isEmpty()) {
        LOG_MODULE("NoticeBridge", "load", LOG_DEBUG, "注意事项为空数组，不提示");
        return;
    }

    const std::string acknowledged =
        AppConfig::instance().get_value<std::string>(kAcknowledgedKey, std::string());
    const QString acknowledged_id = QString::fromStdString(acknowledged);

    int valid_count = 0;
    QString found_id;
    QString found_title;
    QString found_body;
    QString found_level;
    for (const QJsonValue& item : notices) {
        if (!item.isObject()) {
            continue;
        }
        const QJsonObject entry = item.toObject();
        QString id;
        QString entry_title;
        QString entry_level;
        // 关键字段全都要有且非空，缺一个就整条跳过（不是报错）
        if (!read_non_empty_string(entry, "id", id) || !read_non_empty_string(entry, "level", entry_level) || !read_non_empty_string(entry, "title", entry_title)) {
            continue;
        }
        const QJsonValue body_value = entry.value(QStringLiteral("body"));
        if (!body_value.isArray()) {
            continue;
        }
        QStringList lines;
        for (const QJsonValue& line : body_value.toArray()) {
            // body 里非字符串的项直接忽略，不因此丢弃整条
            if (line.isString() && !line.toString().isEmpty()) {
                lines.append(line.toString());
            }
        }
        if (lines.isEmpty()) {
            continue;
        }
        ++valid_count;
        if (found_id.isEmpty() && id != acknowledged_id) {
            found_id = id;
            found_title = entry_title;
            found_level = entry_level;
            found_body = lines.join(QLatin1Char('\n'));
        }
    }

    LOG_MODULE("NoticeBridge", "load", LOG_DEBUG,
        "注意事项：有效条目 " << valid_count << " 条，已确认 id=" << acknowledged_id.toStdString());
    if (found_id.isEmpty()) {
        LOG_MODULE("NoticeBridge", "load", LOG_DEBUG, "没有未读的注意事项，不提示");
        return;
    }
    id_ = found_id;
    title_ = found_title;
    body_text_ = found_body;
    level_ = found_level;
    emit notice_changed();
}

// moc -i 的原始输出：元对象定义（自管 moc，见 cmake/Modules.cmake 的 dglab_add_module_moc）
#include "moc_NoticeBridge.inc"
