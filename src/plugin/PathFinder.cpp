// Copyright (c) 2026 CrimsonSeraph(ltyy.leoyu@gmail.com)
// SPDX-License-Identifier: GPL-3.0-only

#include "PathFinder.h"
#include "SdkLog.h"

#include <algorithm>
#include <cctype>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <string>
#include <utility>
#include <vector>

#if defined(_WIN32)
// 注册表读取是 Windows 专有，全部隔离在本文件的 win 分支里
#ifndef NOMINMAX
#define NOMINMAX
#endif
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>
#endif

namespace {

    namespace fs = std::filesystem;

    // 写入用的容量上限，直接取自结果结构的字段大小
    constexpr std::size_t kPathCapacity = sizeof(DglabFindResult::path);
    constexpr std::size_t kSourceCapacity = sizeof(DglabFindResult::source);
    // 目录内查找最多访问的目录数，避免用户选定大目录时长时间扫描
    constexpr std::size_t kMaxScanDirectories = 4096;

    // RootCandidate - 一个 Steam 根目录候选以及它的来源标签
    struct RootCandidate {
        std::string path;
        const char* source;
    };

    /// @brief 路径文本转小写
    /// @param text 原文
    /// @return 小写化后的文本
    std::string to_lower_ascii(std::string text) {
        for (char& ch : text) {
            ch = static_cast<char>(std::tolower(static_cast<unsigned char>(ch)));
        }
        return text;
    }

    /// @brief 路径转 UTF-8：C++20 起 u8string 返回 char8_t 串
    /// @param path 文件系统路径
    /// @return UTF-8 路径文本
    std::string to_utf8(const fs::path& path) {
#if defined(__cpp_lib_char8_t)
        const std::u8string text = path.u8string();
        return std::string(text.begin(), text.end());
#else
        return path.u8string();
#endif
    }

    /// @brief UTF-8 文本转文件系统路径
    /// @param text UTF-8 文本
    /// @return 文件系统路径
    fs::path path_from_utf8(const std::string& text) {
#if defined(__cpp_lib_char8_t)
        return fs::path(std::u8string(text.begin(), text.end()));
#else
        return fs::u8path(text);
#endif
    }

    /// @brief 是否为目录
    /// @param path 文件系统路径
    /// @return 是否为目录
    bool path_is_directory(const fs::path& path) {
        std::error_code ec;
        const bool ok = fs::is_directory(path, ec);
        return ok && !ec;
    }

    /// @brief 读取环境变量
    /// @param name 环境变量名
    /// @return 环境变量值；未设置时为空串
    std::string env_value(const char* name) {
        const char* value = std::getenv(name);
        return value != nullptr ? std::string(value) : std::string();
    }

    /// @brief 用户主目录路径
    /// @return 主目录路径
    std::string home_directory() {
        std::string home = env_value("HOME");
        if (home.empty()) home = env_value("USERPROFILE");
        return home;
    }

#if defined(_WIN32)

    /// @brief 宽字符文本转 UTF-8
    /// @param text 宽字符文本
    /// @return UTF-8 文本
    std::string wide_to_utf8(const std::wstring& text) {
        if (text.empty()) return std::string();
        const int length = static_cast<int>(text.size());
        const int size = ::WideCharToMultiByte(CP_UTF8, 0, text.c_str(), length, nullptr, 0, nullptr, nullptr);
        if (size <= 0) return std::string();
        std::string result(static_cast<std::size_t>(size), '\0');
        ::WideCharToMultiByte(CP_UTF8, 0, text.c_str(), length, result.data(), size, nullptr, nullptr);
        return result;
    }

    /// @brief 读注册表字符串值：键不存在或类型不符都返回空串，不抛异常
    /// @param root 注册表根键
    /// @param subkey 子键路径
    /// @param value_name 值名称
    /// @return 字符串值；读取失败时为空串
    std::string registry_string_value(HKEY root, const wchar_t* subkey, const wchar_t* value_name) {
        HKEY key = nullptr;
        if (::RegOpenKeyExW(root, subkey, 0, KEY_QUERY_VALUE, &key) != ERROR_SUCCESS) {
            return std::string();
        }
        DWORD type = 0;
        DWORD bytes = 0;
        std::string result;
        if (::RegQueryValueExW(key, value_name, nullptr, &type, nullptr, &bytes) == ERROR_SUCCESS &&
            (type == REG_SZ || type == REG_EXPAND_SZ) && bytes >= sizeof(wchar_t)) {
            std::wstring buffer(static_cast<std::size_t>(bytes) / sizeof(wchar_t) + 1, L'\0');
            if (::RegQueryValueExW(key, value_name, nullptr, &type, reinterpret_cast<LPBYTE>(buffer.data()),
                    &bytes) == ERROR_SUCCESS) {
                buffer.resize(static_cast<std::size_t>(bytes) / sizeof(wchar_t));
                while (!buffer.empty() && buffer.back() == L'\0')
                    buffer.pop_back();
                result = wide_to_utf8(buffer);
            }
        }
        ::RegCloseKey(key);
        return result;
    }

