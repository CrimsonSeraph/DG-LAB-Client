// Copyright (c) 2026 CrimsonSeraph(ltyy.leoyu@gmail.com)
// SPDX-License-Identifier: GPL-3.0-only

// UpdateManager 分区的实现单元。模块声明之后不再出现 #include（末尾的 metaobject .inc 除外）：
// 项目头、Qt 头与标准库头全部留在 GMF。

module;

#include "core/DglabCoreHeaders.hpp"
#include "core/DebugLog_macros.hpp"

#include "AppVersion.h"

// moc 生成的 metaobject 代码里会 #include 这几个头：GMF 先包含，模块 purview 里才会是空操作
#include <QObject>
#include <QtCore/qmetatype.h>
#include <QtCore/qtmochelpers.h>
#include <QtCore/qxptype_traits.h>
#include <memory>
#include <QByteArray>
#include <QCoreApplication>
#include <QCryptographicHash>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QFutureWatcher>
#include <QJsonDocument>
#include <QJsonObject>
#include <QNetworkReply>
#include <QProcess>
#include <QStandardPaths>
#include <QTextStream>
#include <QTimer>
#include <QVersionNumber>
#include <QtConcurrent>
#include <string>

module Dglab.Core:UpdateManager;

// 分区单元对接口分区没有隐式可见性，必须显式 import 自己的分区
import :UpdateManager;
import :AppConfig;
import :AppConfigUtils;
import :DebugLog;

namespace {

    // 更新清单地址的配置键与缺省值，缺省值与 DefaultConfigs 的 app.update.manifest_url 保持一致
    const char* const kManifestUrlKey = "app.update.manifest_url";
    const char* const kDefaultManifestUrl =
        "https://github.com/CrimsonSeraph/DG-LAB-Client/releases/latest/download/manifest.json";
    // 清单请求硬超时（毫秒）：早于 Qt 6.7 没有 setTransferTimeout，各版本都靠这一层兜底
    constexpr int kCheckTimeoutMs = 30'000;

    /// @brief .bat 字面量转义：% -> %%，并转为 Windows 分隔符
    /// @param s 待转义内容
    /// @return 转义结果
    QString bat_literal(QString s) {
        s.replace("%", "%%");
        return QDir::toNativeSeparators(s);
    }

    /// @brief POSIX shell 单引号转义：' -> '\''
    /// @param s 待转义内容
    /// @return 转移结果
    QString sh_quote(QString s) {
        s.replace("'", "'\\''");
        return "'" + s + "'";
    }

    /// @brief 从某个目录逐级向上寻找 *.app bundle，返回最外层 .app 的绝对路径
    /// @param dir 目标目录
    /// @return 最外层 .app 的绝对路径
    QString find_app_bundle(QString dir) {
        dir = QDir(dir).absolutePath();
        while (!dir.isEmpty() && dir != "/") {
            if (dir.endsWith(".app", Qt::CaseInsensitive))
                return dir;
            const int idx = dir.lastIndexOf('/');
            if (idx <= 0) break;
            dir = dir.left(idx);
        }
        return QString();
    }
} // namespace

UpdateManager::UpdateManager(QObject* parent)
    : QObject(parent)
    , network_manager_(new QNetworkAccessManager(this))
    , current_download_reply_(nullptr)
    , current_check_reply_(nullptr)
    , manifest_url_(kDefaultManifestUrl) {
    // 网络挂起时自行中止，避免检查一直停在未完成状态
    check_timeout_timer_.setSingleShot(true);
    check_timeout_timer_.setInterval(kCheckTimeoutMs);
    connect(&check_timeout_timer_, &QTimer::timeout, this, &UpdateManager::on_check_timeout);
}

UpdateManager::~UpdateManager() {
    if (current_check_reply_) {
        disconnect(current_check_reply_, nullptr, this, nullptr);
        current_check_reply_->abort();
        current_check_reply_ = nullptr;
    }
    if (current_download_reply_) {
        disconnect(current_download_reply_, nullptr, this, nullptr);
        current_download_reply_->abort();
        current_download_reply_ = nullptr;
    }
    close_download_file();
}