    /// @brief 先读 WOW6432Node 的 32 位视图，再补一次 64 位视图
    /// @return Steam 安装路径；未找到时为空串
    std::string registry_steam_install_path() {
        const wchar_t* const subkeys[] = {
            L"SOFTWARE\\WOW6432Node\\Valve\\Steam",
            L"SOFTWARE\\Valve\\Steam",
        };
        for (const wchar_t* subkey : subkeys) {
            const std::string value = registry_string_value(HKEY_LOCAL_MACHINE, subkey, L"InstallPath");
            if (!value.empty()) return value;
        }
        // 两个注册表视图都没登记：Steam 根只剩常见安装目录，属于关键探测失败分支（每次查找只报一条）
        dglab_sdk_internal::report_log(DGLAB_SDK_LOG_DEBUG, "registry_steam_install_path",
            "注册表未登记 Steam 安装路径");
        return std::string();
    }

    /// @brief Program Files 一类的安装根：非 Steam 游戏与传统安装目录
    /// @return 可能的安装根目录
    std::vector<std::string> program_files_roots() {
        std::vector<std::string> roots;
        const std::string pf86 = env_value("ProgramFiles(x86)");
        const std::string pf = env_value("ProgramFiles");
        if (!pf86.empty()) roots.push_back(pf86);
        if (!pf.empty()) roots.push_back(pf);
        roots.push_back("C:\\Program Files (x86)");
        roots.push_back("C:\\Program Files");
        return roots;
    }

#endif // _WIN32

    /// @brief Steam 根目录候选：注册表优先，其后是常见安装路径，整段只做目录存在判断
    /// @return 候选根目录列表
    std::vector<RootCandidate> steam_root_candidates() {
        std::vector<RootCandidate> roots;
#if defined(_WIN32)
        const std::string from_registry = registry_steam_install_path();
        if (!from_registry.empty()) roots.push_back({from_registry, "registry"});
        for (const std::string& base : program_files_roots()) {
            roots.push_back({to_utf8(fs::path(base) / "Steam"), "known-path"});
        }
#elif defined(__APPLE__)
        roots.push_back({"/Applications/Steam.app", "known-path"});
        const std::string home = home_directory();
        if (!home.empty()) {
            roots.push_back({to_utf8(fs::path(home) / "Library" / "Application Support" / "Steam"),
                "known-path"});
        }
#else
        const std::string home = home_directory();
        if (!home.empty()) {
            roots.push_back({to_utf8(fs::path(home) / ".steam" / "steam"), "known-path"});
            roots.push_back({to_utf8(fs::path(home) / ".local" / "share" / "Steam"), "known-path"});
        }
#endif
        return roots;
    }

    /// @brief 非 Steam 安装的根目录：只有 Windows 有传统安装目录，其它平台留空
    /// @return 候选根目录列表
    std::vector<std::string> standalone_root_candidates() {
        std::vector<std::string> roots;
#if defined(_WIN32)
        roots = program_files_roots();
#endif
        return roots;
    }

    /// @brief 轻量 VDF 词法切分：只认引号字符串、花括号与注释，够解析 libraryfolders.vdf
    /// @param text VDF 文本
    /// @return 切分出的词元
    std::vector<std::string> vdf_tokens(const std::string& text) {
        std::vector<std::string> tokens;
        std::size_t index = 0;
        while (index < text.size()) {
            const char ch = text[index];
            if (std::isspace(static_cast<unsigned char>(ch))) {
                ++index;
                continue;
            }
            // 行注释 // 一直到行尾
            if (ch == '/' && index + 1 < text.size() && text[index + 1] == '/') {
                while (index < text.size() && text[index] != '\n')
                    ++index;
                continue;
            }
            if (ch == '{' || ch == '}') {
                tokens.emplace_back(1, ch);
                ++index;
                continue;
            }
            if (ch == '"') {
                ++index;
                std::string value;
                while (index < text.size() && text[index] != '"') {
                    // VDF 只把 \\ 与 \" 当转义，其它反斜杠原样保留
                    if (text[index] == '\\' && index + 1 < text.size()) {
                        const char next = text[index + 1];
                        if (next == '\\' || next == '"') {
                            value.push_back(next);
                            index += 2;
                            continue;
                        }
                    }
                    value.push_back(text[index]);
                    ++index;
                }
                ++index;
                tokens.push_back(value);
                continue;
            }
            std::string bare;
            while (index < text.size() && !std::isspace(static_cast<unsigned char>(text[index])) &&
                   text[index] != '"' && text[index] != '{' && text[index] != '}') {
                bare.push_back(text[index]);
                ++index;
            }
            tokens.push_back(bare);
        }
        return tokens;
    }

    /// @brief 解析 libraryfolders.vdf 里登记的库路径，只取 "path" 的值
    /// @param vdf_path 库目录配置文件路径
    /// @return 库目录列表
    std::vector<std::string> parse_library_paths(const fs::path& vdf_path) {
        std::vector<std::string> paths;
        std::ifstream stream(vdf_path, std::ios::binary);
        if (!stream) return paths;
        const std::string text((std::istreambuf_iterator<char>(stream)), std::istreambuf_iterator<char>());
        const std::vector<std::string> tokens = vdf_tokens(text);
        for (std::size_t index = 0; index + 1 < tokens.size(); ++index) {
            if (to_lower_ascii(tokens[index]) == "path") paths.push_back(tokens[index + 1]);
        }
        return paths;
    }

    /// @brief 某个 Steam 根目录登记的附加库，主库不重复返回，只收真实存在的目录
    /// @param steam_root Steam 根目录
    /// @return 额外的库目录列表
    std::vector<std::string> extra_library_folders(const std::string& steam_root) {
        std::vector<std::string> libraries;
        const std::vector<std::string> declared =
            parse_library_paths(fs::path(steam_root) / "steamapps" / "libraryfolders.vdf");
        const std::string root_lower = to_lower_ascii(steam_root);
        for (const std::string& entry : declared) {
            if (entry.empty() || to_lower_ascii(entry) == root_lower) continue;
            if (!path_is_directory(path_from_utf8(entry))) continue;
            libraries.push_back(entry);
        }
        return libraries;
    }

    /// @brief 在 <库>/steamapps/common 下按目录名不区分大小写找游戏目录
    /// @param library_root 库根目录
    /// @param game_name 游戏目录名
    /// @return 游戏目录路径；未找到时为空串
    std::string find_steam_game_dir(const std::string& library_root, const char* game_name) {
        const fs::path common = fs::path(library_root) / "steamapps" / "common";
        std::error_code ec;
        fs::directory_iterator iterator(common, ec);
        if (ec) return std::string();
        const std::string wanted = to_lower_ascii(game_name);
        for (const fs::directory_iterator end; iterator != end; iterator.increment(ec)) {
            if (ec) return std::string();
            const fs::path entry = iterator->path();
            if (!path_is_directory(entry)) continue;
            if (to_lower_ascii(to_utf8(entry.filename())) == wanted) return to_utf8(entry);
        }
        return std::string();
    }

    /// @brief 文件名是否命中 exe_names（不区分大小写）
    /// @param file 文件路径
    /// @param profile 查找线索
    /// @return 命中返回 true
    bool file_name_matches(const fs::path& file, const DglabSearchProfile& profile) {
        if (profile.exe_count <= 0 || profile.exe_names == nullptr) return false;
        const std::string name = to_lower_ascii(to_utf8(file.filename()));
        for (int i = 0; i < profile.exe_count; ++i) {
            if (profile.exe_names[i] != nullptr && name == to_lower_ascii(profile.exe_names[i])) {
                return true;
            }
        }
        return false;
    }