void UpdateManager::check_for_updates() {
    if (current_check_reply_ || current_download_reply_) return;
    if (!is_self_updatable()) {
        current_error_ = unsupported_update_hint();
        LOG_MODULE("UpdateManager", "check_for_updates", LOG_INFO, current_error_);
        emit error_occurred(current_error_);
        return;
    }
    LOG_MODULE("UpdateManager", "check_for_updates", LOG_INFO, "开始检查更新...");
    current_error_.clear();

    // 每次检查都重读配置，改完配置文件重启即可生效，无需重新编译
    manifest_url_ = configured_manifest_url();
    LOG_MODULE("UpdateManager", "check_for_updates", LOG_DEBUG, "更新清单地址: " + manifest_url_);

    // 重置上一轮结果
    remote_version_.clear();
    release_notes_.clear();
    download_url_.clear();
    expected_sha256_.clear();
    download_file_path_.clear();
    release_url_.clear();

    QNetworkRequest req{QUrl(manifest_url_)};
    req.setAttribute(QNetworkRequest::RedirectPolicyAttribute, QNetworkRequest::NoLessSafeRedirectPolicy);
#if QT_VERSION >= QT_VERSION_CHECK(6, 7, 0)
    req.setTransferTimeout(30'000);
#endif

    current_check_reply_ = network_manager_->get(req);
    connect(current_check_reply_, &QNetworkReply::finished, this, [this]() {
        QNetworkReply* reply = current_check_reply_;
        current_check_reply_ = nullptr;
        on_manifest_reply(reply);
    });
    check_timeout_timer_.start();
}

void UpdateManager::start_download() {
    download_write_error_ = false;
    if (download_url_.isEmpty()) return;
    if (current_download_reply_ != nullptr) return;

    LOG_MODULE("UpdateManager", "start_download", LOG_INFO, "开始下载: " + download_url_);

    QNetworkRequest req{QUrl(download_url_)};
    req.setAttribute(QNetworkRequest::RedirectPolicyAttribute, QNetworkRequest::NoLessSafeRedirectPolicy);

    // 临时文件路径
    download_file_path_ = QStandardPaths::writableLocation(QStandardPaths::TempLocation) +
                          "/dglab_update_" +
                          QString::number(QCoreApplication::applicationPid()) + "_" +
                          QFileInfo(download_url_).fileName();
    // 上一轮残留的临时文件会让本次追加写入旧内容，导致 SHA256 必然不匹配
    if (!QFile::remove(download_file_path_) && QFileInfo::exists(download_file_path_)) {
        LOG_MODULE("UpdateManager", "start_download", LOG_WARN,
            "无法删除既有临时文件，继续下载: " + download_file_path_);
    }

    // 文件只在这里打开一次：readyRead 与 finished 共用同一句柄，不再每条数据块开关一次文件
    close_download_file();
    download_file_ = new QFile(download_file_path_, this);
    if (!download_file_->open(QIODevice::WriteOnly | QIODevice::Append)) {
        current_error_ = "无法写入临时文件: " + download_file_->errorString();
        LOG_MODULE("UpdateManager", "start_download", LOG_WARN, "打开下载临时文件失败: " + current_error_);
        close_download_file();
        emit download_finished(false, current_error_);
        return;
    }

    current_download_reply_ = network_manager_->get(req);
    connect(current_download_reply_, &QNetworkReply::readyRead, this, &UpdateManager::on_download_ready_read);
    connect(current_download_reply_, &QNetworkReply::downloadProgress, this, &UpdateManager::download_progress);
    connect(current_download_reply_, &QNetworkReply::finished, this, &UpdateManager::on_download_finished);
}

void UpdateManager::apply_update_and_restart() {
    if (download_file_path_.isEmpty() ||
        !QFileInfo::exists(download_file_path_)) {
        current_error_ = "更新包不存在，请重新下载";
        download_file_path_.clear();
        emit download_finished(false, current_error_);
        return;
    }
    if (!verify_sha256(download_file_path_, expected_sha256_)) {
        current_error_ = "更新包已损坏，请重新下载";
        QFile::remove(download_file_path_);
        download_file_path_.clear();
        emit download_finished(false, current_error_);
        return;
    }

    QString script_path;
#ifdef Q_OS_WIN
    script_path = generate_windows_script(download_file_path_);
#elif defined(Q_OS_MACOS)
    script_path = generate_macos_script(download_file_path_);
#else
    script_path = generate_linux_script(download_file_path_);
#endif
    if (script_path.isEmpty()) {
        if (current_error_.isEmpty()) current_error_ = "生成更新脚本失败";
        emit error_occurred(current_error_);
        return;
    }
    execute_script_and_quit(script_path);
}

bool UpdateManager::has_update() const { return !download_url_.isEmpty(); }
QString UpdateManager::remote_version() const { return remote_version_; }
QString UpdateManager::release_notes() const { return release_notes_; }
QString UpdateManager::error_message() const { return current_error_; }
QString UpdateManager::release_url() const { return release_url_; }

QString UpdateManager::update_flag_path() {
    return QStandardPaths::writableLocation(QStandardPaths::AppDataLocation) + "/update_ok.tmp";
}

void UpdateManager::on_manifest_reply(QNetworkReply* reply) {
    check_timeout_timer_.stop();
    reply->deleteLater();
    if (reply->error() != QNetworkReply::NoError) {
        current_error_ = reply->errorString();
        LOG_MODULE("UpdateManager", "on_manifest_reply", LOG_WARN, "获取更新清单失败: " + current_error_);
        emit error_occurred(current_error_);
        return;
    }

    QJsonDocument doc = QJsonDocument::fromJson(reply->readAll());
    if (!doc.isObject()) {
        current_error_ = "更新清单格式错误";
        emit error_occurred(current_error_);
        return;
    }

    QJsonObject obj = doc.object();
    remote_version_ = obj["version"].toString();
    release_notes_ = obj["release_notes"].toString();
    release_url_ = obj["release_url"].toString();

    if (remote_version_.isEmpty()) {
        current_error_ = "更新清单缺少 version 字段";
        emit error_occurred(current_error_);
        return;
    }
    if (!obj["platforms"].isObject()) {
        current_error_ = "更新清单缺少 platforms 字段";
        emit error_occurred(current_error_);
        return;
    }
    if (release_url_.isEmpty() &&
        (release_notes_.startsWith("http://") || release_notes_.startsWith("https://"))) {
        release_url_ = release_notes_;
        release_notes_ = "详细更新说明请点击下方链接查看";
    }

    if (!is_newer_version(APP_VERSION, remote_version_)) {
        LOG_MODULE("UpdateManager", "on_manifest_reply", LOG_INFO, "当前已是最新版本: " + remote_version_);
        emit update_available(false);
        return;
    }

    QString file_name, file_url;
    if (extract_platform_info(obj["platforms"].toObject(),
            file_name, file_url, expected_sha256_)) {
        if (!file_url.isEmpty()) {
            download_url_ = file_url;
        }
        else {
            QString base_url = manifest_url_.left(manifest_url_.lastIndexOf('/'));
            download_url_ = base_url + "/" + file_name;
        }
        emit update_available(true);
        LOG_MODULE("UpdateManager", "on_manifest_reply", LOG_INFO, "发现新版本: " + remote_version_);
    }
    else {
        current_error_ = "当前平台没有可用的更新包";
        emit error_occurred(current_error_);
    }
}

void UpdateManager::on_check_timeout() {
    if (current_check_reply_ == nullptr) {
        return;
    }
    LOG_MODULE("UpdateManager", "on_check_timeout", LOG_WARN, "检查更新超时，中止本次请求");
    // 中止后 finished 仍会到达，统一由 on_manifest_reply 的失败分支收尾
    current_check_reply_->abort();
}

QString UpdateManager::configured_manifest_url() const {
    const std::string configured =
        AppConfig::instance().get_value<std::string>(kManifestUrlKey, std::string(kDefaultManifestUrl));
    const QString url = QString::fromStdString(configured).trimmed();
    return url.isEmpty() ? QString::fromUtf8(kDefaultManifestUrl) : url;
}

bool UpdateManager::close_download_file() {
    if (download_file_ == nullptr) {
        return true;
    }
    const bool flushed = download_file_->flush();
    download_file_->close();
    download_file_->deleteLater();
    download_file_ = nullptr;
    return flushed;
}

void UpdateManager::on_download_ready_read() {
    if (!current_download_reply_) return;
    if (download_file_ == nullptr || !download_file_->isOpen()) {
        download_write_error_ = true;
        current_error_ = "无法写入临时文件: 下载临时文件句柄不可用";
        current_download_reply_->abort();
        LOG_MODULE("UpdateManager", "on_download_ready_read", LOG_WARN,
            "下载临时文件句柄缺失或已关闭，终止本次下载");
        return;
    }
    const QByteArray chunk = current_download_reply_->readAll();
    if (download_file_->write(chunk) != static_cast<qint64>(chunk.size())) {
        const auto err = download_file_->error();
        const auto desc = download_file_->errorString();
        download_write_error_ = true;
        current_error_ = "无法写入临时文件: " + desc;
        current_download_reply_->abort();
        LOG_MODULE("UpdateManager", "on_download_ready_read", LOG_WARN,
            QString("写入下载文件失败：%1，错误：%2（code=%3）")
                .arg(download_file_path_)
                .arg(desc)
                .arg(static_cast<int>(err)));
    }
}

void UpdateManager::on_download_finished() {
    if (!current_download_reply_) return;
    QNetworkReply* reply = current_download_reply_;
    current_download_reply_ = nullptr;
    reply->deleteLater();

    if (download_write_error_) {
        download_write_error_ = false;
        close_download_file();
        emit download_finished(false, current_error_);
        return;
    }

    if (reply->error() != QNetworkReply::NoError) {
        current_error_ = "下载失败: " + reply->errorString();
        close_download_file();
        emit download_finished(false, current_error_);
        return;
    }

    // 尾部残余数据写进同一句柄，随后统一 flush 并关闭，校验读到的是落盘后的完整文件
    const QByteArray tail = reply->readAll();
    const bool wrote = download_file_ != nullptr && download_file_->write(tail) == static_cast<qint64>(tail.size());
    if (!wrote) {
        current_error_ = "无法写入临时文件: " + (download_file_ == nullptr ? QStringLiteral("句柄缺失") : download_file_->errorString());
        close_download_file();
        emit download_finished(false, current_error_);
        return;
    }
    if (!close_download_file()) {
        current_error_ = "无法写入临时文件: 刷新到磁盘失败";
        emit download_finished(false, current_error_);
        return;
    }

    // 异步校验
    const QString path = download_file_path_;
    const QString expected = expected_sha256_;
    auto* watcher = new QFutureWatcher<bool>(this);
    connect(watcher, &QFutureWatcher<bool>::finished, this, [this, watcher]() {
        watcher->deleteLater();
        if (!watcher->result()) {
            current_error_ = "文件校验失败 (SHA256 不匹配)";
            QFile::remove(download_file_path_);
            emit download_finished(false, current_error_);
            return;
        }
        LOG_MODULE("UpdateManager", "on_download_finished", LOG_INFO, "下载完成并通过校验");
        emit download_finished(true, "");
    });
    watcher->setFuture(QtConcurrent::run(&UpdateManager::verify_sha256, path, expected));
}

bool UpdateManager::is_newer_version(const QString& current, const QString& remote) const {
    QString normalized = remote.trimmed();
    if (normalized.startsWith('v', Qt::CaseInsensitive)) normalized.remove(0, 1);
    const QVersionNumber remote_number = QVersionNumber::fromString(normalized);
    if (remote_number.isNull()) return false;
    const QVersionNumber current_number = QVersionNumber::fromString(current.trimmed());
    return QVersionNumber::compare(current_number, remote_number) < 0;
}

bool UpdateManager::extract_platform_info(const QJsonObject& platforms_obj,
    QString& out_file,
    QString& out_url,
    QString& out_sha) {
    QString key;
#ifdef Q_OS_WIN
    key = "windows";
#elif defined(Q_OS_MACOS)
    key = "macos";
#else
    key = "linux";
#endif

    if (!platforms_obj.contains(key)) return false;
    QJsonObject plat = platforms_obj[key].toObject();
    out_file = plat["file"].toString();
    out_url = plat["url"].toString();
    out_sha = plat["sha256"].toString().toLower();
    if (out_sha.size() != 64) return false;
    return !out_file.isEmpty();
}

bool UpdateManager::verify_sha256(const QString& file_path, const QString& expected_sha) {
    QFile file(file_path);
    if (!file.open(QIODevice::ReadOnly)) return false;
    QCryptographicHash hash(QCryptographicHash::Sha256);
    if (!hash.addData(&file)) return false;
    return QString(hash.result().toHex()) == expected_sha.toLower();
}

QString UpdateManager::generate_windows_script(const QString& installer_path) {
    const QString exe_path = QCoreApplication::applicationFilePath();
    const QString app_dir = QCoreApplication::applicationDirPath();
    const QString script_path = QStandardPaths::writableLocation(QStandardPaths::TempLocation) + "/dglab_update.bat";
    const QString fail_flag = QStandardPaths::writableLocation(QStandardPaths::TempLocation) + "/update_failed.flag";
    const qint64 self_pid = QCoreApplication::applicationPid();

    QFile file(script_path);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Text)) {
        current_error_ = "无法写入更新脚本: " + file.errorString();
        return QString();
    }
    QTextStream out(&file);

    out << "@echo off\n"
        << "chcp 65001 >nul\n"
        << "setlocal EnableExtensions\n"
        << "\n"
        << "set \"TARGET_PID=" << self_pid << "\"\n"
        << "set \"INSTALLER=" << bat_literal(installer_path) << "\"\n"
        << "set \"EXE=" << bat_literal(exe_path) << "\"\n"
        << "set \"INSTDIR=" << bat_literal(app_dir) << "\"\n"
        << "set \"FLAG=" << bat_literal(update_flag_path()) << "\"\n"
        << "set \"FAIL_FLAG=" << bat_literal(fail_flag) << "\"\n"
        << "\n"
        << ":wait_exit\n"
        << "set \"RUNNING=\"\n"
        << "for /f \"tokens=2 delims=,\" %%a in ('tasklist /FI \"PID eq %TARGET_PID%\" /FO CSV /NH 2^>nul') do set \"RUNNING=%%~a\"\n"
        << "if \"%RUNNING%\"==\"%TARGET_PID%\" (\n"
        << "    timeout /t 1 /nobreak >nul\n"
        << "    goto wait_exit\n"
        << ")\n"
        << "\n"
        << "rem 用 PowerShell 调用 NSIS：\n"
        << "rem  -ArgumentList 传单一字符串时原样下发，路径含 & | < > ^ 也\n"
        << "rem  不会被 cmd 二次解释；\n"
        << "rem  /D= 仍置于末尾不加引号，符合 NSIS 约定；\n"
        << "rem  PowerShell 不可用时退回 cmd（此时仅普通路径可靠）。\n"
        << "where powershell.exe >nul 2>&1\n"
        << "if errorlevel 1 goto use_cmd\n"
        << "powershell -NoProfile -ExecutionPolicy Bypass -Command \"Start-Process -FilePath $env:INSTALLER -ArgumentList ('/S /D=' + $env:INSTDIR) -Wait\"\n"
        << "goto after_install\n"
        << ":use_cmd\n"
        << "start /wait \"\" \"%INSTALLER%\" /S /D=%INSTDIR%\n"
        << ":after_install\n"
        << "\n"
        << "if not exist \"%EXE%\" (\n"
        << "    echo update failed > \"%FAIL_FLAG%\"\n"
        << "    goto cleanup\n"
        << ")\n"
        << "\n"
        << "start \"\" \"%EXE%\" --updated\n"
        << "\n"
        << "set /a waited=0\n"
        << ":wait_flag\n"
        << "if exist \"%FLAG%\" goto flag_ok\n"
        << "timeout /t 1 /nobreak >nul\n"
        << "set /a waited+=1\n"
        << "if %waited% lss 20 goto wait_flag\n"
        << "echo update failed > \"%FAIL_FLAG%\"\n"
        << "goto cleanup\n"
        << "\n"
        << ":flag_ok\n"
        << "del \"%FLAG%\"\n"
        << "\n"
        << ":cleanup\n"
        << "del \"%~f0\"\n";

    file.close();
    return script_path;
}