    /// @brief 目录（含不超过 max_depth 的子目录）里是否有 exe_names 指定的可执行文件
    /// @param root 起始目录
    /// @param profile 查找线索；未给 exe_names 时任意存在的目录都算命中
    /// @param max_depth 向下层数，0 只查本层
    /// @return 命中返回 true
    bool dir_contains_exe(const fs::path& root, const DglabSearchProfile& profile, int max_depth) {
        if (profile.exe_count <= 0 || profile.exe_names == nullptr) {
            return path_is_directory(root);
        }
        if (!path_is_directory(root)) return false;

        std::vector<std::pair<fs::path, int>> pending;
        pending.emplace_back(root, 0);
        std::size_t visited = 0;
        while (!pending.empty() && visited < kMaxScanDirectories) {
            const fs::path dir = pending.back().first;
            const int depth = pending.back().second;
            pending.pop_back();
            ++visited;

            std::error_code ec;
            fs::directory_iterator iterator(dir, ec);
            if (ec) continue;
            for (const fs::directory_iterator end; iterator != end; iterator.increment(ec)) {
                if (ec) break;
                const fs::directory_entry& entry = *iterator;
                if (entry.is_regular_file(ec)) {
                    if (file_name_matches(entry.path(), profile)) return true;
                }
                else if (depth < max_depth && entry.is_directory(ec)) {
                    pending.emplace_back(entry.path(), depth + 1);
                }
            }
        }
        return false;
    }

    /// @brief 在用户给定目录内浅层查找所需程序
    /// @param root 用户选定目录
    /// @param profile 查找线索
    /// @param hit 命中目录输出
    /// @return 命中返回 true
    bool find_in_given_dir(const fs::path& root, const DglabSearchProfile& profile, std::string* hit) {
        if (!path_is_directory(root)) return false;

        std::vector<fs::path> candidates;
        candidates.push_back(root);
        if (profile.steam_name != nullptr && profile.steam_name[0] != '\0') {
            candidates.push_back(root / path_from_utf8(profile.steam_name));
        }
        if (profile.dir_names != nullptr) {
            for (int i = 0; i < profile.dir_count; ++i) {
                if (profile.dir_names[i] != nullptr && profile.dir_names[i][0] != '\0') {
                    candidates.push_back(root / path_from_utf8(profile.dir_names[i]));
                }
            }
        }
        std::error_code ec;
        fs::directory_iterator iterator(root, ec);
        if (!ec) {
            for (const fs::directory_iterator end; iterator != end; iterator.increment(ec)) {
                if (ec) break;
                if (iterator->is_directory(ec)) {
                    candidates.push_back(iterator->path());
                }
            }
        }

        const bool needs_exe = profile.exe_count > 0 && profile.exe_names != nullptr;
        for (const fs::path& candidate : candidates) {
            if (!path_is_directory(candidate)) continue;
            if (!needs_exe || dir_contains_exe(candidate, profile, 3)) {
                *hit = to_utf8(candidate);
                return true;
            }
        }
        return false;
    }

    /// @brief 清空结果结构
    /// @param out 结果结构
    void clear_result(DglabFindResult* out) {
        out->found = 0;
        out->path[0] = '\0';
        out->source[0] = '\0';
        out->detail[0] = '\0';
    }

    /// @brief 按当前平台从要求文件里取文件名
    /// @param file 文件要求
    /// @return 文件名；该平台不要求时返回 nullptr
    const char* platform_file_name(const DglabRequiredFile& file) {
#if defined(_WIN32)
        if (file.windows != nullptr && file.windows[0] != '\0') return file.windows;
#elif defined(__APPLE__)
        if (file.macos != nullptr && file.macos[0] != '\0') return file.macos;
#else
        if (file.linux != nullptr && file.linux[0] != '\0') return file.linux;
#endif
        if (file.name != nullptr && file.name[0] != '\0') return file.name;
        return nullptr;
    }

    /// @brief 校验目录是否满足附加文件要求
    /// @param dir 目录（UTF-8）
    /// @param requirements 附加文件要求，可为空
    /// @param out 校验结果；为空时只返回是否通过
    /// @return 全部满足返回 true
    bool check_requirements_impl(const std::string& dir, const DglabFileRequirements* requirements,
        DglabRequirementResult* out) {
        if (out != nullptr) {
            std::memset(out, 0, sizeof(*out));
            out->ok = 1;
        }
        if (requirements == nullptr || requirements->items == nullptr || requirements->item_count <= 0) {
            return true;
        }
        const fs::path root = path_from_utf8(dir);
        if (!path_is_directory(root)) {
            if (out != nullptr) {
                out->ok = 0;
                std::snprintf(out->detail, sizeof(out->detail), "目录不存在: %s", dir.c_str());
            }
            return false;
        }
        for (int i = 0; i < requirements->item_count; ++i) {
            const DglabFileRequirement& item = requirements->items[i];
            const char* id = (item.id != nullptr) ? item.id : "";
            const char* label = (item.label != nullptr && item.label[0] != '\0') ? item.label : id;
            bool item_ok = true;
            std::string missing_name;
            std::string found_path;
            for (int index = 0; index < item.file_count && item.files != nullptr; ++index) {
                const char* name = platform_file_name(item.files[index]);
                if (name == nullptr) {
                    continue;
                }
                const fs::path target = root / path_from_utf8(name);
                std::error_code ec;
                if (!fs::is_regular_file(target, ec) || ec) {
                    item_ok = false;
                    missing_name = name;
                    break;
                }
                found_path = to_utf8(target);
            }
            if (item_ok) {
                if (out != nullptr && !found_path.empty()) {
                    std::snprintf(out->path, sizeof(out->path), "%s", found_path.c_str());
                }
                continue;
            }
            if (out != nullptr) {
                out->ok = 0;
                std::snprintf(out->missing_id, sizeof(out->missing_id), "%s", id);
                std::snprintf(out->detail, sizeof(out->detail), "%s 缺少文件 %s（目录 %s）", label,
                    missing_name.c_str(), dir.c_str());
            }
            return false;
        }
        return true;
    }

    /// @brief 校验命中目录的附加文件要求，失败时写入查找结果并上报
    /// @param out 查找结果
    /// @param dir 校验目录
    /// @param profile 查找线索
    /// @param function 上报用的函数名
    /// @return 通过返回 true
    bool requirement_passes(DglabFindResult* out, const std::string& dir, const DglabSearchProfile* profile,
        const char* function) {
        if (profile->requirements == nullptr) {
            return true;
        }
        DglabRequirementResult result{};
        if (check_requirements_impl(dir, profile->requirements, &result)) {
            return true;
        }
        clear_result(out);
        std::snprintf(out->detail, sizeof(out->detail), "%s", result.detail);
        dglab_sdk_internal::report_log(DGLAB_SDK_LOG_WARN, function, result.detail);
        return false;
    }

    /// @brief 查找线索是否至少给出 steam_name 或 dir_names 之一
    /// @param profile 查找线索
    /// @return 有效返回 true
    bool profile_valid(const DglabSearchProfile* profile) {
        if (profile == nullptr) return false;
        const bool has_steam = profile->steam_name != nullptr && profile->steam_name[0] != '\0';
        const bool has_dirs = profile->dir_names != nullptr && profile->dir_count > 0;
        return has_steam || has_dirs;
    }

    /// @brief 把命中结果写进调用方结构，路径过长时截断并给出可识别码
    /// @param out 结果输出缓冲
    /// @param path 找到的目录
    /// @param source 结果来源
    /// @return 结果状态码
    int write_result(DglabFindResult* out, const std::string& path, const char* source) {
        std::snprintf(out->path, kPathCapacity, "%s", path.c_str());
        std::snprintf(out->source, kSourceCapacity, "%s", source);
        out->found = 1;
        return std::strlen(path.c_str()) < kPathCapacity ? DGLAB_FIND_FOUND : DGLAB_SDK_ERROR_TRUNCATED;
    }

    /// @brief 写命中结果并上报一条命中诊断
    /// @param out 结果输出缓冲
    /// @param path 找到的目录
    /// @param source 结果来源
    /// @param function 上报用的函数名
    /// @return 结果状态码
    int finish_result(DglabFindResult* out, const std::string& path, const char* source, const char* function) {
        const int code = write_result(out, path, source);
        char message[512];
        std::snprintf(message, sizeof(message), "命中 source=%s path=%s", source, path.c_str());
        dglab_sdk_internal::report_log(
            code == DGLAB_FIND_FOUND ? DGLAB_SDK_LOG_INFO : DGLAB_SDK_LOG_WARN, function, message);
        return code;
    }

    /// @brief 未命中的统一上报
    /// @param function 上报用的函数名
    /// @param message 诊断文本
    /// @return DGLAB_FIND_NOT_FOUND
    int miss_result(const char* function, const char* message) {
        dglab_sdk_internal::report_log(DGLAB_SDK_LOG_WARN, function, message);
        return DGLAB_FIND_NOT_FOUND;
    }