QString UpdateManager::generate_macos_script(const QString& dmg_path) {
    QString app_path = find_app_bundle(QCoreApplication::applicationDirPath());
    if (app_path.isEmpty())
        app_path = QCoreApplication::applicationDirPath();

    const QString script_path = QStandardPaths::writableLocation(QStandardPaths::TempLocation) + "/dglab_update.sh";
    const qint64 self_pid = QCoreApplication::applicationPid();

    QFile file(script_path);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Text)) {
        current_error_ = "无法写入更新脚本: " + file.errorString();
        return QString();
    }
    QTextStream out(&file);

    out << "#!/bin/bash\n"
        << "set -euo pipefail\n"
        << "\n"
        << "APP_PATH=" << sh_quote(app_path) << "\n"
        << "DMG_PATH=" << sh_quote(dmg_path) << "\n"
        << "FLAG=" << sh_quote(update_flag_path()) << "\n"
        << "TARGET_PID=" << self_pid << "\n"
        << "MOUNT_DIR=\"\"\n"
        << "\n"
        << "# 以 root 身份执行一段由多条命令构成的提权脚本。\n"
        << "# 把所有操作合并到一次 osascript 调用中，密码框只弹一次。\n"
        << "run_as_root() {\n"
        << "    local body=\"$1\"\n"
        << "    local priv\n"
        << "    priv=$(mktemp /tmp/dglab_priv.XXXXXX)\n"
        << "    {\n"
        << "        echo '#!/bin/bash'\n"
        << "        echo 'set -euo pipefail'\n"
        << "        echo \"$body\"\n"
        << "    } > \"$priv\"\n"
        << "    chmod 755 \"$priv\"\n"
        << "    osascript -e \"do shell script \\\"$priv\\\" with administrator privileges\"\n"
        << "    local rc=$?\n"
        << "    rm -f \"$priv\"\n"
        << "    return $rc\n"
        << "}\n"
        << "\n"
        << "# 优先普通权限，失败再用 root 重试；两种路径输出同一效果。\n"
        << "privileged_replace() {\n"
        << "    if rm -rf \"$APP_PATH\" 2>/dev/null && ditto \"$APP_SRC\" \"$APP_PATH\" 2>/dev/null; then\n"
        << "        return 0\n"
        << "    fi\n"
        << "    local body\n"
        << "    body=$(printf 'rm -rf %q\\nditto %q %q\\n' \"$APP_PATH\" \"$APP_SRC\" \"$APP_PATH\")\n"
        << "    run_as_root \"$body\"\n"
        << "}\n"
        << "\n"
        << "privileged_restore() {\n"
        << "    if rm -rf \"$APP_PATH\" 2>/dev/null && mv \"$APP_PATH.bak\" \"$APP_PATH\" 2>/dev/null; then\n"
        << "        return 0\n"
        << "    fi\n"
        << "    local body\n"
        << "    body=$(printf 'rm -rf %q\\nmv %q %q\\n' \"$APP_PATH\" \"$APP_PATH.bak\" \"$APP_PATH\")\n"
        << "    run_as_root \"$body\"\n"
        << "}\n"
        << "\n"
        << "rollback() {\n"
        << "    trap - ERR\n"
        << "    set +e\n"
        << "    if [ -n \"$MOUNT_DIR\" ] && [ -d \"$MOUNT_DIR\" ]; then\n"
        << "        hdiutil detach \"$MOUNT_DIR\" -quiet 2>/dev/null || true\n"
        << "        rmdir \"$MOUNT_DIR\" 2>/dev/null || true\n"
        << "    fi\n"
        << "    if [ -d \"$APP_PATH.bak\" ]; then\n"
        << "        privileged_restore 2>/dev/null || true\n"
        << "    fi\n"
        << "    open \"$APP_PATH\" 2>/dev/null || true\n"
        << "    rm -f \"$0\" 2>/dev/null || true\n"
        << "    exit 1\n"
        << "}\n"
        << "trap rollback ERR\n"
        << "\n"
        << "elapsed=0\n"
        << "while kill -0 \"$TARGET_PID\" 2>/dev/null; do\n"
        << "    sleep 1\n"
        << "    elapsed=$((elapsed + 1))\n"
        << "    if [ \"$elapsed\" -ge 30 ]; then break; fi\n"
        << "done\n"
        << "\n"
        << "# 备份旧版本（若在只读目录，先普通权限 mv，失败由提权分支接管）\n"
        << "if ! mv \"$APP_PATH\" \"$APP_PATH.bak\" 2>/dev/null; then\n"
        << "    run_as_root \"$(printf 'mv %q %q\\n' \"$APP_PATH\" \"$APP_PATH.bak\")\"\n"
        << "fi\n"
        << "\n"
        << "MOUNT_DIR=$(mktemp -d /tmp/dglab_update.XXXXXX)\n"
        << "hdiutil attach \"$DMG_PATH\" -nobrowse -quiet -mountpoint \"$MOUNT_DIR\"\n"
        << "APP_SRC=\"\"\n"
        << "for candidate in \"$MOUNT_DIR\"/*.app; do\n"
        << "    if [ -d \"$candidate\" ]; then APP_SRC=\"$candidate\"; break; fi\n"
        << "done\n"
        << "if [ -z \"$APP_SRC\" ]; then\n"
        << "    echo \"未在 DMG 中找到 .app\" >&2\n"
        << "    rollback\n"
        << "fi\n"
        << "\n"
        << "privileged_replace\n"
        << "hdiutil detach \"$MOUNT_DIR\" -quiet\n"
        << "rmdir \"$MOUNT_DIR\"\n"
        << "MOUNT_DIR=\"\"\n"
        << "\n"
        << "[ -d \"$APP_PATH\" ]\n"
        << "open -n \"$APP_PATH\" --args --updated\n"
        << "\n"
        << "elapsed=0\n"
        << "while [ ! -f \"$FLAG\" ]; do\n"
        << "    sleep 1\n"
        << "    elapsed=$((elapsed + 1))\n"
        << "    if [ \"$elapsed\" -ge 20 ]; then break; fi\n"
        << "done\n"
        << "\n"
        << "if [ -f \"$FLAG\" ]; then\n"
        << "    rm -rf \"$APP_PATH.bak\" 2>/dev/null || \\\n"
        << "        run_as_root \"$(printf 'rm -rf %q\\n' \"$APP_PATH.bak\")\" || true\n"
        << "    rm -f \"$FLAG\"\n"
        << "else\n"
        << "    rollback\n"
        << "fi\n"
        << "rm -f \"$0\"\n";

    file.close();
    if (!file.setPermissions(QFileDevice::ReadOwner | QFileDevice::WriteOwner |
                             QFileDevice::ExeOwner |
                             QFileDevice::ReadGroup | QFileDevice::ExeGroup |
                             QFileDevice::ReadOther | QFileDevice::ExeOther)) {
        current_error_ = "无法为更新脚本设置可执行权限: " + file.errorString();
        QFile::remove(script_path);
        return QString();
    }
    return script_path;
}