    /// @brief 在 Steam 库中按 steam_name 找目录
    /// @param profile 查找线索
    /// @param path 命中目录输出
    /// @param source 命中来源输出
    /// @return 命中返回 true
    bool lookup_steam(const DglabSearchProfile& profile, std::string* path, const char** source) {
        if (profile.steam_name == nullptr || profile.steam_name[0] == '\0') return false;
        for (const RootCandidate& root : steam_root_candidates()) {
            const std::string hit = find_steam_game_dir(root.path, profile.steam_name);
            if (!hit.empty()) {
                *path = hit;
                *source = std::strcmp(root.source, "registry") == 0 ? "steam-registry" : "steam-known";
                return true;
            }
            for (const std::string& library : extra_library_folders(root.path)) {
                const std::string library_hit = find_steam_game_dir(library, profile.steam_name);
                if (!library_hit.empty()) {
                    *path = library_hit;
                    *source = "steam-vdf";
                    return true;
                }
            }
        }
        return false;
    }

    /// @brief 在非 Steam 安装根下按 dir_names 找目录
    /// @param profile 查找线索
    /// @param path 命中目录输出
    /// @return 命中返回 true
    bool lookup_standalone(const DglabSearchProfile& profile, std::string* path, const char** source) {
        if (profile.dir_names == nullptr || profile.dir_count <= 0) return false;
        for (const std::string& base : standalone_root_candidates()) {
            for (int i = 0; i < profile.dir_count; ++i) {
                if (profile.dir_names[i] == nullptr || profile.dir_names[i][0] == '\0') continue;
                const fs::path candidate = path_from_utf8(base) / path_from_utf8(profile.dir_names[i]);
                if (path_is_directory(candidate)) {
                    *path = to_utf8(candidate);
                    *source = "known-path";
                    return true;
                }
            }
        }
        return false;
    }

} // namespace

/// @brief 查询 SDK 版本号
/// @return 版本号
const char* dglab_sdk_version(void) {
    return DGLAB_SDK_VERSION;
}

/// @brief 按插件声明的线索查找程序目录
/// @param profile 查找线索
/// @param out 结果输出缓冲
/// @return 结果状态码
int dglab_find_program(const DglabSearchProfile* profile, DglabFindResult* out) {
    if (out == nullptr) return DGLAB_SDK_ERROR_ARGUMENT;
    clear_result(out);
    if (!profile_valid(profile)) {
        dglab_sdk_internal::report_log(DGLAB_SDK_LOG_WARN, "dglab_find_program", "查找线索为空");
        return DGLAB_SDK_ERROR_ARGUMENT;
    }

    try {
        std::string path;
        const char* source = nullptr;
        const bool steam_first = profile->prefer_steam != 0;
        bool hit = false;
        if (steam_first) {
            hit = lookup_steam(*profile, &path, &source) || lookup_standalone(*profile, &path, &source);
        }
        else {
            hit = lookup_standalone(*profile, &path, &source) || lookup_steam(*profile, &path, &source);
        }
        if (hit) {
            if (!requirement_passes(out, path, profile, "dglab_find_program")) {
                return DGLAB_SDK_ERROR_REQUIREMENT;
            }
            return finish_result(out, path, source, "dglab_find_program");
        }
        return miss_result("dglab_find_program", "未找到所需程序目录");
    }
    catch (...) {
        clear_result(out);
        dglab_sdk_internal::report_log(DGLAB_SDK_LOG_ERROR, "dglab_find_program", "查找过程中抛出异常，已按内部错误返回");
        return DGLAB_SDK_ERROR_INTERNAL;
    }
}

/// @brief 在指定目录内查找所需程序
/// @param root 起始目录
/// @param profile 查找线索
/// @param out 结果输出缓冲
/// @return 结果状态码
int dglab_find_program_in(const char* root, const DglabSearchProfile* profile, DglabFindResult* out) {
    if (out == nullptr) return DGLAB_SDK_ERROR_ARGUMENT;
    clear_result(out);
    if (root == nullptr || root[0] == '\0' || !profile_valid(profile)) {
        dglab_sdk_internal::report_log(DGLAB_SDK_LOG_WARN, "dglab_find_program_in", "参数无效");
        return DGLAB_SDK_ERROR_ARGUMENT;
    }

    try {
        std::string hit;
        if (!find_in_given_dir(path_from_utf8(root), *profile, &hit)) {
            return miss_result("dglab_find_program_in", "指定目录下未找到所需程序");
        }
        if (!requirement_passes(out, hit, profile, "dglab_find_program_in")) {
            return DGLAB_SDK_ERROR_REQUIREMENT;
        }
        return finish_result(out, hit, "given-dir", "dglab_find_program_in");
    }
    catch (...) {
        clear_result(out);
        dglab_sdk_internal::report_log(DGLAB_SDK_LOG_ERROR, "dglab_find_program_in", "查找过程中抛出异常，已按内部错误返回");
        return DGLAB_SDK_ERROR_INTERNAL;
    }
}