QString UpdateManager::generate_linux_script(const QString& appimage_path) {
    QString current_appimage = qEnvironmentVariable("APPIMAGE");
    if (current_appimage.isEmpty())
        current_appimage = QCoreApplication::applicationFilePath();

    const QString script_path = QStandardPaths::writableLocation(QStandardPaths::TempLocation) + "/dglab_update.sh";
    const qint64 self_pid = QCoreApplication::applicationPid();

    QFile file(script_path);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Text)) {
        current_error_ = "无法写入更新脚本: " + file.errorString();
        return QString();
    }
    QTextStream out(&file);

    out << "#!/bin/bash\n"
        << "set -euo pipefail\n"
        << "\n"
        << "CURRENT_APPIMAGE=" << sh_quote(current_appimage) << "\n"
        << "NEW_APPIMAGE=" << sh_quote(appimage_path) << "\n"
        << "FLAG=" << sh_quote(update_flag_path()) << "\n"
        << "TARGET_PID=" << self_pid << "\n"
        << "\n"
        << "# 用 pkexec 以 root 身份执行一段命令。\n"
        << "# 直接把命令字符串交给 bash -c，避免创建用户可写的临时脚本\n"
        << "# （pkexec 会拒绝执行这种脚本）。多次命令合在一起来只弹一次\n"
        << "# 图形化密码框。\n"
        << "run_as_root() {\n"
        << "    pkexec /bin/bash -c \"$1\"\n"
        << "}\n"
        << "\n"
        << "privileged_replace() {\n"
        << "    if mv \"$CURRENT_APPIMAGE\" \"$CURRENT_APPIMAGE.bak\" 2>/dev/null && \\\n"
        << "       mv \"$NEW_APPIMAGE\" \"$CURRENT_APPIMAGE\" 2>/dev/null && \\\n"
        << "       chmod +x \"$CURRENT_APPIMAGE\" 2>/dev/null; then\n"
        << "        return 0\n"
        << "    fi\n"
        << "    local cmd\n"
        << "    cmd=$(printf 'mv %q %q && mv %q %q && chmod +x %q' \\\n"
        << "        \"$CURRENT_APPIMAGE\" \"$CURRENT_APPIMAGE.bak\" \\\n"
        << "        \"$NEW_APPIMAGE\" \"$CURRENT_APPIMAGE\" \\\n"
        << "        \"$CURRENT_APPIMAGE\")\n"
        << "    run_as_root \"$cmd\"\n"
        << "}\n"
        << "\n"
        << "privileged_restore() {\n"
        << "    if rm -f \"$CURRENT_APPIMAGE\" 2>/dev/null && \\\n"
        << "       mv \"$CURRENT_APPIMAGE.bak\" \"$CURRENT_APPIMAGE\" 2>/dev/null; then\n"
        << "        chmod +x \"$CURRENT_APPIMAGE\" 2>/dev/null || true\n"
        << "        return 0\n"
        << "    fi\n"
        << "    local cmd\n"
        << "    cmd=$(printf 'rm -f %q && mv %q %q && chmod +x %q' \\\n"
        << "        \"$CURRENT_APPIMAGE\" \\\n"
        << "        \"$CURRENT_APPIMAGE.bak\" \"$CURRENT_APPIMAGE\" \\\n"
        << "        \"$CURRENT_APPIMAGE\")\n"
        << "    run_as_root \"$cmd\"\n"
        << "}\n"
        << "\n"
        << "rollback() {\n"
        << "    trap - ERR\n"
        << "    set +e\n"
        << "    if [ -f \"$CURRENT_APPIMAGE.bak\" ]; then\n"
        << "        privileged_restore 2>/dev/null || true\n"
        << "    fi\n"
        << "    nohup \"$CURRENT_APPIMAGE\" >/dev/null 2>&1 &\n"
        << "    rm -f \"$0\" 2>/dev/null\n"
        << "    exit 1\n"
        << "}\n"
        << "trap rollback ERR\n"
        << "\n"
        << "elapsed=0\n"
        << "while kill -0 \"$TARGET_PID\" 2>/dev/null; do\n"
        << "    sleep 1\n"
        << "    elapsed=$((elapsed + 1))\n"
        << "    if [ \"$elapsed\" -ge 30 ]; then break; fi\n"
        << "done\n"
        << "\n"
        << "privileged_replace\n"
        << "[ -x \"$CURRENT_APPIMAGE\" ]\n"
        << "nohup \"$CURRENT_APPIMAGE\" --updated >/dev/null 2>&1 &\n"
        << "\n"
        << "elapsed=0\n"
        << "while [ ! -f \"$FLAG\" ]; do\n"
        << "    sleep 1\n"
        << "    elapsed=$((elapsed + 1))\n"
        << "    if [ \"$elapsed\" -ge 20 ]; then break; fi\n"
        << "done\n"
        << "\n"
        << "if [ -f \"$FLAG\" ]; then\n"
        << "    rm -f \"$CURRENT_APPIMAGE.bak\" 2>/dev/null || \\\n"
        << "        run_as_root \"$(printf 'rm -f %q' \"$CURRENT_APPIMAGE.bak\")\" || true\n"
        << "    rm -f \"$FLAG\"\n"
        << "else\n"
        << "    rollback\n"
        << "fi\n"
        << "rm -f \"$0\"\n";

    file.close();
    if (!file.setPermissions(QFileDevice::ReadOwner | QFileDevice::WriteOwner |
                             QFileDevice::ExeOwner |
                             QFileDevice::ReadGroup | QFileDevice::ExeGroup |
                             QFileDevice::ReadOther | QFileDevice::ExeOther)) {
        current_error_ = "无法为更新脚本设置可执行权限: " + file.errorString();
        QFile::remove(script_path);
        return QString();
    }
    return script_path;
}

void UpdateManager::execute_script_and_quit(const QString& script_path) {
    LOG_MODULE("UpdateManager", "execute_script_and_quit", LOG_INFO, "执行更新脚本并退出程序");
#ifdef Q_OS_WIN
    bool ok = QProcess::startDetached("cmd.exe", {"/c", script_path});
#else
    bool ok = QProcess::startDetached("bash", {script_path});
#endif
    if (!ok) {
        current_error_ = "无法启动更新脚本";
        emit error_occurred(current_error_);
        return;
    }
    QTimer::singleShot(100, qApp, &QCoreApplication::quit);
}

bool UpdateManager::is_self_updatable() const {
#ifdef Q_OS_LINUX
    // AppImage：环境变量非空
    if (!qEnvironmentVariableIsEmpty("APPIMAGE")) return true;

    // Flatpak / Snap：由各自商店管理
    if (qEnvironmentVariableIsSet("FLATPAK_ID")) return false;
    if (qEnvironmentVariableIsSet("SNAP")) return false;

    // 落在系统包路径下（deb/rpm 安装）
    const QString path = QFileInfo(QCoreApplication::applicationFilePath()).canonicalFilePath();
    static const QStringList system_prefixes = {
        "/usr/", "/opt/", "/snap/", "/var/lib/", "/nix/"};
    for (const auto& prefix : system_prefixes) {
        if (path.startsWith(prefix)) return false;
    }
    return true; // 便携版/源码运行
#else
    return true;
#endif
}

QString UpdateManager::unsupported_update_hint() const {
#ifdef Q_OS_LINUX
    if (qEnvironmentVariableIsSet("FLATPAK_ID")) {
        return "当前为 Flatpak 版本，请通过 flatpak update 或软件中心更新";
    }
    if (qEnvironmentVariableIsSet("SNAP")) {
        return "当前为 Snap 版本，请通过 snap refresh 或软件中心更新";
    }
    const QString path = QFileInfo(QCoreApplication::applicationFilePath()).canonicalFilePath();
    if (path.startsWith("/usr/") || path.startsWith("/opt/") ||
        path.startsWith("/var/lib/") || path.startsWith("/nix/")) {
        return "当前为系统包管理器安装，请使用 apt/dnf/pacman 等工具更新";
    }
#endif
    return QString();
}

// moc -i 的原始输出：元对象定义（moc 不认识模块，由构建期 dglab_add_module_moc 生成）
#include "moc_UpdateManager.inc"