/// @brief 校验用户选定的文件或目录
/// @param path 用户选定的路径
/// @param profile 查找线索
/// @param out 结果输出缓冲
/// @return 结果状态码
int dglab_probe_program(const char* path, const DglabSearchProfile* profile, DglabFindResult* out) {
    if (out == nullptr) return DGLAB_SDK_ERROR_ARGUMENT;
    clear_result(out);
    if (path == nullptr || path[0] == '\0' || !profile_valid(profile)) {
        dglab_sdk_internal::report_log(DGLAB_SDK_LOG_WARN, "dglab_probe_program", "参数无效");
        return DGLAB_SDK_ERROR_ARGUMENT;
    }

    try {
        const fs::path target = path_from_utf8(path);
        std::error_code ec;
        if (fs::is_regular_file(target, ec) && !ec) {
            if (!file_name_matches(target, *profile)) {
                return miss_result("dglab_probe_program", "所选文件不是插件所需程序");
            }
            if (!requirement_passes(out, to_utf8(target.parent_path()), profile, "dglab_probe_program")) {
                return DGLAB_SDK_ERROR_REQUIREMENT;
            }
            return finish_result(out, to_utf8(target), "given-file", "dglab_probe_program");
        }
        if (path_is_directory(target)) {
            std::string hit;
            if (!find_in_given_dir(target, *profile, &hit)) {
                return miss_result("dglab_probe_program", "所选目录下未找到插件所需程序");
            }
            if (!requirement_passes(out, hit, profile, "dglab_probe_program")) {
                return DGLAB_SDK_ERROR_REQUIREMENT;
            }
            return finish_result(out, hit, "given-dir", "dglab_probe_program");
        }
        return miss_result("dglab_probe_program", "所选路径不存在");
    }
    catch (...) {
        clear_result(out);
        dglab_sdk_internal::report_log(DGLAB_SDK_LOG_ERROR, "dglab_probe_program", "校验过程中抛出异常，已按内部错误返回");
        return DGLAB_SDK_ERROR_INTERNAL;
    }
}

/// @brief 校验目录是否满足附加文件要求
/// @param dir 目录
/// @param requirements 附加文件要求
/// @param out 校验结果
/// @return 结果状态码
int dglab_check_requirements(const char* dir, const DglabFileRequirements* requirements, DglabRequirementResult* out) {
    if (out == nullptr) return DGLAB_SDK_ERROR_ARGUMENT;
    std::memset(out, 0, sizeof(*out));
    if (dir == nullptr || dir[0] == '\0') {
        dglab_sdk_internal::report_log(DGLAB_SDK_LOG_WARN, "dglab_check_requirements", "参数无效");
        return DGLAB_SDK_ERROR_ARGUMENT;
    }
    try {
        if (check_requirements_impl(dir, requirements, out)) {
            out->ok = 1;
            return DGLAB_FIND_FOUND;
        }
        dglab_sdk_internal::report_log(DGLAB_SDK_LOG_WARN, "dglab_check_requirements", out->detail);
        return DGLAB_FIND_NOT_FOUND;
    }
    catch (...) {
        std::memset(out, 0, sizeof(*out));
        dglab_sdk_internal::report_log(DGLAB_SDK_LOG_ERROR, "dglab_check_requirements",
            "校验过程中抛出异常，已按内部错误返回");
        return DGLAB_SDK_ERROR_INTERNAL;
    }
}

/// @brief 内建 BepInEx 5 文件要求
/// @return 要求集合常量
const DglabFileRequirements* dglab_bepinex5_requirements(void) {
    static const DglabRequiredFile files[] = {
        {nullptr, "winhttp.dll", "libdoorstop.dylib", "libdoorstop.so"},
    };
    static const DglabFileRequirement items[] = {
        {"bepinex5", "BepInEx 5", files, 1},
    };
    static const DglabFileRequirements requirements = {items, 1};
    return &requirements;
}
